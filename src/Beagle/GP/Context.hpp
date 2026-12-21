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
 *  \file   Beagle/GP/Context.hpp
 *  \brief  Definition of the class GP::Context.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::Context, the evolutionary context of GP, with the call
 *  stack and the execution limits used when trees are interpreted.
 */

#ifndef Beagle_GP_Context_hpp
#define Beagle_GP_Context_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Timer.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/AssertException.hpp"
#include "Beagle/Core/Context.hpp"
#include "Beagle/GP/Individual.hpp"
#include "Beagle/GP/Tree.hpp"
#include "Beagle/GP/MaxNodesExecutionException.hpp"
#include "Beagle/GP/MaxTimeExecutionException.hpp"

#include <string>
#include <unordered_map>
#include <vector>


namespace Beagle
{

namespace Coev
{
class EvaluationOp;
class GPEvaluationOp;
}

namespace GP
{

class EvaluationOp;
class Primitive;


/*!
 *  \class InputSlot Beagle/GP/Context.hpp "Beagle/GP/Context.hpp"
 *  \brief An input variable resolved once per evaluation: the primitives of one
 *    name in every primitive set.
 *  \ingroup GPF
 *
 *  Beagle::GP::EvaluationOp::setValue() by name looks the name up at each call,
 *  in the context's primitive table (see Beagle::GP::Context, Primitive table of
 *  an evaluation), a hash lookup per input and per fitness case. An evaluation
 *  operator that sets the same inputs for many fitness cases binds each name
 *  once with Beagle::GP::EvaluationOp::bindInput() at the start of evaluate(),
 *  and passes the slot to Beagle::GP::EvaluationOp::setValue(const InputSlot&,
 *  const Object&, GP::Context&) in the loop:
 *  \code
 *  Fitness::Handle MyEvalOp::evaluate(GP::Individual& inIndividual, GP::Context& ioContext)
 *  {
 *    const GP::InputSlot lX = bindInput("X", ioContext);
 *    for(unsigned int i = 0; i < mCases.size(); ++i) {
 *      setValue(lX, Double(mCases[i]), ioContext);
 *      Double lResult;
 *      inIndividual.run(lResult, ioContext);
 *      ...
 *    }
 *  }
 *  \endcode
 *
 *  \par Validity
 *  A slot is valid in the evaluation, and for the context, in which it was
 *  bound. During an evaluation it points into the context's primitive table,
 *  which is emptied when the evaluation ends; between evaluations, the primitive
 *  sets may be replaced (a milestone read at a restart). A slot must therefore
 *  be bound again at each evaluate(), never kept in the operator. A slot bound
 *  outside an evaluation holds its own copy of the primitive pointers and stays
 *  valid until the context starts its next evaluation, as long as the primitive
 *  sets are not replaced. In a Debug build,
 *  Beagle::GP::EvaluationOp::setValue(const InputSlot&, const Object&, GP::Context&)
 *  checks this (Beagle::GP::Context::checkInputSlot()) and throws
 *  Beagle::RunTimeException for a slot used with another context (a new
 *  per-thread clone included, even at the address of the destroyed one: the
 *  epochs are unique in the process), after its evaluation ended, or never
 *  bound.
 *
 *  \par Threading
 *  A slot belongs to the thread of its context, like the context itself.
 *
 *  \sa Beagle::GP::EvaluationOp::bindInput(), Beagle::Coev::GPEvaluationOp::bindInput()
 */
class InputSlot
{
public:
	//! Constructs an empty slot, holding no primitive and bound to no context.
	InputSlot() :
		mTable(NULL),
		mContext(NULL),
		mEpoch(0)
	{ }

	/*!
	 *  \brief Returns the primitives of the slot.
	 *  \return The primitives of the bound name, in the order of the primitive sets;
	 *    empty for a slot never bound.
	 */
	inline const std::vector<Primitive*>& getPrimitives() const
	{
		return (mTable != NULL) ? *mTable : mOwned;
	}

