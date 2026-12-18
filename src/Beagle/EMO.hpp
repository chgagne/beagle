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
 *  \file   Beagle/EMO.hpp
 *  \brief  Umbrella header of the EMO library (multi-objective optimization).
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Includes the Core and EC headers and every header of the EMO library (link
 *  with `Beagle::EMO`). It also defines the namespace Beagle::EMO and the
 *  documentation group of the library.
 */

/*!
 *  \namespace Beagle::EMO
 *  \brief     Evolutionary multi-objective optimization: multi-objective fitnesses,
 *             NSGA-II and NPGA2, Pareto-front hall-of-fame and statistics.
 *  \ingroup MultiObj
 */

/*!
 *  \defgroup MultiObj Multi-objective Evolutionary Algorithms
 *  \brief Multi-objective fitnesses and Pareto-based operators, the `Beagle::EMO` library.
 *
 *  In multi-objective optimization an individual is rated on several objectives
 *  at once, and two individuals are compared by Pareto dominance rather than by
 *  a single value: \e a dominates \e b when \e a is at least as good as \e b on
 *  every objective and strictly better on at least one. The individuals that no
 *  other individual dominates form the Pareto front; a multi-objective
 *  evolutionary algorithm tries to approach the true front and to spread its
 *  individuals along it.
 *
 *  \par The fitness interface
 *  The EMO operators use only four virtual methods of Beagle::Fitness, which the
 *  base class leaves undefined (they throw): Beagle::Fitness::isDominated(),
 *  Beagle::Fitness::getNumberOfObjectives(), Beagle::Fitness::getObjective() and
 *  Beagle::Fitness::getDistance(). Beagle::EMO::FitnessMultiObj implements them
 *  for a vector of objectives that are all maximized, and
 *  Beagle::EMO::FitnessMultiObjMin for objectives that are all minimized. A
 *  problem that mixes both, or that needs another distance, derives its own
 *  fitness class from one of them (or from Beagle::Fitness) and overrides these
 *  methods. The evaluation operator of the problem returns such a fitness; the
 *  knapsack example (`src/Beagle-Examples/knapsack`) maximizes the value of the
 *  items taken and the weight left out with a two-objective FitnessMultiObj.
 *
 *  \par The algorithms
 *  - Beagle::EMO::NSGA2Op, a replacement strategy, keeps the best individuals of
 *    parents and offspring by non-dominated sorting and crowding distance (NSGA-II,
 *    Deb et al. 2002). Beagle::EMO::AlgoNSGA2 builds an evolver around it.
 *  - Beagle::EMO::NPGA2Op, a selection operator applied to the whole deme, runs
 *    Pareto tournaments with niche counts to break ties (NPGA2, Erickson et al.
 *    2001).
 *
 *  Each class documents its departures from the reference.
 *
 *  \par Hall-of-fame and statistics
 *  A Pareto front has no single best individual, so the ordinary
 *  Beagle::HallOfFame, which keeps the best individuals by Beagle::Fitness::isLess(),
 *  does not fit. Beagle::EMO::ParetoFrontHOF keeps instead every non-dominated
 *  individual seen; with it as the `HallOfFame` concept, a hall-of-fame size
 *  greater than 0 (`ec.hof.vivasize`, `ec.hof.demesize`) only switches it on, and
 *  the size itself is ignored. Beagle::EMO::ParetoFrontCalculateOp computes the
 *  front of each deme and of the vivarium when a milestone is about to be
 *  written. Beagle::EMO::StatsCalcFitnessMultiObjOp computes the mean, standard
 *  deviation, maximum and minimum of each objective.
 *
 *  \par Setting up the library
 *  A program adds a Beagle::EMO::PackageMultiObj to its Beagle::System after
 *  the package of its representation (a package added later would override the
 *  concepts it sets). The package registers the EMO classes in
 *  the factory and makes AlgoNSGA2, FitnessMultiObj, ParetoFrontHOF and
 *  StatsCalcFitnessMultiObjOp the defaults of the concepts `Algorithm`,
 *  `Fitness`, `HallOfFame` and `StatsCalculateOp` (see the package for the
 *  details). The configuration file then
 *  chooses the operators, for example:
 *  \code{.xml}
 *  <MainLoopSet>
 *    <NSGA2Op>
 *      <KnapsackEvalOp>
 *        <BitStr-CrossoverOnePointOp><SelectRandomOp/><SelectRandomOp/></BitStr-CrossoverOnePointOp>
 *      </KnapsackEvalOp>
 *      <KnapsackEvalOp>
 *        <BitStr-MutationFlipBitOp><SelectRandomOp/></BitStr-MutationFlipBitOp>
 *      </KnapsackEvalOp>
 *    </NSGA2Op>
 *    <StatsCalcFitnessMultiObjOp/>
 *    <TermMaxGenOp/>
 *    <MilestoneWriteOp/>
 *  </MainLoopSet>
 *  \endcode
 */

#ifndef Beagle_EMO_hpp
#define Beagle_EMO_hpp


// Beagle generic components

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"

// EMO library

#include "Beagle/EMO/AlgoNSGA2.hpp"
#include "Beagle/EMO/FitnessMultiObj.hpp"
#include "Beagle/EMO/FitnessMultiObjMin.hpp"
#include "Beagle/EMO/NPGA2Op.hpp"
#include "Beagle/EMO/NSGA2Op.hpp"
#include "Beagle/EMO/PackageMultiObj.hpp"
#include "Beagle/EMO/ParetoFrontCalculateOp.hpp"
#include "Beagle/EMO/ParetoFrontHOF.hpp"
#include "Beagle/EMO/StatsCalcFitnessMultiObjOp.hpp"

#endif // Beagle_EMO_hpp
