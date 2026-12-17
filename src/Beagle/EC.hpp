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
 *  \file   Beagle/EC.hpp
 *  \brief  File to include to import the generic EC library.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Includes Beagle/Core.hpp and every header of the EC library (target
 *  `Beagle::EC`), that is every class of the namespace Beagle::EC.
 */

/*!
 *  \namespace Beagle::EC
 *  \brief     Classes of the generic EC library: representation-independent
 *             operators, algorithms and fitness types.
 *  \ingroup EC
 */

/*!
 *  \defgroup EC Generic EC library
 *  \brief Representation-independent operators, algorithms and fitness types.
 *
 *  The EC library (namespace Beagle::EC, header Beagle/EC.hpp, CMake target
 *  `Beagle::EC`) holds everything an evolutionary algorithm needs that does not
 *  depend on the genotype: selection, the generic parts of variation, replacement
 *  strategies, evaluation helpers, statistics, termination criteria, migration
 *  between demes, milestones, and the single-valued fitness types. The
 *  representation libraries (BitStr, IntVec, FltVec, ES, SAES, CMA, GP, LinGP)
 *  build on it: they supply the genotype, its initialization and its variation
 *  operators, often as instances of the templates of this library
 *  (Beagle::EC::CrossoverOnePointOpT, Beagle::EC::CrossoverTwoPointsOpT,
 *  Beagle::EC::CrossoverUniformOpT).
 *
 *  \par Two ways to write an evolutionary loop
 *  A Beagle::Evolver applies its bootstrap set once (generation 0) and then its
 *  main-loop set at every generation, deme after deme. Its operators can be
 *  arranged in two ways:
 *  - **A sequence of deme operators.** Each operator transforms the whole deme in
 *    turn: a selection operator replaces the deme by selected copies, a crossover
 *    operator mates pairs in place, a mutation operator mutates individuals in
 *    place, an evaluation operator evaluates the individuals whose fitness is
 *    invalid. This is what Beagle::EC::AlgoSequential builds.
 *  - **A replacement strategy with a breeder tree.** A
 *    Beagle::ReplacementStrategyOp (Beagle::EC::GenerationalOp,
 *    Beagle::EC::SteadyStateOp, Beagle::EC::MuCommaLambdaOp,
 *    Beagle::EC::MuPlusLambdaOp, Beagle::EC::OneCommaLambdaAdaptedOp,
 *    Beagle::EC::HierarchicalFairCompetitionOp) produces each new individual by
 *    calling breed() on one of its child breeder operators, chosen at random in
 *    proportion to their breeding probabilities. A breeder pulls its parents from
 *    its own children, down to the selection operators at the leaves, so the
 *    tree reads from the leaves up: select, vary, evaluate.
 *    Beagle::EC::AlgoGenerational and Beagle::EC::AlgoSteadyState build such trees.
 *
 *  \par
 *  The variation operators (Beagle::EC::CrossoverOp, Beagle::EC::MutationOp,
 *  Beagle::EC::RecombinationOp) and the selection operators
 *  (Beagle::EC::SelectionOp and its subclasses) work in both arrangements: each
 *  implements operate() for the first and breed() for the second.
 *
 *  \par Factory names and default concepts
 *  Beagle::EC::Package adds every class of the library to the factory, under its
 *  full name (`Beagle::EC::GenerationalOp`) and its short name (`GenerationalOp`),
 *  which configuration files use. It also sets the default concepts: `Fitness` is
 *  Beagle::EC::FitnessSimple, `SelectionOp` is Beagle::EC::SelectTournamentOp,
 *  `StatsCalculateOp` is Beagle::EC::StatsCalcFitnessSimpleOp, `TerminationOp`
 *  is Beagle::EC::TermMaxGenOp, `MigrationOp` is Beagle::EC::MigrationRingOp,
 *  `MigrationBuffer` is Beagle::EC::MigrationBuffer, and `Algorithm`, the
 *  algorithm an evolver starts from when no configuration file gives one, is
 *  Beagle::EC::AlgoSequential. A representation package added after it sets the
 *  concepts that depend on the genotype (initialization, crossover, mutation)
 *  and may replace some of these.
 */


