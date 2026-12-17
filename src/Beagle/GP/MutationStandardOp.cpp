/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/GP/MutationStandardOp.cpp
 *  \brief  Implementation of the class GP::MutationStandardOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

#include <algorithm>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs a standard mutation operator.
 *  \param inInitOp Initialization operator that grows the new subtrees; the
 *    mutation keeps the handle and registers and initializes it.
 *  \param inMutationPbName Register key of the mutation probability; it can also be
 *    set by the XML attribute `mutationpb`.
 *  \param inMaxRegenDepthName Register key of the maximum depth of a grown subtree;
 *    it can also be set by the XML attribute `maxdepth`.
 *  \param inName Name of the operator, used as its XML tag.
 */
GP::MutationStandardOp::MutationStandardOp(GP::InitializationOp::Handle inInitOp,
                                           std::string                  inMutationPbName,
                                           std::string                  inMaxRegenDepthName,
                                           std::string                  inName) :
	Beagle::EC::MutationOp(inMutationPbName, inName),
	mInitOp(inInitOp),
	mMaxRegenDepthName(inMaxRegenDepthName)
{ }


/*!
 *  \brief Registers the parameters of the initialization operator and of the
 *    mutation.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls the initialization operator's registerParams(), registers the mutation
 *  probability (Double, default 0.05), calls
 *  Beagle::EC::MutationOp::registerParams(), which finds that entry already there,
 *  then registers `gp.tree.maxdepth` (UInt, 17) and the maximum regeneration depth
 *  (UInt, 5). Existing entries are taken as they are.
 */
