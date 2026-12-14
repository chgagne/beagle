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
 *  \file   IslandMaxFctMain.cpp
 *  \brief  Main routine of the island model applied to the function maximisation problem.
 *  \ingroup IslandMaxFct
 */

#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"
#include "Beagle/Island.hpp"
// The evaluation operator is the one of the maxfct example.
#include "../maxfct/MaxFctEvalOp.hpp"

#include <atomic>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace Beagle;

/*!
 *  \brief An island of the program: its name, command line and System.
 *
 *  The System is built, with its Communications component (which attaches the island to the
 *  network), before any island starts: the operators check at initialization that the islands
 *  they talk to exist. It is kept here, outside the island's thread and its exception
 *  handler, so that an island that fails does not detach from the network (which its
 *  neighbours would read as a clean stop) before the network is aborted.
 */
struct IslandRun {
  std::string mName;                  //!< Name of the island, its address on the network.
  std::vector<std::string> mArgs;     //!< Command line of the island, program name first.
  System::Handle mSystem;             //!< System of the island.
  std::atomic<bool> mFailed;          //!< Set if the island ends on an exception.
  bool mThrow;                        //!< Make the island fail (test of the failure path).
  IslandRun() : mFailed(false), mThrow(false) {}
};


/*!
 *  \brief Evolve one island.
 *  \param inNetwork Network shared by the islands.
 *  \param ioIsland Island to evolve.
 *
 *  An exception ends the island only: it is reported and the network is aborted, so that the
 *  other islands stop with an exception instead of waiting for this one.
 */
static void evolveIsland(Island::LocalNetwork::Handle inNetwork, IslandRun& ioIsland)
{
  try {
    std::vector<char*> lArgv;
    for(unsigned int i=0; i<ioIsland.mArgs.size(); ++i) lArgv.push_back(&ioIsland.mArgs[i][0]);
    Evolver::Handle lEvolver = new Evolver;
    lEvolver->initialize(ioIsland.mSystem, int(lArgv.size()), lArgv.data());
    if(ioIsland.mThrow) throw std::runtime_error("island "+ioIsland.mName+" asked to fail (-fail)");
    Vivarium::Handle lVivarium = new Vivarium;
    lEvolver->evolve(lVivarium, ioIsland.mSystem);
  }
  catch(Exception& inException) {
    ioIsland.mFailed = true;
    inNetwork->abort();
    std::cerr << "Island " << ioIsland.mName << ":" << std::endl;
    inException.explain(std::cerr);
  }
  catch(std::exception& inException) {
    ioIsland.mFailed = true;
    inNetwork->abort();
    std::cerr << "Island " << ioIsland.mName << ", standard exception caught:" << std::endl
              << inException.what() << std::endl << std::flush;
  }
  catch(...) {
    ioIsland.mFailed = true;
    inNetwork->abort();
    std::cerr << "Island " << ioIsland.mName << ", unknown exception caught!" << std::endl << std::flush;
  }
}


/*!
 *  \brief Main routine for the island model on the function maximisation problem.
 *  \param argc Number of arguments on the command-line.
 *  \param argv Arguments on the command-line.
 *  \return 0 if every island ended normally, 1 otherwise.
 *  \ingroup IslandMaxFct
 *
 *  Three islands, each evolved by its own std::thread with its own System and configuration
 *  file (island_maxfct-island1.conf to -island3.conf), exchange individuals in a ring
 *  (island1 to island2 to island3 to island1) through an in-process Island::LocalNetwork.
 *  The arguments of the command line follow the configuration file (-OBconf=...) and go to
 *  every island. Options for this program only:
 *  -prefix=<name> gives each island the milestone prefix and log file <name>-island1, ... (an
 *  -OBms.write.prefix would give the same one to all);
 *  -restart-island1=<milestone> (and 2, 3) gives its island -OBrestart=<milestone>;
 *  -async makes the migration asynchronous (-OBec.transport.sync=0);
 *  -fail=<island> makes that island throw once initialized (to test that the others stop).
 */
