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
 *  \file   Beagle/GP/MutationShrinkOp.cpp
 *  \brief  Implementation of the class GP::MutationShrinkOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

#include <algorithm>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs a shrink mutation operator.
 *  \param inMutationPbName Register key of the mutation probability; it can also be
 *    set by the XML attribute `mutationpb`.
 *  \param inName Name of the operator, used as its XML tag.
 */
GP::MutationShrinkOp::MutationShrinkOp(std::string inMutationPbName,
                                       std::string inName) :
	Beagle::EC::MutationOp(inMutationPbName, inName)
{ }


/*!
 *  \brief Registers the mutation probability.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers the mutation probability (Double, default 0.05), or takes the
 *  existing entry, then calls Beagle::EC::MutationOp::registerParams(), which finds
 *  it already there.
 */
void GP::MutationShrinkOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	std::ostringstream lOSS;
	lOSS << "Shrink mutation probability for an individual. ";
	lOSS << "Shrink mutation consists in replacing a branch (a node with one ";
	lOSS << "or more arguments) with one of his child node. This erases ";
	lOSS << "the chosen node and the other child nodes.";
	Register::Description lProbaDescription(
		"Individual shrink mutation prob.",
		"Double",
		"0.05",
		lOSS.str());
	mMutationProba = castHandleT<Double>(
		ioSystem.getRegister().insertEntry(mMutationPbName, new Double(0.05), lProbaDescription));
	Beagle::EC::MutationOp::registerParams(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces a random branch of a GP individual by one of its children.
 *  \param ioIndividual Individual to mutate; must be a Beagle::GP::Individual.
 *  \param ioContext Evolutionary context; must be a Beagle::GP::Context. Its
 *    genotype is restored at the end, and its call stack is left empty.
 *  \return True if the individual was mutated, false if the chosen tree has fewer
 *    than two nodes.
 *
 *  See the class description. The subtree sizes of the ancestors are corrected
 *  with the call stack set by Beagle::GP::Tree::setContextToNode() on the old tree.
 */
bool GP::MutationShrinkOp::mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	GP::Individual& lIndividual = castObjectT<GP::Individual&>(ioIndividual);
	GP::Context&    lContext = castObjectT<GP::Context&>(ioContext);

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Individual before GP shrink mutation");
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		lIndividual);

	unsigned int lChosenTree = lIndividual.chooseRandomTree(lContext);
	Beagle_LogDetailedM(
		ioContext.getSystem().getLogger(),
		std::string("Applying shrink mutation to ") + uint2ordinal(lChosenTree + 1) + std::string(" tree"));

	GP::Tree::Handle lActualTree = lIndividual[lChosenTree];
	if(lActualTree->size() < 2) {
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			std::string("Shrink mutation failed because the chosen tree has a size less than two (hence it doesn't have any primitives with arguments)."));
		return false;
	}

	GP::Tree::Handle lOldTreeHandle = lContext.getGenotypeHandle();
	unsigned int     lOldTreeIndex = lContext.getGenotypeIndex();

	unsigned int lChosenNode = lIndividual.chooseRandomNodeWithArgs(lChosenTree, lContext);

	const Factory&          lFactory = ioContext.getSystem().getFactory();
	GP::Tree::Alloc::Handle lTreeAlloc =
		castHandleT<GP::Tree::Alloc>(lFactory.getConceptAllocator("Genotype"));

	lIndividual[lChosenTree] = castHandleT<GP::Tree>(lTreeAlloc->allocate());

	// Copy lActualTree's attributes into new tree
	lIndividual[lChosenTree]->setPrimitiveSetIndex(lActualTree->getPrimitiveSetIndex());
	lIndividual[lChosenTree]->setNumberArguments(lActualTree->getNumberArguments());
	lIndividual[lChosenTree]->clear();
	lIndividual[lChosenTree]->insert(lIndividual[lChosenTree]->end(),
	                                 lActualTree->begin(),
	                                 lActualTree->begin() + lChosenNode);
	unsigned int lChosenArg = lContext.getSystem().getRandomizer().rollInteger(0,
	                                                                           (*lActualTree)[lChosenNode].mPrimitive->getNumberArguments() - 1);
	unsigned int lChosenArgIndex = lChosenNode + 1;
	for(unsigned int k = 0; k < lChosenArg; k++) {
		lChosenArgIndex += (*lActualTree)[lChosenArgIndex].mSubTreeSize;
	}
	unsigned int lChosenArgSubTreeSize = (*lActualTree)[lChosenArgIndex].mSubTreeSize;
	lIndividual[lChosenTree]->insert(lIndividual[lChosenTree]->end(),
	                                 lActualTree->begin() + lChosenArgIndex,
	                                 lActualTree->begin() + lChosenArgIndex + lChosenArgSubTreeSize);
	unsigned int lChosenNodeSubTreeSize = (*lActualTree)[lChosenNode].mSubTreeSize;
	lIndividual[lChosenTree]->insert(lIndividual[lChosenTree]->end(),
	                                 lActualTree->begin() + lChosenNode + lChosenNodeSubTreeSize,
	                                 lActualTree->end());
	lActualTree->setContextToNode(lChosenNode, lContext);
	unsigned int lDiffSize =
		(*lActualTree)[lChosenNode].mSubTreeSize - (*lActualTree)[lChosenArgIndex].mSubTreeSize;
	for(unsigned int l = 0; l < (lContext.getCallStackSize() - 1); l++) {
		(*lIndividual[lChosenTree])[lContext.getCallStackElement(l)].mSubTreeSize -= lDiffSize;
	}

	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Replacing the ") + uint2ordinal(lChosenNode + 1) +
			std::string(" node of the ") + uint2ordinal(lChosenTree + 1) +
			std::string(" tree with its ") + uint2ordinal(lChosenArg + 1) +
			std::string(" argument, that is the ") +
			uint2ordinal(lChosenArgIndex + 1) + std::string(" node"));

	lContext.emptyCallStack();
	lContext.setGenotypeHandle(lOldTreeHandle);
	lContext.setGenotypeIndex(lOldTreeIndex);

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Individual after GP shrink mutation");
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		ioIndividual);

	return true;
	Beagle_StackTraceEndM();
}