void GP::MutationStandardOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();

	mInitOp->registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Standard mutation probability for an individual. ";
		lOSS << "A standard mutation replaces a sub-tree with a randomly generated one.";
		Register::Description lProbaDescription(
			"Individual std mutation prob.",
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
		lOSS << "Maximum depth for standard mutation. ";
		lOSS << "A standard mutation replaces a sub-tree with a randomly generated one.";
		Register::Description lDescription(
			"Maximum regeneration depth",
			"UInt",
			"5",
			lOSS.str());
		mMaxRegenerationDepth = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry(mMaxRegenDepthName, new UInt(5), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the subtree at a random node of a GP individual by a new one.
 *  \param ioIndividual Individual to mutate; must be a Beagle::GP::Individual.
 *  \param ioContext Evolutionary context; must be a Beagle::GP::Context. Its
 *    genotype is set to the new tree while the subtree is grown and restored at the
 *    end, also when the chosen node is too deep. Its call stack holds the ancestors
 *    of the chosen node while the subtree is grown, and is left empty.
 *  \return True if the individual was mutated, false if the chosen node is deeper
 *    than `gp.tree.maxdepth`.
 *
 *  See the class description for the steps and the depth bound.
 */
bool GP::MutationStandardOp::mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_LogDetailedM(
		ioContext.getSystem().getLogger(),
		std::string("Mutating individual with GP::MutationStandardOp"));

	GP::Individual& lIndividual = castObjectT<GP::Individual&>(ioIndividual);
	GP::Context&    lContext = castObjectT<GP::Context&>(ioContext);
	unsigned int    lMaxTreeDepth = mMaxTreeDepth->getWrappedValue();
	unsigned int    lMaxRegenerationDepth = mMaxRegenerationDepth->getWrappedValue();

	// Store original context values
	unsigned int     lOldGenotypeIndex = lContext.getGenotypeIndex();
	GP::Tree::Handle lOldGenotypeHandle = lContext.getGenotypeHandle();

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		ioIndividual);

	// Choose tree and node to mutate
	unsigned int     lChosenTree = lIndividual.chooseRandomTree(lContext);
	unsigned int     lChosenNode = lIndividual.chooseRandomNode(lChosenTree, lContext);
	GP::Tree::Handle lOriginalTree = lIndividual[lChosenTree];
	unsigned int     lChosenNodeSubTreeSize = (*lOriginalTree)[lChosenNode].mSubTreeSize;

	// Choose tree depth for mutation
	lContext.setGenotypeIndex(lChosenTree);
	lContext.setGenotypeHandle(lOriginalTree);
	lContext.emptyCallStack();

	// Depths count nodes, as GP::Tree::getTreeDepth does: the root is at depth 1,
	// and a new subtree of depth d at the chosen node gives the branch a depth
	// of lChosenNodeDepth-1+d.
	lOriginalTree->setContextToNode(lChosenNode, lContext);
	unsigned int lChosenNodeDepth = lContext.getCallStackSize();
	lContext.popCallStack();

	// Check that chosen node is not deeper than the maximum depth of a tree
	if(lChosenNodeDepth > lMaxTreeDepth) {
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			std::string("Chosen node's depth (") + uint2str(lChosenNodeDepth) +
				std::string(") is greater than the maximum depth allowed for a tree (") +
				uint2str(lMaxTreeDepth) + std::string("; specified by the register variable ") +
				std::string("'gp.tree.maxdepth').  Mutation attempt failed"));
		lContext.emptyCallStack();
		lContext.setGenotypeIndex(lOldGenotypeIndex);
		lContext.setGenotypeHandle(lOldGenotypeHandle);
		return false;
	}

	// Calculate maximum mutation depth
	unsigned int lMaxMutationDepth = lMaxTreeDepth - lChosenNodeDepth + 1;
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Chosen node's depth is ") + uint2str(lChosenNodeDepth) +
			std::string(" and a tree's maximum depth is ") + uint2str(lMaxTreeDepth) +
			std::string(" (specified by the register variable 'gp.tree.maxdepth'), ") +
			std::string("hence the maximum depth for the mutation tree is ") + uint2str(lMaxMutationDepth));

	// Ensure maximum mutation depth is not larger than maximum regeneration depth
	if(lMaxMutationDepth > lMaxRegenerationDepth) {
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			std::string("Maximum mutation depth (") + uint2str(lMaxMutationDepth) +
				std::string(") is greater than the maximum regeneration depth (") +
				uint2str(lMaxRegenerationDepth) + std::string("; as specified by the register variable '") +
				mMaxRegenDepthName + std::string("').  Reducing maximum mutation depth to ") +
				uint2str(lMaxRegenerationDepth));
		lMaxMutationDepth = lMaxRegenerationDepth;
	}

	// Randomly choose depth
	Beagle_AssertM(lMaxMutationDepth >= 1);
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("GP standard mutate the ") + uint2ordinal(lChosenNode + 1) +
			std::string(" node of the ") + uint2ordinal(lChosenTree + 1) +
			std::string(" tree with maximum depth ") + uint2str(lMaxMutationDepth));

	// Create new tree
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Creating new tree"));

	const Factory&          lFactory = ioContext.getSystem().getFactory();
	GP::Tree::Alloc::Handle lTreeAlloc =
		castHandleT<GP::Tree::Alloc>(lFactory.getConceptAllocator("Genotype"));

	GP::Tree::Handle lNewTree = castHandleT<GP::Tree>(lTreeAlloc->allocate());
	lNewTree->setPrimitiveSetIndex(lOriginalTree->getPrimitiveSetIndex());
	lNewTree->setNumberArguments(lOriginalTree->getNumberArguments());

	// Copy start of original tree into new tree, before the mutation is initialized:
	// the context's call stack holds the indices of the chosen node's ancestors,
	// which the initialization may read in the context's genotype (as
	// GP::Module::getCandidatesToInvoke does).
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Copying unchanged part of original tree to new tree");
	lNewTree->insert(lNewTree->end(), lOriginalTree->begin(), lOriginalTree->begin() + lChosenNode);

	// Replace original tree with new tree
	lIndividual[lChosenTree] = lNewTree;
	lContext.setGenotypeHandle(lNewTree);

	// Initialize the tree that will be the mutation
	GP::Tree::Handle lInitTree = castHandleT<GP::Tree>(lTreeAlloc->allocate());
	lInitTree->setPrimitiveSetIndex(lNewTree->getPrimitiveSetIndex());
	lInitTree->setNumberArguments(lNewTree->getNumberArguments());
	mInitOp->initTree(*lInitTree, 1, lMaxMutationDepth, lContext);
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Subtree generated by mutation is");
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		*lInitTree);

	// Append mutation to new tree
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Appending mutation to new tree");
	lNewTree->insert(lNewTree->end(), lInitTree->begin(), lInitTree->end());

	// Append the rest of the original tree
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Appending the remainder of the original tree to new tree");
	lNewTree->insert(lNewTree->end(),
	                 lOriginalTree->begin() + lChosenNode + lChosenNodeSubTreeSize,
	                 lOriginalTree->end());

	// Correct subtree size data
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Correcting the 'mSubTreeSize' fields of tree");
	lNewTree->fixSubTreeSize();

	// Restore original context values
	lContext.emptyCallStack();
	lContext.setGenotypeIndex(lOldGenotypeIndex);
	lContext.setGenotypeHandle(lOldGenotypeHandle);

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		ioIndividual);

	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes the initialization operator used to grow the subtrees.
 *  \param ioSystem System of the evolution.
 */
void GP::MutationStandardOp::init(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	mInitOp->init(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator's element.
 *  \param inIter XML element to read.
 *  \param ioSystem Unused.
 *  \throw Beagle::IOException If the element is not named after the operator.
 *
 *  Takes the register keys from the optional attributes `mutationpb` and
 *  `maxdepth`; an absent attribute keeps the current key.
 */
void GP::MutationStandardOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string lMutationPbReadName = inIter->getAttribute("mutationpb");
	if(lMutationPbReadName.empty() == false) mMutationPbName = lMutationPbReadName;
	std::string lMaxRegenDepthReadName = inIter->getAttribute("maxdepth");
	if(lMaxRegenDepthReadName.empty() == false) mMaxRegenDepthName = lMaxRegenDepthReadName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the operator's attributes.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 *
 *  Writes `mutationpb` (through Beagle::EC::MutationOp::writeContent()) and
 *  `maxdepth`, the register keys of the two parameters.
 */
void GP::MutationStandardOp::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	Beagle::EC::MutationOp::writeContent(ioStreamer, inIndent);
	ioStreamer.insertAttribute("maxdepth", mMaxRegenDepthName);
	Beagle_StackTraceEndM();
}