int main(int argc, char** argv)
{
  try {
    // Directory of the configuration files, from argv[0].
    std::string lProgramName = argv[0];
    std::string::size_type lSlashPos = lProgramName.find_last_of("/\\");
    std::string lDirectory;
    if(lSlashPos != std::string::npos) lDirectory.assign(lProgramName, 0, lSlashPos+1);

    const unsigned int lNumberOfIslands = 3;
    const unsigned int lNumberOfBits = 125;
    Island::LocalNetwork::Handle lNetwork = new Island::LocalNetwork;
    std::vector<IslandRun> lIslands(lNumberOfIslands);
    for(unsigned int i=0; i<lNumberOfIslands; ++i) {
      IslandRun& lIsland = lIslands[i];
      const std::string lNumber = std::to_string(i+1);
      lIsland.mName = "island"+lNumber;
      lIsland.mArgs.push_back(lProgramName);
      lIsland.mArgs.push_back("-OBconf="+lDirectory+"island_maxfct-island"+lNumber+".conf");
    }

    for(int i=1; i<argc; ++i) {
      const std::string lArg = argv[i];
      const std::string lPrefix = "-prefix=";
      const std::string lRestart = "-restart-";
      const std::string lFail = "-fail=";
      if(lArg.compare(0, lPrefix.size(), lPrefix) == 0) {
        const std::string lName = lArg.substr(lPrefix.size());
        for(unsigned int j=0; j<lNumberOfIslands; ++j) {
          lIslands[j].mArgs.push_back("-OBms.write.prefix="+lName+"-"+lIslands[j].mName);
          lIslands[j].mArgs.push_back("-OBlg.file.name="+lName+"-"+lIslands[j].mName+".log");
        }
      } else if(lArg.compare(0, lRestart.size(), lRestart) == 0) {
        const std::string::size_type lEqual = lArg.find('=');
        const std::string lTarget = lArg.substr(lRestart.size(),
                                                lEqual == std::string::npos ? std::string::npos
                                                                            : lEqual-lRestart.size());
        bool lFound = false;
        for(unsigned int j=0; j<lNumberOfIslands; ++j) {
          if(lIslands[j].mName != lTarget) continue;
          lFound = true;
          lIslands[j].mArgs.push_back("-OBrestart="+(lEqual == std::string::npos ? std::string() : lArg.substr(lEqual+1)));
        }
        if(!lFound) throw std::runtime_error("unknown island in option '"+lArg+"'");
      } else if(lArg.compare(0, lFail.size(), lFail) == 0) {
        bool lFound = false;
        for(unsigned int j=0; j<lNumberOfIslands; ++j) {
          if(lIslands[j].mName == lArg.substr(lFail.size())) {
            lIslands[j].mThrow = true;
            lFound = true;
          }
        }
        if(!lFound) throw std::runtime_error("unknown island in option '"+lArg+"'");
      } else if(lArg == "-async") {
        for(unsigned int j=0; j<lNumberOfIslands; ++j) lIslands[j].mArgs.push_back("-OBec.transport.sync=0");
      } else {
        for(unsigned int j=0; j<lNumberOfIslands; ++j) lIslands[j].mArgs.push_back(lArg);
      }
    }

    // Every island is built and attached before the first thread starts.
    for(unsigned int i=0; i<lNumberOfIslands; ++i) {
      IslandRun& lIsland = lIslands[i];
      lIsland.mSystem = new System;
      lIsland.mSystem->addPackage(new BitStr::Package(lNumberOfBits));
      lIsland.mSystem->addPackage(new Island::Package);
      lIsland.mSystem->setEvaluationOp("MaxFctEvalOp", new MaxFctEvalOp::Alloc);
      lIsland.mSystem->addComponent(new Island::CommunicationsLocal(lNetwork, lIsland.mName));
    }

    std::vector<std::thread> lThreads;
    for(unsigned int i=0; i<lNumberOfIslands; ++i) {
      lThreads.push_back(std::thread(evolveIsland, lNetwork, std::ref(lIslands[i])));
    }
    for(unsigned int i=0; i<lThreads.size(); ++i) lThreads[i].join();
    for(unsigned int i=0; i<lNumberOfIslands; ++i) {
      if(lIslands[i].mFailed) return 1;
    }
    return 0;
  }
  catch(Exception& inException) {
    inException.explain(std::cerr);
    return 1;
  }
  catch(std::exception& inException) {
    std::cerr << "Standard exception caught:" << std::endl << std::flush;
    std::cerr << inException.what() << std::endl << std::flush;
    return 1;
  }
}
