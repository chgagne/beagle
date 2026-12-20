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
 *  \file   Beagle/GP/InitFullOp.cpp
 *  \brief  Source code of class GP::InitFullOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

#include <sstream>

using namespace Beagle;


/*!
 *  \brief Constructs a "full" initialization operator.
 *  \param inReproProbaName Register key of the reproduction probability (see
 *    Beagle::GP::InitializationOp).
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
GP::InitFullOp::InitFullOp(std::string inReproProbaName, std::string inName) :
	Beagle::GP::InitializationOp(inReproProbaName, inName)
{ }


/*!
 *  \brief Appends a full subtree of a given depth at the end of a tree.
 *  \param ioTree Tree that receives the nodes, in prefix order.
 *  \param ioPrimitSet The tree's primitive set, looked up once per tree by the caller.
 *  \param inSubTreeDepth Depth of the subtree, at least 1 (checked in Debug builds
 *    only); 1 gives a single leaf.
 *  \param ioContext GP context, passed to the primitive set and the primitives;
 *    its randomizer is used. Its genotype is \p ioTree; the new node's index is
 *    pushed on its call stack while its children are built, then popped.
 *  \return Number of nodes appended.
 *  \throw Beagle::RunTimeException If the primitive set has no leaf (when one is
 *    needed) or no branch (when one is needed).
 *
 *  Recursive; see the class description.
 */
unsigned int GP::InitFullOp::initSubTreeFullInSet(GP::Tree&         ioTree,
                                                  GP::PrimitiveSet& ioPrimitSet,
                                                  unsigned int      inSubTreeDepth,
                                                  GP::Context&      ioContext) const
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(inSubTreeDepth > 0);
	GP::PrimitiveSet&     lPrimitSet = ioPrimitSet;
	GP::Primitive::Handle lPrimit = NULL;
	if(inSubTreeDepth == 1) {
		lPrimit = lPrimitSet.select(GP::Primitive::eTerminal, ioContext);
		if(!lPrimit) {
			std::string lMessage = "There is no leaf (primitive without argument) in the ";
			lMessage += uint2ordinal(ioTree.getPrimitiveSetIndex() + 1);
			lMessage += " primitive set!";
			throw Beagle_RunTimeExceptionM(lMessage);
		}
		lPrimit = lPrimit->giveReference(GP::Primitive::eTerminal, ioContext);
	} else {
		lPrimit = lPrimitSet.select(GP::Primitive::eBranch, ioContext);
		if(!lPrimit) {
			std::string lMessage = "There is no branch (primitive with arguments) in the ";
			lMessage += uint2ordinal(ioTree.getPrimitiveSetIndex() + 1);
			lMessage += " primitive set!";
			throw Beagle_RunTimeExceptionM(lMessage);
		}
		lPrimit = lPrimit->giveReference(GP::Primitive::eBranch, ioContext);
	}
	unsigned int lNodeIndex = ioTree.size();
	ioTree.push_back(GP::Node(lPrimit, 0));
	unsigned int lSubTreeSize = 1;
	ioContext.pushCallStack(lNodeIndex);
	for(unsigned int i = 0; i < ioTree[lNodeIndex].mPrimitive->getNumberArguments(); i++) {
		lSubTreeSize += initSubTreeFullInSet(ioTree, ioPrimitSet, inSubTreeDepth - 1, ioContext);
	}
	ioContext.popCallStack();
	ioTree[lNodeIndex].mSubTreeSize = lSubTreeSize;
	return lSubTreeSize;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Same as the overload that takes the primitive set, with the tree's
 *    primitive set (Beagle::GP::Tree::getPrimitiveSet()).
 *  \param ioTree Tree the subtree is appended to.
 *  \param inSubTreeDepth As in the overload.
 *  \param ioContext Context, as in the overload.
 *  \return As the overload.
 *  \throw Beagle::RunTimeException If the system has no primitive super set, or as the overload.
 */
unsigned int GP::InitFullOp::initSubTreeFull(GP::Tree&    ioTree,
                                             unsigned int inSubTreeDepth,
                                             GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	return initSubTreeFullInSet(ioTree, ioTree.getPrimitiveSet(ioContext), inSubTreeDepth, ioContext);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Builds a full tree of depth \p inMaxDepth.
 *  \param outTree Tree that receives the nodes (see
 *    Beagle::GP::InitializationOp::initTree()).
 *  \param inMinDepth Minimum depth; ignored.
 *  \param inMaxDepth Depth of the tree, at least 1 (checked in Debug builds only).
 *  \param ioContext GP context.
 *  \return Number of nodes added.
 *  \throw Beagle::RunTimeException If the primitive set lacks a leaf or a branch
 *    needed by the depth.
 */
unsigned int GP::InitFullOp::initTree(GP::Tree& outTree,
                                      unsigned int /*inMinDepth*/,
                                      unsigned int inMaxDepth,
                                      GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();

	const unsigned int lDepth = inMaxDepth;
	Beagle_AssertM(lDepth > 0);

	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Using the \'full\' method (with depth ") +
			uint2str(lDepth) + std::string(") to initialize the ") +
			uint2ordinal(ioContext.getGenotypeIndex() + 1) + std::string(" tree."));

	return initSubTreeFullInSet(outTree, outTree.getPrimitiveSet(ioContext), lDepth, ioContext);
	Beagle_StackTraceEndM();
}
