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
 *  \file   Beagle/STGP/InitGrowConstrainedOp.cpp
 *  \brief  Source code of class STGP::InitGrowConstrainedOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/STGP.hpp"

#include <sstream>

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI

using namespace Beagle;


/*!
 *  \brief Constructs a constrained "grow" initialization operator.
 *  \param inReproProbaName Register key of the reproduction probability; the XML
 *    attribute `repropb` can change it.
 *  \param inName Name of the operator, used as its XML tag.
 */
STGP::InitGrowConstrainedOp::InitGrowConstrainedOp(std::string inReproProbaName,
                                                   std::string inName) :
	GP::InitGrowOp(inReproProbaName, inName),
	mNumberAttempts(NULL)
{ }


/*!
 *  \brief Appends to a tree a valid "grow" subtree whose leaves lie between two
 *    depths, with backtracking.
 *  \param ioTree Tree the subtree is appended to, at index `ioTree.size()`; the
 *    nodes before it must be in place.
 *  \param ioPrimitSet The tree's primitive set, looked up once per tree by the caller.
 *  \param inMinDepth Minimum depth of the subtree's leaves, counted from its root
 *    (at depth 1); must be > 0.
 *  \param inMaxDepth Maximum depth of the subtree; must be >= \p inMinDepth.
 *  \param ioContext Context whose genotype is \p ioTree and whose call stack holds
 *    the path from the root to the parent of the new subtree (empty for a root).
 *    It is left as it was.
 *  \return Size of the subtree appended, or 0 if no valid subtree was found, in
 *    which case \p ioTree is as it was.
 *
 *  Follows the algorithm of the class description: at most `gp.try` primitives
 *  are tried for the subtree's root, each with a full search below it.
 */
