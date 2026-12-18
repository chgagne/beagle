/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2026 by Christian Gagne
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
 *  \file   Beagle-Examples/onemax_api/OneMaxApiMain.cpp
 *  \brief  OneMax set up entirely through API calls, without configuration file.
 *  \ingroup OneMaxApi
 *
 *  Holds the whole onemax_api program: the parameter values, the operator sets
 *  and the main routine, and the description of the example (group OneMaxApi).
 */

/*!
 *  \defgroup OneMaxApi OneMax API Example
 *  \brief OneMax through the API (onemax_api): Open BEAGLE set up in code, without
 *    configuration file.
 *
 *  The onemax example takes its algorithm and parameters from a configuration file
 *  (onemax-generational.conf). This program builds the same genetic algorithm in code:
 *  parameter values in the Register, the operators of the Evolver, then the run and its
 *  result read from the Vivarium. Command-line arguments `-OB<key>=<value>` still override
 *  the values set here (for example `-OBec.term.maxgen=10` or `-OBec.rand.seed=7`).
 *
 *  The order of the calls in main() matters, because Beagle::Evolver::initialize()
 *  registers the parameters, applies the defaults and reads the command line in
 *  one go:
 *  1. build the Beagle::System and add the package and the evaluation operator;
 *  2. set the parameter defaults (setParameters()), before initialize();
 *  3. remove the factory's `Algorithm` concept, so that initialize() does not
 *     replace the operator sets with the package's default algorithm;
 *  4. fill the bootstrap and main-loop sets (buildOperators());
 *  5. call initialize(), then Beagle::Evolver::evolve();
 *  6. read the result from the vivarium's hall-of-fame.
 *
 *  initialize() still reads a `beagle.conf` found in the current directory; the
 *  example's build directory has none. Unlike onemax-generational.conf, the
 *  operator sets hold no `MilestoneWriteOp`, so the run writes no milestone.
 */

#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"
// The evaluation operator (count the ones of the bit string) is the one of the onemax example.
#include "../onemax/OneMaxEvalOp.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace Beagle;

/*!
 *  \brief Sets the parameter values of the run in the Register.
 *  \param ioSystem Evolutionary system holding the Register.
 *
 *  A parameter is registered by the operator or component that uses it, during
 *  Evolver::initialize, with a default value. setEntryDefaultValue replaces that default
 *  and must be called before the registration (it throws otherwise); the command line,
 *  parsed after it, can still change the value. The object given must have the type the
 *  operator registers (shown by `-OBhelp`): UIntArray for `ec.pop.size`, Double for an
 *  operator probability. A default given as text only, as for `ec.rand.seed`, is read
 *  by the type the key is registered with.
 */
