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
 *  \file   Beagle/Core/ParallelLoop.hpp
 *  \brief  Definition of the class ParallelLoop, which runs the static blocks of
 *    a loop in a team of threads or one after the other on the calling thread.
 */

#ifndef Beagle_Core_ParallelLoop_hpp
#define Beagle_Core_ParallelLoop_hpp

#include <atomic>
#include <chrono>
#include <vector>

#include "Beagle/config.hpp"
#include "Beagle/Core/ThreadIndex.hpp"

#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>
#endif // BEAGLE_HAVE_OPENMP


namespace Beagle
{

/*!
 *  \class ParallelLoop Beagle/Core/ParallelLoop.hpp "Beagle/Core/ParallelLoop.hpp"
 *  \brief Runs a loop split in static blocks, one per thread, either in a team of
 *    threads or block after block on the calling thread, with the same results.
 *  \ingroup Core
 *
 *  In STATIC mode (\c BEAGLE_USE_OMP_R), the parallel loops of the library
 *  (Beagle::EvaluationOp::operate(), the parallel breeding of
 *  Beagle::ReplacementStrategyOp::breedOffspring(), and the operate() of
 *  Beagle::EC::MutationOp, Beagle::EC::CrossoverOp and Beagle::EC::SelectionOp)
 *  give each of T threads one contiguous block of the iterations, and thread
 *  \e t works with context \e t and randomizer \e t. The results therefore
 *  depend on the blocks and on T, not on which OS thread runs a block or when.
 *  runStatic() uses this to run a loop in one of two ways:
 *  - **in parallel**: a team of T threads, each running its own block;
 *  - **serially**: the T blocks one after the other on the calling thread, each
 *    inside a Beagle::ThreadIndex::BlockScope, so that block \e t sees thread
 *    number \e t (Beagle::ThreadIndex::current(), the randomizer of
 *    Beagle::System::getRandomizer(), the slots of Beagle::PerThreadT; see
 *    Beagle::ThreadIndex, "Blocks run one after the other"). During the
 *    serial execution, the number of threads of a parallel region opened inside
 *    a block is set to one (omp_set_num_threads(1), restored afterwards), as
 *    for a region nested in a real team (nested parallelism is off by default).
 *
 *  Both ways give the same results, bit for bit, for a given T. Opening a team
 *  costs the fork and join of T threads (and, on a busy machine, waiting for
 *  them to be scheduled); for a short loop, such as the breeding and evaluation
 *  of a small population, the serial execution is faster.
 *
 *  \par Blocks
 *  The blocks are those of `schedule(static)` without a chunk size in the GCC
 *  and LLVM runtimes, computed by getStaticBlock(): \e n iterations over T
 *  threads give blocks of \e n / T iterations, the first \e n mod T blocks
 *  getting one more. Both ways use this function, so they do not depend on the
 *  runtime's split. A loop that would not get its T threads (nested in a
 *  parallel region or in a serial block with nested parallelism off, or under a
 *  thread limit below T) runs serially; if the runtime still gives a parallel
 *  team fewer threads than asked, its thread 0 runs all the blocks serially.
 *
 *  \par Choice between the two ways
 *  The mode is given by the caller (`ec.omp.serial`, Beagle::OpenMP::getSerialMode()):
 *  eNever runs a team whenever the runtime can give the T threads (otherwise,
 *  see "Blocks", the blocks run one after the other, as with eAlways), eAlways
 *  always serially. With eAuto, each loop site (a Site, one per operator)
 *  measures its executions and chooses:
 *  - a team of one thread runs the loop in a parallel region of one thread, as
 *    the library did before 4.1.0, and measures nothing;
 *  - the first two executions run in parallel; the first is not measured (it
 *    may include the start of the runtime's threads), the second measures the
 *    wall time of the region on the calling thread and the work of its blocks
 *    (the sum of the time each thread spends in its block);
 *  - while no serial execution has been measured, the loop runs serially once
 *    when the estimated serial time (work per iteration times the number of
 *    iterations) is under 300 microseconds (getProbeLimit()), so that a long
 *    loop is never run serially just to measure it;
 *  - once both are measured, each execution takes the way whose estimated time
 *    (time per iteration, an average of the last executions, times the
 *    number of iterations) is the shorter, and the other way is tried again
 *    after 4, 8, 16, 32 and then every 64 executions, the serial one only under
 *    the limit above (or when it was the faster), so that the choice follows
 *    changes in the work and in the load of the machine;
 *  - when nested parallelism is on (omp_get_max_active_levels() above one), the
 *    loop always runs in parallel, since a region nested in a block would get a
 *    team of its own in the parallel execution.
 *  The choice affects the time of a run only, never its results.
 *
 *  \par Threading
 *  runStatic() is called outside any parallel region, or inside one (the team
 *  is then usually one thread). A Site is read and written by the thread that
 *  calls runStatic() only: an operator that owns one must not run its loop in
 *  several threads at the same time (each Beagle::System is evolved by one
 *  thread). The body of a loop must not throw: the loops of the library catch
 *  the exception of each iteration and rethrow the one of the lowest index
 *  after the loop.
 *
 *  \sa Beagle::ThreadIndex, Beagle::OpenMP
 */
class ParallelLoop
{

public:

