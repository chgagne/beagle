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
 *  \file   Beagle/Coev.hpp
 *  \brief  File to include to import all the co-evolution specific classes.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Includes the Core, EC and GP umbrella headers and every header of the Coev
 *  module, and defines the documentation group COEVF.
 */

/*!
 *  \defgroup COEVF Co-evolution Framework
 *  \brief Several populations, each in its own thread, evaluated together.
 *
 *  In a co-evolution the fitness of an individual depends on individuals of
 *  other populations: GP expressions against training sets in the example
 *  coev_symbreg, two populations of prisoners' dilemma strategies against each
 *  other in ipd. Each population is an ordinary Open BEAGLE evolution, with its
 *  own System, configuration file, evaluation operator, vivarium and evolver,
 *  built as in the main function of a mono-population evolution, and run by its
 *  own std::thread. The populations evolve independently and meet at two
 *  points of each generation: the co-evolutionary evaluation
 *  (Beagle::Coev::EvaluationOp) and, with Beagle::Coev::TermBroadcastOp, the
 *  termination check. Both meetings go through one Beagle::Coev::Exchange,
 *  created by the program and shared by all the populations.
 *
 *  \par Setting up a co-evolution
 *  The program creates the Exchange with its trigger, the number of evaluation
 *  sets that start an evaluation (the total number of sets that all the
 *  populations add in one generation), and adds the same handle to the System
 *  of every population before the evolver is initialized:
 *  \code
 *  Coev::Exchange::Handle lExchange = new Coev::Exchange(2);
 *  // In each population's thread:
 *  System::Handle lSystem = new System;
 *  lSystem->addPackage(new Coev::Package);
 *  lSystem->addComponent(lExchange);
 *  lSystem->setEvaluationOp("MyEvalOp", new MyEvalOp::Alloc);
 *  Evolver::Handle lEvolver = new Evolver;
 *  lEvolver->initialize(lSystem, argc, argv);
 *  Vivarium::Handle lVivarium = new Vivarium;
 *  lEvolver->evolve(lVivarium, lSystem);
 *  lExchange->abort();  // releases the others if this population ends first
 *  \endcode
 *  Each population's configuration puts its evaluation operator (a subclass of
 *  Coev::EvaluationOp) where a plain evaluation operator would be, and
 *  `Coev-TermBroadcastOp` after its other termination operators, in both the
 *  bootstrap and the main-loop sets. A population has one deme: the operators
 *  check at init that `ec.pop.size` has a single entry
 *  (Coev::Exchange::checkOneDeme).
 *
 *  \par One generation
 *  When the evaluation operator of a population runs, it calls the
 *  user-defined Coev::EvaluationOp::makeSets with the deme. makeSets groups
 *  individuals into evaluation sets (Coev::EvaluationOp::EvalSet: a bag of
 *  individuals, their context and an ID) and gives each one to
 *  Coev::EvaluationOp::addSet. The exchange collects the sets; the call that
 *  brings the number of pending sets to the trigger sorts them by ID (stable
 *  sort) and calls the user-defined Coev::EvaluationOp::evaluateSets of its own
 *  operator, in its own thread, with all the sets. evaluateSets computes the
 *  fitnesses and gives each one to its individual with
 *  Coev::EvaluationOp::assignFitness. A blocking addSet returns only once its
 *  set is evaluated, so the last addSet of makeSets must be blocking: the
 *  population then waits, its deme untouched, while another thread may be
 *  writing its fitnesses. After the evaluation, each population goes on with
 *  its own operators until Coev::TermBroadcastOp, where every population waits
 *  for the others and all stop if any reached its termination criterion.
 *
 *  For example, in coev_symbreg (trigger 4), one generation runs as follows
 *  (the arrival order of the two threads varies; the result does not):
 *  \verbatim
 *  symgp thread                         trainset thread
 *  ------------                         ---------------
 *  addSet(ID 0: whole deme, no block)   addSet(ID 3: best of last gen, no block)
 *  addSet(ID 1: best of last gen) waits addSet(ID 2: whole deme)  -> 4th set:
 *                                         sort by ID [0, 1, 2, 3]
 *                                         evaluateSets(sets) in this thread
 *  <- released                          <- returns
 *  statistics, TermMaxGenOp             statistics, TermMaxGenOp
 *  TermBroadcastOp waits ............... TermBroadcastOp -> both get the result
 *  \endverbatim
 *  Since the population that adds the last set evaluates every set, the
 *  evaluateSets of every population's operator must handle the sets of all of
 *  them (in coev_symbreg both operators derive from one class, CoSymEvalOp).
 *  Give each population distinct set IDs: evaluateSets finds the sets by ID,
 *  and with equal IDs the order would depend on thread timing, and seeded runs
 *  would not repeat.
 *
 *  \par Errors and the end of a run
 *  If evaluateSets throws, or a population calls Coev::Exchange::abort(), every
 *  thread waiting in the exchange, and every later call to it, throws a
 *  Beagle::RunTimeException, so that no population waits forever for one that
 *  has stopped. The examples call abort() when a population ends, normally or
 *  on an exception.
 *
 *  \par Milestones and restarts
 *  The Exchange writes an empty element (`<Coev-Exchange/>`) in each
 *  population's milestone, and a System reading such a milestone must have an
 *  Exchange added. A population is restarted from its own milestone; restart
 *  every population of the co-evolution, from milestones of the same
 *  generation, so that they stay in step.
 *
 *  Several co-evolutions can run in one process, each with its own Exchange.
 */

/*!
 *  \namespace Beagle::Coev
 *  \brief     Namespace of the co-evolution classes.
 *  \ingroup COEVF
 */

#ifndef Beagle_Coev_hpp
#define Beagle_Coev_hpp


// Beagle generic components

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/GP.hpp"

// Co-evolution classes

#include "Beagle/Coev/EvaluationOp.hpp"
#include "Beagle/Coev/Exchange.hpp"
#include "Beagle/Coev/GPEvaluationOp.hpp"
#include "Beagle/Coev/Package.hpp"
#include "Beagle/Coev/TermBroadcastOp.hpp"

#endif // Beagle_Coev_hpp