unsigned int STGP::InitGrowConstrainedOp::initConstrainedSubTreeGrowInSet(GP::Tree&         ioTree,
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
	const unsigned int    lNodeIndex = ioTree.size();
	for(unsigned int lAttempt = 0; lAttempt < mNumberAttempts->getWrappedValue(); ++lAttempt) {
#ifdef BEAGLE_HAVE_RTTI
		const std::type_info* lDesiredType = NULL;
		if(ioTree.size() == 0)
			lDesiredType = ioTree.getRootType(ioContext);
		else {
			const unsigned int lParentIndex = ioContext.getCallStackTop();
			unsigned int       lArgsIndexChild = 0;
			for(unsigned int lChildIndex = (lParentIndex + 1);
			    lChildIndex != lNodeIndex; lChildIndex += ioTree[lChildIndex].mSubTreeSize) {
				Beagle_AssertM(lChildIndex <= ioTree.size());
				++lArgsIndexChild;
				Beagle_AssertM(lArgsIndexChild < ioTree[lParentIndex].mPrimitive->getNumberArguments());
			}
			lDesiredType = ioTree[lParentIndex].mPrimitive->getArgType(lArgsIndexChild, ioContext);
		}
		if(inMinDepth > 1) {
			lPrimit = lPrimitSet.selectWithType(GP::Primitive::eBranch, lDesiredType, ioContext);
			if(!lPrimit) return 0;
			lPrimit = lPrimit->giveReference(GP::Primitive::eBranch, ioContext);
		} else if(inMaxDepth == 1) {
			lPrimit = lPrimitSet.selectWithType(GP::Primitive::eTerminal, lDesiredType, ioContext);
			if(!lPrimit) return 0;
			lPrimit = lPrimit->giveReference(GP::Primitive::eTerminal, ioContext);
		} else {
			lPrimit = lPrimitSet.selectWithType(GP::Primitive::eAny, lDesiredType, ioContext);
			if(!lPrimit) return 0;
			lPrimit = lPrimit->giveReference(GP::Primitive::eAny, ioContext);
		}
#else // BEAGLE_HAVE_RTTI
		if(inMinDepth > 1) {
			lPrimit = lPrimitSet.select(GP::Primitive::eBranch, ioContext);
			if(!lPrimit) {
				string lMessage = "There is no branch (primitive with argument) in the ";
				lMessage += uint2ordinal(ioTree.getPrimitiveSetIndex() + 1);
				lMessage += " primitive set!";
				throw Beagle_RunTimeExceptionM(lMessage);
			}
			lPrimit = lPrimit->giveReference(GP::Primitive::eBranch, ioContext);
		} else if(inMaxDepth == 1) {
			lPrimit = lPrimitSet.select(GP::Primitive::eTerminal, ioContext);
			if(!lPrimit) {
				string lMessage = "There is no leaf (primitive without argument) in the ";
				lMessage += uint2ordinal(ioTree.getPrimitiveSetIndex() + 1);
				lMessage += " primitive set!";
				throw Beagle_RunTimeExceptionM(lMessage);
			}
			lPrimit = lPrimit->giveReference(GP::Primitive::eTerminal, ioContext);
		} else {
			lPrimit = lPrimitSet.select(GP::Primitive::eAny, ioContext);
			if(!lPrimit) {
				string lMessage = "There is no primitive in the ";
				lMessage += uint2ordinal(ioTree.getPrimitiveSetIndex() + 1);
				lMessage += " primitive set!";
				throw Beagle_RunTimeExceptionM(lMessage);
			}
			lPrimit = lPrimit->giveReference(GP::Primitive::eAny, ioContext);
		}
#endif // BEAGLE_HAVE_RTTI
		ioTree.push_back(GP::Node(lPrimit, 0));
		ioContext.pushCallStack(lNodeIndex);
		if(lPrimit->validate(ioContext)) {
			unsigned int lSubTreeSize = 1;
			unsigned int lMinDepth = (inMinDepth > 1) ? (inMinDepth - 1) : 1;
			bool         lGoodInit = true;
			for(unsigned int i = 0; i < lPrimit->getNumberArguments(); i++) {
				unsigned int lArgSubTreeSize =
					initConstrainedSubTreeGrowInSet(ioTree, ioPrimitSet, lMinDepth, inMaxDepth - 1, ioContext);
				if(lArgSubTreeSize == 0) {
					for(unsigned int j = 1; j < lSubTreeSize; j++) ioTree.pop_back();
					lGoodInit = false;
					break;
				}
				lSubTreeSize += lArgSubTreeSize;
			}
			if(lGoodInit) {
				ioContext.popCallStack();
				ioTree[lNodeIndex].mSubTreeSize = lSubTreeSize;
				return lSubTreeSize;
			}
		}
		ioContext.popCallStack();
		ioTree.pop_back();
	}
	return 0;  // Could not initialize this node correctly, backtracking instead.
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
unsigned int STGP::InitGrowConstrainedOp::initConstrainedSubTreeGrow(GP::Tree&    ioTree,
                                                                     unsigned int inMinDepth,
                                                                     unsigned int inMaxDepth,
                                                                     GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	return initConstrainedSubTreeGrowInSet(ioTree, ioTree.getPrimitiveSet(ioContext), inMinDepth, inMaxDepth, ioContext);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers `gp.try` and the parameters of the base classes.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::GP::InitGrowOp::registerParams(), then registers `gp.try` (UInt,
 *  default 2), or takes the existing entry if another operator registered it
 *  first.
 */
void STGP::InitGrowConstrainedOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	InitGrowOp::registerParams(ioSystem);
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
		mNumberAttempts = castHandleT<UInt>(ioSystem.getRegister().insertEntry("gp.try", new UInt(2), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Builds a valid "grow" tree, or subtree, whose leaves lie between two
 *    depths.
 *  \param outTree Tree to fill. It is empty when a tree is initialized; it holds
 *    the nodes before the insertion point when a mutation grows a subtree.
 *  \param inMinDepth Minimum depth of the leaves; replaced by 2 when
 *    `gp.init.kozagrow` is true and \p inMaxDepth is at least 2.
 *  \param inMaxDepth Maximum depth of the tree or subtree; must be >= the
 *    minimum (checked in Debug builds).
 *  \param ioContext Context whose genotype is \p outTree and whose call stack
 *    holds the path to the parent of the insertion point (empty for a whole
 *    tree).
 *  \return Size of the tree or subtree built, never 0.
 *  \throw Beagle::ValidationException If `gp.try` is 0.
 *  \throw Beagle::RunTimeException If 1000 calls build no valid tree.
 *
 *  Calls initConstrainedSubTreeGrow() until it succeeds, at most 1000 times (see
 *  the class description).
 */
unsigned int STGP::InitGrowConstrainedOp::initTree(GP::Tree&    outTree,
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
	Beagle_ValidateParameterM(mNumberAttempts->getWrappedValue() > 0, "gp.try", ">0");

	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Using the constrained \'grow\' method (with maximum depth ") + uint2str(inMaxDepth) +
			std::string(" and minimum depth ") + uint2str(inMinDepth) + std::string(") to initialize the ") +
			uint2ordinal(ioContext.getGenotypeIndex() + 1) + std::string(" tree"));

	// A typed primitive set may admit no valid tree at all: give up after a bound
	// on the restarts instead of looping forever.
	const unsigned int lMaxRestarts = 1000;
	GP::PrimitiveSet&  lPrimitSet = outTree.getPrimitiveSet(ioContext);
	for(unsigned int lRestart = 0; lRestart < lMaxRestarts; ++lRestart) {
		const unsigned int lSubTreeSize = initConstrainedSubTreeGrowInSet(outTree, lPrimitSet, inMinDepth, inMaxDepth, ioContext);
		if(lSubTreeSize != 0) return lSubTreeSize;
	}
	std::ostringstream lOSS;
	lOSS << "Could not build a valid tree with the constrained 'grow' method in " << lMaxRestarts;
	lOSS << " restarts: check that the primitive set of the " << uint2ordinal(ioContext.getGenotypeIndex() + 1);
	lOSS << " tree has primitives of the types its root and arguments need";
	throw Beagle_RunTimeExceptionM(lOSS.str());
	Beagle_StackTraceEndM();
}