	//! How runStatic() runs the blocks of a loop of more than one thread (`ec.omp.serial`).
	enum Mode
	{
		eAuto,   //!< Serially or in parallel, whichever the measurements of the site show to be faster.
		eNever,  //!< In a team of threads whenever the runtime can give them (see "Blocks").
		eAlways  //!< Always serially (block after block on the calling thread).
	};

	/*!
	 *  \class Site Beagle/Core/ParallelLoop.hpp "Beagle/Core/ParallelLoop.hpp"
	 *  \brief Measurements of one loop site, from which runStatic() chooses how to run it.
	 *
	 *  An operator keeps one Site per loop (a member), so that the choice is
	 *  made for that loop, in that System. See the class description of
	 *  Beagle::ParallelLoop, "Choice between the two ways". A Site is plain
	 *  data: copying an operator copies its measurements.
	 */
	class Site
	{
	public:

		//! Constructs a site with no measurement.
		Site() :
			mSerialPerItem(-1.0),
			mParallelPerItem(-1.0),
			mWorkPerItem(-1.0),
			mSinceProbe(0),
			mProbePeriod(4),
			mWarm(false)
		{ }

		/*!
		 *  \brief Chooses how the next execution of the loop runs.
		 *  \param inCount Number of iterations of the execution.
		 *  \param inMode Mode asked by the caller.
		 *  \return True to run the blocks serially, false to run them in parallel.
		 */
		bool chooseSerial(int inCount, Mode inMode)
		{
			if(inMode == eAlways) return true;
			if(inMode == eNever) return false;
#ifdef BEAGLE_HAVE_OPENMP
			if(omp_get_max_active_levels() > 1) return false;
#endif // BEAGLE_HAVE_OPENMP
			if(mParallelPerItem < 0.0) return false;
			const double lCount = double(inCount);
			const bool   lCheapProbe = (mWorkPerItem * lCount) < getProbeLimit();
			if(mSerialPerItem < 0.0) return lCheapProbe;
			const bool lSerial = (mSerialPerItem < mParallelPerItem);
			if(++mSinceProbe >= mProbePeriod) {
				mSinceProbe = 0;
				if(mProbePeriod < 64) mProbePeriod *= 2;
				if(lSerial) return false;
				if(lCheapProbe) return true;
			}
			return lSerial;
		}

		/*!
		 *  \brief Records a serial execution.
		 *  \param inSeconds Wall time of the execution, in seconds.
		 *  \param inCount Number of iterations.
		 */
		void recordSerial(double inSeconds, int inCount)
		{
			if(inCount > 0) mSerialPerItem = average(mSerialPerItem, inSeconds / inCount);
		}

		/*!
		 *  \brief Records a parallel execution.
		 *  \param inWall Wall time of the region on the calling thread, in seconds.
		 *  \param inWork Sum of the times the threads spent in their blocks, in seconds.
		 *  \param inCount Number of iterations.
		 *
		 *  The first parallel execution of the site is ignored: it may include the
		 *  start of the runtime's thread pool, which would make the team look slow
		 *  for many executions.
		 */
		void recordParallel(double inWall, double inWork, int inCount)
		{
			if(inCount <= 0) return;
			if(!mWarm) {
				mWarm = true;
				return;
			}
			mParallelPerItem = average(mParallelPerItem, inWall / inCount);
			mWorkPerItem = average(mWorkPerItem, inWork / inCount);
		}

