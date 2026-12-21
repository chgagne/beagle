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
 *    into current().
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
 *  Beagle::OpenMP::inParallelSection() call them too). A scheduler that runs
 *  the blocks of a parallel loop one after the other on one thread only has to
 *  give each block its context, with the block's index, and make current() and
 *  inParallel() report the block it runs; no call site changes.
 *
 *  \par Threading
 *  The functions only read the OpenMP runtime state of the calling thread. In a
 *  build without OpenMP, current() is 0 and inParallel() is false.
 *
 *  \sa Beagle::Context::getThreadIndex(), Beagle::PerThreadT, Beagle::OpenMP
 */
class ThreadIndex
{

public:

	//! Index of a context that is not bound to a thread (Beagle::Context::getThreadIndex()).
	static constexpr unsigned int None = 0xFFFFFFFFu;

	/*!
	 *  \brief Returns the number of the calling thread in its team.
	 *  \return omp_get_thread_num(): from 0 to the team size minus 1, 0 outside a
	 *    parallel region; 0 in a build without OpenMP.
	 */
	static inline unsigned int current()
	{
#ifdef BEAGLE_HAVE_OPENMP
		return static_cast<unsigned int>(omp_get_thread_num());
#else  // BEAGLE_HAVE_OPENMP
		return 0;
#endif // BEAGLE_HAVE_OPENMP
	}

	/*!
	 *  \brief Returns a known thread index, or the calling thread's index if it is unknown.
	 *  \param inIndex Index read from a context (Beagle::Context::getThreadIndex()), or None.
	 *  \return \p inIndex, or current() if \p inIndex is None.
	 */
	static inline unsigned int resolve(unsigned int inIndex)
	{
		return (inIndex != None) ? inIndex : current();
	}

	/*!
	 *  \brief Tells whether the caller is inside an active parallel region.
	 *  \return omp_in_parallel(): true inside a parallel region run by more than one
	 *    thread; always false in a build without OpenMP.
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
};

}

#endif // Beagle_Core_ThreadIndex_hpp
