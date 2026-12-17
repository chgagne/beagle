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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/EC/AlgoSteadyState.hpp
 *  \brief  Definition of the class AlgoSteadyState.
 *  \author Christian Gagne
 *
 *  Declares Beagle::EC::AlgoSteadyState, the steady-state default algorithm.
 */

#ifndef Beagle_EC_AlgoSteadyState_hpp
#define Beagle_EC_AlgoSteadyState_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{


/*!
 *  \class AlgoSteadyState Beagle/EC/AlgoSteadyState.hpp "Beagle/EC/AlgoSteadyState.hpp"
 *  \brief Algorithm that builds a steady-state evolver around Beagle::EC::SteadyStateOp.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  An algorithm (Beagle::Algorithm) fills an evolver's bootstrap and main-loop
 *  sets from the factory concepts, so that a program can evolve without a
 *  configuration file that lists the operators. AlgoSteadyState builds a
 *  steady-state evolutionary algorithm: offspring are bred one at a time and
 *  each one replaces an individual of the deme at once, so that later offspring
 *  can be bred from it within the same generation (see
 *  Beagle::EC::SteadyStateOp). The only difference with
 *  Beagle::EC::AlgoGenerational is the replacement strategy.
 *
 *  \par Algorithm
 *  configure() empties the evolver's two operator sets and fills them as follows,
 *  each operator being a new instance of the class the factory associates with
 *  the concept named in parentheses:
 *  \verbatim
    bootstrap set                     main-loop set
    -------------                     -------------
    (InitializationOp)                SteadyStateOp
    (EvaluationOp)                      (EvaluationOp)
    (StatsCalculateOp)                    (CrossoverOp)
    (TerminationOp)                         (SelectionOp)
    MilestoneWriteOp                        (SelectionOp)
                                        (EvaluationOp)
                                          (MutationOp)
                                            (SelectionOp)
                                        (SelectionOp)
                                      (MigrationOp)
                                      (StatsCalculateOp)
                                      (TerminationOp)
                                      MilestoneWriteOp
    \endverbatim
 *  Indentation shows the breeder tree of the SteadyStateOp: three branches,
 *  crossover then evaluation, mutation then evaluation, and reproduction (a
 *  copy of a selected individual). Beagle::EC::SteadyStateOp picks a branch for each new
 *  individual with probability proportional to the branch's breeding
 *  probability: the crossover probability (`ec.cx.prob` for
 *  Beagle::EC::CrossoverOp, the representation's key for its subclasses), the
 *  mutation probability (`ec.mut.prob` or the representation's key) and the
 *  reproduction probability (`ec.repro.prob`).
 *
 *  \par Threading and life cycle
 *  Beagle::Evolver::initialize() calls configure() through
 *  Beagle::Evolver::configureDefaultAlgorithm() when the factory concept
 *  `Algorithm` names this class (`AlgoSteadyState`). That happens before any
 *  configuration file is read: a file with its own `<BootStrapSet>` or
 *  `<MainLoopSet>` replaces the corresponding set.
 *
 *  \sa Beagle::EC::SteadyStateOp, Beagle::EC::AlgoGenerational,
 *      Beagle::EC::AlgoSequential, Beagle::Evolver
 */
class AlgoSteadyState : public Beagle::Algorithm
{

public:

	//! AlgoSteadyState allocator type.
	typedef Beagle::AllocatorT<AlgoSteadyState, Beagle::Algorithm::Alloc> Alloc;
	//! AlgoSteadyState handle type.
	typedef Beagle::PointerT<AlgoSteadyState, Beagle::Algorithm::Handle> Handle;
	//! AlgoSteadyState bag type.
	typedef Beagle::ContainerT<AlgoSteadyState, Beagle::Algorithm::Bag> Bag;

	AlgoSteadyState();
	//! Destructor.
	virtual ~AlgoSteadyState()
	{ }

	virtual void configure(Beagle::Evolver& ioEvolver, Beagle::System& ioSystem);
};

}

}

#endif // Beagle_EC_AlgoSteadyState_hpp
