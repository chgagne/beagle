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
 *  \file   Beagle/Core/ThreadIndex.hpp
 *  \brief  Definition of the class ThreadIndex.
 */

#ifndef Beagle_Core_ThreadIndex_hpp
#define Beagle_Core_ThreadIndex_hpp

#include "Beagle/config.hpp"

#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>
#endif // BEAGLE_HAVE_OPENMP


namespace Beagle
{

/*!
 *  \class ThreadIndex Beagle/Core/ThreadIndex.hpp "Beagle/Core/ThreadIndex.hpp"
 *  \brief The library's one source of the calling thread's index and of the
 *    "inside a parallel region" test.
 *  \ingroup Core
 *
 *  Per-thread state (Beagle::PerThreadT, Beagle::GP::TokenT) is indexed by the
 *  number of the thread that works on it. Since 4.1.0 the library finds that
 *  number in two ways, both through this class:
 *  - **From a context.** The operators that work in parallel (evaluation,
 *    selection, crossover, mutation, the parallel breeding of the replacement
 *    strategies, the Coev evaluation sets) give each thread of the region its
 *    own clone of the context and record the thread's index in it with
 *    Beagle::Context::setThreadIndex(). Code that has the context, such as the
 *    execution of a GP terminal or Beagle::GP::EvaluationOp::setValue(), reads
 *    the index with Beagle::Context::getThreadIndex() and passes it to
 *    resolve(), with no call into the OpenMP runtime.
 *  - **Without a context**, current() asks the runtime (omp_get_thread_num()).
 *    A context that is not bound to a thread holds None, which resolve() turns
 *    into omp_get_thread_num() (current() outside a block run serially, see
 *    below).
 *
 *  inParallel() tells whether the caller is inside an active parallel region; it
 *  decides, for example, whether Beagle::GP::TokenT::setToken() writes the
 *  calling thread's value only or every thread's value.
 *
 *  \par Nested regions
 *  current() is the thread number in the innermost team, as in 4.0. In a region
 *  nested in a parallel region with nested parallelism off (the default), the
 *  inner team has one thread and current() is 0, while a context bound by the
 *  outer region keeps the outer thread's index: code there must use the
 *  context for both writing and reading per-thread values (as
 *  Beagle::GP::EvaluationOp::setValue() and Beagle::GP::TokenT::execute() do),
 *  since a write without a context (Beagle::GP::TokenT::setToken()) goes to
 *  slot current().
 *
 *  Every index and parallel-region test of the library goes through current(),
 *  inParallel() or a context index (Beagle::OpenMP::getThreadNum() and
 *  Beagle::OpenMP::inParallelSection() call them too, see below).
 *
 *  \par Blocks run one after the other (4.1.0)
 *  Beagle::ParallelLoop may run the T blocks of a parallel loop one after the
 *  other on the calling thread instead of in a team of T threads. It gives
 *  block \e t the contexts of thread \e t (bound to index \e t), and runs it
 *  inside a BlockScope, so that the calling thread reports thread \e t:
 *  current() is \e t, teamSize() is T and inBlock() is true. Block \e t thus
 *  uses slot \e t of every Beagle::PerThreadT and, through its System's
 *  Beagle::OpenMP component, randomizer \e t: the results are those of the
 *  parallel execution. The scope covers the nesting level at which it was
 *  opened: in a region opened inside the block (a team of one), current() is
 *  omp_get_thread_num() again (0), as in a region nested in a real team.
 *  Two queries keep their runtime meaning inside a block:
 *  - inParallel() stays omp_in_parallel(), false in a block. Its callers ask
 *    whether other threads may run at the same time (Beagle::GP::TokenT::setToken()
 *    writes every slot when none can, Beagle::GP::PrimitiveSet::select() publishes
 *    its roulettes); in a block run serially none can, and writing every slot
 *    gives the block the value it would have had in its own slot.
 *    Beagle::OpenMP::inParallelSection() reports a block of its System as a
 *    parallel section (no nested parallel breeding there, as in a team).
 *  - resolve() of an unbound index (None) is omp_get_thread_num(), not
 *    current(): the library binds every context it gives to a loop, an unbound
 *    context belongs to serial code, and resolving it costs no thread_local
 *    access (the terminals of a GP tree evaluated by a serial breeding loop
 *    resolve one per execution). Inside a block, code that uses an unbound
 *    context therefore reads and writes slot 0, consistently, while
 *    PerThreadT::local() without an index uses slot \e t.
 *
 *  omp_get_thread_num(), omp_get_num_threads() and omp_get_max_threads() called
 *  directly know nothing of these scopes: inside a block run serially they give
 *  0, 1 and 1. Code that runs in the loops of the library (an evaluate(), a
 *  breed()) and keeps per-thread state must take its thread number from the
 *  context, from current() or from Beagle::OpenMP::getThreadNum().
 *
 *  \par Threading
 *  The functions read the OpenMP runtime state and the block scope of the
 *  calling thread only (a thread_local variable in an OpenMP build, read by
 *  current(), teamSize() and inBlock()). In a build without OpenMP, current()
 *  is 0, teamSize() is 1, inParallel() and inBlock() are false, and BlockScope
 *  does nothing.
 *
 *  \sa Beagle::Context::getThreadIndex(), Beagle::PerThreadT, Beagle::OpenMP,
 *    Beagle::ParallelLoop
 */
class ThreadIndex
{

private:
#ifdef BEAGLE_HAVE_OPENMP
	/*!
	 *  \brief Block that the calling thread runs for Beagle::ParallelLoop (see BlockScope).
	 */
	struct Block
	{
		unsigned int mThread; //!< Thread number reported by current(); None (0xFFFFFFFF) outside any block.
		unsigned int mTeam;   //!< Team size reported by teamSize().
		int          mLevel;  //!< omp_get_level() where the scope was opened.
	};

