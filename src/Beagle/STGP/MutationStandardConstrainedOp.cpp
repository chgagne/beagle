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
 *  \file   Beagle/STGP/MutationStandardConstrainedOp.cpp
 *  \brief  Source code of class STGP::MutationStandardConstrainedOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/STGP.hpp"

#include <algorithm>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs a constrained standard mutation operator.
 *  \param inInitOp Initialization operator that grows the new subtrees; it should
 *    be a constrained one (Beagle::STGP::InitGrowConstrainedOp by default), since
 *    the result is not validated afterwards.
 *  \param inMutationPbName Register key of the mutation probability; the XML
 *    attribute `mutationpb` can change it.
 *  \param inMaxRegenDepthName Register key of the maximum depth of a new subtree;
 *    the XML attribute `maxdepth` can change it.
 *  \param inName Name of the operator, used as its XML tag.
 */
STGP::MutationStandardConstrainedOp::MutationStandardConstrainedOp(GP::InitializationOp::Handle inInitOp,
                                                                   std::string                  inMutationPbName,
                                                                   std::string                  inMaxRegenDepthName,
                                                                   std::string                  inName) :
	GP::MutationStandardOp(inInitOp, inMutationPbName, inMaxRegenDepthName, inName)
{ }


/*!
 *  \brief Registers `gp.try` and the parameters of the base classes.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::GP::MutationStandardOp::registerParams(), which also registers
 *  the initialization operator's parameters, then registers `gp.try` (UInt,
 *  default 2), or takes the existing entry if another operator registered it
 *  first.
 */
void STGP::MutationStandardConstrainedOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	MutationStandardOp::registerParams(ioSystem);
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
 *  \brief Replaces a subtree of a GP individual by a new valid subtree.
 *  \param ioIndividual Individual to mutate, a Beagle::GP::Individual; the
 *    mutated tree is replaced by a new tree object.
 *  \param ioContext Context, a Beagle::GP::Context whose individual is
 *    \p ioIndividual; its randomizer makes the draws. Its genotype handle and
 *    index are restored.
 *  \return True if the subtree was replaced; false if the individual has no
 *    node, if the chosen node is deeper than `gp.tree.maxdepth`, or if no
 *    subtree was built, in which cases the individual is unchanged.
 *
 *  Follows the algorithm of the class description.
 */
bool STGP::MutationStandardConstrainedOp::mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	GP::Individual& lIndividual = castObjectT<GP::Individual&>(ioIndividual);
	GP::Context&    lContext = castObjectT<GP::Context&>(ioContext);
	unsigned int    lMaxTreeDepth = mMaxTreeDepth->getWrappedValue();
	unsigned int    lMaxRegenerationDepth = mMaxRegenerationDepth->getWrappedValue();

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

	const Factory&          lFactory = ioContext.getSystem().getFactory();
	GP::Tree::Alloc::Handle lTreeAlloc =
		castHandleT<GP::Tree::Alloc>(lFactory.getConceptAllocator("Genotype"));

	unsigned int     lOldGenotypeIndex = lContext.getGenotypeIndex();
	GP::Tree::Handle lOldGenotypeHandle = lContext.getGenotypeHandle();

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Individual before GP standard mutation");
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		ioIndividual);

	GP::Tree::Handle lActualTree = lIndividual[lChoosenTree];
	GP::Tree::Handle lNewTree = castHandleT<GP::Tree>(lTreeAlloc->allocate());
	lNewTree->setPrimitiveSetIndex(lActualTree->getPrimitiveSetIndex());
	lNewTree->setNumberArguments(lActualTree->getNumberArguments());
	unsigned int lChoosenNodeSubTreeSize = (*lActualTree)[lChoosenNode].mSubTreeSize;
	lNewTree->insert(lNewTree->end(), lActualTree->begin(), lActualTree->begin() + lChoosenNode);
	lContext.setGenotypeIndex(lChoosenTree);
	lContext.setGenotypeHandle(lActualTree);
	lContext.emptyCallStack();
	lActualTree->setContextToNode(lChoosenNode, lContext);
	lContext.popCallStack();
	// The call stack now holds the ancestors of the chosen node: the node is at depth
	// getCallStackSize()+1. A node deeper than the maximum tree depth (a tree made
	// deeper by another operator, such as GP-ModuleExpandOp) leaves no room for a new
	// subtree: the mutation fails, as in GP::MutationStandardOp. Without this check,
	// the depth below was 0 (initTree asserts; a Release build crashed) or wrapped
	// around to a huge value (the subtree took the regeneration depth).
	if(lContext.getCallStackSize() >= lMaxTreeDepth) {
		lContext.setGenotypeIndex(lOldGenotypeIndex);
		lContext.setGenotypeHandle(lOldGenotypeHandle);
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			std::string("Chosen node's depth (") + uint2str(lContext.getCallStackSize() + 1) +
				std::string(") is greater than the maximum depth allowed for a tree (") +
				uint2str(lMaxTreeDepth) + std::string("; 'gp.tree.maxdepth'): GP standard mutation attempt failed"));
		return false;
	}
	const unsigned int lMaxSubTreeDepth =
		minOf<unsigned int>(lMaxTreeDepth - lContext.getCallStackSize(), lMaxRegenerationDepth);
	lIndividual[lChoosenTree] = lNewTree;
	lContext.setGenotypeHandle(lNewTree);

	unsigned int lAttempt = 0;
	for(; lAttempt < mNumberAttempts->getWrappedValue(); lAttempt++) {
		if(mInitOp->initTree(*lNewTree, 1, lMaxSubTreeDepth, lContext) != 0) break;
	}
	if(lAttempt == mNumberAttempts->getWrappedValue()) {
		lIndividual[lChoosenTree] = lActualTree;
		lContext.setGenotypeIndex(lOldGenotypeIndex);
		lContext.setGenotypeHandle(lOldGenotypeHandle);
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			"Unable to GP standard mutate the individual");
		return false;
	}

	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("GP standard mutate the ") + uint2ordinal(lChoosenNode + 1) +
			std::string(" node of the ") + uint2ordinal(lChoosenTree + 1) +
			std::string(" tree with max depth ") + uint2str(lMaxSubTreeDepth));

	lNewTree->insert(lNewTree->end(),
	                 lActualTree->begin() + lChoosenNode + lChoosenNodeSubTreeSize,
	                 lActualTree->end());
	unsigned int lDiffSize =
		(*lActualTree)[lChoosenNode].mSubTreeSize - (*lNewTree)[lChoosenNode].mSubTreeSize;
	for(unsigned int l = 0; l < lContext.getCallStackSize(); l++) {
		(*lNewTree)[lContext.getCallStackElement(l)].mSubTreeSize -= lDiffSize;
	}

	lContext.setGenotypeIndex(lOldGenotypeIndex);
	lContext.setGenotypeHandle(lOldGenotypeHandle);

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Individual after GP standard mutation");
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		ioIndividual);

	return true;
	Beagle_StackTraceEndM();
}
