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
 *  \file   Beagle/Core/Context.hpp
 *  \brief  Definition of the class Context.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Context, the evolutionary context passed to every operator.
 */

#ifndef Beagle_Core_Context_hpp
#define Beagle_Core_Context_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/Genotype.hpp"
#include "Beagle/Core/Individual.hpp"
#include "Beagle/Core/Deme.hpp"
#include "Beagle/Core/ThreadIndex.hpp"
#include "Beagle/Core/Vivarium.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/Core/Evolver.hpp"
#include "Beagle/Core/RunTimeException.hpp"

#include <utility>

namespace Beagle
{

/*!
 *  \class Context Beagle/Core/Context.hpp "Beagle/Core/Context.hpp"
 *  \brief Evolutionary context: where the evolution is, passed to every operator.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  An operator receives the deme it works on and a context. The context gives
 *  access to the objects of the run (the system, the evolver, the vivarium) and
 *  tells where the evolution is: the current generation, deme, individual and
 *  genotype, and the number of evaluations done. It also carries the flags with
 *  which an operator stops the evolution.
 *
 *  \par Who sets what
 *  | Field | Set by | Read by (examples) |
 *  |---|---|---|
 *  | system, evolver, vivarium | Beagle::Evolver::evolve(), once | every operator (getSystem() for the register, the randomizer, the logger) |
 *  | generation, deme index and handle | Evolver::evolve(), before each deme is processed | statistics, milestones, termination and migration operators |
 *  | individual index and handle | the operators that process one individual at a time: evaluation, initialization, selection, crossover, mutation | evaluation and history code, log messages |
 *  | genotype index and handle | code that works on one genotype of an individual (Individual's reading, GP evaluation) | primitives and per-genotype code |
 *  | evaluation counts | Beagle::EvaluationOp | statistics operators (`processed`, `total-processed`), EC::TermMaxEvalsOp |
 *  | selection index | Evolver::evolve() sets it to 0 each generation | saved and restored by migration operators; no built-in selection operator reads it |
 *  | continue flag | Evolver::evolve() sets it true; termination operators set it false | Evolver::evolve(), which stops after the current deme |
 *  | successful termination | termination operators that reach their target (EC::TermMaxFitnessOp...) | the end-of-evolution log message, Island::TermSendOp |
 *
 *  The handles of the current deme, individual and genotype are only meaningful
 *  while an operator works on them: they are not reset afterwards and may point to
 *  an object no longer in the population.
 *
 *  \par Evaluation counts
 *  The context counts evaluations for the current deme and for the whole vivarium,
 *  each in the current generation (getProcessedDeme(), getProcessedVivarium()) and
 *  since the start of the run (getTotalProcessedDeme(),
 *  getTotalProcessedVivarium()). EvaluationOp adds one to each count per
 *  individual evaluated. Before evaluating in a deme, it prepares the deme's
 *  counts from the deme statistics (EvaluationOp::prepareStats()):
 *  - statistics still valid, those of the previous generation: this is the first
 *    evaluation of the deme in the generation. The count of the generation is
 *    reset to 0 and the total is taken from the `total-processed` item of the
 *    statistics (0 at generation 0); the statistics are then marked invalid;
 *  - no statistics yet: both counts start at 0;
 *  - statistics already invalid: an earlier evaluation operator of the same
 *    generation prepared them and the counts go on, unless the statistics are
 *    older than the previous generation (no statistics operator, or a restart
 *    within a generation), in which case only the count of the generation is reset.
 *
 *  The vivarium counts are prepared the same way at the first deme (deme index 0),
 *  from the vivarium statistics. Each deme's total thus follows it as the context
 *  moves from deme to deme, and a restart from a milestone continues the counts
 *  (Evolver::evolve() rebuilds the vivarium counts when the milestone was written
 *  within a generation).
 *
 *  \par Concrete type and copies
 *  The evolver allocates its context from the factory concept `Context`, so a
 *  package can use a subclass: GP uses Beagle::GP::Context, which adds the call
 *  stack of the primitives. The default copy constructor copies the handles, so a
 *  copy refers to the same system, deme and individual. Operators that need a
 *  second context clone the first one with the context allocator (a crossover
 *  breeds its two parents with two contexts).
 *
 *  \par Threading
 *  A context is not shared between threads. In an OpenMP build, operators that
 *  work in parallel (evaluation, selection, crossover, mutation, the parallel
 *  breeding of Beagle::ReplacementStrategyOp) clone one context per thread from
 *  the current one, and only the thread's own context is modified inside the
 *  parallel loop. Since 4.1.0, each clone also records the index of its thread
 *  (setThreadIndex()), so that per-thread state is found without asking the
 *  OpenMP runtime (see Beagle::ThreadIndex). The context of the evolver, and any
 *  context made outside such a clone, holds Beagle::ThreadIndex::None.
 *
 *  \par Checks
 *  In a Debug build, getSystem(), getEvolver(), getVivarium(), getDeme(),
 *  getIndividual() and getGenotype() throw Beagle::RunTimeException when the
 *  handle is NULL; in other builds they dereference it without check. The
 *  get...Handle() methods return the handle, possibly NULL, in every build.
 *
 *  A context is not read or written in XML: milestones store the generation and
 *  the deme index through the evolver.
 */
class Context : public Object
{

public:

	//! Context allocator type.
	typedef AllocatorT<Context, Object::Alloc>
		Alloc;
	//! Context handle type.
	typedef PointerT<Context, Object::Handle>
		Handle;
	//! Context bag type.
	typedef ContainerT<Context, Object::Bag>
		Bag;

	Context();
	//! Destroys the context; the objects it refers to are released through their handles.
	virtual ~Context()
	{ }

	/*!
	 *  \brief Returns whether the evolution continues after the current deme.
	 *  \return The continue flag: true until a termination operator clears it.
	 */
	inline bool getContinueFlag() const
	{
		Beagle_StackTraceBeginM();
		return mContinueFlag;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the current deme.
	 *  \return Constant reference to the deme being processed.
	 *  \throw Beagle::RunTimeException In a Debug build, if no deme is set.
	 */
	inline const Deme& getDeme() const
	{
		Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
		if(mDemeHandle == NULL) throw Beagle_RunTimeExceptionM(
			std::string("The context does not have a handle to a deme. ") +
			std::string("Consider Beagle::Context::setDemeHandle() and setDemeIndex()."));
#endif // BEAGLE_NDEBUG
		return *mDemeHandle;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the current deme.
	 *  \return Reference to the deme being processed.
	 *  \throw Beagle::RunTimeException In a Debug build, if no deme is set.
	 */
	inline Deme& getDeme()
	{
		Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
		if(mDemeHandle == NULL) throw Beagle_RunTimeExceptionM(
			std::string("The context does not have a handle to a deme. ") +
			std::string("Consider Beagle::Context::setDemeHandle() and setDemeIndex()."));
#endif // BEAGLE_NDEBUG
		return *mDemeHandle;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the handle of the current deme.
	 *  \return Handle to the deme being processed; NULL before the first deme.
	 */
	inline Deme::Handle getDemeHandle()
	{
		Beagle_StackTraceBeginM();
		return mDemeHandle;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the index of the current deme in the vivarium.
	 *  \return Index of the deme, from 0.
	 */
	inline unsigned int getDemeIndex() const
	{
		Beagle_StackTraceBeginM();
		return mDemeIndex;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the evolver of the run.
	 *  \return Constant reference to the evolver.
	 *  \throw Beagle::RunTimeException In a Debug build, if no evolver is set.
	 */
	inline const Evolver& getEvolver() const
	{
		Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
		if(mEvolverHandle == NULL) throw Beagle_RunTimeExceptionM(
			std::string("The context does not have a handle to an evolver. ") +
			std::string("Consider Beagle::Context::setEvolverHandle()."));
#endif // BEAGLE_NDEBUG
		return *mEvolverHandle;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the evolver of the run.
	 *  \return Reference to the evolver.
	 *  \throw Beagle::RunTimeException In a Debug build, if no evolver is set.
	 */
	inline Evolver& getEvolver()
	{
		Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
		if(mEvolverHandle == NULL) throw Beagle_RunTimeExceptionM(
			std::string("The context does not have a handle to an evolver. ") +
			std::string("Consider Beagle::Context::setEvolverHandle()."));
#endif // BEAGLE_NDEBUG
		return *mEvolverHandle;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the handle of the evolver of the run.
	 *  \return Handle to the evolver; NULL if none is set.
	 */
	inline Evolver::Handle getEvolverHandle()
	{
		Beagle_StackTraceBeginM();
		return mEvolverHandle;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the current individual.
	 *  \return Constant reference to the individual last set by an operator.
	 *  \throw Beagle::RunTimeException In a Debug build, if no individual is set.
	 */
	inline const Individual& getIndividual() const
	{
		Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
		if(mIndividualHandle == NULL) throw Beagle_RunTimeExceptionM(
			std::string("The context does not have a handle to an individual. ") +
			std::string("Consider Beagle::Context::setIndividualHandle() and setIndividualIndex()."));
#endif // BEAGLE_NDEBUG
		return *mIndividualHandle;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the current individual.
	 *  \return Reference to the individual last set by an operator.
	 *  \throw Beagle::RunTimeException In a Debug build, if no individual is set.
	 */
	inline Individual& getIndividual()
	{
		Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
		if(mIndividualHandle == NULL) throw Beagle_RunTimeExceptionM(
			std::string("The context does not have a handle to an individual. ") +
			std::string("Consider Beagle::Context::setIndividualHandle() and setIndividualIndex()."));
#endif // BEAGLE_NDEBUG
		return *mIndividualHandle;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the index of the thread this context is reserved for.
	 *  \return The index set by setThreadIndex() on the per-thread clones made for
	 *    a parallel region, or Beagle::ThreadIndex::None for a context that is not
	 *    bound to a thread. Code that indexes per-thread state passes it to
	 *    Beagle::ThreadIndex::resolve() (or Beagle::PerThreadT::local(unsigned int)),
	 *    which asks the OpenMP runtime only for an unbound context.
	 *
	 *  A copy or clone of a context keeps the index: a clone made by a thread for
	 *  its own use (a crossover's second context, the saved caller context of an
	 *  ADF argument) belongs to the same thread. See the class description,
	 *  Threading.
	 */
	inline unsigned int getThreadIndex() const
	{
		return mThreadIndex;
	}

	/*!
	 *  \brief Binds this context to one thread of a parallel region, or unbinds it.
	 *  \param inThreadIndex Index of the thread (its omp_get_thread_num() in the
	 *    region) that alone uses this context; Beagle::ThreadIndex::None to unbind it.
	 *
	 *  Called by the operators that clone one context per thread for a parallel
	 *  region, on each clone, before the region. User code that does the same
	 *  must give the clone of thread \e t the index \e t, and use it only in thread
	 *  \e t, or per-thread values (Beagle::GP::TokenT) end up in another thread's
	 *  slot.
	 */
	inline void setThreadIndex(unsigned int inThreadIndex)
	{
		mThreadIndex = inThreadIndex;
	}

	/*!
	 *  \brief Returns the handle of the current individual.
	 *  \return Handle to the individual last set by an operator; NULL if none.
	 */
	inline Individual::Handle getIndividualHandle()
	{
		Beagle_StackTraceBeginM();
		return mIndividualHandle;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the index of the current individual in its deme.
	 *  \return Index last set by an operator, from 0.
	 */
	inline unsigned int getIndividualIndex() const
	{
		Beagle_StackTraceBeginM();
		return mIndividualIndex;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the current genotype.
	 *  \return Constant reference to the genotype last set.
	 *  \throw Beagle::RunTimeException In a Debug build, if no genotype is set.
	 */
	inline const Genotype& getGenotype() const
	{
		Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
		if(mGenotypeHandle == NULL) throw Beagle_RunTimeExceptionM(
			std::string("The context does not have a handle to a genotype. ") +
			std::string("Consider Beagle::Context::setGenotypeHandle()."));
#endif // BEAGLE_NDEBUG
		return *mGenotypeHandle;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the current genotype.
	 *  \return Reference to the genotype last set.
	 *  \throw Beagle::RunTimeException In a Debug build, if no genotype is set.
	 */
	inline Genotype& getGenotype()
	{
		Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
		if(mGenotypeHandle == NULL) throw Beagle_RunTimeExceptionM(
			std::string("The context does not have a handle to a genotype. ") +
			std::string("Consider Beagle::Context::setGenotypeHandle()."));
#endif // BEAGLE_NDEBUG
		return *mGenotypeHandle;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the handle of the current genotype.
	 *  \return Handle to the genotype last set; NULL if none.
	 */
	inline Genotype::Handle getGenotypeHandle()
	{
		Beagle_StackTraceBeginM();
		return mGenotypeHandle;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the index of the current genotype in its individual.
	 *  \return Index last set, from 0.
	 */
	inline unsigned int getGenotypeIndex() const
	{
		Beagle_StackTraceBeginM();
		return mGenotypeIndex;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the current generation.
	 *  \return Generation number; 0 is the generation of the bootstrap operators.
	 */
	inline unsigned int getGeneration() const
	{
		Beagle_StackTraceBeginM();
		return mGeneration;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the selection index, a state that selection code may keep
	 *    between calls in a generation.
	 *  \return Selection index; set to 0 by the evolver at each generation.
	 */
	inline unsigned int getSelectionIndex() const
	{
		Beagle_StackTraceBeginM();
		return mSelectionIndex;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief  Returns the number of evaluations in the current deme in this generation.
	 *  \return Evaluation count; see the class description.
	 */
	inline unsigned int getProcessedDeme() const
	{
		Beagle_StackTraceBeginM();
		return mProcessedDeme;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief  Returns the number of evaluations in the current deme since the start of
	 *    the run.
	 *  \return Evaluation count; see the class description.
	 */
	inline unsigned int getTotalProcessedDeme() const
	{
		Beagle_StackTraceBeginM();
		return mTotalProcDeme;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief  Returns the number of evaluations in the vivarium in this generation.
	 *  \return Evaluation count; see the class description.
	 */
	inline unsigned int getProcessedVivarium() const
	{
		Beagle_StackTraceBeginM();
		return mProcessedViva;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief  Returns the number of evaluations in the vivarium since the start of the run.
	 *  \return Evaluation count, tested by EC::TermMaxEvalsOp; see the class description.
	 */
	inline unsigned int getTotalProcessedVivarium() const
	{
		Beagle_StackTraceBeginM();
		return mTotalProcViva;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the system of the run.
	 *  \return Constant reference to the system.
	 *  \throw Beagle::RunTimeException In a Debug build, if no system is set.
	 */
	inline const System& getSystem() const
	{
		Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
		if(mSystemHandle == NULL) throw Beagle_RunTimeExceptionM(
			std::string("The context does not have a handle to a system. ") +
			std::string("Consider Beagle::Context::setSystemHandle()."));
#endif // BEAGLE_NDEBUG
		return *mSystemHandle;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the system of the run.
	 *  \return Reference to the system.
	 *  \throw Beagle::RunTimeException In a Debug build, if no system is set.
	 */
	inline System& getSystem()
	{
		Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
		if(mSystemHandle == NULL) throw Beagle_RunTimeExceptionM(
			std::string("The context does not have a handle to a system. ") +
			std::string("Consider Beagle::Context::setSystemHandle()."));
#endif // BEAGLE_NDEBUG
		return *mSystemHandle;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the handle of the system of the run.
	 *  \return Handle to the system; NULL if none is set.
	 */
	inline System::Handle getSystemHandle()
	{
		Beagle_StackTraceBeginM();
		return mSystemHandle;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the vivarium evolved.
	 *  \return Constant reference to the vivarium.
	 *  \throw Beagle::RunTimeException In a Debug build, if no vivarium is set.
	 */
	inline const Vivarium& getVivarium() const
	{
		Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
		if(mVivariumHandle == NULL) throw Beagle_RunTimeExceptionM(
			std::string("The context does not have a handle to a vivarium. ") +
			std::string("Consider Beagle::Context::setVivariumHandle()."));
#endif // BEAGLE_NDEBUG
		return *mVivariumHandle;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the vivarium evolved.
	 *  \return Reference to the vivarium.
	 *  \throw Beagle::RunTimeException In a Debug build, if no vivarium is set.
	 */
	inline Vivarium& getVivarium()
	{
		Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
		if(mVivariumHandle == NULL) throw Beagle_RunTimeExceptionM(
			std::string("The context does not have a handle to a vivarium. ") +
			std::string("Consider Beagle::Context::setVivariumHandle()."));
#endif // BEAGLE_NDEBUG
		return *mVivariumHandle;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the handle of the vivarium evolved.
	 *  \return Handle to the vivarium; NULL if none is set.
	 */
	inline Vivarium::Handle getVivariumHandle()
	{
		Beagle_StackTraceBeginM();
		return mVivariumHandle;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns whether a termination operator reached its target (a fitness, a
	 *    number of hits...).
	 *  \return True if a termination operator called setTerminationSuccessful().
	 */
	inline bool isTerminationSuccessful() const
	{
		Beagle_StackTraceBeginM();
		return mSuccessfulTermination;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets whether the evolution continues.
	 *  \param inContinueFlag False stops the evolution once the current deme has been
	 *    processed by all the operators of its set.
	 */
	inline void setContinueFlag(bool inContinueFlag)
	{
		Beagle_StackTraceBeginM();
		mContinueFlag = inContinueFlag;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the current deme.
	 *  \param inDemeHandle Handle to the deme.
	 */
	inline void setDemeHandle(Deme::Handle inDemeHandle)
	{
		Beagle_StackTraceBeginM();
		mDemeHandle = std::move(inDemeHandle);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the index of the current deme.
	 *  \param inDemeIndex Index in the vivarium, from 0. If an operator changes it,
	 *    the evolver, once the current deme is done, continues from that deme instead
	 *    of the next one.
	 */
	inline void setDemeIndex(unsigned int inDemeIndex)
	{
		Beagle_StackTraceBeginM();
		mDemeIndex = inDemeIndex;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the evolver of the run.
	 *  \param inEvolverHandle Handle to the evolver.
	 */
	inline void setEvolverHandle(Evolver::Handle inEvolverHandle)
	{
		Beagle_StackTraceBeginM();
		mEvolverHandle = std::move(inEvolverHandle);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the current individual.
	 *  \param inIndividualHandle Handle to the individual.
	 */
	inline void setIndividualHandle(Individual::Handle inIndividualHandle)
	{
		Beagle_StackTraceBeginM();
		mIndividualHandle = std::move(inIndividualHandle);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the index of the current individual.
	 *  \param inIndividualIndex Index in the deme, from 0.
	 */
	inline void setIndividualIndex(unsigned int inIndividualIndex)
	{
		Beagle_StackTraceBeginM();
		mIndividualIndex = inIndividualIndex;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the current genotype.
	 *  \param inGenotypeHandle Handle to the genotype.
	 */
	inline void setGenotypeHandle(Genotype::Handle inGenotypeHandle)
	{
		Beagle_StackTraceBeginM();
		mGenotypeHandle = std::move(inGenotypeHandle);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the index of the current genotype.
	 *  \param inGenotypeIndex Index in the individual, from 0.
	 */
	inline void setGenotypeIndex(unsigned int inGenotypeIndex)
	{
		Beagle_StackTraceBeginM();
		mGenotypeIndex = inGenotypeIndex;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the current generation.
	 *  \param inGeneration Generation number. If an operator changes it, the evolver,
	 *    once the current deme is done, goes on with that generation, from the deme
	 *    index of the context.
	 */
	inline void setGeneration(unsigned int inGeneration)
	{
		Beagle_StackTraceBeginM();
		mGeneration = inGeneration;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the selection index.
	 *  \param inSelectionIndex New value.
	 */
	inline void setSelectionIndex(unsigned int inSelectionIndex)
	{
		Beagle_StackTraceBeginM();
		mSelectionIndex = inSelectionIndex;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the number of evaluations in the current deme in this generation.
	 *  \param inProcessedDeme Evaluation count.
	 */
	inline void setProcessedDeme(unsigned int inProcessedDeme)
	{
		Beagle_StackTraceBeginM();
		mProcessedDeme = inProcessedDeme;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the number of evaluations in the current deme since the start of the run.
	 *  \param inTotalProcDeme Evaluation count.
	 */
	inline void setTotalProcessedDeme(unsigned int inTotalProcDeme)
	{
		Beagle_StackTraceBeginM();
		mTotalProcDeme = inTotalProcDeme;
		Beagle_StackTraceEndM();
	}


	/*!
	 *  \brief Sets the number of evaluations in the vivarium in this generation.
	 *  \param inProcessedViva Evaluation count.
	 */
	inline void setProcessedVivarium(unsigned int inProcessedViva)
	{
		Beagle_StackTraceBeginM();
		mProcessedViva = inProcessedViva;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the number of evaluations in the vivarium since the start of the run.
	 *  \param inTotalProcViva Evaluation count.
	 */
	inline void setTotalProcessedVivarium(unsigned int inTotalProcViva)
	{
		Beagle_StackTraceBeginM();
		mTotalProcViva = inTotalProcViva;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the system of the run.
	 *  \param inSystemHandle Handle to the system.
	 */
	inline void setSystemHandle(System::Handle inSystemHandle)
	{
		Beagle_StackTraceBeginM();
		mSystemHandle = std::move(inSystemHandle);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Records whether the evolution reached its target.
	 *  \param inSuccessfulTermination True if a termination criterion of success is met.
	 *
	 *  This does not stop the evolution: the termination operators also clear the
	 *  continue flag.
	 */
	inline void setTerminationSuccessful(bool inSuccessfulTermination = true)
	{
		Beagle_StackTraceBeginM();
		mSuccessfulTermination = inSuccessfulTermination;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the vivarium evolved.
	 *  \param inVivariumHandle Handle to the vivarium.
	 */
	inline void setVivariumHandle(Vivarium::Handle inVivariumHandle)
	{
		Beagle_StackTraceBeginM();
		mVivariumHandle = std::move(inVivariumHandle);
		Beagle_StackTraceEndM();
	}

protected:

	System::Handle     mSystemHandle;           //!< System of the run.
	Evolver::Handle    mEvolverHandle;          //!< Evolver of the run.
	Vivarium::Handle   mVivariumHandle;         //!< Vivarium evolved.
	Deme::Handle       mDemeHandle;             //!< Current deme.
	unsigned int       mDemeIndex;              //!< Index of the current deme in the vivarium.
	Individual::Handle mIndividualHandle;       //!< Current individual.
	unsigned int       mIndividualIndex;        //!< Index of the current individual in its deme.
	Genotype::Handle   mGenotypeHandle;         //!< Current genotype.
	unsigned int       mGenotypeIndex;          //!< Index of the current genotype in its individual.
	unsigned int       mGeneration;             //!< Current generation.
	unsigned int       mSelectionIndex;         //!< State kept by selection code within a generation.
	unsigned int       mProcessedDeme;          //!< Evaluations in the current deme in this generation.
	unsigned int       mTotalProcDeme;          //!< Evaluations in the current deme since the start.
	unsigned int       mProcessedViva;          //!< Evaluations in the vivarium in this generation.
	unsigned int       mTotalProcViva;          //!< Evaluations in the vivarium since the start.
	bool               mContinueFlag;           //!< Whether the evolution continues.
	bool               mSuccessfulTermination;  //!< Whether a termination operator reached its target.
	unsigned int       mThreadIndex;            //!< Thread this context is reserved for; Beagle::ThreadIndex::None if none.
};

}

#endif // Beagle_Core_Context_hpp