	//! Block run by the calling thread; its mThread is None outside any block.
	static inline thread_local Block sBlock = {0xFFFFFFFFu, 1, 0};
#endif // BEAGLE_HAVE_OPENMP

public:

	//! Index of a context that is not bound to a thread (Beagle::Context::getThreadIndex()).
	static constexpr unsigned int None = 0xFFFFFFFFu;

	/*!
	 *  \brief Returns the number of the calling thread in its team.
	 *  \return In a block run by Beagle::ParallelLoop on the calling thread, at the
	 *    nesting level where its BlockScope was opened, the block's thread number;
	 *    otherwise omp_get_thread_num(): from 0 to the team size minus 1, 0 outside
	 *    a parallel region. 0 in a build without OpenMP.
	 */
	static inline unsigned int current()
	{
#ifdef BEAGLE_HAVE_OPENMP
		const Block& lBlock = sBlock;
		if((lBlock.mThread != None) && (lBlock.mLevel == omp_get_level())) return lBlock.mThread;
		return static_cast<unsigned int>(omp_get_thread_num());
#else  // BEAGLE_HAVE_OPENMP
		return 0;
#endif // BEAGLE_HAVE_OPENMP
	}

	/*!
	 *  \brief Returns the number of threads of the calling thread's team.
	 *  \return In a block run by Beagle::ParallelLoop on the calling thread, at the
	 *    nesting level where its BlockScope was opened, the size of the team whose
	 *    work it runs; otherwise omp_get_num_threads() (1 outside a parallel
	 *    region). 1 in a build without OpenMP.
	 */
	static inline unsigned int teamSize()
	{
#ifdef BEAGLE_HAVE_OPENMP
		const Block& lBlock = sBlock;
		if((lBlock.mThread != None) && (lBlock.mLevel == omp_get_level())) return lBlock.mTeam;
		return static_cast<unsigned int>(omp_get_num_threads());
#else  // BEAGLE_HAVE_OPENMP
		return 1;
#endif // BEAGLE_HAVE_OPENMP
	}

	/*!
	 *  \brief Tells whether the calling thread runs a block for Beagle::ParallelLoop.
	 *  \return True inside a BlockScope (regions nested in the block included);
	 *    always false in a build without OpenMP.
	 */
	static inline bool inBlock()
	{
#ifdef BEAGLE_HAVE_OPENMP
		return sBlock.mThread != None;
#else  // BEAGLE_HAVE_OPENMP
		return false;
#endif // BEAGLE_HAVE_OPENMP
	}

