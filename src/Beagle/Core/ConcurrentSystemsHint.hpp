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
 *  \file   Beagle/Core/ConcurrentSystemsHint.hpp
 *  \brief  Definition of the class ConcurrentSystemsHint.
 *
 *  Declares Beagle::ConcurrentSystemsHint, the interface of a component that
 *  knows how many Systems of the process evolve at the same time.
 */

#ifndef Beagle_Core_ConcurrentSystemsHint_hpp
#define Beagle_Core_ConcurrentSystemsHint_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"


namespace Beagle
{

class System;

/*!
 *  \class ConcurrentSystemsHint Beagle/Core/ConcurrentSystemsHint.hpp "Beagle/Core/ConcurrentSystemsHint.hpp"
 *  \brief Interface of a component that knows how many Systems run at the same time in the process.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  Some programs evolve several Systems at once, one per std::thread: the
 *  islands of an in-process island model (Beagle::Island::LocalNetwork) and
 *  the populations of a co-evolution (Beagle::Coev::Exchange). In a build with
 *  OpenMP, each of these threads opens its own team of OpenMP threads, so a
 *  run with \e k Systems computes on \e k times as many threads as the
 *  machine has cores when each team takes them all.
 *
 *  A component that knows \e k derives from this interface, next to its
 *  Beagle::Component base, and the program adds it to each System as usual.
 *  In STATIC mode, Beagle::OpenMP::registerParams() asks the System's
 *  components for the hint (findConcurrentSystems()) and, when \c
 *  OMP_NUM_THREADS is not set, gives `ec.omp.threads` the default
 *  max(1, omp_get_max_threads() / \e k), so that the Systems share the cores
 *  instead of each taking them all. A value given in a configuration file, on
 *  the command line or read from a milestone replaces that default, as any
 *  register default. Without OpenMP the hint is not used.
 *
 *  \par Implementations
 *  | Class | Count |
 *  |---|---|
 *  | Beagle::Island::CommunicationsLocal | Islands attached to its Beagle::Island::LocalNetwork |
 *  | Beagle::Coev::Exchange | Number of populations given to its constructor; 0 (unknown) with the 4.0.0 constructor |
 *
 *  \par Threading and life cycle
 *  getConcurrentSystems() is called while the parameters of a System are
 *  registered (Beagle::Evolver::initialize() or Beagle::System::initialize()),
 *  possibly in several threads at the same time for components shared by
 *  several Systems: an implementation must be safe to call concurrently, and
 *  its answer must be final by then (the islands are all attached before
 *  any island thread starts, the population count is fixed at construction).
 *  Each System must be initialized in the thread that evolves it: the share is
 *  computed from the calling thread's OpenMP thread count, which the
 *  initialization of a System sets for that thread (omp_set_num_threads()), so
 *  k Systems initialized one after the other in one thread would get smaller
 *  and smaller shares, and a System evolved in another thread would run its
 *  parallel regions with that thread's count, beyond its randomizers. The
 *  shipped Coev and Island examples initialize each System in its own thread.
 *
 *  \sa Beagle::OpenMP
 */
class ConcurrentSystemsHint
{

public:

	//! Destructor.
	virtual ~ConcurrentSystemsHint()
	{ }

	/*!
	 *  \brief Returns the number of Systems of the process that evolve at the same time.
	 *  \return The count, this component's System included; 0 if it is unknown.
	 *    A value of 0 or 1 leaves the thread count unchanged.
	 */
	virtual unsigned int getConcurrentSystems() const = 0;

	static unsigned int findConcurrentSystems(const System& inSystem);
};

}

#endif // Beagle_Core_ConcurrentSystemsHint_hpp
