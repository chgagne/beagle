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
 *  \file   Beagle/GP/PrimitiveInline.hpp
 *  \brief  Implementation of some inlined methods of GP::Primitive.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Defines the inline methods of Beagle::GP::Primitive that need the complete
 *  Beagle::GP::Tree and Beagle::GP::Context: the argument methods, which execute the
 *  children of the current node, and the arity accessors. Primitive headers include
 *  it after Primitive.hpp.
 */

#ifndef Beagle_GP_PrimitiveInline_hpp
#define Beagle_GP_PrimitiveInline_hpp

#include "Beagle/GP/Tree.hpp"
#include "Beagle/GP/Context.hpp"
#include "Beagle/GP/Primitive.hpp"


/*!
 *  \brief Returns the index in the tree of a child of the current node.
 *  \param inN Index of the child, from 0; not checked.
 *  \param ioContext Context set to the current node (top of the call stack).
 *  \return Index of the root of the \p inN-th child's subtree in the context's
 *    current tree.
 *
 *  Starts at the node after the current one and adds the subtree size of each
 *  preceding child (see Beagle::GP::Tree). The cost is linear in \p inN.
 */
inline unsigned int Beagle::GP::Primitive::getArgumentIndex(unsigned int         inN,
                                                            Beagle::GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	GP::Tree&    lActualTree = ioContext.getGenotype();
	unsigned int lNodeIndex = ioContext.getCallStackTop() + 1;
	for(unsigned int i = 0; i < inN; i++) lNodeIndex += lActualTree[lNodeIndex].mSubTreeSize;
	return lNodeIndex;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Executes one child of the current node and returns its value.
 *  \param inN Index of the child, from 0.
 *  \param outResult Receives the value of the child; an object of the type the child
 *    returns.
 *  \param ioContext Context set to the current node (top of the call stack), whose
 *    child is executed; for Beagle::GP::Argument, the invoker's node.
 *  \throw Beagle::AssertException If \p inN is not below the arity of the node on
 *    top of the call stack (Debug builds only).
 *  \throw Beagle::GP::MaxNodesExecutionException If the count of executed nodes of the
 *    context exceeds its limit.
 *  \throw Beagle::GP::MaxTimeExecutionException If the time limit of the context is set
 *    and exceeded.
 *
 *  Finds the child with getArgumentIndex(), counts one more executed node and
 *  checks the time limit, pushes the child's index on the call stack, calls its
 *  execute() and pops it. A child can be executed several times; each execution
 *  counts.
 */
inline void Beagle::GP::Primitive::getArgument(unsigned int         inN,
                                               Beagle::GP::Datum&   outResult,
                                               Beagle::GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	using namespace Beagle;
	GP::Tree& lActualTree = ioContext.getGenotype();
	// The node whose child is taken is the one on top of the call stack: this
	// primitive's node, or for Beagle::GP::Argument the invoker's node.
	Beagle_AssertM(inN < lActualTree[ioContext.getCallStackTop()].mPrimitive->getNumberArguments());
	unsigned int lNodeIndex = getArgumentIndex(inN, ioContext);
	ioContext.incrementNodesExecuted();
	ioContext.checkExecutionTime();
	ioContext.pushCallStack(lNodeIndex);
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Executing the primitive '") +
			lActualTree[lNodeIndex].mPrimitive->getName() + std::string("' of the ") + uint2ordinal(lNodeIndex + 1) +
			std::string(" node of the ") + uint2ordinal(ioContext.getGenotypeIndex() + 1) + " tree");
	lActualTree[lNodeIndex].mPrimitive->execute(outResult, ioContext);
	ioContext.popCallStack();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Executes all the children of the current node, in order.
 *  \param outResults First element of an array with one datum per argument, all of the
 *    same class; element \e i receives the value of child \e i.
 *  \param inSizeTDatum Size in bytes of one element of the array (`sizeof` of its
 *    class), used to step from one element to the next.
 *  \param ioContext Context set to the current node.
 *  \throw Beagle::GP::MaxNodesExecutionException If the count of executed nodes of the
 *    context exceeds its limit.
 *  \throw Beagle::GP::MaxTimeExecutionException If the time limit of the context is set
 *    and exceeded.
 *
 *  Walks the children as getArgument() does, without recomputing each index from
 *  the first child. The array is addressed by byte offsets because GP::Datum is a
 *  base class: the elements must be of the class whose size is \p inSizeTDatum,
 *  for example
 *  \code
 *  Double lArgs[2];
 *  getArguments(lArgs, sizeof(Double), ioContext);
 *  \endcode
 *  The array size is not checked. The execution of the first child is not logged
 *  at the debug level, unlike the others.
 */
inline void Beagle::GP::Primitive::getArguments(Beagle::GP::Datum    outResults[],
                                                size_t               inSizeTDatum,
                                                Beagle::GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	using namespace Beagle;
	char*        lCharResults = reinterpret_cast<char*>(outResults);
	GP::Tree&    lActualTree = ioContext.getGenotype();
	unsigned int lNodeIndex = ioContext.getCallStackTop() + 1;
	ioContext.incrementNodesExecuted();
	ioContext.checkExecutionTime();
	ioContext.pushCallStack(lNodeIndex);
	lActualTree[lNodeIndex].mPrimitive->execute(*outResults, ioContext);
	ioContext.popCallStack();
	for(unsigned int i = 1; i < mNumberArguments; i++) {
		lNodeIndex += lActualTree[lNodeIndex].mSubTreeSize;
		ioContext.incrementNodesExecuted();
		ioContext.checkExecutionTime();
		ioContext.pushCallStack(lNodeIndex);
		GP::Datum* lResultsI = reinterpret_cast<GP::Datum*>(lCharResults + (i * inSizeTDatum));
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			std::string("Executing the primitive '") +
				lActualTree[lNodeIndex].mPrimitive->getName() + std::string("' of the ") +
				uint2ordinal(lNodeIndex + 1) + std::string(" node of the ") +
				uint2ordinal(ioContext.getGenotypeIndex() + 1) + " tree");
		lActualTree[lNodeIndex].mPrimitive->execute(*lResultsI, ioContext);
		ioContext.popCallStack();
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Executes the first child of the current node and returns its value.
 *  \param outResult Receives the value of the first child.
 *  \param ioContext Context set to the current node.
 *  \throw Beagle::AssertException If the primitive has no argument (Debug builds
 *    only).
 *  \throw Beagle::GP::MaxNodesExecutionException If the count of executed nodes of the
 *    context exceeds its limit.
 *  \throw Beagle::GP::MaxTimeExecutionException If the time limit of the context is set
 *    and exceeded.
 *
 *  Same steps as getArgument() for child 0, the node after the current one; the
 *  child's value is also logged at the debug level.
 */
inline void Beagle::GP::Primitive::get1stArgument(Beagle::GP::Datum&   outResult,
                                                  Beagle::GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	using namespace Beagle;
	Beagle_AssertM(getNumberArguments() >= 1);
	unsigned int lNodeIndex = ioContext.getCallStackTop() + 1;
	ioContext.incrementNodesExecuted();
	ioContext.checkExecutionTime();
	ioContext.pushCallStack(lNodeIndex);
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Executing the primitive '") +
			ioContext.getGenotype()[lNodeIndex].mPrimitive->getName() + std::string("' of the ") +
			uint2ordinal(lNodeIndex + 1) + std::string(" node of the ") +
			uint2ordinal(ioContext.getGenotypeIndex() + 1) + " tree");
	ioContext.getGenotype()[lNodeIndex].mPrimitive->execute(outResult, ioContext);
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Result of executing '") +
			ioContext.getGenotype()[lNodeIndex].mPrimitive->getName() + std::string("': ") +
			outResult.serialize());
	ioContext.popCallStack();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Executes the second child of the current node and returns its value.
 *  \param outResult Receives the value of the second child.
 *  \param ioContext Context set to the current node.
 *  \throw Beagle::AssertException If the primitive has fewer than two arguments (Debug
 *    builds only).
 *  \throw Beagle::GP::MaxNodesExecutionException If the count of executed nodes of the
 *    context exceeds its limit.
 *  \throw Beagle::GP::MaxTimeExecutionException If the time limit of the context is set
 *    and exceeded.
 */
inline void Beagle::GP::Primitive::get2ndArgument(Beagle::GP::Datum&   outResult,
                                                  Beagle::GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	using namespace Beagle;
	Beagle_AssertM(getNumberArguments() >= 2);
	GP::Tree&    lActualTree = ioContext.getGenotype();
	unsigned int lNodeIndex = getArgumentIndex(1, ioContext);
	ioContext.incrementNodesExecuted();
	ioContext.checkExecutionTime();
	ioContext.pushCallStack(lNodeIndex);
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Executing the primitive '") +
			lActualTree[lNodeIndex].mPrimitive->getName() + std::string("' of the ") +
			uint2ordinal(lNodeIndex + 1) + std::string(" node of the ") +
			uint2ordinal(ioContext.getGenotypeIndex() + 1) + " tree");
	lActualTree[lNodeIndex].mPrimitive->execute(outResult, ioContext);
	ioContext.popCallStack();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Executes the third child of the current node and returns its value.
 *  \param outResult Receives the value of the third child.
 *  \param ioContext Context set to the current node.
 *  \throw Beagle::AssertException If the primitive has fewer than three arguments
 *    (Debug builds only).
 *  \throw Beagle::GP::MaxNodesExecutionException If the count of executed nodes of the
 *    context exceeds its limit.
 *  \throw Beagle::GP::MaxTimeExecutionException If the time limit of the context is set
 *    and exceeded.
 */
inline void Beagle::GP::Primitive::get3rdArgument(Beagle::GP::Datum&   outResult,
                                                  Beagle::GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	using namespace Beagle;
	Beagle_AssertM(getNumberArguments() >= 3);
	GP::Tree&    lActualTree = ioContext.getGenotype();
	unsigned int lNodeIndex = getArgumentIndex(2, ioContext);
	ioContext.incrementNodesExecuted();
	ioContext.checkExecutionTime();
	ioContext.pushCallStack(lNodeIndex);
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Executing the primitive '") +
			lActualTree[lNodeIndex].mPrimitive->getName() + std::string("' of the ") +
			uint2ordinal(lNodeIndex + 1) + std::string(" node of the ") +
			uint2ordinal(ioContext.getGenotypeIndex() + 1) + " tree");
	lActualTree[lNodeIndex].mPrimitive->execute(outResult, ioContext);
	ioContext.popCallStack();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the arity of the primitive.
 *  \return Number of children of the nodes holding the primitive (may be eAny for a
 *    primitive whose arity is not set yet).
 */
inline unsigned int Beagle::GP::Primitive::getNumberArguments() const
{
	Beagle_StackTraceBeginM();
	return mNumberArguments;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the arity of the primitive.
 *  \param inNumberArguments Number of children of the nodes holding the primitive.
 *
 *  Changing the arity of a primitive already held by tree nodes breaks the
 *  structure of these trees. Beagle::GP::Invoker calls it on its own instance when
 *  it reads a node, with the number of children of the element.
 */
inline void Beagle::GP::Primitive::setNumberArguments(unsigned int inNumberArguments)
{
	Beagle_StackTraceBeginM();
	mNumberArguments = inNumberArguments;
	Beagle_StackTraceEndM();
}


#endif // Beagle_GP_PrimitiveInline_hpp
