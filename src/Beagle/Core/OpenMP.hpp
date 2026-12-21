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
 *  \file   Beagle/Core/OpenMP.hpp
 *  \brief  Definition of the class OpenMP.
 *	\author Francois-Michel De Rainville
 *	\author Felix-Antoine Fortin
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::OpenMP, the system component that sets and reports the
 *  OpenMP thread count. The header includes `<omp.h>`: it is included (by
 *  Beagle/Core.hpp) and installed only when the library is built with
 *  BEAGLE_OMP_MODE STATIC or DYNAMIC.
 */

#ifndef Beagle_Core_OpenMp_hpp
#define Beagle_Core_OpenMp_hpp

#include <omp.h>

#include "Beagle/Core.hpp"
#include "Beagle/Core/ThreadIndex.hpp"
#include "Beagle/Core/ParallelLoop.hpp"

namespace Beagle
{

/*!
 *  \class OpenMP Beagle/Core/OpenMP.hpp "Beagle/Core/OpenMP.hpp"
 *  \brief System component that sets and reports the number of OpenMP threads.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  In a build with OpenMP, each Beagle::System adds one OpenMP component, named
 *  "OpenMP", next to its Beagle::RandomizerMulti. The parallel operators
 *  (evaluation, selection, crossover, mutation, and the replacement strategies
 *  that breed in parallel) ask it for the thread count,
 *  to make one context per thread, and for the calling thread's
 *  number; Beagle::System::getRandomizer() uses that number to return the
 *  calling thread's randomizer. Without OpenMP (BEAGLE_OMP_MODE=NONE), the
 *  class is not compiled in and the system has no such component.
 *
 *  \par The two OpenMP modes
 *  | Mode | Macro | Thread count | Loop schedule of the parallel operators |
 *  |---|---|---|---|
 *  | STATIC | \c BEAGLE_USE_OMP_R | `ec.omp.threads`, set with omp_set_num_threads() by init() | static, one contiguous block per thread, of sizes that differ by at most one |
 *  | DYNAMIC | \c BEAGLE_USE_OMP_NR | omp_get_max_threads() (\c OMP_NUM_THREADS) | dynamic |
 *  In STATIC mode, the individuals each thread handles depend only on the
 *  thread count, and dynamic adjustment of the team size is turned off
 *  (omp_set_dynamic(0)), so that a run with a given seed and thread count is
 *  reproducible. The OpenMP specification only asks a static schedule without a
 *  chunk size for blocks of about equal size; the GCC and LLVM runtimes give
 *  blocks whose sizes differ by at most one, and a run is reproducible for a
 *  given binary, runtime, seed and thread count. DYNAMIC mode balances the load at the price of
 *  reproducibility: which thread, and so which randomizer, handles an
 *  individual changes from run to run.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.omp.threads` | UInt | omp_get_max_threads() when the parameters are registered, shared among concurrent Systems (below) | Number of threads of the parallel regions; must be at least 1. STATIC mode only. |
 *  | `ec.omp.breed` | Bool | 1 | Whether the replacement strategies breed their offspring in parallel (Beagle::ReplacementStrategyOp::breedOffspring()); 0 keeps the serial loop. Both modes. |
 *  | `ec.omp.serial` | String | auto | How the parallel loops of the library run their thread blocks (Beagle::ParallelLoop): \c auto (one after the other on the calling thread, or in parallel, whichever is measured faster for each loop), \c never (a team whenever the runtime can give all the threads; otherwise one after the other, as with \c always) or \c always (always one after the other); read by init(). The results are the same in every case. STATIC mode only (4.1.0). |
 *  The default is therefore \c OMP_NUM_THREADS when it is set, and otherwise
 *  the OpenMP runtime's default (usually the number of processors). Any count
 *  can be given, even above the number of processors; a run is reproduced only
 *  with the same count.
 *
 *  \par Loops run serially (4.1.0)
 *  In STATIC mode, the parallel loops of the library run through runStatic()
 *  (Beagle::ParallelLoop): each loop runs its T static blocks either in a team
 *  of T threads or one after the other on the calling thread, block \e t then
 *  reporting thread \e t (getThreadNum(), Beagle::ThreadIndex::current(),
 *  Beagle::Context::getThreadIndex()) and using randomizer \e t. Both give the
 *  same results; `ec.omp.serial` chooses between them (by default, whichever
 *  each loop's previous executions show to be faster). Code that runs inside
 *  these loops (an evaluate(), a breed(), a mutate()) and keeps per-thread state
 *  must index it with one of these thread numbers: omp_get_thread_num() is 0
 *  in every block of a serial execution, and omp_get_max_threads() is 1 there.
 *  A program whose code relies on omp_get_thread_num() sets `ec.omp.serial`
 *  to \c never, which gives the parallel regions of 4.0.0.
 *
 *  \par Concurrent Systems
 *  A program that evolves k Systems at the same time, one per std::thread
 *  (the islands of Beagle::Island::LocalNetwork, the populations of a
 *  Beagle::Coev::Exchange constructed with their number), opens k OpenMP
 *  teams at once. When \c OMP_NUM_THREADS is not set, registerParams() gives
 *  `ec.omp.threads` the default max(1, omp_get_max_threads() / k), where k is
 *  the count given by the System's Beagle::ConcurrentSystemsHint components
 *  (getDefaultNumThreads()), so that the Systems share the cores (4.1.0). With
 *  \c OMP_NUM_THREADS set, or a value of `ec.omp.threads` in a configuration
 *  file, on the command line or in a milestone, that value is used as before.
 *  The share is the registered default, so milestones record it and a restart
 *  uses the recorded count on any machine.
 *
 *  \par XML
 *  In STATIC mode the component writes the thread count, and reading it back
 *  (from a milestone given to `-OBrestart`) sets `ec.omp.threads`:
 *  \code{.xml}
 *  <OpenMP threads="4"/>
 *  \endcode
 *  In DYNAMIC mode it writes an empty `<OpenMP/>` element and reads nothing.
 *
 *  \par Threading and life cycle
 *  registerParams() runs with the other components', and
 *  Beagle::System::initComponents() calls init() before it initializes the
 *  randomizer, so that Beagle::RandomizerMulti::init() sees the final thread
 *  count. All the methods are called from the main thread, except the
 *  thread-number queries, which are made inside parallel regions.
 *
 *  \sa Beagle::RandomizerMulti, Beagle::PerThreadT, Beagle::System, Beagle::ConcurrentSystemsHint
 */
class OpenMP : public Component
{

public:

