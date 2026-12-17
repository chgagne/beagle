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
 *  \file   Beagle/EC/AlgoGenerational.hpp
 *  \brief  Definition of the class AlgoGenerational.
 *  \author Christian Gagne
 *
 *  Declares Beagle::EC::AlgoGenerational, the generational default algorithm.
 */

#ifndef Beagle_EC_AlgoGenerational_hpp
#define Beagle_EC_AlgoGenerational_hpp

#include <map>
#include <string>

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class AlgoGenerational Beagle/EC/AlgoGenerational.hpp "Beagle/EC/AlgoGenerational.hpp"
 *  \brief Algorithm that builds a generational evolver around Beagle::EC::GenerationalOp.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  An algorithm (Beagle::Algorithm) fills an evolver's bootstrap and main-loop
 *  sets from the factory concepts, so that a program can evolve without a
 *  configuration file that lists the operators. AlgoGenerational builds a
 *  generational evolutionary algorithm: at each generation the whole deme is
 *  replaced by offspring bred from the previous generation, except the
 *  `ec.elite.keepsize` best individuals, which are copied unchanged (see
 *  Beagle::EC::GenerationalOp).
 *
 *  \par Algorithm
 *  configure() empties the evolver's two operator sets and fills them as follows,
 *  each operator being a new instance of the class the factory associates with
 *  the concept named in parentheses:
 *  \verbatim
    bootstrap set                     main-loop set
    -------------                     -------------
    (InitializationOp)                GenerationalOp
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
 *  Indentation shows the breeder tree of the GenerationalOp: three branches,
 *  crossover then evaluation, mutation then evaluation, and reproduction (a
 *  copy of a selected individual). Beagle::EC::GenerationalOp picks a branch for each new
 *  individual with probability proportional to the branch's breeding
 *  probability: the crossover probability (`ec.cx.prob` for
 *  Beagle::EC::CrossoverOp, the representation's key for its subclasses), the
 *  mutation probability (`ec.mut.prob` or the representation's key) and the
 *  reproduction probability (`ec.repro.prob`).
 *
 *  \par Threading and life cycle
 *  Beagle::Evolver::initialize() calls configure() through
 *  Beagle::Evolver::configureDefaultAlgorithm() when the factory concept
 *  `Algorithm` names this class (`AlgoGenerational`). That happens before any
 *  configuration file is read: a file with its own `<BootStrapSet>` or
 *  `<MainLoopSet>` replaces the corresponding set. The operators' parameters are
 *  registered afterwards, with the evolver's.
 *
 *  \sa Beagle::EC::GenerationalOp, Beagle::EC::AlgoSequential,
 *      Beagle::EC::AlgoSteadyState, Beagle::Evolver
 */
class AlgoGenerational : public Beagle::Algorithm
{

public:

	//! AlgoGenerational allocator type.
	typedef Beagle::AllocatorT<AlgoGenerational, Beagle::Algorithm::Alloc> Alloc;
	//! AlgoGenerational handle type.
	typedef Beagle::PointerT<AlgoGenerational, Beagle::Algorithm::Handle> Handle;
	//! AlgoGenerational bag type.
	typedef Beagle::ContainerT<AlgoGenerational, Beagle::Algorithm::Bag> Bag;

	AlgoGenerational();
	//! Destructor.
	virtual ~AlgoGenerational()
	{ }

	virtual void configure(Beagle::Evolver& ioEvolver, Beagle::System& ioSystem);
};

}

}

#endif // Beagle_EC_AlgoGenerational_hpp
