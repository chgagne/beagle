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
 *  \file   Beagle/GP/MutationInsertOp.cpp
 *  \brief  Implementation of the class GP::MutationInsertOp.
 *  \author Christian Gagne
 */

#include "Beagle/GP.hpp"

#include <algorithm>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs an insert mutation operator.
 *  \param inMutationPbName Register key of the mutation probability; it can also be
 *    set by the XML attribute `mutationpb`.
 *  \param inName Name of the operator, used as its XML tag.
 */
GP::MutationInsertOp::MutationInsertOp(std::string inMutationPbName,
                                       std::string inName) :
	Beagle::EC::MutationOp(inMutationPbName, inName)
{ }


/*!
 *  \brief Registers the mutation probability, the depth limit and the number of
 *    attempts.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers the mutation probability (Double, default 0.05), calls
 *  Beagle::EC::MutationOp::registerParams(), which finds that entry already there,
 *  then registers `gp.tree.maxdepth` (UInt, 17) and `gp.try` (UInt, 2). Existing
 *  entries are taken as they are.
 */
void GP::MutationInsertOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		std::ostringstream lOSS;
		lOSS << "Insert mutation probability for an individual. ";
		lOSS << "An insert mutation insert a branch primitive at at randomly selected point ";
		lOSS << "along with terminal primitives to complete the tree.";
		Register::Description lProbaDescription(
			"Individual insert mutation prob.",
			"Double",
			"0.05",
			lOSS.str());
		mMutationProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMutationPbName, new Double(0.05), lProbaDescription));
	}
	Beagle::EC::MutationOp::registerParams(ioSystem);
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
 *  \brief Inserts a new branch above a random node of a GP individual.
 *  \param ioIndividual Individual to mutate; must be a Beagle::GP::Individual.
 *  \param ioContext Evolutionary context; must be a Beagle::GP::Context. Its
 *    genotype is set to the chosen tree during the call and restored after, and
 *    its call stack is left empty.
 *  \return True if a branch was inserted, false if all `gp.try` attempts failed.
 *
 *  See the class description for the steps. The branch and the terminals are
 *  drawn while the context's call stack holds the path to the chosen node, and
 *  placed with Beagle::GP::Primitive::giveReference(). The successful insertion is
 *  logged at the trace level.
 */
