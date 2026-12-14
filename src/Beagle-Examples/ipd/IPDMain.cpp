/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2007 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   IPDMain.cpp
 *  \brief  Implementation of the main routine for the iterated prisoner's dilemma problem.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.8.2.1 $
 *  $Date: 2007/05/09 01:51:22 $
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
 *  \brief Evolve one population of the co-evolution: build its System, give it the shared
 *    exchange, initialize the evolver and evolve.
 *  \param inSetID ID of the evaluation sets of the population (0 or 1).
 *  \param inExchange Exchange shared by the populations.
 *  \param inArgs Command-line arguments, the first one being the program name.
 *  \param inName Name of the population, for the error messages.
 *  \param outFailed Set to true if the population ends on an exception.
 *
 *  An exception ends the population only: it is reported, and the exchange is aborted so that
 *  the other populations stop with an exception instead of waiting for this one forever.
 */
static void evolvePopulation(unsigned int inSetID,
                             Coev::Exchange::Handle inExchange,
                             std::vector<std::string> inArgs,
                             const std::string& inName,
                             std::atomic<bool>& outFailed)
{
  try {
    // 1. Set encoding, that is a bitstring of 3 bits
    const unsigned int lNumberOfBits=3;
    // 2. Build the system, with the bit string package and the evaluation operator.
    System::Handle lSystem = new System;
    lSystem->addPackage(new BitStr::Package(lNumberOfBits));
    lSystem->addPackage(new Coev::Package);
    lSystem->setEvaluationOp("IPDEvalOp", new IPDEvalOp::Alloc(inSetID));
    lSystem->addComponent(inExchange);
    // 3. Initialize the evolver by reading the configuration file and the arguments.
    std::vector<char*> lArgv;
    for(unsigned int i=0; i<inArgs.size(); ++i) lArgv.push_back(&inArgs[i][0]);
    Evolver::Handle lEvolver = new Evolver;
    lEvolver->initialize(lSystem, int(lArgv.size()), lArgv.data());
    // 4. Evolve vivarium.
    Vivarium::Handle lVivarium = new Vivarium;
    lEvolver->evolve(lVivarium, lSystem);
    // A population that ends releases the others: a misconfigured run (for example one
    // configuration without Coev-TermBroadcastOp) ends with an error instead of hanging.
    inExchange->abort();
  }
  catch(Exception& inException) {
    outFailed = true;
    inExchange->abort();
    std::cerr << "Population " << inName << ":" << std::endl;
    inException.explain(std::cerr);
  }
  catch(std::exception& inException) {
    outFailed = true;
    inExchange->abort();
    std::cerr << "Population " << inName << ", standard exception caught:" << std::endl
              << inException.what() << std::endl << std::flush;
  }
  catch(...) {
    outFailed = true;
    inExchange->abort();
    std::cerr << "Population " << inName << ", unknown exception caught!" << std::endl << std::flush;
  }
}


/*!
 *  \brief Main routine for the iteration prisoner's dilemma problem.
 *  \param argc Number of arguments on the command-line.
 *  \param argv Arguments on the command-line.
 *  \return Return value of the program.
 *  \ingroup IPD
 *
 *  Each population is evolved by its own std::thread, with its own System and configuration
 *  file. The arguments of the command line follow the population configuration file
 *  (-OBconf=...) and go to both populations. Three options are for this program only:
 *  -prefix=<name> gives each population the milestone prefix and log file
 *  <name>-thread1 and <name>-thread2 (an -OBms.write.prefix would give the same one to both);
 *  -restart-thread1=<milestone> and -restart-thread2=<milestone> are given to their
 *  population as -OBrestart=<milestone>.
 */
int main(int argc, char** argv)
{
  try {
    // Deduce the directory of the configuration files from argv[0].
    std::string lProgramName = argv[0];
    std::string::size_type lSlashPos = lProgramName.find_last_of("/\\");
    std::string lDirectory;
    if(lSlashPos != std::string::npos) lDirectory.assign(lProgramName, 0, lSlashPos+1);

    // Command-line of each population: program name, configuration file, then the arguments.
    std::vector<std::string> lArgs1(1, lProgramName);
    std::vector<std::string> lArgs2(1, lProgramName);
    lArgs1.push_back("-OBconf="+lDirectory+"ipd-thread1.conf");
    lArgs2.push_back("-OBconf="+lDirectory+"ipd-thread2.conf");
    const std::string lPrefix = "-prefix=";
    const std::string lRestart1 = "-restart-thread1=";
    const std::string lRestart2 = "-restart-thread2=";
    for(int i=1; i<argc; ++i) {
      const std::string lArg = argv[i];
      if(lArg.compare(0, lPrefix.size(), lPrefix) == 0) {
        const std::string lName = lArg.substr(lPrefix.size());
        lArgs1.push_back("-OBms.write.prefix="+lName+"-thread1");
        lArgs1.push_back("-OBlg.file.name="+lName+"-thread1.log");
        lArgs2.push_back("-OBms.write.prefix="+lName+"-thread2");
        lArgs2.push_back("-OBlg.file.name="+lName+"-thread2.log");
      } else if(lArg.compare(0, lRestart1.size(), lRestart1) == 0) {
        lArgs1.push_back("-OBrestart="+lArg.substr(lRestart1.size()));
      } else if(lArg.compare(0, lRestart2.size(), lRestart2) == 0) {
        lArgs2.push_back("-OBrestart="+lArg.substr(lRestart2.size()));
      } else {
        lArgs1.push_back(lArg);
        lArgs2.push_back(lArg);
      }
    }

    // One exchange shared by the two populations: 2 sets (1 per population) start an evaluation.
    Coev::Exchange::Handle lExchange = new Coev::Exchange(2);
    std::atomic<bool> lFailed1(false);
    std::atomic<bool> lFailed2(false);
    std::cout << "Starting the two threads for co-evolution with configuration files \""
              << lDirectory << "ipd-thread1.conf\" and \"" << lDirectory << "ipd-thread2.conf\""
              << std::endl << std::flush;
    std::thread lThread1(evolvePopulation, 0u, lExchange, lArgs1,
                         std::string("thread1"), std::ref(lFailed1));
    std::thread lThread2(evolvePopulation, 1u, lExchange, lArgs2,
                         std::string("thread2"), std::ref(lFailed2));
    std::cout << "Waiting for the threads to finish" << std::endl << std::flush;
    lThread1.join();
    lThread2.join();
    std::cout << "Threads finished, exiting" << std::endl << std::flush;
    return (lFailed1 || lFailed2) ? 1 : 0;
  }
  catch(std::exception& inException) {
    std::cerr << "Standard exception caught:" << std::endl << std::flush;
    std::cerr << inException.what() << std::endl << std::flush;
    return 1;
  }
}