	private:

		/*!
		 *  \brief Folds a new measurement into an average.
		 *  \param inOld Current average, negative if there is none.
		 *  \param inNew New measurement.
		 *  \return \p inNew if there was no average, otherwise the mean of \p inOld and \p inNew.
		 */
		static double average(double inOld, double inNew)
		{
			return (inOld < 0.0) ? inNew : 0.5 * (inOld + inNew);
		}

		double       mSerialPerItem;   //!< Wall time per iteration of the serial executions (s); negative before the first.
		double       mParallelPerItem; //!< Wall time per iteration of the parallel executions (s); negative before the first.
		double       mWorkPerItem;     //!< Work per iteration of the parallel executions, summed over the threads (s).
		unsigned int mSinceProbe;      //!< Executions since the other way was last tried.
		unsigned int mProbePeriod;     //!< Executions between two tries of the other way: 4, doubled up to 64.
		bool         mWarm;            //!< Whether the first parallel execution, which is not measured, has run.
	};

	/*!
	 *  \class ScopeCounter Beagle/Core/ParallelLoop.hpp "Beagle/Core/ParallelLoop.hpp"
	 *  \brief Number of loops of one System whose blocks run under a Beagle::ThreadIndex::BlockScope.
	 *
	 *  Incremented and decremented by runStatic() around such blocks, and read
	 *  by the thread-number queries of Beagle::OpenMP. The count is atomic
	 *  (relaxed order: it only says whether a thread_local must be read), so
	 *  that a component shared by Systems evolving in several threads is no data
	 *  race. A copy starts at zero: no loop of the copy is running.
	 */
	class ScopeCounter
	{
	public:
		//! Constructs a counter at zero.
		ScopeCounter() :
			mCount(0)
		{ }
		//! Constructs a counter at zero (the original's count belongs to the original's loops).
		ScopeCounter(const ScopeCounter&) :
			mCount(0)
		{ }
		/*!
		 *  \brief Keeps the count (the original's count belongs to the original's loops).
		 *  \return This counter.
		 */
		ScopeCounter& operator=(const ScopeCounter&)
		{
			return *this;
		}
		//! Counts one more loop running scoped blocks.
		void increment()
		{
			mCount.fetch_add(1u, std::memory_order_relaxed);
		}
		//! Counts one loop less.
		void decrement()
		{
			mCount.fetch_sub(1u, std::memory_order_relaxed);
		}
		/*!
		 *  \brief Tells whether a loop of the System runs scoped blocks.
		 *  \return True when the count is not zero.
		 */
		bool isActive() const
		{
			return mCount.load(std::memory_order_relaxed) != 0u;
		}

	private:
		std::atomic<unsigned int> mCount; //!< Number of loops running scoped blocks.
	};

	/*!
	 *  \brief Returns the estimated serial time under which a loop may be run serially to measure it.
	 *  \return 300 microseconds, in seconds.
	 */
	static constexpr double getProbeLimit()
	{
		return 300e-6;
	}

	/*!
	 *  \brief Computes the block of one thread of a `schedule(static)` loop without a chunk size.
	 *  \param inCount Number of iterations.
	 *  \param inTeam Number of threads, at least 1.
	 *  \param inThread Thread number, from 0 to \p inTeam minus 1.
	 *  \param outBegin First iteration of the block.
	 *  \param outEnd One past the last iteration of the block.
	 *
	 *  The split of the GCC and LLVM runtimes: blocks of \p inCount / \p inTeam
	 *  iterations, the first \p inCount mod \p inTeam threads getting one more.
	 *  For example, 10 iterations over 4 threads give [0,3), [3,6), [6,8), [8,10).
	 */
	static inline void getStaticBlock(int inCount, int inTeam, int inThread, int& outBegin, int& outEnd)
	{
		int lQuotient = inCount / inTeam;
		int lRemainder = inCount % inTeam;
		if(inThread < lRemainder) {
			++lQuotient;
			lRemainder = 0;
		}
		outBegin = lQuotient * inThread + lRemainder;
		outEnd = outBegin + lQuotient;
	}

