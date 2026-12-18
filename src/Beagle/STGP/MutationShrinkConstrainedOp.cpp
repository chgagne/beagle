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
 *  \file   Beagle/STGP/MutationShrinkConstrainedOp.cpp
 *  \brief  Source code of class STGP::MutationShrinkConstrainedOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/STGP.hpp"

#include <algorithm>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs a constrained shrink mutation operator.
 *  \param inMutationPbName Register key of the mutation probability; the XML
 *    attribute `mutationpb` can change it.
 *  \param inName Name of the operator, used as its XML tag.
 */
STGP::MutationShrinkConstrainedOp::MutationShrinkConstrainedOp(std::string inMutationPbName,
                                                               std::string inName) :
	GP::MutationShrinkOp(inMutationPbName, inName)
{ }


/*!
 *  \brief Registers `gp.try` and the parameters of the base classes.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::GP::MutationShrinkOp::registerParams(), then registers `gp.try`
 *  (UInt, default 2), or takes the existing entry if another operator registered
 *  it first.
 */
void STGP::MutationShrinkConstrainedOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	MutationShrinkOp::registerParams(ioSystem);
	std::ostringstream lOSS;
	lOSS << "Maximum number of attempts to modify a GP tree in a genetic ";
	lOSS << "operation. As there is topological constraints on GP trees (i.e. tree ";
	lOSS << "depth limit), it is often necessary to try a genetic operation several times.";
	Register::Description lDescription("Max number of attempts", "UInt", "2", lOSS.str());
	mNumberAttempts =
		castHandleT<UInt>(ioSystem.getRegister().insertEntry("gp.try", new UInt(2), lDescription));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces a branch of a GP individual by one of its arguments, keeping
 *    the tree valid.
 *  \param ioIndividual Individual to mutate, a Beagle::GP::Individual; the
 *    mutated tree is replaced by a new tree object.
 *  \param ioContext Context, a Beagle::GP::Context whose individual is
 *    \p ioIndividual; its randomizer makes the draws. Its genotype handle and
 *    index are restored; its call stack is left on the path to the last branch
 *    tried.
 *  \return True if a shrink was valid and kept; false if the individual has no
 *    node, if the chosen tree has fewer than two nodes, or if every attempt was
 *    refused, in which cases the individual is unchanged.
 *  \throw Beagle::ValidationException If `gp.try` is 0.
 *
 *  Follows the algorithm of the class description.
 */
