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
 *  \file   coev_symbreg/CoevSymbregMain.cpp
 *  \brief  Main routine of the co-evolutionary symbolic regression example.
 *  \author Jiachuan Wang
 *  \author Christian Gagne
 */

#include "Beagle/Coev.hpp"
#include "Beagle/FltVec.hpp"
#include "CoSymEvalOp.hpp"
#include "TrainSetEvalOp.hpp"
#include "SymGPEvalOp.hpp"

#include <atomic>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace Beagle;

/*!
 *  \brief Evolves one population of the co-evolution, in the calling thread.
 *  \param inBuild Builds the System of the population, with its packages and evaluation operator.
 *  \param inExchange Exchange shared by the populations; added to the System as a component.
 *  \param inArgs Command line of this population, program name first; copied, since
 *    Beagle::Evolver::initialize() takes non-const `char*` arguments.
 *  \param inName Name of the population, for the error messages.
 *  \param outFailed Set to true if the population ends on an exception.
 *
 *  Builds the System, adds the exchange, initializes a new Beagle::Evolver
 *  with \p inArgs and evolves a new Beagle::Vivarium. When the evolution
 *  ends, normally or on an exception, the exchange is aborted
 *  (Beagle::Coev::Exchange::abort()): a population still waiting for the other
 *  then stops with an exception instead of waiting forever. The exception is
 *  written to the standard error, prefixed by \p inName; it ends this
 *  population only, not the program.
 */
static void evolvePopulation(System::Handle (*inBuild)(),
                             Coev::Exchange::Handle   inExchange,
                             std::vector<std::string> inArgs,
                             const std::string&       inName,
                             std::atomic<bool>&       outFailed)
{
	try {
		System::Handle lSystem = inBuild();
		lSystem->addComponent(inExchange);
		std::vector<char*> lArgv;
		for(unsigned int i = 0; i < inArgs.size(); ++i) lArgv.push_back(&inArgs[i][0]);
		Evolver::Handle lEvolver = new Evolver;
		lEvolver->initialize(lSystem, int(lArgv.size()), lArgv.data());
		Vivarium::Handle lVivarium = new Vivarium;
		lEvolver->evolve(lVivarium, lSystem);
		// A population that ends releases the others: a misconfigured run (for example one
		// configuration without Coev-TermBroadcastOp) ends with an error instead of hanging.
		inExchange->abort();
	} catch(Exception& inException) {
		outFailed = true;
		inExchange->abort();
		std::cerr << "Population " << inName << ":" << std::endl;
		inException.explain(std::cerr);
	} catch(std::exception& inException) {
		outFailed = true;
		inExchange->abort();
		std::cerr << "Population " << inName << ", standard exception caught:" << std::endl
		          << inException.what() << std::endl
		          << std::flush;
	} catch(...) {
		outFailed = true;
		inExchange->abort();
		std::cerr << "Population " << inName << ", unknown exception caught!" << std::endl
		          << std::flush;
	}
}


/*!
 *  \brief Builds the System of the population of expressions.
 *  \return System with Beagle::GP::PackageBase, Beagle::Coev::Package and
 *    SymGPEvalOp as the evaluation operator.
 *
 *  The primitive set holds Beagle::GP::Add, Subtract, Multiply, Divide
 *  (protected), the variable `X` (a Beagle::GP::TokenT of Double, set by
 *  CoSymEvalOp before each run) and Beagle::GP::EphemeralDouble. The
 *  `Fitness` concept is set to `FitnessSimpleMin`, since expressions minimize
 *  their error.
 */
static System::Handle buildSymGPSystem()
{
	GP::PrimitiveSet::Handle lSet = new GP::PrimitiveSet;
	lSet->insert(new GP::Add);
	lSet->insert(new GP::Subtract);
	lSet->insert(new GP::Multiply);
	lSet->insert(new GP::Divide);
	lSet->insert(new GP::TokenT<Double>("X"));
	lSet->insert(new GP::EphemeralDouble);
	System::Handle lSystem = new System;
	lSystem->addPackage(new GP::PackageBase(lSet));
	lSystem->addPackage(new Coev::Package);
	// Expressions minimize the RMS error.
	lSystem->getFactory().setConcept("Fitness", "FitnessSimpleMin");
	lSystem->setEvaluationOp("SymGPEvalOp", new SymGPEvalOp::Alloc);
	return lSystem;
}


/*!
 *  \brief Builds the System of the population of training sets.
 *  \return System with Beagle::FltVec::Package (vectors of 20 values),
 *    Beagle::Coev::Package and TrainSetEvalOp as the evaluation operator.
 */
static System::Handle buildTrainSetSystem()
{
	const unsigned int lVectorSize = 20;
	System::Handle     lSystem = new System;
	lSystem->addPackage(new FltVec::Package(lVectorSize));
	lSystem->addPackage(new Coev::Package);
	lSystem->setEvaluationOp("TrainSetEvalOp", new TrainSetEvalOp::Alloc);
	return lSystem;
}