	/*!
	 *  \brief Returns the number of threads a `#pragma omp parallel` without a num_threads clause would get here.
	 *  \return 1 when no further level of parallelism can be active
	 *    (omp_get_active_level() reached omp_get_max_active_levels(), a block run
	 *    serially by runStatic() counting as one active level), otherwise
	 *    omp_get_max_threads(); 1 in a build without OpenMP.
	 *
	 *  Used for the team of the loops that opened such a region before 4.1.0,
	 *  so that a serial execution splits them as the parallel one would.
	 */
	static inline unsigned int getImplicitTeamSize()
	{
#ifdef BEAGLE_HAVE_OPENMP
		int lActiveLevel = omp_get_active_level();
		if((lActiveLevel == 0) && ThreadIndex::inBlock()) lActiveLevel = 1;
		if(lActiveLevel >= omp_get_max_active_levels()) return 1;
		return static_cast<unsigned int>(omp_get_max_threads());
#else  // BEAGLE_HAVE_OPENMP
		return 1;
#endif // BEAGLE_HAVE_OPENMP
	}

	/*!
	 *  \brief Runs a loop of \p inCount iterations split in \p inTeam static blocks.
	 *  \param ioSite Measurements of this loop (see Site).
	 *  \param inMode How to run a team of more than one thread (see Mode).
	 *  \param inCount Number of iterations; nothing is run when it is not positive.
	 *  \param inTeam Number of threads, that is of blocks.
	 *  \param inBody Called as inBody(k, t) for each iteration \e k of the block
	 *    of thread \e t (an int and an unsigned int); must not throw.
	 *  \param ioScopes Counter of the caller's System, or NULL (see the other runStatic()).
	 *
	 *  See the class description. Equivalent to the other runStatic() with an
	 *  enter and a leave that do nothing.
	 */
	template <class Body>
	static void runStatic(Site& ioSite, Mode inMode, int inCount, unsigned int inTeam, Body&& inBody, ScopeCounter* ioScopes)
	{
		runStatic(ioSite, inMode, inCount, inTeam, [](unsigned int) { }, inBody, [](unsigned int) { }, ioScopes);
	}