static void setParameters(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Register& lRegister = ioSystem.getRegister();
	// One deme of 100 individuals.
	lRegister.setEntryDefaultValue("ec.pop.size", new UIntArray(1, 100), "100");
	// Stop after 200 generations if the optimum has not been found before.
	lRegister.setEntryDefaultValue("ec.term.maxgen", new UInt(200), "200");
	// Seed of the random number generator, so that every run gives the same result.
	// A sequential build has one seed (ULong); an OpenMP build (BEAGLE_OMP_MODE STATIC or
	// DYNAMIC) has a list of seeds (ULongArray), from which each thread derives its own.
	// Given as text, the default is read by the type the key is registered with.
	lRegister.setEntryDefaultValue("ec.rand.seed", "1");
	// Breeding: each new individual comes from crossover, mutation or reproduction (a copy),
	// chosen with these relative probabilities.
	lRegister.setEntryDefaultValue("bitstr.cx1p.prob", new Double(0.3), "0.3");
	lRegister.setEntryDefaultValue("bitstr.mutflip.indpb", new Double(0.1), "0.1");
	lRegister.setEntryDefaultValue("ec.repro.prob", new Double(0.6), "0.6");
	// Probability that the mutation flips each bit of the individual it mutates.
	lRegister.setEntryDefaultValue("bitstr.mutflip.bitpb", new Float(0.1f), "0.1");
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Builds the operator sets of the evolver: a generational genetic algorithm.
 *  \param ioEvolver Evolver whose bootstrap and main-loop sets are filled.
 *
 *  The bootstrap set runs once, on generation 0; the main-loop set runs on every later
 *  generation. Without a milestone operator, the run writes no milestone file.
 *
 *  A breeder tree is made of Beagle::BreederNode objects linked by setFirstChild() (the
 *  operator's input) and setNextSibling() (the next input of the same parent, or the
 *  next alternative under the root). This is the tree that the `<GenerationalOp>`
 *  element of onemax-generational.conf describes in XML.
 */
static void buildOperators(Evolver& ioEvolver)
{
	Beagle_StackTraceBeginM();
	const float lOptimum = 50.0f;  // fitness of the bit string of 50 ones

	// Bootstrap: random initial population, evaluation, statistics, termination tests.
	Operator::Bag& lBootStrap = ioEvolver.getBootStrapSet();
	lBootStrap.push_back(new BitStr::InitUniformOp);
	lBootStrap.push_back(new OneMaxEvalOp);
	lBootStrap.push_back(new EC::StatsCalcFitnessSimpleOp);
	lBootStrap.push_back(new EC::TermMaxGenOp);
	lBootStrap.push_back(new EC::TermMaxFitnessOp(lOptimum));

	// Main loop. GenerationalOp replaces the population by a new one, each new individual
	// coming from one of the branches of a breeder tree:
	//   evaluation <- one-point crossover <- two tournament selections
	//   evaluation <- bit-flip mutation <- one tournament selection
	//   tournament selection (reproduction)
	// A branch is drawn according to the probabilities set in setParameters.
	BreederNode::Handle lCrossoverSelect1 = new BreederNode(new EC::SelectTournamentOp);
	BreederNode::Handle lCrossoverSelect2 = new BreederNode(new EC::SelectTournamentOp);
	lCrossoverSelect1->setNextSibling(lCrossoverSelect2);
	BreederNode::Handle lCrossover = new BreederNode(new BitStr::CrossoverOnePointOp);
	lCrossover->setFirstChild(lCrossoverSelect1);
	BreederNode::Handle lCrossoverBranch = new BreederNode(new OneMaxEvalOp);
	lCrossoverBranch->setFirstChild(lCrossover);

	BreederNode::Handle lMutation = new BreederNode(new BitStr::MutationFlipBitOp);
	lMutation->setFirstChild(new BreederNode(new EC::SelectTournamentOp));
	BreederNode::Handle lMutationBranch = new BreederNode(new OneMaxEvalOp);
	lMutationBranch->setFirstChild(lMutation);

	BreederNode::Handle lReproductionBranch = new BreederNode(new EC::SelectTournamentOp);

	lCrossoverBranch->setNextSibling(lMutationBranch);
	lMutationBranch->setNextSibling(lReproductionBranch);
	EC::GenerationalOp::Handle lGenerational = new EC::GenerationalOp;
	lGenerational->setRootNode(lCrossoverBranch);

	Operator::Bag& lMainLoop = ioEvolver.getMainLoopSet();
	lMainLoop.push_back(lGenerational);
	lMainLoop.push_back(new EC::StatsCalcFitnessSimpleOp);
	lMainLoop.push_back(new EC::TermMaxGenOp);
	lMainLoop.push_back(new EC::TermMaxFitnessOp(lOptimum));
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Sets up the OneMax run through API calls, runs it and prints the best
 *    individual.
 *  \param argc Number of arguments on the command line.
 *  \param argv Arguments on the command line: `-OB<key>=<value>` options.
 *  \return 0 after printing the result; 1 if the vivarium's hall-of-fame is empty
 *    (`ec.hof.vivasize` 0) or after a standard exception. An Open BEAGLE exception
 *    is written to the standard error and aborts the program
 *    (Beagle::Exception::terminate()).
 *  \ingroup OneMaxApi
 *
 *  The steps and their order are given in the group description (OneMaxApi). The
 *  result is copied out of the inner block, so that it is printed after the System,
 *  and with it the console log, is destroyed.
 */
int main(int argc, char** argv)
{
	try {
		std::string  lBestBits;          // best individual, as a string of 0 and 1
		double       lBestFitness = 0.0;      // its fitness, the number of ones
		unsigned int lBestGeneration = 0; // generation where it entered the hall of fame
		{
			// The System holds what the run shares: the Register of parameters, the Factory
			// of types, the Logger and the random number generator.
			System::Handle lSystem = new System;
			// The bit string package: 50-bit individuals and the operators that act on them.
			lSystem->addPackage(new BitStr::Package(50));
			lSystem->setEvaluationOp("OneMaxEvalOp", new OneMaxEvalOp::Alloc);
			setParameters(*lSystem);

			// Without an "Algorithm" in the Factory, Evolver::initialize keeps the operator
			// sets built here (otherwise it replaces them with those of the package's
			// default algorithm).
			lSystem->getFactory().removeConcept("Algorithm");
			Evolver::Handle lEvolver = new Evolver;
			buildOperators(*lEvolver);
			// Register the parameters, read the command line, initialize the operators.
			lEvolver->initialize(lSystem, argc, argv);

			// Run the evolution.
			Vivarium::Handle lVivarium = new Vivarium;
			lEvolver->evolve(lVivarium, lSystem);

			// The evaluation operator keeps the best individual of the run in the hall of
			// fame of the vivarium (ec.hof.vivasize individuals, default 1).
			HallOfFame::Handle lHallOfFame = lVivarium->getHallOfFame();
			if((lHallOfFame == NULL) || (lHallOfFame->size() == 0)) {
				std::cerr << "The hall of fame of the vivarium is empty (is ec.hof.vivasize 0?)."
				          << std::endl;
				return 1;
			}
			lHallOfFame->sort();  // best first
			const HallOfFame::Entry&  lBest = (*lHallOfFame)[0];
			BitStr::BitString::Handle lBits =
				castHandleT<BitStr::BitString>((*lBest.mIndividual)[0]);
			for(unsigned int i = 0; i < lBits->size(); ++i) lBestBits += ((*lBits)[i] ? '1' : '0');
			lBestFitness = castHandleT<EC::FitnessSimple>(lBest.mIndividual->getFitness())->getValue();
			lBestGeneration = lBest.mGeneration;
		}
		// The System and its Logger are gone: the console log is closed, print the result.
		std::cout << "Best individual (found at generation " << lBestGeneration << "): "
		          << lBestBits << std::endl;
		std::cout << "Fitness: " << lBestFitness << " ones out of " << lBestBits.size() << std::endl;
	} catch(Exception& inException) {
		inException.terminate(std::cerr);
	} catch(std::exception& inException) {
		std::cerr << "Standard exception caught:" << std::endl
		          << std::flush;
		std::cerr << inException.what() << std::endl
		          << std::flush;
		return 1;
	}
	return 0;
}