/*!
 *  \brief Main routine of coev_symbreg: evolves the two populations in two threads.
 *  \param argc Number of arguments on the command line.
 *  \param argv Arguments on the command line (see below).
 *  \return 0 if both populations ended normally, 1 if either ended on an
 *    exception or if a standard exception reached the main thread.
 *  \ingroup CoSym
 *
 *  Builds a command line for each population: the program name,
 *  `-OBconf=<dir>symgp-thread.conf` or `-OBconf=<dir>trainset-thread.conf`,
 *  where `<dir>` is the directory part of `argv[0]` (empty when the program is
 *  run without a path), then the arguments of the program's command line, in
 *  order. Three arguments are translated for one population or both:
 *  | Argument | Expressions | Training sets |
 *  |---|---|---|
 *  | `-prefix=<name>` | `-OBms.write.prefix=<name>-symgp`, `-OBlg.file.name=<name>-symgp.log` | `-OBms.write.prefix=<name>-trainset`, `-OBlg.file.name=<name>-trainset.log` |
 *  | `-restart-symgp=<file>` | `-OBrestart=<file>` | (none) |
 *  | `-restart-trainset=<file>` | (none) | `-OBrestart=<file>` |
 *  Every other argument goes to both populations, so a register option such as
 *  `-OBec.term.maxgen=3` applies to both; an `-OBec.rand.seed`,
 *  `-OBms.write.prefix` or `-OBlg.file.name` would give both the same seed or
 *  file, which is why the configuration files set them and `-prefix` exists.
 *
 *  It then creates one Beagle::Coev::Exchange with a trigger of 4 (two sets
 *  per population per round, see the CoSym group), starts one std::thread per
 *  population with evolvePopulation(), and waits for both.
 */
int main(int argc, char** argv)
{
	try {
		// Deduce the directory of the configuration files from argv[0].
		std::string            lProgramName = argv[0];
		std::string::size_type lSlashPos = lProgramName.find_last_of("/\\");
		std::string            lDirectory;
		if(lSlashPos != std::string::npos) lDirectory.assign(lProgramName, 0, lSlashPos + 1);

		// Command-line of each population: program name, configuration file, then the arguments.
		std::vector<std::string> lArgs1(1, lProgramName);
		std::vector<std::string> lArgs2(1, lProgramName);
		lArgs1.push_back("-OBconf=" + lDirectory + "symgp-thread.conf");
		lArgs2.push_back("-OBconf=" + lDirectory + "trainset-thread.conf");
		const std::string lPrefix = "-prefix=";
		const std::string lRestart1 = "-restart-symgp=";
		const std::string lRestart2 = "-restart-trainset=";
		for(int i = 1; i < argc; ++i) {
			const std::string lArg = argv[i];
			if(lArg.compare(0, lPrefix.size(), lPrefix) == 0) {
				const std::string lName = lArg.substr(lPrefix.size());
				lArgs1.push_back("-OBms.write.prefix=" + lName + "-symgp");
				lArgs1.push_back("-OBlg.file.name=" + lName + "-symgp.log");
				lArgs2.push_back("-OBms.write.prefix=" + lName + "-trainset");
				lArgs2.push_back("-OBlg.file.name=" + lName + "-trainset.log");
			} else if(lArg.compare(0, lRestart1.size(), lRestart1) == 0) {
				lArgs1.push_back("-OBrestart=" + lArg.substr(lRestart1.size()));
			} else if(lArg.compare(0, lRestart2.size(), lRestart2) == 0) {
				lArgs2.push_back("-OBrestart=" + lArg.substr(lRestart2.size()));
			} else {
				lArgs1.push_back(lArg);
				lArgs2.push_back(lArg);
			}
		}

		// One exchange shared by the two populations: 4 sets (2 per population) start an evaluation.
		// The count of populations (2) lets them share the cores in an OpenMP build (Beagle::ConcurrentSystemsHint).
		Coev::Exchange::Handle lExchange = new Coev::Exchange(4, 2);
		std::atomic<bool>      lFailed1(false);
		std::atomic<bool>      lFailed2(false);
		std::thread            lThread1(evolvePopulation, buildSymGPSystem, lExchange, lArgs1,
		                                std::string("symgp"), std::ref(lFailed1));
		std::thread            lThread2(evolvePopulation, buildTrainSetSystem, lExchange, lArgs2,
		                                std::string("trainset"), std::ref(lFailed2));
		lThread1.join();
		lThread2.join();
		return (lFailed1 || lFailed2) ? 1 : 0;
	} catch(std::exception& inException) {
		std::cerr << "Standard exception caught:" << std::endl
		          << std::flush;
		std::cerr << inException.what() << std::endl
		          << std::flush;
		return 1;
	}
}
