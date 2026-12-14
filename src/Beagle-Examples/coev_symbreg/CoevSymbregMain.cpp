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
 *  \file   CoevSymbregMain.cpp
 *  \brief  Implementation of the main routine of co-evolutionary symbolic regression.
 *  \author Jiachuan Wang <jiacwang@ecs.umass.edu>
 *  \author Christian Gagne <cgagne@gmail.com>
 *  $Revision: 1.10.2.1 $
 *  $Date: 2007/05/09 01:51:22 $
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
 *  \brief Evolve one population of the co-evolution: build its System, give it the shared
 *    exchange, initialize the evolver and evolve.
 *  \param inBuild Builds the System of the population, with its packages and evaluation operator.
 *  \param inExchange Exchange shared by the populations.
 *  \param inArgs Command-line arguments, the first one being the program name.
 *  \param inName Name of the population, for the error messages.
 *  \param outFailed Set to true if the population ends on an exception.
 *
 *  An exception ends the population only: it is reported, and the exchange is aborted so that
 *  the other populations stop with an exception instead of waiting for this one forever.
 */
static void evolvePopulation(System::Handle (*inBuild)(),
                             Coev::Exchange::Handle inExchange,
                             std::vector<std::string> inArgs,
                             const std::string& inName,
                             std::atomic<bool>& outFailed)
{
  try {
    System::Handle lSystem = inBuild();
    lSystem->addComponent(inExchange);
    std::vector<char*> lArgv;
    for(unsigned int i=0; i<inArgs.size(); ++i) lArgv.push_back(&inArgs[i][0]);
    Evolver::Handle lEvolver = new Evolver;
    lEvolver->initialize(lSystem, int(lArgv.size()), lArgv.data());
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
 *  \brief Build the System of the GP population of symbolic expressions.
 *  \return System with the GP package and the evaluation operator SymGPEvalOp.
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
 *  \brief Build the System of the population of training sets.
 *  \return System with the float vector package (vectors of 20 values) and the evaluation
 *    operator TrainSetEvalOp.
 */
static System::Handle buildTrainSetSystem()
{
  const unsigned int lVectorSize=20;
  System::Handle lSystem = new System;
  lSystem->addPackage(new FltVec::Package(lVectorSize));
  lSystem->addPackage(new Coev::Package);
  lSystem->setEvaluationOp("TrainSetEvalOp", new TrainSetEvalOp::Alloc);
  return lSystem;
}


/*!
 *  \brief Main routine for the co-evolutionary symbolic regression example.
 *  \param argc Number of arguments on the command-line.
 *  \param argv Arguments on the command-line.
 *  \return Return value of the program.
 *  \ingroup CoSym
 *
 *  Each population is evolved by its own std::thread, with its own System and configuration
 *  file. The arguments of the command line follow the population configuration file
 *  (-OBconf=...) and go to both populations. Three options are for this program only:
 *  -prefix=<name> gives each population the milestone prefix and log file
 *  <name>-symgp and <name>-trainset (an -OBms.write.prefix would give the same one to both);
 *  -restart-symgp=<milestone> and -restart-trainset=<milestone> are given to their population
 *  as -OBrestart=<milestone>.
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
    lArgs1.push_back("-OBconf="+lDirectory+"symgp-thread.conf");
    lArgs2.push_back("-OBconf="+lDirectory+"trainset-thread.conf");
    const std::string lPrefix = "-prefix=";
    const std::string lRestart1 = "-restart-symgp=";
    const std::string lRestart2 = "-restart-trainset=";
    for(int i=1; i<argc; ++i) {
      const std::string lArg = argv[i];
      if(lArg.compare(0, lPrefix.size(), lPrefix) == 0) {
        const std::string lName = lArg.substr(lPrefix.size());
        lArgs1.push_back("-OBms.write.prefix="+lName+"-symgp");
        lArgs1.push_back("-OBlg.file.name="+lName+"-symgp.log");
        lArgs2.push_back("-OBms.write.prefix="+lName+"-trainset");
        lArgs2.push_back("-OBlg.file.name="+lName+"-trainset.log");
      } else if(lArg.compare(0, lRestart1.size(), lRestart1) == 0) {
        lArgs1.push_back("-OBrestart="+lArg.substr(lRestart1.size()));
      } else if(lArg.compare(0, lRestart2.size(), lRestart2) == 0) {
        lArgs2.push_back("-OBrestart="+lArg.substr(lRestart2.size()));
      } else {
        lArgs1.push_back(lArg);
        lArgs2.push_back(lArg);
      }
    }

    // One exchange shared by the two populations: 4 sets (2 per population) start an evaluation.
    Coev::Exchange::Handle lExchange = new Coev::Exchange(4);
    std::atomic<bool> lFailed1(false);
    std::atomic<bool> lFailed2(false);
    std::thread lThread1(evolvePopulation, buildSymGPSystem, lExchange, lArgs1,
                         std::string("symgp"), std::ref(lFailed1));
    std::thread lThread2(evolvePopulation, buildTrainSetSystem, lExchange, lArgs2,
                         std::string("trainset"), std::ref(lFailed2));
    lThread1.join();
    lThread2.join();
    return (lFailed1 || lFailed2) ? 1 : 0;
  }
  catch(std::exception& inException) {
    std::cerr << "Standard exception caught:" << std::endl << std::flush;
    std::cerr << inException.what() << std::endl << std::flush;
    return 1;
  }
}
