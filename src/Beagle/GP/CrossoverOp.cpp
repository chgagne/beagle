/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Lesser General Public License as
 *  published by the Free Software Foundation, version 3 of the License.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU Lesser General Public License and GNU General Public License for
 *  more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License and GNU General Public License along with this library.
 *  If not, see <http://www.gnu.org/licenses/>.
 *
 *  Contact:
 *  Christian Gagne
 *  Laboratoire de vision et systemes numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec (Quebec), Canada  G1V 0A6
 *  https://christiangagne.net
 *  https://github.com/chgagne/beagle
 *
 */

/*!
 *  \file   Beagle/GP/CrossoverOp.cpp
 *  \brief  Implementation of the class GP::CrossoverOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

#include <algorithm>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs a GP crossover operator.
 *  \param inMatingPbName Register key of the mating probability.
 *  \param inDistribPbName Register key of the probability that a crossover point
 *    is a branch.
 *  \param inName Name of the operator.
 */
GP::CrossoverOp::CrossoverOp(std::string inMatingPbName,
                             std::string inDistribPbName,
                             std::string inName) :
	Beagle::EC::CrossoverOp(inMatingPbName, inName),
	mDistribPbName(inDistribPbName)
{ }


/*!
 *  \brief Registers the parameters of the operator (see the class description).
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers the mating probability with the GP default 0.8 before calling
 *  Beagle::EC::CrossoverOp::registerParams(), which then finds the key already
 *  registered and keeps it.
 */
