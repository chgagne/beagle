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
 *  \file   Beagle/EC/AlgoSequential.hpp
 *  \brief  Definition of the class AlgoSequential.
 *  \author Christian Gagne
 *
 *  Declares Beagle::EC::AlgoSequential, the default algorithm of the EC library.
 */

#ifndef Beagle_EC_AlgoSequential_hpp
#define Beagle_EC_AlgoSequential_hpp

#include <map>
#include <string>

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class AlgoSequential Beagle/EC/AlgoSequential.hpp "Beagle/EC/AlgoSequential.hpp"
 *  \brief Default algorithm: a sequence of deme operators (select, cross, mutate, evaluate).
 *  \ingroup EC
 *  \ingroup Op
 *
 *  An algorithm (Beagle::Algorithm) fills an evolver's bootstrap and main-loop
 *  sets from the factory concepts, so that a program can evolve without a
 *  configuration file that lists the operators. AlgoSequential is the algorithm
 *  that Beagle::EC::Package sets as the `Algorithm` concept, so it is the one an
 *  evolver starts from unless a package or the program sets another.
 *
 *  It builds no breeder tree. Each operator of the main loop transforms the whole
 *  deme in turn, which gives an implicitly generational algorithm: the
 *  selection operator replaces the deme by as many selected copies, the
 *  crossover operator mates pairs of them in place, the mutation operator
 *  mutates some of them in place, and the evaluation operator evaluates those
 *  whose fitness was invalidated. There is no elitism.
 *
 *  \par Algorithm
 *  configure() empties the evolver's two operator sets and fills them as follows,
 *  each operator being a new instance of the class the factory associates with
 *  the concept named in parentheses:
 *  \verbatim
    bootstrap set         main-loop set
    -------------         -------------
    (InitializationOp)    (SelectionOp)
    (EvaluationOp)        (CrossoverOp)
    (StatsCalculateOp)    (MutationOp)
    (TerminationOp)       (EvaluationOp)
    MilestoneWriteOp      (MigrationOp)
                          (StatsCalculateOp)
                          (TerminationOp)
                          MilestoneWriteOp
    \endverbatim
 *  The crossover operator chooses each individual for mating with the crossover
 *  probability (see Beagle::EC::CrossoverOp::operate()), and the mutation
 *  operator each individual for mutation with the mutation probability.
 *
 *  \par Threading and life cycle
 *  Beagle::Evolver::initialize() calls configure() through
 *  Beagle::Evolver::configureDefaultAlgorithm() when the factory concept
 *  `Algorithm` names this class. That happens before any configuration file is
 *  read: a file with its own `<BootStrapSet>` or `<MainLoopSet>` replaces the
 *  corresponding set.
 *
 *  \sa Beagle::EC::AlgoGenerational, Beagle::EC::AlgoSteadyState, Beagle::Evolver
 */
class AlgoSequential : public Beagle::Algorithm
{

public:

	//! AlgoSequential allocator type.
	typedef Beagle::AllocatorT<AlgoSequential, Beagle::Algorithm::Alloc> Alloc;
	//! AlgoSequential handle type.
	typedef Beagle::PointerT<AlgoSequential, Beagle::Algorithm::Handle> Handle;
	//! AlgoSequential bag type.
	typedef Beagle::ContainerT<AlgoSequential, Beagle::Algorithm::Bag> Bag;

	AlgoSequential(void);
	//! Destructor.
	virtual ~AlgoSequential()
	{ }

	virtual void configure(Beagle::Evolver& ioEvolver, Beagle::System& ioSystem);
};

}

}

#endif // Beagle_EC_AlgoSequential_hpp
