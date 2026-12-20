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
 *  \file   Beagle/GP/InitGrowOp.cpp
 *  \brief  Source code of class GP::InitGrowOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

#include <sstream>

using namespace Beagle;


/*!
 *  \brief Constructs a "grow" initialization operator.
 *  \param inReproProbaName Register key of the reproduction probability (see
 *    Beagle::GP::InitializationOp).
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
GP::InitGrowOp::InitGrowOp(std::string inReproProbaName, std::string inName) :
	Beagle::GP::InitializationOp(inReproProbaName, inName)
{ }


/*!
 *  \brief Registers `gp.init.kozagrow` and the parameters of the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::GP::InitializationOp::registerParams(), then registers
 *  `gp.init.kozagrow` (Bool, default false), or takes the existing entry.
 */
void GP::InitGrowOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	GP::InitializationOp::registerParams(ioSystem);
	{
		Register::Description lDescription(
			"Flag for whether the 'grow' method works as defined by Koza",
			"Bool",
			"0",
			"Set this flag if you wish to initialize individuals using the 'grow' method as defined by Koza in GPI (and as used in GPII, GPIII, and probably GPIV---although it is not made entirely clear).  If this flag is set to true then individuals are grown with a minimum depth of 2.  If this flag is set to false then the minimum depth of individuals is paired to the register variable 'gp.init.mindepth'.  Irrespective of this flag, maximum depth of individuals will range according to the values of 'gp.init.mindepth' and 'gp.init.maxdepth'; note that if you wish to entirely replicate Koza's method then mindepth and maxdepth should be set to the same value.");
		mKozaGrow = castHandleT<Bool>(ioSystem.getRegister().insertEntry("gp.init.kozagrow", new Bool(false), lDescription));
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Appends a grown subtree at the end of a tree.
 *  \param ioTree Tree that receives the nodes, in prefix order.
 *  \param ioPrimitSet The tree's primitive set, looked up once per tree by the caller.
 *  \param inMinDepth Minimum depth of the subtree, at least 1.
 *  \param inMaxDepth Maximum depth of the subtree, at least \p inMinDepth (both
 *    checked in Debug builds only).
 *  \param ioContext GP context, passed to the primitive set and the primitives;
 *    its randomizer is used. Its genotype is \p ioTree; the new node's index is
 *    pushed on its call stack while its children are built, then popped.
 *  \return Number of nodes appended.
 *  \throw Beagle::RunTimeException If the primitive set has no primitive of the
 *    kind needed (branch, leaf or any). The message numbers the primitive set by
 *    the context's genotype index, which differs from the set's index when trees
 *    share the last set.
 *
 *  Recursive; see the class description.
 */
unsigned int GP::InitGrowOp::initSubTreeGrowInSet(GP::Tree&         ioTree,
                                                  GP::PrimitiveSet& ioPrimitSet,
                                                  unsigned int      inMinDepth,
                                                  unsigned int      inMaxDepth,
                                                  GP::Context&      ioContext) const
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(inMaxDepth >= inMinDepth);
	Beagle_AssertM(inMinDepth > 0);
	GP::PrimitiveSet&     lPrimitSet = ioPrimitSet;
	GP::Primitive::Handle lPrimit = NULL;
	if(inMinDepth > 1) {
		lPrimit = lPrimitSet.select(GP::Primitive::eBranch, ioContext);
		if(!lPrimit) {
			std::string lMessage = "There is no branch (primitive with arguments) in the ";
			lMessage += uint2ordinal(ioTree.getPrimitiveSetIndex() + 1);
			lMessage += " primitive set!";
			throw Beagle_RunTimeExceptionM(lMessage);
		}
		lPrimit = lPrimit->giveReference(GP::Primitive::eBranch, ioContext);
	} else if(inMaxDepth == 1) {
		lPrimit = lPrimitSet.select(GP::Primitive::eTerminal, ioContext);
		if(!lPrimit) {
			std::string lMessage = "There is no leaf (primitive without argument) in the ";
			lMessage += uint2ordinal(ioTree.getPrimitiveSetIndex() + 1);
			lMessage += " primitive set!";
			throw Beagle_RunTimeExceptionM(lMessage);
		}
		lPrimit = lPrimit->giveReference(GP::Primitive::eTerminal, ioContext);
	} else {
		lPrimit = lPrimitSet.select(GP::Primitive::eAny, ioContext);
		if(!lPrimit) {
			std::string lMessage = "There is no primitive in the ";
			lMessage += uint2ordinal(ioTree.getPrimitiveSetIndex() + 1);
			lMessage += " primitive set!";
			throw Beagle_RunTimeExceptionM(lMessage);
		}
		lPrimit = lPrimit->giveReference(GP::Primitive::eAny, ioContext);
	}
	unsigned int lNodeIndex = ioTree.size();
	ioTree.push_back(GP::Node(lPrimit, 1));
	unsigned int lSubTreeSize = 1;
	unsigned int lMinDepth = (inMinDepth > 1) ? (inMinDepth - 1) : 1;
	ioContext.pushCallStack(lNodeIndex);
	for(unsigned int i = 0; i < ioTree[lNodeIndex].mPrimitive->getNumberArguments(); i++) {
		lSubTreeSize += initSubTreeGrowInSet(ioTree, ioPrimitSet, lMinDepth, inMaxDepth - 1, ioContext);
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
 *  \param inMinDepth As in the overload.
 *  \param inMaxDepth As in the overload.
 *  \param ioContext Context, as in the overload.
 *  \return As the overload.
 *  \throw Beagle::RunTimeException If the system has no primitive super set, or as the overload.
 */
unsigned int GP::InitGrowOp::initSubTreeGrow(GP::Tree&    ioTree,
                                             unsigned int inMinDepth,
                                             unsigned int inMaxDepth,
                                             GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	return initSubTreeGrowInSet(ioTree, ioTree.getPrimitiveSet(ioContext), inMinDepth, inMaxDepth, ioContext);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Grows a tree of depth between \p inMinDepth and \p inMaxDepth.
 *  \param outTree Tree that receives the nodes (see
 *    Beagle::GP::InitializationOp::initTree()).
 *  \param inMinDepth Minimum depth, at least 1; replaced by 2 when
 *    `gp.init.kozagrow` is set and \p inMaxDepth is at least 2.
 *  \param inMaxDepth Maximum depth, at least the minimum (both checked in Debug
 *    builds only).
 *  \param ioContext GP context.
 *  \return Number of nodes added.
 *  \throw Beagle::RunTimeException If the primitive set lacks a primitive of a
 *    kind needed.
 */
unsigned int GP::InitGrowOp::initTree(GP::Tree&    outTree,
                                      unsigned int inMinDepth,
                                      unsigned int inMaxDepth,
                                      GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();

	// Koza's minimum depth of 2 cannot hold when the maximum depth is 1 (a mutation
	// at the deepest allowed node): the tree is then a single leaf.
	if(mKozaGrow->getWrappedValue() && (inMaxDepth >= 2)) {
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			"Setting the minimum depth to 2 (as per 'gp.init.kozagrow')");
		inMinDepth = 2;
	}

	Beagle_AssertM(inMaxDepth >= inMinDepth);
	Beagle_AssertM(inMinDepth > 0);

	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Using the \'grow\' method (with maximum depth ") + uint2str(inMaxDepth) +
			std::string(" and minimum depth ") + uint2str(inMinDepth) + std::string(") to initialize the ") +
			uint2ordinal(ioContext.getGenotypeIndex() + 1) + std::string(" tree"));

	return initSubTreeGrowInSet(outTree, outTree.getPrimitiveSet(ioContext), inMinDepth, inMaxDepth, ioContext);
	Beagle_StackTraceEndM();
}
