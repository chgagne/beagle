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
 *  \file   Beagle/STGP/InitFullConstrainedOp.cpp
 *  \brief  Source code of class STGP::InitFullConstrainedOp.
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
 *  \brief Constructs a constrained "full" initialization operator.
 *  \param inReproProbaName Register key of the reproduction probability; the XML
 *    attribute `repropb` can change it.
 *  \param inName Name of the operator, used as its XML tag.
 */
STGP::InitFullConstrainedOp::InitFullConstrainedOp(std::string inReproProbaName,
                                                   std::string inName) :
	GP::InitFullOp(inReproProbaName, inName),
	mNumberAttempts(NULL)
{ }


/*!
 *  \brief Appends to a tree a valid "full" subtree of a given depth, with
 *    backtracking.
 *  \param ioTree Tree the subtree is appended to, at index `ioTree.size()`; the
 *    nodes before it must be in place.
 *  \param ioPrimitSet The tree's primitive set, looked up once per tree by the caller.
 *  \param inSubTreeDepth Depth of the subtree; must be > 0.
 *  \param ioContext Context whose genotype is \p ioTree and whose call stack holds
 *    the path from the root to the parent of the new subtree (empty for a root).
 *    It is left as it was.
 *  \return Size of the subtree appended, or 0 if no valid subtree was found, in
 *    which case \p ioTree is as it was.
 *
 *  Follows the algorithm of the class description: at most `gp.try` primitives
 *  are tried for the subtree's root, each with a full search below it. The
 *  failures are logged at the debug level.
 */
unsigned int STGP::InitFullConstrainedOp::initConstrainedSubTreeFullInSet(GP::Tree&         ioTree,
                                                                          GP::PrimitiveSet& ioPrimitSet,
                                                                          unsigned int      inSubTreeDepth,
                                                                          GP::Context&      ioContext) const
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(inSubTreeDepth > 0);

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
		if(inSubTreeDepth == 1) {
			lPrimit = lPrimitSet.selectWithType(GP::Primitive::eTerminal, lDesiredType, ioContext);
			if(!lPrimit) return 0;
			lPrimit = lPrimit->giveReference(GP::Primitive::eTerminal, ioContext);
		} else {
			lPrimit = lPrimitSet.selectWithType(GP::Primitive::eBranch, lDesiredType, ioContext);
			if(!lPrimit) return 0;
			lPrimit = lPrimit->giveReference(GP::Primitive::eBranch, ioContext);
		}
#else // BEAGLE_HAVE_RTTI
		if(inSubTreeDepth == 1) {
			lPrimit = lPrimitSet.select(GP::Primitive::eTerminal, ioContext);
			if(!lPrimit) {
				string lMessage = "There is no leaf (primitive without argument) in the ";
				lMessage += uint2ordinal(ioContext.getGenotypeIndex());
				lMessage += " primitive set!";
				throw Beagle_RunTimeExceptionM(lMessage);
			}
			lPrimit = lPrimit->giveReference(GP::Primitive::eTerminal, ioContext);
		} else {
			lPrimit = lPrimitSet.select(GP::Primitive::eBranch, ioContext);
			if(!lPrimit) {
				string lMessage = "There is no branch (primitive with arguments) in the ";
				lMessage += uint2ordinal(ioContext.getGenotypeIndex());
				lMessage += " primitive set!";
				throw Beagle_RunTimeExceptionM(lMessage);
			}
			lPrimit = lPrimit->giveReference(GP::Primitive::eBranch, ioContext);
		}
#endif // BEAGLE_HAVE_RTTI
		ioTree.push_back(GP::Node(lPrimit, 0));
		ioContext.pushCallStack(lNodeIndex);
		if(lPrimit->validate(ioContext)) {
			unsigned int lSubTreeSize = 1;
			bool         lGoodInit = true;
			for(unsigned int i = 0; i < lPrimit->getNumberArguments(); i++) {
				unsigned int lArgSubTreeSize =
					initConstrainedSubTreeFullInSet(ioTree, ioPrimitSet, inSubTreeDepth - 1, ioContext);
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
		} else {
			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				"Primitive failed validation testing");
		}
		ioContext.popCallStack();
		ioTree.pop_back();
	}
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Could not correctly initialize this node; backtracking instead.");
	return 0; // Could not initialize this node correctly, backtracking instead.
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
unsigned int STGP::InitFullConstrainedOp::initConstrainedSubTreeFull(GP::Tree&    ioTree,
                                                                     unsigned int inSubTreeDepth,
                                                                     GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	return initConstrainedSubTreeFullInSet(ioTree, ioTree.getPrimitiveSet(ioContext), inSubTreeDepth, ioContext);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers `gp.try` and the parameters of the base classes.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::GP::InitFullOp::registerParams(), then registers `gp.try` (UInt,
 *  default 2), or takes the existing entry if another operator registered it
 *  first.
 */
void STGP::InitFullConstrainedOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	InitFullOp::registerParams(ioSystem);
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
 *  \brief Builds a valid "full" tree, or subtree, of a given depth.
 *  \param outTree Tree to fill. It is empty when a tree is initialized; it holds
 *    the nodes before the insertion point when a mutation grows a subtree.
 *  \param inMinDepth Unused: a full tree has exactly the depth \p inMaxDepth.
 *  \param inMaxDepth Depth of the tree or subtree built; must be > 0.
 *  \param ioContext Context whose genotype is \p outTree and whose call stack
 *    holds the path to the parent of the insertion point (empty for a whole
 *    tree).
 *  \return Size of the tree or subtree built, never 0.
 *  \throw Beagle::ValidationException If `gp.try` is 0.
 *  \throw Beagle::RunTimeException If 1000 calls build no valid tree.
 *
 *  Calls initConstrainedSubTreeFull() until it succeeds, at most 1000 times (see
 *  the class description).
 */
unsigned int STGP::InitFullConstrainedOp::initTree(GP::Tree& outTree,
                                                   unsigned int /*inMinDepth*/,
                                                   unsigned int inMaxDepth,
                                                   GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();

	const unsigned int lDepth = inMaxDepth;
	Beagle_AssertM(lDepth > 0);
	Beagle_ValidateParameterM(mNumberAttempts->getWrappedValue() > 0, "gp.try", ">0");

	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Using the constrained \'full\' method (with depth ") +
			uint2str(lDepth) + std::string(") to initialize the ") +
			uint2ordinal(ioContext.getGenotypeIndex() + 1) + std::string(" tree."));

	// A typed primitive set may admit no valid tree at all: give up after a bound
	// on the restarts instead of looping forever.
	const unsigned int lMaxRestarts = 1000;
	GP::PrimitiveSet&  lPrimitSet = outTree.getPrimitiveSet(ioContext);
	for(unsigned int lRestart = 0; lRestart < lMaxRestarts; ++lRestart) {
		const unsigned int lSubTreeSize = initConstrainedSubTreeFullInSet(outTree, lPrimitSet, lDepth, ioContext);
		if(lSubTreeSize != 0) return lSubTreeSize;
	}
	std::ostringstream lOSS;
	lOSS << "Could not build a valid tree with the constrained 'full' method in " << lMaxRestarts;
	lOSS << " restarts: check that the primitive set of the " << uint2ordinal(ioContext.getGenotypeIndex() + 1);
	lOSS << " tree has primitives of the types its root and arguments need";
	throw Beagle_RunTimeExceptionM(lOSS.str());
	Beagle_StackTraceEndM();
}
