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
 *  \file   Beagle/EMO/AlgoNSGA2.hpp
 *  \brief  Definition of the class AlgoNSGA2.
 *  \author Christian Gagne
 *
 *  Declares Beagle::EMO::AlgoNSGA2, the algorithm that builds an NSGA-II evolver.
 */

#ifndef Beagle_EMO_AlgoNSGA2_hpp
#define Beagle_EMO_AlgoNSGA2_hpp

#include <map>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Algorithm.hpp"


namespace Beagle
{
namespace EMO
{

/*!
 *  \class AlgoNSGA2 Beagle/EMO/AlgoNSGA2.hpp "Beagle/EMO/AlgoNSGA2.hpp"
 *  \brief Algorithm that builds an NSGA-II evolver around Beagle::EMO::NSGA2Op.
 *  \ingroup MultiObj
 *  \ingroup Op
 *
 *  An algorithm (Beagle::Algorithm) fills an evolver's bootstrap and main-loop
 *  sets from the factory concepts, so that a program can evolve without a
 *  configuration file that lists the operators. AlgoNSGA2 is the default
 *  `Algorithm` concept of the EMO library (Beagle::EMO::PackageMultiObj). At each
 *  generation, Beagle::EMO::NSGA2Op breeds offspring from the deme and keeps the
 *  best of parents and offspring by non-dominated sorting and crowding distance.
 *
 *  \par Algorithm
 *  configure() empties the evolver's two operator sets and fills them as follows,
 *  each operator being a new instance of the class the factory associates with
 *  the concept named in parentheses; the others are named directly:
 *  \verbatim
    bootstrap set                     main-loop set
    -------------                     -------------
    (InitializationOp)                NSGA2Op
    (EvaluationOp)                      (EvaluationOp)
    (StatsCalculateOp)                    (CrossoverOp)
    (TerminationOp)                         SelectRandomOp
    MilestoneWriteOp                        SelectRandomOp
                                        (EvaluationOp)
                                          (MutationOp)
                                            SelectRandomOp
                                      (MigrationOp)
                                      (StatsCalculateOp)
                                      (TerminationOp)
                                      MilestoneWriteOp
    \endverbatim
 *  Indentation shows the breeder tree of the NSGA2Op: two branches, crossover
 *  then evaluation, and mutation then evaluation, chosen for each offspring in
 *  proportion to their breeding probabilities (the crossover and mutation
 *  probabilities of the representation's operators). There is no reproduction
 *  branch.
 *
 *  \par
 *  **Departure from NSGA-II.** Deb et al. (2002) choose the parents by binary
 *  tournament on (rank, crowding distance). AlgoNSGA2 puts
 *  Beagle::EC::SelectRandomOp at the leaves, named directly rather than through
 *  the `SelectionOp` concept, so the parents are drawn uniformly from the deme;
 *  the selection pressure comes only from the replacement by NSGA2Op. This was
 *  kept as is in 4.0. A configuration file can give another breeder tree, with
 *  another selection operator, under its own `<NSGA2Op>`.
 *
 *  \par Threading and life cycle
 *  Beagle::Evolver::initialize() calls configure() through
 *  Beagle::Evolver::configureDefaultAlgorithm() when the factory concept
 *  `Algorithm` names this class (`AlgoNSGA2`). That happens before any
 *  configuration file is read: a file with its own `<BootStrapSet>` or
 *  `<MainLoopSet>` replaces the corresponding set. The operators' parameters are
 *  registered afterwards, with the evolver's.
 *
 *  \sa Beagle::EMO::NSGA2Op, Beagle::EC::AlgoGenerational, Beagle::Evolver
 */
class AlgoNSGA2 : public Algorithm
{

public:

	//! AlgoNSGA2 allocator type.
	typedef AllocatorT<AlgoNSGA2, Algorithm::Alloc> Alloc;
	//! AlgoNSGA2 handle type.
	typedef PointerT<AlgoNSGA2, Algorithm::Handle> Handle;
	//! AlgoNSGA2 bag type.
	typedef ContainerT<AlgoNSGA2, Algorithm::Bag> Bag;

	AlgoNSGA2(void);
	//! Destructor.
	virtual ~AlgoNSGA2()
	{ }

	virtual void configure(Evolver& ioEvolver, System& ioSystem);
};

}
}

#endif // Beagle_EMO_AlgoNSGA2_hpp