	/*!
	 *  \brief Returns a known thread index, or the calling thread's runtime index if it is unknown.
	 *  \param inIndex Index read from a context (Beagle::Context::getThreadIndex()), or None.
	 *  \return \p inIndex, or omp_get_thread_num() if \p inIndex is None (0 in a
	 *    build without OpenMP). Outside a block run serially, that is current();
	 *    inside one it is 0 (see the class description).
	 */
	static inline unsigned int resolve(unsigned int inIndex)
	{
		if(inIndex != None) return inIndex;
#ifdef BEAGLE_HAVE_OPENMP
		return static_cast<unsigned int>(omp_get_thread_num());
#else  // BEAGLE_HAVE_OPENMP
		return 0;
#endif // BEAGLE_HAVE_OPENMP
	}

	/*!
	 *  \brief Tells whether the caller is inside an active parallel region.
	 *  \return omp_in_parallel(): true inside a parallel region run by more than one
	 *    thread; always false in a build without OpenMP. False in a block run
	 *    serially by Beagle::ParallelLoop (see the class description).
	 */
	static inline bool inParallel()
	{
#ifdef BEAGLE_HAVE_OPENMP
		return omp_in_parallel() != 0;
#else  // BEAGLE_HAVE_OPENMP
		return false;
#endif // BEAGLE_HAVE_OPENMP
	}

	/*!
	 *  \brief Returns the calling thread's number in the innermost team of more than one thread.
	 *  \return omp_get_ancestor_thread_num() at the innermost nesting level whose
	 *    team has more than one thread; 0 if there is none, and in a build
	 *    without OpenMP.
	 *
	 *  Equal to current() except in a team of one thread nested in a parallel
	 *  region, where it is the outer thread's number. Used by the Debug check
	 *  of Beagle::GP::TokenT::setInputValue(); not meant for indexing (a library
	 *  region opened inside a user's region numbers its contexts from 0).
	 */
	static inline unsigned int activeAncestor()
	{
#ifdef BEAGLE_HAVE_OPENMP
		for(int lLevel = omp_get_level(); lLevel > 0; --lLevel) {
			if(omp_get_team_size(lLevel) > 1) return static_cast<unsigned int>(omp_get_ancestor_thread_num(lLevel));
		}
#endif // BEAGLE_HAVE_OPENMP
		return 0;
	}

	/*!
	 *  \class BlockScope Beagle/Core/ThreadIndex.hpp "Beagle/Core/ThreadIndex.hpp"
	 *  \brief Makes the calling thread report one thread of a team while it runs that thread's block.
	 *
	 *  Opened by Beagle::ParallelLoop around each block it runs on the calling
	 *  thread instead of in a team (see the class description of
	 *  Beagle::ThreadIndex, "Blocks run one after the other"). From its
	 *  construction to its destruction, at the current nesting level, current()
	 *  returns the block's thread number and teamSize() the team size, and
	 *  inBlock() is true. The previous scope of the thread, if any, is restored at
	 *  destruction, so scopes nest.
	 *
	 *  \par Threading
	 *  A scope belongs to the thread that constructs it and must be destroyed by
	 *  that thread, in reverse order of construction (a local variable). It
	 *  writes a thread_local variable; it does nothing in a build without OpenMP.
	 */
	class BlockScope
	{
	public:
		/*!
		 *  \brief Enters block \p inThread of a team of \p inTeam threads.
		 *  \param inThread Thread number of the block, from 0 to \p inTeam minus 1.
		 *  \param inTeam Number of threads of the team whose work is run.
		 */
		BlockScope([[maybe_unused]] unsigned int inThread, [[maybe_unused]] unsigned int inTeam)
#ifdef BEAGLE_HAVE_OPENMP
			:
			mSaved(sBlock)
#endif // BEAGLE_HAVE_OPENMP
		{
#ifdef BEAGLE_HAVE_OPENMP
			sBlock = Block{inThread, inTeam, omp_get_level()};
#endif // BEAGLE_HAVE_OPENMP
		}

		//! Leaves the block: the thread reports again what it reported before the scope.
		~BlockScope()
		{
#ifdef BEAGLE_HAVE_OPENMP
			sBlock = mSaved;
#endif // BEAGLE_HAVE_OPENMP
		}

		BlockScope(const BlockScope&) = delete;
		BlockScope& operator=(const BlockScope&) = delete;

#ifdef BEAGLE_HAVE_OPENMP
	private:
		Block mSaved; //!< Scope of the thread before this one, restored by the destructor.
#endif // BEAGLE_HAVE_OPENMP
	};
};

}

#endif // Beagle_Core_ThreadIndex_hpp