	//! OpenMP Component allocator type.
	typedef AllocatorT<OpenMP, Component::Alloc> Alloc;

	//! OpenMP Component handle type.
	typedef PointerT<OpenMP, Component::Handle> Handle;

	//! OpenMP Component bag type.
	typedef ContainerT<OpenMP, Component::Bag> Bag;

	explicit OpenMP();
	//! Destructor.
	virtual ~OpenMP()
	{ }

	virtual void init(System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	unsigned int getDefaultNumThreads(const System& inSystem) const;
	virtual void registerParams(System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the number of threads of the current team.
	 *  \return The team size inside a parallel region, or inside a block that a
	 *    loop of this System runs on the calling thread
	 *    (Beagle::ThreadIndex::teamSize()); 1 outside both. See getThreadNum().
	 */
	inline unsigned int getNumThreads() const
	{
		Beagle_StackTraceBeginM();
		if(!mBlockScopes.isActive()) return omp_get_num_threads();
		return ThreadIndex::teamSize();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the number of threads that the parallel regions of the run use.
	 *  \return In STATIC mode, the value of `ec.omp.threads`, or omp_get_max_threads()
	 *    before the parameter is registered; in DYNAMIC mode, omp_get_max_threads(),
	 *    but at most its value when init() ran (4.1.0: the randomizers are made
	 *    for that count; a program that raises omp_set_num_threads() afterwards
	 *    does not get more threads in the library's regions).
	 *
	 *  The parallel operators size their per-thread contexts with this value,
	 *  and Beagle::RandomizerMulti makes one randomizer per thread from it.
	 */
	inline unsigned int getMaxNumThreads() const
	{
		Beagle_StackTraceBeginM();
#if defined(BEAGLE_USE_OMP_NR)
		const unsigned int lMaxThreads = static_cast<unsigned int>(omp_get_max_threads());
		if((mInitMaxThreads != 0) && (lMaxThreads > mInitMaxThreads)) return mInitMaxThreads;
		return lMaxThreads;
#elif defined(BEAGLE_USE_OMP_R)
		if(mNumThreads == NULL)
			return omp_get_max_threads();
		return mNumThreads->getWrappedValue();
#endif
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Tells whether the replacement strategies may breed their offspring in parallel.
	 *  \return The value of `ec.omp.breed`, or true before the parameter is registered.
	 */
	inline bool isBreedParallel() const
	{
		Beagle_StackTraceBeginM();
		if(mBreedParallel == NULL) return true;
		return mBreedParallel->getWrappedValue();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns how the parallel loops of the library run their blocks (`ec.omp.serial`).
	 *  \return In STATIC mode, Beagle::ParallelLoop::eAuto, eNever or eAlways for
	 *    the values \c auto, \c never and \c always, as init() read them (eAuto
	 *    before init()); in DYNAMIC mode, eNever.
	 *
	 *  The value is parsed and validated once, by init(), so that no loop parses
	 *  a string or throws for it (an exception could not leave a parallel region).
	 *  A change of `ec.omp.serial` after init() takes effect at the next init().
	 */
	inline ParallelLoop::Mode getSerialMode() const
	{
		return mSerialMode;
	}

	static ParallelLoop::Mode parseSerialMode(const std::string& inValue);

	/*!
	 *  \brief Runs a loop of the System in static blocks with Beagle::ParallelLoop::runStatic().
	 *  \param ioSite Measurements of the loop.
	 *  \param inCount Number of iterations.
	 *  \param inTeam Number of threads, that is of blocks.
	 *  \param inEnter Called as inEnter(t) before the block of thread \e t.
	 *  \param inBody Called as inBody(k, t) for each iteration \e k of the block of thread \e t.
	 *  \param inLeave Called as inLeave(t) after the block of thread \e t.
	 *
	 *  Runs the loop in the mode of getSerialMode(), and counts the loops of this
	 *  System whose blocks run under block scopes, so that getThreadNum(),
	 *  getNumThreads() and inParallelSection() report the block's thread there
	 *  (see getThreadNum()). The loops of the library that use it are listed in
	 *  the class description of Beagle::ParallelLoop.
	 */
	template <class Enter, class Body, class Leave>
	void runStatic(ParallelLoop::Site& ioSite, int inCount, unsigned int inTeam, Enter&& inEnter, Body&& inBody, Leave&& inLeave)
	{
		ParallelLoop::runStatic(ioSite, getSerialMode(), inCount, inTeam, inEnter, inBody, inLeave, &mBlockScopes);
	}

	/*!
	 *  \brief Runs a loop of the System in static blocks, without per-thread setup.
	 *  \param ioSite Measurements of the loop.
	 *  \param inCount Number of iterations.
	 *  \param inTeam Number of threads, that is of blocks.
	 *  \param inBody Called as inBody(k, t) for each iteration \e k of the block of thread \e t.
	 *
	 *  See the other runStatic().
	 */
	template <class Body>
	void runStatic(ParallelLoop::Site& ioSite, int inCount, unsigned int inTeam, Body&& inBody)
	{
		ParallelLoop::runStatic(ioSite, getSerialMode(), inCount, inTeam, inBody, &mBlockScopes);
	}

	/*!
	 *  \brief Returns the number of the calling thread in its team.
	 *  \return From 0 to the team size minus 1; 0 outside a parallel region; the
	 *    block's thread number inside a block that a loop of this System
	 *    (runStatic()) runs on the calling thread.
	 *
	 *  While a loop of this System runs blocks under a
	 *  Beagle::ThreadIndex::BlockScope, it returns Beagle::ThreadIndex::current();
	 *  otherwise omp_get_thread_num() directly, which spares the hot path of
	 *  Beagle::System::getRandomizer() the thread_local access (an emulated one
	 *  with GCC on macOS). The two values are the same outside a block scope:
	 *  scopes opened by another System's loop on the same thread, or by user
	 *  code with Beagle::ThreadIndex::BlockScope, are not seen here.
	 */
	inline unsigned int getThreadNum() const
	{
		Beagle_StackTraceBeginM();
		if(!mBlockScopes.isActive()) return omp_get_thread_num();
		return ThreadIndex::current();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the number of processors available to the program (omp_get_num_procs()).
	 *  \return Number of processors.
	 */
	inline unsigned int getNumProcs() const
	{
		Beagle_StackTraceBeginM();
		return omp_get_num_procs();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Tests whether the caller is inside an active parallel region.
	 *  \return True inside a parallel region run by more than one thread
	 *    (Beagle::ThreadIndex::inParallel()), and inside a block that a loop of
	 *    this System runs on the calling thread (Beagle::ThreadIndex::inBlock()),
	 *    so that no parallel breeding starts there, as in a team. See getThreadNum().
	 */
	inline bool inParallelSection() const
	{
		Beagle_StackTraceBeginM();
		if(ThreadIndex::inParallel()) return true;
		return mBlockScopes.isActive() && ThreadIndex::inBlock();
		Beagle_StackTraceEndM();
	}

protected:
	/*!
	 *  \brief Sets the number of threads of the following parallel regions (omp_set_num_threads()).
	 *  \param inNumThreads Number of threads.
	 *
	 *  Called by init() in STATIC mode. It does not change `ec.omp.threads`.
	 */
	inline virtual void setNumThreads(unsigned int inNumThreads)
	{
		Beagle_StackTraceBeginM();
		omp_set_num_threads(inNumThreads);
		Beagle_StackTraceEndM();
	}

	UInt::Handle       mNumThreads;    //!< Value of `ec.omp.threads` (STATIC mode); NULL before registerParams() and in DYNAMIC mode.
	Bool::Handle       mBreedParallel; //!< Value of `ec.omp.breed`; NULL before registerParams().
	String::Handle     mSerial;        //!< Value of `ec.omp.serial` (STATIC mode); NULL before registerParams() and in DYNAMIC mode.
	ParallelLoop::Mode mSerialMode; //!< `ec.omp.serial` as parsed by init(); eAuto before (STATIC), eNever (DYNAMIC).
	//! Number of loops of this System (runStatic()) whose blocks run under a Beagle::ThreadIndex::BlockScope.
	ParallelLoop::ScopeCounter mBlockScopes;
	unsigned int               mInitMaxThreads; //!< DYNAMIC mode: omp_get_max_threads() when init() ran, the bound of getMaxNumThreads(); 0 before.
};

}

#endif // Beagle_Core_OpenMP_hpp