	/*!
	 *  \brief Runs a loop of \p inCount iterations split in \p inTeam static blocks, with per-thread setup.
	 *  \param ioSite Measurements of this loop (see Site).
	 *  \param inMode How to run a team of more than one thread (see Mode).
	 *  \param inCount Number of iterations; nothing is run when it is not positive.
	 *  \param inTeam Number of threads, that is of blocks.
	 *  \param inEnter Called as inEnter(t) before the block of thread \e t, by the
	 *    thread that runs the block; must not throw.
	 *  \param inBody Called as inBody(k, t) for each iteration \e k of the block
	 *    of thread \e t (an int and an unsigned int); must not throw.
	 *  \param inLeave Called as inLeave(t) after the block of thread \e t, by the
	 *    thread that runs the block; must not throw.
	 *  \param ioScopes Counter incremented while blocks run under a
	 *    Beagle::ThreadIndex::BlockScope, and decremented after; NULL for none.
	 *    Beagle::OpenMP::runStatic() passes the counter of its System, which its
	 *    thread-number queries read (see Beagle::OpenMP::getThreadNum()).
	 *
	 *  With \p inTeam of 1 (or less), the loop runs in a parallel region of one
	 *  thread (\e t = 0). Otherwise, in parallel or serially as the mode and the
	 *  site decide (see the class description); every block, empty ones included,
	 *  gets its inEnter() and inLeave() calls in both ways. A loop that would not
	 *  get its \p inTeam threads (inside a parallel region or a serial block when
	 *  nested parallelism is off, or under a thread limit, omp_get_thread_limit(),
	 *  below \p inTeam) runs serially. In a build without OpenMP, the iterations run
	 *  in order with \e t = 0.
	 */
	template <class Enter, class Body, class Leave>
	static void runStatic(Site&         ioSite,
	                      Mode          inMode,
	                      int           inCount,
	                      unsigned int  inTeam,
	                      Enter&&       inEnter,
	                      Body&&        inBody,
	                      Leave&&       inLeave,
	                      ScopeCounter* ioScopes)
	{
		if(inCount <= 0) return;
#ifdef BEAGLE_HAVE_OPENMP
		if(inTeam <= 1) {
#pragma omp parallel num_threads(1)
			{
				inEnter(0u);
				for(int k = 0; k < inCount; ++k) inBody(k, 0u);
				inLeave(0u);
			}
			return;
		}
		const int lTeam = int(inTeam);
		if(!canStartTeam(inTeam)) {
			runSerial(inCount, lTeam, inEnter, inBody, inLeave, ioScopes);
		} else if(ioSite.chooseSerial(inCount, inMode)) {
			const bool   lMeasure = (inMode == eAuto);
			const double lStart = lMeasure ? now() : 0.0;
			runSerial(inCount, lTeam, inEnter, inBody, inLeave, ioScopes);
			if(lMeasure) ioSite.recordSerial(now() - lStart, inCount);
		} else if(inMode != eAuto) {
#pragma omp parallel num_threads(lTeam)
			runTeamBlocks(inCount, lTeam, inEnter, inBody, inLeave, ioScopes);
		} else {
			std::vector<double> lWork(inTeam, 0.0);
			const double        lStart = now();
#pragma omp parallel num_threads(lTeam)
			{
				const double lBegin = now();
				runTeamBlocks(inCount, lTeam, inEnter, inBody, inLeave, ioScopes);
				lWork[omp_get_thread_num()] = now() - lBegin;
			}
			const double lWall = now() - lStart;
			double       lSum = 0.0;
			for(int t = 0; t < lTeam; ++t) lSum += lWork[t];
			ioSite.recordParallel(lWall, lSum, inCount);
		}
#else  // BEAGLE_HAVE_OPENMP
		(void)ioSite;
		(void)inMode;
		(void)inTeam;
		(void)ioScopes;
		inEnter(0u);
		for(int k = 0; k < inCount; ++k) inBody(k, 0u);
		inLeave(0u);
#endif // BEAGLE_HAVE_OPENMP
	}

private:

#ifdef BEAGLE_HAVE_OPENMP
	/*!
	 *  \brief Increments a counter for its lifetime (see the \c ioScopes parameter of runStatic()).
	 */
	class ScopeCount
	{
	public:
		/*!
		 *  \brief Increments the counter.
		 *  \param ioCounter Counter, or NULL for none.
		 */
		explicit ScopeCount(ScopeCounter* ioCounter) :
			mCounter(ioCounter)
		{
			if(mCounter != NULL) mCounter->increment();
		}
		//! Decrements the counter.
		~ScopeCount()
		{
			if(mCounter != NULL) mCounter->decrement();
		}
		ScopeCount(const ScopeCount&) = delete;
		ScopeCount& operator=(const ScopeCount&) = delete;

	private:
		ScopeCounter* mCounter; //!< Counter incremented by the constructor, or NULL.
	};

	/*!
	 *  \brief Sets the thread count of nested regions to one for its lifetime (omp_set_num_threads()).
	 *
	 *  Opened around a serial execution, so that a region opened inside a block
	 *  gets one thread, as a region nested in the parallel execution's team
	 *  would; the previous count is restored by the destructor.
	 */
	class SerialRegion
	{
	public:
		//! Saves the thread count of the calling thread and sets it to one.
		SerialRegion() :
			mSaved(omp_get_max_threads())
		{
			omp_set_num_threads(1);
		}
		//! Restores the saved thread count.
		~SerialRegion()
		{
			omp_set_num_threads(mSaved);
		}
		SerialRegion(const SerialRegion&) = delete;
		SerialRegion& operator=(const SerialRegion&) = delete;

	private:
		int mSaved; //!< Thread count (omp_get_max_threads()) before the scope.
	};

	/*!
	 *  \brief Tells whether a parallel region opened here would get a team of the given size.
	 *  \param inTeam Number of threads asked.
	 *  \return False inside an active parallel region or a serial block when no
	 *    further level can be active, or when the thread limit is below \p inTeam.
	 */
	static inline bool canStartTeam(unsigned int inTeam)
	{
		int lActiveLevel = omp_get_active_level();
		if((lActiveLevel == 0) && ThreadIndex::inBlock()) lActiveLevel = 1;
		if(lActiveLevel >= omp_get_max_active_levels()) return false;
		return omp_get_thread_limit() >= int(inTeam);
	}