bool GP::MutationInsertOp::mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();

	Beagle_LogDetailedM(
		ioContext.getSystem().getLogger(),
		std::string("Mutating individual with GP::MutationInsertOp"));

	GP::Individual&    lIndividual = castObjectT<GP::Individual&>(ioIndividual);
	GP::Context&       lContext = castObjectT<GP::Context&>(ioContext);
	const unsigned int lMaxAttempts = mNumberAttempts->getWrappedValue();
	const unsigned int lMaxTreeDepth = mMaxTreeDepth->getWrappedValue();

	const Factory&          lFactory = ioContext.getSystem().getFactory();
	GP::Tree::Alloc::Handle lTreeAlloc =
		castHandleT<GP::Tree::Alloc>(lFactory.getConceptAllocator("Genotype"));

	// Store original context values
	const unsigned int     lOldGenotypeIndex = lContext.getGenotypeIndex();
	const GP::Tree::Handle lOldGenotypeHandle = lContext.getGenotypeHandle();

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		ioIndividual);

	// Mutation attempts loop
	for(unsigned int i = 0; i < lMaxAttempts; ++i) {

		// Choose tree and node to mutate
		const unsigned int lChosenTree = lIndividual.chooseRandomTree(lContext);
		const unsigned int lChosenNodeIndex = lIndividual.chooseRandomNode(lChosenTree, lContext);
		GP::Tree::Handle   lOriginalTree = lIndividual[lChosenTree];

		// Compute depth of tree generated by mutation
		lContext.setGenotypeIndex(lChosenTree);
		lContext.setGenotypeHandle(lOriginalTree);
		lContext.emptyCallStack();
		lOriginalTree->setContextToNode(lChosenNodeIndex, lContext);
		const unsigned int lMutationDepth =
			lContext.getCallStackSize() + lOriginalTree->getTreeDepth(lChosenNodeIndex);

		// Check that mutation will not generate a tree deeper than the maximum allowed depth
		if(lMutationDepth > lMaxTreeDepth) {
			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				std::string("Insert mutation attempt failed as the generated tree will exceed ") +
					std::string("maximum allowed tree depth"));
			continue;
		}

		// Create new tree
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			std::string("Creating new tree"));
		GP::Tree::Handle lNewTree = castHandleT<GP::Tree>(lTreeAlloc->allocate());
		lNewTree->setPrimitiveSetIndex(lOriginalTree->getPrimitiveSetIndex());
		lNewTree->setNumberArguments(lOriginalTree->getNumberArguments());

		// Replace original tree with new tree
		lIndividual[lChosenTree] = lNewTree;
		lContext.setGenotypeHandle(lNewTree);

		// Copy unchanged part of original tree into new tree
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			std::string("Copying unchanged part of original tree to new tree"));
		lNewTree->insert(lNewTree->end(),
		                 lOriginalTree->begin(),
		                 lOriginalTree->begin() + lChosenNodeIndex);
		Beagle_AssertM(lNewTree->size() == lChosenNodeIndex);

		// Generate new branch primitive to insert.
		GP::PrimitiveSet& lPrimitiveSet = lNewTree->getPrimitiveSet(lContext);
		Primitive::Handle lBranchInserted = lPrimitiveSet.select(GP::Primitive::eBranch, lContext);
		if(lBranchInserted == NULL) {
			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				std::string("Insert mutation attempt failed as it seems impossible to select a branch ") +
					std::string("primitive in the actual context"));
			lIndividual[lChosenTree] = lOriginalTree;
			lContext.setGenotypeHandle(lOriginalTree);
			continue;
		}
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			std::string("Branch primitive to be inserted by mutation is primitive '") +
				lBranchInserted->getName() + std::string("'"));

		// Insert new branch
		lBranchInserted = lBranchInserted->giveReference(GP::Primitive::eBranch, lContext);
		lNewTree->push_back(Node(lBranchInserted, 1));
		const unsigned int lNbArgsInsertedBranch = lBranchInserted->getNumberArguments();
		Beagle_AssertM(lNbArgsInsertedBranch != 0);
		const unsigned int lSubtreeArgIndex =
			lContext.getSystem().getRandomizer().rollInteger(0, lNbArgsInsertedBranch - 1);
		Beagle_AssertM(lSubtreeArgIndex < lNbArgsInsertedBranch);
		const unsigned int lSubtreeSize = (*lOriginalTree)[lChosenNodeIndex].mSubTreeSize;

		// Generate inserted node subtrees
		bool lArgsGenFailed = false;
		for(unsigned int j = 0; j < lNbArgsInsertedBranch; ++j) {
			if(j == lSubtreeArgIndex) {
				lNewTree->insert(lNewTree->end(),
				                 lOriginalTree->begin() + lChosenNodeIndex,
				                 lOriginalTree->begin() + lChosenNodeIndex + lSubtreeSize);
				(*lNewTree)[lChosenNodeIndex].mSubTreeSize += lSubtreeSize;
			} else {
				Primitive::Handle lArgInserted = lPrimitiveSet.select(GP::Primitive::eTerminal, lContext);
				if(lArgInserted == NULL) {
					lArgsGenFailed = true;
					break;
				}
				lArgInserted = lArgInserted->giveReference(GP::Primitive::eTerminal, lContext);
				lNewTree->push_back(Node(lArgInserted, 1));
				++(*lNewTree)[lChosenNodeIndex].mSubTreeSize;
			}
		}
		if(lArgsGenFailed) {
			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				std::string("Insert mutation attempt failed as it seems impossible to select a terminal ") +
					std::string("primitive under the inserted branch in the actual context"));
			lIndividual[lChosenTree] = lOriginalTree;
			lContext.setGenotypeHandle(lOriginalTree);
			continue;
		}

		// Complete new tree with rest of original tree
		Beagle_AssertM(lOriginalTree->size() >= (lChosenNodeIndex + lSubtreeSize));
		lNewTree->insert(lNewTree->end(),
		                 lOriginalTree->begin() + lChosenNodeIndex + lSubtreeSize,
		                 lOriginalTree->end());
		Beagle_AssertM(lNewTree->size() == (lOriginalTree->size() + lNbArgsInsertedBranch));

		// Correct subtree size data and terminate mutation process
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			std::string("Correcting the 'mSubTreeSize' fields of tree"));
		lContext.popCallStack();
		for(unsigned int j = 0; j < lContext.getCallStackSize(); ++j) {
			(*lNewTree)[lContext[j]].mSubTreeSize += lNbArgsInsertedBranch;
		}

		// Mutation successful, log messages and return
		std::ostringstream lOSS;
		lOSS << "Successfully inserted a new node at index " << lChosenNodeIndex;
		lOSS << " of the " << uint2ordinal(lChosenTree + 1) << " tree of the actual individual";
		Beagle_LogTraceM(
			ioContext.getSystem().getLogger(),
			lOSS.str());
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			ioIndividual);
		lContext.emptyCallStack();
		lContext.setGenotypeIndex(lOldGenotypeIndex);
		lContext.setGenotypeHandle(lOldGenotypeHandle);
		return true;
	}

	// Insert mutation failed, return without mutating the individual
	lContext.emptyCallStack();
	lContext.setGenotypeIndex(lOldGenotypeIndex);
	lContext.setGenotypeHandle(lOldGenotypeHandle);
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("All insert mutation attempts failed; ") +
			std::string("resuming from mutation without modifying the individual"));
	return false;

	Beagle_StackTraceEndM();
}
