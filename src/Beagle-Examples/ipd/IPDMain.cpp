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
 *  \file   ipd/IPDMain.cpp
 *  \brief  Main routine of the iterated prisoner's dilemma example.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Coev.hpp"
#include "Beagle/BitStr.hpp"
#include "IPDEvalOp.hpp"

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
 *  \param inSetID ID of the evaluation sets of the population (0 or 1), given to its IPDEvalOp allocator.
 *  \param inExchange Exchange shared by the populations; added to the System as a component.
 *  \param inArgs Command line of this population, program name first; copied, since
 *    Beagle::Evolver::initialize() takes non-const `char*` arguments.
 *  \param inName Name of the population, for the error messages.
 *  \param outFailed Set to true if the population ends on an exception.
 *
 *  Builds the System (Beagle::BitStr::Package for 3 bits, Beagle::Coev::Package,
 *  IPDEvalOp as the evaluation operator, the exchange as a component),
 *  initializes a new Beagle::Evolver with \p inArgs and evolves a new
 *  Beagle::Vivarium. When the evolution ends, normally or on an exception, the
 *  exchange is aborted (Beagle::Coev::Exchange::abort()): a population still
 *  waiting for the other then stops with an exception instead of waiting
 *  forever. The exception is written to the standard error, prefixed by
 *  \p inName; it ends this population only, not the program.
 */
static void evolvePopulation(unsigned int             inSetID,
                             Coev::Exchange::Handle   inExchange,
                             std::vector<std::string> inArgs,
                             const std::string&       inName,
                             std::atomic<bool>&       outFailed)
{
	try {
		// 1. Set encoding, that is a bitstring of 3 bits
		const unsigned int lNumberOfBits = 3;
		// 2. Build the system, with the bit string package and the evaluation operator.
		System::Handle lSystem = new System;
		lSystem->addPackage(new BitStr::Package(lNumberOfBits));
		lSystem->addPackage(new Coev::Package);
		lSystem->setEvaluationOp("IPDEvalOp", new IPDEvalOp::Alloc(inSetID));
		lSystem->addComponent(inExchange);
		// 3. Initialize the evolver by reading the configuration file and the arguments.
		std::vector<char*> lArgv;
		for(unsigned int i = 0; i < inArgs.size(); ++i) lArgv.push_back(&inArgs[i][0]);
		Evolver::Handle lEvolver = new Evolver;
		lEvolver->initialize(lSystem, int(lArgv.size()), lArgv.data());
		// 4. Evolve vivarium.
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
 *  \brief Main routine of ipd: evolves the two populations in two threads.
 *  \param argc Number of arguments on the command line.
 *  \param argv Arguments on the command line (see below).
 *  \return 0 if both populations ended normally, 1 if either ended on an
 *    exception or if a standard exception reached the main thread.
 *  \ingroup IPD
 *
 *  Builds a command line for each population: the program name,
 *  `-OBconf=<dir>ipd-thread1.conf` or `-OBconf=<dir>ipd-thread2.conf`, where
 *  `<dir>` is the directory part of `argv[0]` (empty when the program is run
 *  without a path), then the arguments of the program's command line, in
 *  order. Three arguments are translated:
 *  | Argument | First population | Second population |
 *  |---|---|---|
 *  | `-prefix=<name>` | `-OBms.write.prefix=<name>-thread1`, `-OBlg.file.name=<name>-thread1.log` | `-OBms.write.prefix=<name>-thread2`, `-OBlg.file.name=<name>-thread2.log` |
 *  | `-restart-thread1=<file>` | `-OBrestart=<file>` | (none) |
 *  | `-restart-thread2=<file>` | (none) | `-OBrestart=<file>` |
 *  Every other argument goes to both populations, so an `-OBec.rand.seed`,
 *  `-OBms.write.prefix` or `-OBlg.file.name` would give both the same seed or
 *  file; the configuration files set them, and `-prefix` renames both files.
 *
 *  It then creates one Beagle::Coev::Exchange with a trigger of 2 (one set per
 *  population per round), starts one std::thread per population with
 *  evolvePopulation() (set IDs 0 and 1), and waits for both, writing progress
 *  messages to the standard output.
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
		lArgs1.push_back("-OBconf=" + lDirectory + "ipd-thread1.conf");
		lArgs2.push_back("-OBconf=" + lDirectory + "ipd-thread2.conf");
		const std::string lPrefix = "-prefix=";
		const std::string lRestart1 = "-restart-thread1=";
		const std::string lRestart2 = "-restart-thread2=";
		for(int i = 1; i < argc; ++i) {
			const std::string lArg = argv[i];
			if(lArg.compare(0, lPrefix.size(), lPrefix) == 0) {
				const std::string lName = lArg.substr(lPrefix.size());
				lArgs1.push_back("-OBms.write.prefix=" + lName + "-thread1");
				lArgs1.push_back("-OBlg.file.name=" + lName + "-thread1.log");
				lArgs2.push_back("-OBms.write.prefix=" + lName + "-thread2");
				lArgs2.push_back("-OBlg.file.name=" + lName + "-thread2.log");
			} else if(lArg.compare(0, lRestart1.size(), lRestart1) == 0) {
				lArgs1.push_back("-OBrestart=" + lArg.substr(lRestart1.size()));
			} else if(lArg.compare(0, lRestart2.size(), lRestart2) == 0) {
				lArgs2.push_back("-OBrestart=" + lArg.substr(lRestart2.size()));
			} else {
				lArgs1.push_back(lArg);
				lArgs2.push_back(lArg);
			}
		}

		// One exchange shared by the two populations: 2 sets (1 per population) start an evaluation.
		// The count of populations (2) lets them share the cores in an OpenMP build (Beagle::ConcurrentSystemsHint).
		Coev::Exchange::Handle lExchange = new Coev::Exchange(2, 2);
		std::atomic<bool>      lFailed1(false);
		std::atomic<bool>      lFailed2(false);
		std::cout << "Starting the two threads for co-evolution with configuration files \""
		          << lDirectory << "ipd-thread1.conf\" and \"" << lDirectory << "ipd-thread2.conf\""
		          << std::endl
		          << std::flush;
		std::thread lThread1(evolvePopulation, 0u, lExchange, lArgs1,
		                     std::string("thread1"), std::ref(lFailed1));
		std::thread lThread2(evolvePopulation, 1u, lExchange, lArgs2,
		                     std::string("thread2"), std::ref(lFailed2));
		std::cout << "Waiting for the threads to finish" << std::endl
		          << std::flush;
		lThread1.join();
		lThread2.join();
		std::cout << "Threads finished, exiting" << std::endl
		          << std::flush;
		return (lFailed1 || lFailed2) ? 1 : 0;
	} catch(std::exception& inException) {
		std::cerr << "Standard exception caught:" << std::endl
		          << std::flush;
		std::cerr << inException.what() << std::endl
		          << std::flush;
		return 1;
	}
}