	/*!
	 *  \brief Runs the blocks one after the other on the calling thread.
	 *  \param inCount Number of iterations of the loop.
	 *  \param inTeam Number of threads of the loop.
	 *  \param inEnter Called as inEnter(t) before each block.
	 *  \param inBody Called as inBody(k, t) for each iteration.
	 *  \param inLeave Called as inLeave(t) after each block.
	 *  \param ioScopes Counter incremented for the duration, or NULL.
	 */
	template <class Enter, class Body, class Leave>
	static void runSerial(int inCount, int inTeam, Enter& inEnter, Body& inBody, Leave& inLeave, ScopeCounter* ioScopes)
	{
		ScopeCount   lCount(ioScopes);
		SerialRegion lSerial;
		for(int t = 0; t < inTeam; ++t) runBlock(inCount, inTeam, t, inEnter, inBody, inLeave, true);
	}

	/*!
	 *  \brief Runs the block of one thread.
	 *  \param inCount Number of iterations of the loop.
	 *  \param inTeam Number of threads of the loop.
	 *  \param inThread Thread number of the block.
	 *  \param inEnter Called as inEnter(t) before the block.
	 *  \param inBody Called as inBody(k, t) for each iteration of the block.
	 *  \param inLeave Called as inLeave(t) after the block.
	 *  \param inScope Whether to run the block inside a Beagle::ThreadIndex::BlockScope.
	 */
	template <class Enter, class Body, class Leave>
	static void runBlock(int inCount, int inTeam, int inThread, Enter& inEnter, Body& inBody, Leave& inLeave, bool inScope)
	{
		int lBegin = 0;
		int lEnd = 0;
		getStaticBlock(inCount, inTeam, inThread, lBegin, lEnd);
		const unsigned int lThread = static_cast<unsigned int>(inThread);
		if(inScope) {
			ThreadIndex::BlockScope lScope(lThread, static_cast<unsigned int>(inTeam));
			inEnter(lThread);
			for(int k = lBegin; k < lEnd; ++k) inBody(k, lThread);
			inLeave(lThread);
		} else {
			inEnter(lThread);
			for(int k = lBegin; k < lEnd; ++k) inBody(k, lThread);
			inLeave(lThread);
		}
	}

	/*!
	 *  \brief Runs, in a thread of a parallel region, the block given to that thread.
	 *  \param inCount Number of iterations of the loop.
	 *  \param inTeam Number of threads asked for the region.
	 *  \param inEnter Called as inEnter(t) before each block.
	 *  \param inBody Called as inBody(k, t) for each iteration.
	 *  \param inLeave Called as inLeave(t) after each block.
	 *  \param ioScopes Counter incremented while thread 0 runs the blocks serially, or NULL.
	 *
	 *  Thread \e i runs block \e i. If the runtime gave the region fewer threads
	 *  than \p inTeam despite canStartTeam(), thread 0 runs every block, one after
	 *  the other inside a Beagle::ThreadIndex::BlockScope, and the other threads
	 *  nothing: the results are still those of a team of \p inTeam threads.
	 */
	template <class Enter, class Body, class Leave>
	static void runTeamBlocks(int inCount, int inTeam, Enter& inEnter, Body& inBody, Leave& inLeave, ScopeCounter* ioScopes)
	{
		const int lThread = omp_get_thread_num();
		if(omp_get_num_threads() == inTeam) {
			runBlock(inCount, inTeam, lThread, inEnter, inBody, inLeave, false);
		} else if(lThread == 0) {
			ScopeCount lCount(ioScopes);
			for(int t = 0; t < inTeam; ++t) runBlock(inCount, inTeam, t, inEnter, inBody, inLeave, true);
		}
	}

	/*!
	 *  \brief Returns the time of a steady clock.
	 *  \return Seconds since an arbitrary origin.
	 */
	static inline double now()
	{
		return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
	}
#endif // BEAGLE_HAVE_OPENMP
};

}

#endif // Beagle_Core_ParallelLoop_hpp