#ifndef Beagle_EC_hpp
#define Beagle_EC_hpp

// Include Core library
#include "Beagle/Core.hpp"

// Generic EC library headers
#include "Beagle/EC/AdaptBreedingProbaOp.hpp"
#include "Beagle/EC/AlgoGenerational.hpp"
#include "Beagle/EC/AlgoSequential.hpp"
#include "Beagle/EC/AlgoSteadyState.hpp"
#include "Beagle/EC/CrossoverOp.hpp"
#include "Beagle/EC/CrossoverOnePointOpT.hpp"
#include "Beagle/EC/CrossoverTwoPointsOpT.hpp"
#include "Beagle/EC/CrossoverUniformOpT.hpp"
#include "Beagle/EC/DecimateOp.hpp"
#include "Beagle/EC/EvaluationMultipleOp.hpp"
#include "Beagle/EC/FitnessSimple.hpp"
#include "Beagle/EC/FitnessSimpleMin.hpp"
#include "Beagle/EC/GenerationalOp.hpp"
#include "Beagle/EC/HierarchicalFairCompetitionOp.hpp"
#include "Beagle/EC/HistoryFlushOp.hpp"
#include "Beagle/EC/HistoryMarkOp.hpp"
#include "Beagle/EC/IfThenElseOp.hpp"
#include "Beagle/EC/IndividualSizeFrequencyStatsOp.hpp"
#include "Beagle/EC/InitializationOp.hpp"
#include "Beagle/EC/InvalidateFitnessOp.hpp"
#include "Beagle/EC/MigrationBuffer.hpp"
#include "Beagle/EC/MigrationOp.hpp"
#include "Beagle/EC/MigrationGridOp.hpp"
#include "Beagle/EC/MigrationMapOp.hpp"
#include "Beagle/EC/MigrationRingOp.hpp"
#include "Beagle/EC/MilestoneWriteOp.hpp"
#include "Beagle/EC/MuCommaLambdaOp.hpp"
#include "Beagle/EC/MuPlusLambdaOp.hpp"
#include "Beagle/EC/MutationOp.hpp"
#include "Beagle/EC/OneCommaLambdaAdaptedOp.hpp"
#include "Beagle/EC/OversizeOp.hpp"
#include "Beagle/EC/Package.hpp"
#include "Beagle/EC/RandomShuffleDemeOp.hpp"
#include "Beagle/EC/RecombinationOp.hpp"
#include "Beagle/EC/RegisterReadOp.hpp"
#include "Beagle/EC/SelectionOp.hpp"
#include "Beagle/EC/SelectBestOp.hpp"
#include "Beagle/EC/SelectFirstOp.hpp"
#include "Beagle/EC/SelectParsimonyTournOp.hpp"
#include "Beagle/EC/SelectRandomOp.hpp"
#include "Beagle/EC/SelectRouletteOp.hpp"
#include "Beagle/EC/SelectTournamentOp.hpp"
#include "Beagle/EC/SelectWorstOp.hpp"
#include "Beagle/EC/SelectWorstTournOp.hpp"
#include "Beagle/EC/StatsCalculateOp.hpp"
#include "Beagle/EC/StatsCalcFitnessSimpleOp.hpp"
#include "Beagle/EC/SteadyStateOp.hpp"
#include "Beagle/EC/TerminationOp.hpp"
#include "Beagle/EC/TermMaxEvalsOp.hpp"
#include "Beagle/EC/TermMaxFitnessOp.hpp"
#include "Beagle/EC/TermMaxGenOp.hpp"
#include "Beagle/EC/TermMinFitnessOp.hpp"

#endif // Beagle_EC_hpp