void GP::CrossoverOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription(
			"Individual crossover probability",
			"Double",
			"0.8",
			"Individual crossover probability at each generation.");
		mMatingProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMatingProbaName, new Double(0.8), lDescription));
	}
	Beagle::EC::CrossoverOp::registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Probability that a crossover point is a branch ";
		lOSS << "(node with sub-trees). Value of 1.0 means that all crossover points are ";
		lOSS << "branches, and value of 0.0 means that all crossover points are leaves.";
		Register::Description lDescription(
			"Crossover distribution prob.",
			"Float",
			"0.9",
			lOSS.str());
		mDistributionProba = castHandleT<Float>(
			ioSystem.getRegister().insertEntry(mDistribPbName, new Float(0.9f), lDescription));
	}
	{
		Register::Description lDescription(
			"Maximum tree depth",
			"UInt",
			"17",
			"Maximum allowed depth for the trees.");
		mMaxTreeDepth = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("gp.tree.maxdepth", new UInt(17), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Maximum number of attempts to modify a GP tree in a genetic ";
		lOSS << "operation. As there is topological constraints on GP trees (i.e. tree ";
		lOSS << "depth limit), it is often necessary to try a genetic operation several times.";
		Register::Description lDescription(
			"Max number of attempts",
			"UInt",
			"2",
			lOSS.str());
		mNumberAttempts = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("gp.try", new UInt(2), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes the operator and checks the primitive sets.
 *  \param ioSystem System of the evolution.
 *  \throw Beagle::RunTimeException If a primitive set holds invokers or arguments (see
 *    checkNoInvokers()).
 */
void GP::CrossoverOp::init(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle::EC::CrossoverOp::init(ioSystem);
	checkNoInvokers(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Stops when a primitive set holds invokers (ADFs, modules) or their arguments.
 *  \param ioSystem System whose component `GP-PrimitiveSuperSet` is checked; the
 *    check is skipped when there is none.
 *  \throw Beagle::RunTimeException If a primitive set holds a Beagle::GP::Invoker or a
 *    Beagle::GP::Argument; the message names the set, the primitives and the
 *    operator to use instead.
 *
 *  This crossover exchanges subtrees between trees of the same primitive set without
 *  validating the result, so a subtree holding an ADF call, a module call or an argument
 *  can land in a tree where it is not valid (an ADF calling its own tree or an earlier one,
 *  a call whose number of arguments differs from the invoked tree, an argument beyond the
 *  arguments of the receiving tree), which crashes the evaluation.
 *  STGP::CrossoverConstrainedOp validates each exchange and must be used instead.
 */
void GP::CrossoverOp::checkNoInvokers(Beagle::System& ioSystem) const
{
	Beagle_StackTraceBeginM();
	GP::PrimitiveSuperSet::Handle lSuperSet =
		castHandleT<GP::PrimitiveSuperSet>(ioSystem.getComponent("GP-PrimitiveSuperSet"));
	if(lSuperSet == NULL) return;
	for(unsigned int i = 0; i < lSuperSet->size(); ++i) {
		const GP::PrimitiveSet& lSet = *(*lSuperSet)[i];
		std::string             lNames;
		for(unsigned int j = 0; j < lSet.size(); ++j) {
			const GP::Primitive* lPrimitive = lSet[j].getPointer();
			if((dynamic_cast<const GP::Invoker*>(lPrimitive) == NULL) &&
			   (dynamic_cast<const GP::Argument*>(lPrimitive) == NULL)) continue;
			if(lNames.empty() == false) lNames += ", ";
			lNames += std::string("'") + lPrimitive->getName() + "'";
		}
		if(lNames.empty() == false) {
			throw Beagle_RunTimeExceptionM(
				std::string("The operator '") + getName() + "' (plain GP crossover) cannot be used with " +
				"invokers (ADFs, modules) or arguments in the primitive sets, but the " + uint2ordinal(i + 1) +
				" primitive set holds " + lNames + ". It exchanges subtrees without validating them, which " +
				"breaks the calls between trees. Use 'GP-CrossoverConstrainedOp' (STGP package) instead.");
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Exchanges a subtree of one GP individual with a subtree of another.
 *  \param ioIndiv1 First parent, a Beagle::GP::Individual; modified in place.
 *  \param ioContext1 Context of the first parent, a Beagle::GP::Context; its
 *    randomizer draws the first point.
 *  \param ioIndiv2 Second parent, a Beagle::GP::Individual; modified in place.
 *  \param ioContext2 Context of the second parent; its randomizer draws the
 *    second point.
 *  \return True if an attempt succeeded and the subtrees were exchanged, false if
 *    every attempt failed and the individuals are unchanged.
 *  \throw Beagle::ValidationException If `gp.try` is 0.
 *
 *  Follows the algorithm of the class description. The two individuals must be
 *  distinct objects and the first must hold at least one tree (checked in Debug
 *  builds only). The genotype handles and indices of the contexts are restored;
 *  their call stacks are left on the path to the last points examined.
 */
bool GP::CrossoverOp::mate(Beagle::Individual& ioIndiv1, Beagle::Context& ioContext1,
                           Beagle::Individual& ioIndiv2, Beagle::Context& ioContext2)
{
	Beagle_StackTraceBeginM();
	// Initial parameters checks
	Beagle_AssertM(&ioIndiv1 != &ioIndiv2);
	Beagle_AssertM(ioIndiv1.size() > 0);
	Beagle_ValidateParameterM(mNumberAttempts->getWrappedValue() > 0, "gp.try", ">0");

	// Cast method arguments.
	GP::Individual& lIndiv1 = castObjectT<GP::Individual&>(ioIndiv1);
	GP::Individual& lIndiv2 = castObjectT<GP::Individual&>(ioIndiv2);
	GP::Context&    lContext1 = castObjectT<GP::Context&>(ioContext1);
	GP::Context&    lContext2 = castObjectT<GP::Context&>(ioContext2);

	// Get parameters in local values, with the total number of nodes of an individual.
	bool             lMatingDone = false;
	float            lDistrProba = mDistributionProba->getWrappedValue();
	unsigned int     lMaxTreeDepth = mMaxTreeDepth->getWrappedValue();
	GP::Tree::Handle lOldTreeHandle1 = lContext1.getGenotypeHandle();
	unsigned int     lOldTreeIndex1 = lContext1.getGenotypeIndex();
	GP::Tree::Handle lOldTreeHandle2 = lContext2.getGenotypeHandle();
	unsigned int     lOldTreeIndex2 = lContext2.getGenotypeIndex();
	unsigned int     lSizeIndiv1 = 0;
	for(unsigned int i = 0; i < lIndiv1.size(); i++) lSizeIndiv1 += lIndiv1[i]->size();

	Beagle_LogDebugM(
		ioContext1.getSystem().getLogger(),
		"Individuals to mate (before GP crossover)");
	Beagle_LogDebugM(
		ioContext1.getSystem().getLogger(),
		lIndiv1);
	Beagle_LogDebugM(
		ioContext1.getSystem().getLogger(),
		lIndiv2);

	// Crossover loop. Try the given number of attempts to mate two individuals.
	for(unsigned int lAttempt = 0; lAttempt < mNumberAttempts->getWrappedValue(); lAttempt++) {

		// Choose a node in all the individual node.
		unsigned int lChoosenNode1 =
			lContext1.getSystem().getRandomizer().rollInteger(0, lSizeIndiv1 - 1);

		// Get the tree in which the choosen node is. Change the global
		// node index to the tree's index.
		unsigned int lChoosenTree1 = 0;
		for(; lChoosenTree1 < lIndiv1.size(); lChoosenTree1++) {
			if(lChoosenNode1 < lIndiv1[lChoosenTree1]->size()) break;
			Beagle_AssertM(lChoosenNode1 >= lIndiv1[lChoosenTree1]->size());
			lChoosenNode1 -= lIndiv1[lChoosenTree1]->size();
		}
		Beagle_AssertM(lChoosenTree1 < lIndiv1.size());

		// Choose a type of node (branch or leaf) following the
		// distribution probability and change the node for another node
		// of the same tree if the types mismatch.
		GP::Tree&          lTree1 = *lIndiv1[lChoosenTree1];
		const unsigned int lPrimitiveSetIndex1 = lTree1.getPrimitiveSetIndex();
		if(lTree1.size() > 1) {
			bool lTypeNode1 =
				(lContext1.getSystem().getRandomizer().rollUniform(0.0, 1.0) < lDistrProba);
			while((lTree1[lChoosenNode1].mPrimitive->getNumberArguments() != 0) != lTypeNode1) {
				lChoosenNode1 = lContext1.getSystem().getRandomizer().rollInteger(0, lTree1.size() - 1);
			}
		}

		// Choose a node in the second individual from a tree with the same primitive set index.
		unsigned int lSizeIndiv2 = 0;
		for(unsigned int i = 0; i < lIndiv2.size(); i++) {
			if(lIndiv2[i]->getPrimitiveSetIndex() == lPrimitiveSetIndex1) {
				lSizeIndiv2 += lIndiv2[i]->size();
			}
		}

		// Check to see that there is at least one node that can be selected
		if(lSizeIndiv2 == 0) {
			Beagle_LogVerboseM(
				ioContext1.getSystem().getLogger(),
				std::string("Crossover attempt failed:  The tree chosen from the first individual has") +
					" a primitive set index of " + uint2str(lPrimitiveSetIndex1) +
					" and there are no trees in the second individual with that primitive set index");
			continue;
		}

		// Choose a node in the second individual
		unsigned int lChoosenNode2 = lContext2.getSystem().getRandomizer().rollInteger(0, lSizeIndiv2 - 1);

		// Find which tree the choosen node is in.
		unsigned int lChoosenTree2 = 0;
		for(; lChoosenTree2 < lIndiv2.size(); lChoosenTree2++) {
			if(lIndiv2[lChoosenTree2]->getPrimitiveSetIndex() == lPrimitiveSetIndex1) {
				if(lChoosenNode2 < lIndiv2[lChoosenTree2]->size()) break;
				Beagle_AssertM(lChoosenNode2 >= lIndiv2[lChoosenTree2]->size());
				lChoosenNode2 -= lIndiv2[lChoosenTree2]->size();
			}
		}
		Beagle_AssertM(lChoosenTree2 < lIndiv2.size());
		GP::Tree& lTree2 = *lIndiv2[lChoosenTree2];

		// Choose a type of node (branch or leaf) following the
		// distribution probability and change the node for another node
		// of the same tree if the types mismatch.
		if(lTree2.size() > 1) {
			bool lTypeNode2 =
				(lContext2.getSystem().getRandomizer().rollUniform(0.0, 1.0) < lDistrProba);
			while((lTree2[lChoosenNode2].mPrimitive->getNumberArguments() != 0) != lTypeNode2) {
				lChoosenNode2 = lContext2.getSystem().getRandomizer().rollInteger(0, lTree2.size() - 1);
			}
		}

		// Set the first context to the node of the first tree.
		// Check if depth is ok. Do a new crossover attempt if not.
		lTree1.setContextToNode(lChoosenNode1, lContext1);
		unsigned int lNewDepthTree1 =
			lContext1.getCallStackSize() + lTree2.getTreeDepth(lChoosenNode2) - 1;
		if(lNewDepthTree1 > lMaxTreeDepth) {
			Beagle_LogVerboseM(
				ioContext1.getSystem().getLogger(),
				std::string("Crossover attempt failed because the depth of the resulting tree in the ") +
					std::string("first individual would exceed the depth constraint"));
			continue;
		}

		// Set the first context to the node of the second tree.
		// Check if depth is ok. Do a new crossover attempt if not.
		lTree2.setContextToNode(lChoosenNode2, lContext2);
		unsigned int lNewDepthTree2 =
			lContext2.getCallStackSize() + lTree1.getTreeDepth(lChoosenNode1) - 1;
		if(lNewDepthTree2 > lMaxTreeDepth) {
			Beagle_LogVerboseM(
				ioContext1.getSystem().getLogger(),
				std::string("Crossover attempt failed because the depth of the resulting tree in the ") +
					std::string("second individual would exceed the depth constraint"));
			continue;
		}

		// Mate the trees.
		Beagle_LogVerboseM(
			ioContext1.getSystem().getLogger(),
			std::string("Trying to mate the ") + uint2ordinal(lChoosenTree1 + 1) +
				std::string(" tree of the first individual with the ") + uint2ordinal(lChoosenTree2 + 1) +
				std::string(" tree of the second individual"));
		Beagle_LogVerboseM(
			ioContext1.getSystem().getLogger(),
			std::string("Trying to exchange the ") + uint2ordinal(lChoosenNode1 + 1) +
				std::string(" node of the first tree with the ") + uint2ordinal(lChoosenNode2 + 1) +
				std::string(" node of the second tree"));

		mateTrees(lTree1, lChoosenNode1, lContext1, lTree2, lChoosenNode2, lContext2);

		lMatingDone = true;
		Beagle_LogVerboseM(
			ioContext1.getSystem().getLogger(),
			"GP crossover valid");
		break;   // The crossover is valid.
	}

	// Replace the contexts.
	lContext1.setGenotypeHandle(lOldTreeHandle1);
	lContext1.setGenotypeIndex(lOldTreeIndex1);
	lContext2.setGenotypeHandle(lOldTreeHandle2);
	lContext2.setGenotypeIndex(lOldTreeIndex2);

	if(lMatingDone) {
		Beagle_LogDebugM(
			ioContext1.getSystem().getLogger(),
			"Individuals mated (after GP crossover)");
		Beagle_LogDebugM(
			ioContext1.getSystem().getLogger(),
			lIndiv1);
		Beagle_LogDebugM(
			ioContext1.getSystem().getLogger(),
			lIndiv2);
	} else {
		Beagle_LogVerboseM(
			ioContext1.getSystem().getLogger(),
			"No GP crossover done");
	}

	return lMatingDone;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Exchanges the subtrees rooted at two nodes of two trees and repairs the
 *    subtree sizes of their ancestors.
 *  \param ioTree1 First tree.
 *  \param inNode1 Index of the first subtree's root in \p ioTree1.
 *  \param ioContext1 Context whose call stack is the path from the root of
 *    \p ioTree1 to \p inNode1 (Beagle::GP::Tree::setContextToNode()).
 *  \param ioTree2 Second tree, a different object from \p ioTree1.
 *  \param inNode2 Index of the second subtree's root in \p ioTree2.
 *  \param ioContext2 Context whose call stack is the path to \p inNode2 in
 *    \p ioTree2.
 *
 *  Swaps the common length of the two node ranges, moves the excess of the
 *  longer range into the other tree with a vector insert and erase, and corrects
 *  the ancestors' sizes from the call stacks, as described in the class
 *  description. No primitive is validated.
 */
void GP::CrossoverOp::mateTrees(GP::Tree& ioTree1, unsigned int inNode1, GP::Context& ioContext1,
                                GP::Tree& ioTree2, unsigned int inNode2, GP::Context& ioContext2)
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(&ioTree1 != &ioTree2);
	unsigned int lSwapSize1 = ioTree1[inNode1].mSubTreeSize;
	unsigned int lSwapSize2 = ioTree2[inNode2].mSubTreeSize;
	if(lSwapSize1 <= lSwapSize2) {
		std::swap_ranges(ioTree1.begin() + inNode1, ioTree1.begin() + inNode1 + lSwapSize1, ioTree2.begin() + inNode2);
		ioTree1.insert(ioTree1.begin() + inNode1 + lSwapSize1,
		               ioTree2.begin() + inNode2 + lSwapSize1,
		               ioTree2.begin() + inNode2 + lSwapSize2);
		ioTree2.erase(ioTree2.begin() + inNode2 + lSwapSize1, ioTree2.begin() + inNode2 + lSwapSize2);
	} else {
		std::swap_ranges(ioTree1.begin() + inNode1, ioTree1.begin() + inNode1 + lSwapSize2, ioTree2.begin() + inNode2);
		ioTree2.insert(ioTree2.begin() + inNode2 + lSwapSize2,
		               ioTree1.begin() + inNode1 + lSwapSize2,
		               ioTree1.begin() + inNode1 + lSwapSize1);
		ioTree1.erase(ioTree1.begin() + inNode1 + lSwapSize2, ioTree1.begin() + inNode1 + lSwapSize1);
	}
	int lDiffSize = lSwapSize1 - lSwapSize2;
	for(unsigned int i = 0; i < (ioContext1.getCallStackSize() - 1); i++)
		ioTree1[ioContext1.getCallStackElement(i)].mSubTreeSize -= lDiffSize;
	for(unsigned int j = 0; j < (ioContext2.getCallStackSize() - 1); j++)
		ioTree2[ioContext2.getCallStackElement(j)].mSubTreeSize += lDiffSize;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator's element from a configuration file.
 *  \param inIter XML element of the operator.
 *  \param ioSystem Unused.
 *  \throw Beagle::IOException If the element is not a tag of the operator's name.
 *
 *  Sets the register keys of the mating probability and of the branch
 *  probability from the optional attributes `matingpb` and `distrpb`; an absent
 *  attribute keeps the current key. Child elements (breeder children) are read
 *  by the breeder tree, not here.
 */
void GP::CrossoverOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string mMatingProbaReadName = inIter->getAttribute("matingpb");
	if(mMatingProbaReadName.empty() == false) mMatingProbaName = mMatingProbaReadName;
	std::string mDistribPbReadName = inIter->getAttribute("distrpb");
	if(mDistribPbReadName.empty() == false) mDistribPbName = mDistribPbReadName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the attributes `matingpb` and `distrpb`, the register keys of the
 *    two probabilities.
 *  \param ioStreamer XML streamer, inside the operator's element.
 *  \param inIndent Whether the output is indented.
 */
void GP::CrossoverOp::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	Beagle::EC::CrossoverOp::writeContent(ioStreamer, inIndent);
	ioStreamer.insertAttribute("distrpb", mDistribPbName);
	Beagle_StackTraceEndM();
}