bool STGP::MutationShrinkConstrainedOp::mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_ValidateParameterM(mNumberAttempts->getWrappedValue() > 0, "gp.try", ">0");
	GP::Individual& lIndividual = castObjectT<GP::Individual&>(ioIndividual);
	GP::Context&    lContext = castObjectT<GP::Context&>(ioContext);
	unsigned int    lNumberAttempts = mNumberAttempts->getWrappedValue();
	bool            lMutationDone = false;

	unsigned int lNbNodes = 0;
	for(unsigned int i = 0; i < lIndividual.size(); i++) lNbNodes += lIndividual[i]->size();
	if(lNbNodes == 0) return false;
	unsigned int lChoosenNode = lContext.getSystem().getRandomizer().rollInteger(0, lNbNodes - 1);
	unsigned int lChoosenTree = 0;
	for(; (lChoosenTree + 1) < lIndividual.size(); lChoosenTree++) {
		if(lChoosenNode < lIndividual[lChoosenTree]->size())
			break;
		else
			lChoosenNode -= lIndividual[lChoosenTree]->size();
	}
	GP::Tree::Handle lActualTree = lIndividual[lChoosenTree];
	if(lActualTree->size() < 2) return false;

	GP::Tree::Handle lOldTreeHandle = lContext.getGenotypeHandle();
	unsigned int     lOldTreeIndex = lContext.getGenotypeIndex();

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Individual before constrained GP tree shrink mutation");
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		ioIndividual);

	const Factory&          lFactory = ioContext.getSystem().getFactory();
	GP::Tree::Alloc::Handle lTreeAlloc =
		castHandleT<GP::Tree::Alloc>(lFactory.getConceptAllocator("Genotype"));

	lIndividual[lChoosenTree] = castHandleT<GP::Tree>(lTreeAlloc->allocate());
	lIndividual[lChoosenTree]->setPrimitiveSetIndex(lActualTree->getPrimitiveSetIndex());
	lIndividual[lChoosenTree]->setNumberArguments(lActualTree->getNumberArguments());

	for(unsigned int lAttempt = 0; lAttempt < lNumberAttempts; lAttempt++) {
		while((*lActualTree)[lChoosenNode].mPrimitive->getNumberArguments() == 0) {
			lChoosenNode = lContext.getSystem().getRandomizer().rollInteger(0, lActualTree->size() - 1);
		}
		lIndividual[lChoosenTree]->clear();
		lIndividual[lChoosenTree]->insert(lIndividual[lChoosenTree]->end(),
		                                  lActualTree->begin(),
		                                  lActualTree->begin() + lChoosenNode);
		unsigned int lChoosenArg =
			lContext.getSystem().getRandomizer().rollInteger(0,
			                                                 (*lActualTree)[lChoosenNode].mPrimitive->getNumberArguments() - 1);
		unsigned int lChoosenArgIndex = lChoosenNode + 1;
		for(unsigned int k = 0; k < lChoosenArg; k++) {
			lChoosenArgIndex += (*lActualTree)[lChoosenArgIndex].mSubTreeSize;
		}
		unsigned int lChoosenArgSubTreeSize = (*lActualTree)[lChoosenArgIndex].mSubTreeSize;
		lIndividual[lChoosenTree]->insert(lIndividual[lChoosenTree]->end(),
		                                  lActualTree->begin() + lChoosenArgIndex,
		                                  lActualTree->begin() + lChoosenArgIndex + lChoosenArgSubTreeSize);
		unsigned int lChoosenNodeSubTreeSize = (*lActualTree)[lChoosenNode].mSubTreeSize;
		lIndividual[lChoosenTree]->insert(lIndividual[lChoosenTree]->end(),
		                                  lActualTree->begin() + lChoosenNode + lChoosenNodeSubTreeSize,
		                                  lActualTree->end());
		lActualTree->setContextToNode(lChoosenNode, lContext);
		unsigned int lDiffSize =
			(*lActualTree)[lChoosenNode].mSubTreeSize - (*lActualTree)[lChoosenArgIndex].mSubTreeSize;
		for(unsigned int l = 0; l < (lContext.getCallStackSize() - 1); l++) {
			(*lIndividual[lChoosenTree])[lContext.getCallStackElement(l)].mSubTreeSize -= lDiffSize;
		}

		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			std::string("Trying to replace the ") + uint2ordinal(lChoosenNode + 1) +
				std::string(" node of the ") + uint2ordinal(lChoosenTree + 1) +
				std::string(" tree with its ") + uint2ordinal(lChoosenArg + 1) +
				std::string(" argument, that is the ") +
				uint2ordinal(lChoosenArgIndex + 1) + std::string(" node"));

		lContext.setGenotypeHandle(lIndividual[lChoosenTree]);
		lContext.setGenotypeIndex(lChoosenTree);
		if(lIndividual[lChoosenTree]->validateSubTree(lChoosenNode, lContext)) {
			lMutationDone = true;
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"Constrained GP tree shrink mutation valid");
			break;
		} else if(lAttempt == (lNumberAttempts - 1)) {
			lIndividual[lChoosenTree] = lActualTree;
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"Constrained GP tree shrink mutation invalid");
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"Unable to shrink mutate the individual");
			break;
		} else {
			lChoosenNode = lContext.getSystem().getRandomizer().rollInteger(0, lActualTree->size() - 1);
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				"Constrained GP tree shrink mutation invalid");
			continue;
		}
	}

	lContext.setGenotypeHandle(lOldTreeHandle);
	lContext.setGenotypeIndex(lOldTreeIndex);

	if(lMutationDone) {
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			"Individual after constrained GP tree shrink mutation");
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			ioIndividual);
	} else {
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			"No constrained GP tree shrink mutation done");
	}

	return lMutationDone;
	Beagle_StackTraceEndM();
}