	/*!
	 *  \brief Tells whether the slot was bound by Beagle::GP::Context::bindInput().
	 *  \return True for a bound slot, false for a default-constructed one.
	 */
	inline bool isBound() const
	{
		return mContext != NULL;
	}

private:
	friend class Context;
	const std::vector<Primitive*>* mTable;   //!< Entry of the context's primitive table; NULL if bound outside an evaluation.
	std::vector<Primitive*>        mOwned;   //!< Primitives looked up outside an evaluation.
	const Context*                 mContext; //!< Context that bound the slot; NULL if none.
	unsigned long                  mEpoch;   //!< Evaluation epoch of that context when it bound the slot.
};


/*!
 *  \class Context Beagle/GP/Context.hpp "Beagle/GP/Context.hpp"
 *  \brief Evolutionary context of GP: adds the call stack of tree interpretation
 *    and limits on the nodes executed and the execution time.
 *  \ingroup GPF
 *  \ingroup GPSys
 *
 *  Beagle::GP::PackageBase makes this class the `Context` concept of the system, so
 *  the evolver, the operators and the evaluation operator all work with GP
 *  contexts. Besides the fields of Beagle::Context (system, deme, individual,
 *  current genotype and their indices), a GP context holds what the
 *  interpretation of a tree needs.
 *
 *  \par The call stack
 *  The call stack is a vector of node indices: the path from the root of the
 *  current tree to the node being executed or examined, root first. Because a
 *  tree is stored in prefix order without parent links (see Beagle::GP::Tree), the
 *  call stack is how a primitive knows where it is: its own index is the top of
 *  the stack, the index of its first child is the top plus 1, and the others
 *  follow by skipping subtree sizes (Beagle::GP::Primitive::getArgument()). It is
 *  filled in two ways:
 *  - **during interpretation**, Beagle::GP::Individual::run() pushes the root
 *    (index 0), and each argument fetch pushes the child's index before executing
 *    it and pops it after; the size of the stack is the depth of the node being
 *    executed;
 *  - **by operators**, Beagle::GP::Tree::setContextToNode() empties the stack and
 *    rebuilds the path to a given node. Variation operators use it to measure a
 *    node's depth (the stack size) and to update the subtree sizes of its
 *    ancestors after splicing a subtree; validation uses it to find a node's
 *    parent (the element below the top).
 *
 *  \par
 *  When an ADF or a module is called, the invoker changes the context's genotype
 *  to the called tree and pushes that tree's root (Beagle::GP::ADF::invoke()), so
 *  during a call the stack holds the path in the caller's tree followed by the
 *  path in the called tree; only the indices above the last call belong to the
 *  current genotype. Argument terminals evaluate their expressions in a saved
 *  copy of the caller's context (see Beagle::GP::Argument).
 *
 *  \par Execution limits
 *  Two limits stop programs that run too long, which matters for programs with
 *  loops, iterations or deep ADF hierarchies:
 *  - a node counter: Beagle::GP::Individual::run() resets it to 1 (the root) and
 *    every node executed, child or called tree root, increments it with
 *    incrementNodesExecuted(), which throws Beagle::GP::MaxNodesExecutionException
 *    when the count goes over getAllowedNodesExecution() (UINT_MAX by default,
 *    that is no limit);
 *  - a timer: Beagle::GP::Individual::run() resets it when a time limit is set
 *    (since 4.1.0, not otherwise: a run without a limit spares the clock read,
 *    and the timer then keeps the time of its last reset), and checkExecutionTime(),
 *    called at each argument fetch, throws Beagle::GP::MaxTimeExecutionException
 *    when the elapsed time goes over getAllowedExecutionTime() seconds (0 by
 *    default, that is no limit).
 *
 *  \par
 *  Neither the library nor the examples set the limits or catch the exceptions.
 *  An evaluation operator that needs them sets them on the context before running
 *  an individual and catches the exceptions (both derive from
 *  Beagle::GP::ResourcesExceededExecutionException), for example to give the
 *  individual a poor fitness.
 *
 *  \par Primitive table of an evaluation
 *  Beagle::GP::EvaluationOp::setValue() and Beagle::Coev::GPEvaluationOp::setValue()
 *  are called once per input and per fitness case. Without help, each call looks
 *  up the primitive super set in the system and the name in every primitive set.
 *  While an evaluation runs (Beagle::GP::EvaluationOp::evaluate() on one
 *  individual, or Beagle::Coev::GPEvaluationOp on one round of evaluation sets),
 *  the context therefore holds a private table from each name already set to
 *  the primitives of that name in every set, filled at the first setValue() of
 *  the name and emptied when the evaluation ends, even by an exception. The
 *  table holds plain pointers that are used only during that evaluation, while
 *  the primitive sets cannot change, so primitive sets replaced between two
 *  evaluations (a milestone read at a restart) are looked up again. Outside an
 *  evaluation, setValue() looks up the names as before. A copy of a context
 *  starts with no table; the copies that
 *  Beagle::Coev::EvaluationOp::evaluateSetParallel() gives its threads start
 *  their own, for the time of the parallel loop.
 *
 *  \par
 *  Since 4.1.0, bindInput() resolves a name once per evaluation into a
 *  Beagle::GP::InputSlot that points to its entry in the table, so that the
 *  evaluation operators set the inputs of each fitness case without any lookup
 *  (Beagle::GP::EvaluationOp::bindInput()). The table's epoch, incremented when
 *  an evaluation starts or ends, lets Debug builds detect a slot used outside
 *  the evaluation it was bound in (checkInputSlot()).
 *
 *  \par Threading
 *  A context is used by one thread at a time. The evaluation and variation
 *  operators that run in parallel give each thread its own clone of the context,
 *  so the call stacks, the counters and the primitive table are not shared.
 *
 *  \sa Beagle::Context, Beagle::GP::Tree, Beagle::GP::Primitive, Beagle::GP::Individual
 */
class Context : public Beagle::Context
{

public:

	//! GP::Context allocator type.
	typedef AllocatorT<Context, Beagle::Context::Alloc>
		Alloc;
	//! GP::Context handle type.
	typedef PointerT<Context, Beagle::Context::Handle>
		Handle;
	//! GP::Context bag type.
	typedef ContainerT<Context, Beagle::Context::Bag>
		Bag;

	Context();
	virtual ~Context()
	{ }

	InputSlot bindInput(const std::string& inName);
	void      checkInputSlot(const InputSlot& inSlot) const;

	/*!
	 *  \brief Returns an element of the call stack, same as getCallStackElement().
	 *  \param inN Position in the call stack, 0 for the bottom (the root of the
	 *    first tree of the path).
	 *  \return Node index stored at that position.
	 *  \throw Beagle::AssertException If \p inN is not below the stack size (Debug
	 *    builds only).
	 */
	inline unsigned int operator[](unsigned int inN) const
	{
		Beagle_StackTraceBeginM();
		Beagle_UpperBoundCheckAssertM(static_cast<long>(inN), static_cast<long>(mCallStack.size()) - 1);
		return mCallStack[inN];
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Checks the execution timer against the allowed execution time.
	 *  \throw Beagle::GP::MaxTimeExecutionException If an allowed time greater than 0
	 *    is set and the timer is past it.
	 *
	 *  Does nothing when the allowed time is 0 (no limit). Only that test is
	 *  inline; the timer is read in an out-of-line member.
	 */
	inline void checkExecutionTime() const
	{
		Beagle_StackTraceBeginM();
		if(mAllowedExecutionTime > 0.0) checkExecutionTimeLimit();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Empties the call stack.
	 */
	inline void emptyCallStack()
	{
		Beagle_StackTraceBeginM();
		mCallStack.clear();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the time allowed for one run of an individual.
	 *  \return Allowed time in seconds; 0 means no limit.
	 */
	inline double getAllowedExecutionTime() const
	{
		Beagle_StackTraceBeginM();
		return mAllowedExecutionTime;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the maximum number of nodes one run of an individual may execute.
	 *  \return Maximum count; UINT_MAX (the default) means no limit.
	 */
	inline unsigned int getAllowedNodesExecution() const
	{
		Beagle_StackTraceBeginM();
		return mAllowedNodesExecution;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the call stack (see the class description).
	 *  \return Constant reference to the call stack, bottom first.
	 */
	inline const std::vector<unsigned int>& getCallStack() const
	{
		Beagle_StackTraceBeginM();
		return mCallStack;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the call stack, for modification.
	 *  \return Reference to the call stack, bottom first.
	 */
	inline std::vector<unsigned int>& getCallStack()
	{
		Beagle_StackTraceBeginM();
		return mCallStack;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns an element of the call stack.
	 *  \param inN Position in the call stack, 0 for the bottom.
	 *  \return Node index stored at that position.
	 *  \throw Beagle::AssertException If \p inN is not below the stack size (Debug
	 *    builds only).
	 */
	inline unsigned int getCallStackElement(unsigned int inN) const
	{
		Beagle_StackTraceBeginM();
		Beagle_UpperBoundCheckAssertM(static_cast<long>(inN), static_cast<long>(mCallStack.size()) - 1);
		return mCallStack[inN];
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the call stack size.
	 *  \return Number of node indices on the stack; after
	 *    Beagle::GP::Tree::setContextToNode(), the depth of the node (1 for the root).
	 */
	inline unsigned int getCallStackSize() const
	{
		Beagle_StackTraceBeginM();
		return mCallStack.size();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the top of the call stack: the index of the current node.
	 *  \return Node index at the top of the stack.
	 *  \throw Beagle::AssertException If the call stack is empty (Debug builds only).
	 */
	inline unsigned int getCallStackTop() const
	{
		Beagle_StackTraceBeginM();
		Beagle_AssertM(mCallStack.empty() == false);
		return mCallStack.back();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the execution timer, reset at the start of each run of an
	 *    individual when a time limit is set (see the class description).
	 *  \return Constant reference to the timer.
	 */
	inline const Beagle::Timer& getExecutionTimer() const
	{
		Beagle_StackTraceBeginM();
		return mExecutionTimer;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the execution timer, for modification.
	 *  \return Reference to the timer.
	 */
	inline Beagle::Timer& getExecutionTimer()
	{
		Beagle_StackTraceBeginM();
		return mExecutionTimer;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the current tree.
	 *  \return Constant reference to the current genotype, cast to Beagle::GP::Tree.
	 *  \throw Beagle::RunTimeException If the context has no genotype (Debug builds
	 *    only; Release builds dereference the NULL handle).
	 */
	inline const GP::Tree& getGenotype() const
	{
		Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
		if(mGenotypeHandle == NULL) throw Beagle_RunTimeExceptionM(
			"The context does not have a handle to a genotype.  Consider Beagle::Context::setGenotypeHandle().");
#endif // BEAGLE_NDEBUG
		return castObjectT<const GP::Tree&>(*mGenotypeHandle);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the current tree, for modification.
	 *  \return Reference to the current genotype, cast to Beagle::GP::Tree.
	 *  \throw Beagle::RunTimeException If the context has no genotype (Debug builds
	 *    only; Release builds dereference the NULL handle).
	 */
	inline GP::Tree& getGenotype()
	{
		Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
		if(mGenotypeHandle == NULL) throw Beagle_RunTimeExceptionM(
			"The context does not have a handle to a genotype.  Consider Beagle::Context::setGenotypeHandle().");
#endif // BEAGLE_NDEBUG
		return castObjectT<GP::Tree&>(*mGenotypeHandle);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns a handle to the current tree.
	 *  \return Handle to the current genotype, cast to Beagle::GP::Tree; NULL if
	 *    none is set.
	 */
	GP::Tree::Handle getGenotypeHandle()
	{
		Beagle_StackTraceBeginM();
		return castHandleT<GP::Tree>(mGenotypeHandle);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the current individual.
	 *  \return Constant reference to the current individual, cast to
	 *    Beagle::GP::Individual.
	 */
	inline const GP::Individual& getIndividual() const
	{
		Beagle_StackTraceBeginM();
		return castObjectT<const GP::Individual&>(Beagle::Context::getIndividual());
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the current individual, for modification.
	 *  \return Reference to the current individual, cast to Beagle::GP::Individual.
	 */
	inline GP::Individual& getIndividual()
	{
		Beagle_StackTraceBeginM();
		return castObjectT<GP::Individual&>(Beagle::Context::getIndividual());
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns a handle to the current individual.
	 *  \return Handle to the current individual, cast to Beagle::GP::Individual;
	 *    NULL if none is set.
	 */
	inline GP::Individual::Handle getIndividualHandle()
	{
		Beagle_StackTraceBeginM();
		return castHandleT<GP::Individual>(mIndividualHandle);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the number of nodes executed since the start of the current run.
	 *  \return Node count.
	 */
	inline unsigned int getNodesExecutionCount() const
	{
		Beagle_StackTraceBeginM();
		return mNodesExecutionCount;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Counts one more node executed.
	 *  \throw Beagle::GP::MaxNodesExecutionException If the count goes over the
	 *    allowed number of nodes.
	 */
	inline void incrementNodesExecuted()
	{
		Beagle_StackTraceBeginM();
		if((++mNodesExecutionCount) > mAllowedNodesExecution) throwMaxNodesExecution();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Removes the top of the call stack.
	 *  \throw Beagle::AssertException If the call stack is empty (Debug builds only).
	 */
	inline void popCallStack()
	{
		Beagle_StackTraceBeginM();
		Beagle_AssertM(mCallStack.empty() == false);
		mCallStack.pop_back();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Pushes a node index on the call stack.
	 *  \param inNodeIndex Index of the node entered, in the current tree.
	 */
	inline void pushCallStack(unsigned int inNodeIndex)
	{
		Beagle_StackTraceBeginM();
		mCallStack.push_back(inNodeIndex);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the time allowed for one run of an individual.
	 *  \param inAllowedExecutionTime Allowed time in seconds; 0 means no limit.
	 */
	inline void setAllowedExecutionTime(double inAllowedExecutionTime)
	{
		Beagle_StackTraceBeginM();
		mAllowedExecutionTime = inAllowedExecutionTime;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the maximum number of nodes one run of an individual may execute.
	 *  \param inAllowedNodesExecution Maximum count; UINT_MAX means no limit.
	 */
	inline void setAllowedNodesExecution(unsigned int inAllowedNodesExecution)
	{
		Beagle_StackTraceBeginM();
		mAllowedNodesExecution = inAllowedNodesExecution;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the current tree.
	 *  \param inTreeHandle Handle to the tree. The genotype index is set separately
	 *    (Beagle::Context::setGenotypeIndex()).
	 */
	inline void setGenotypeHandle(GP::Tree::Handle inTreeHandle)
	{
		Beagle_StackTraceBeginM();
		mGenotypeHandle = std::move(inTreeHandle);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Exchanges the context's current tree with a handle, without changing any reference count.
	 *  \param ioHandle Handle that receives the context's current tree (NULL if
	 *    none is set) and gives the new current tree.
	 *
	 *  GP::Individual::run() and GP::ADF::invoke() save and restore the current
	 *  tree with two swaps, where getGenotypeHandle() and setGenotypeHandle() would
	 *  update the tree's reference count about ten times per run. The genotype
	 *  index is not changed. Like getGenotypeHandle(), it assumes that the
	 *  context's genotype, if any, is a Beagle::GP::Tree (unchecked).
	 */
	inline void swapGenotypeHandle(GP::Tree::Handle& ioHandle) noexcept
	{
		mGenotypeHandle.Beagle::Pointer::swap(ioHandle);
	}

	/*!
	 *  \brief Sets the current individual.
	 *  \param inIndividualHandle Handle to the individual. The individual index is
	 *    set separately (Beagle::Context::setIndividualIndex()).
	 */
	inline void setIndividualHandle(GP::Individual::Handle inIndividualHandle)
	{
		Beagle_StackTraceBeginM();
		mIndividualHandle = std::move(inIndividualHandle);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the number of nodes executed.
	 *  \param inNodesExecutionCount New count.
	 */
	inline void setNodesExecutionCount(unsigned int inNodesExecutionCount)
	{
		Beagle_StackTraceBeginM();
		mNodesExecutionCount = inNodesExecutionCount;
		Beagle_StackTraceEndM();
	}

private:

	void              checkExecutionTimeLimit() const;
	[[noreturn]] void throwMaxNodesExecution() const;

protected:

	std::vector<unsigned int> mCallStack;             //!< Node indices from the root to the current node, bottom first.
	Beagle::Timer             mExecutionTimer;        //!< Timer of the current run of an individual.
	double                    mAllowedExecutionTime;  //!< Allowed time per run, in seconds; 0 for no limit.
	unsigned int              mNodesExecutionCount;   //!< Number of nodes executed in the current run.
	unsigned int              mAllowedNodesExecution; //!< Maximum nodes per run; UINT_MAX for no limit.

private:

	friend class Beagle::GP::EvaluationOp;
	friend class Beagle::Coev::EvaluationOp;
	friend class Beagle::Coev::GPEvaluationOp;

	/*!
	 *  \brief Primitives by name for the evaluation in progress (see the class
	 *    description, Primitive table of an evaluation).
	 *
	 *  A copy, by construction or assignment, is an empty, inactive table, so
	 *  that the clones of a context given to the threads never share or inherit
	 *  one.
	 */
	struct PrimitiveTable
	{
		const System* mSystem; //!< System the table was started for; NULL when no evaluation is in progress.
		//! Primitives of each name looked up, in the order of the primitive sets.
		std::unordered_map<std::string, std::vector<GP::Primitive*>> mPrimitives;
		//! Changed when an evaluation starts or ends, at construction and on assignment: the input slots bound before are no longer valid (see nextInputEpoch()).
		unsigned long mEpoch;

		//! Makes an inactive table.
		PrimitiveTable() :
			mSystem(NULL),
			mEpoch(nextInputEpoch(0))
		{ }

		//! Makes an inactive table (a copy does not inherit the table).
		PrimitiveTable(const PrimitiveTable&) :
			mSystem(NULL),
			mEpoch(nextInputEpoch(0))
		{ }

		/*!
		 *  \brief Empties the table (a copy does not inherit the table).
		 *  \return This table.
		 */
		PrimitiveTable& operator=(const PrimitiveTable&)
		{
			mSystem = NULL;
			mPrimitives.clear();
			mEpoch = nextInputEpoch(mEpoch);
			return *this;
		}
	};

	static unsigned long               nextInputEpoch(unsigned long inEpoch);
	bool                               beginPrimitiveTable();
	void                               endPrimitiveTable();
	const std::vector<GP::Primitive*>* findPrimitives(const std::string& inName);

	PrimitiveTable mPrimitiveTable; //!< Primitives by name during an evaluation.
};

}
}

#endif // Beagle_GP_Context_hpp
