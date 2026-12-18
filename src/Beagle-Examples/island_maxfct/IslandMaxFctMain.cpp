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
 *  \file   island_maxfct/IslandMaxFctMain.cpp
 *  \brief  Main routine of the island model example on the function maximization problem.
 *
 *  Defines the IslandMaxFct group, the per-island state IslandRun, and the
 *  functions that evolve the islands in threads or MPI processes.
 */

/*!
 *  \defgroup IslandMaxFct Island Model Example
 *  \brief Island model (island_maxfct): the maxfct problem on three islands that exchange individuals.
 *
 *  The problem, the representation and the evaluation operator are those of
 *  the maxfct example (MaxFctEvalOp, compiled from the maxfct sources): a
 *  function of five variables decoded from 125-bit strings. Three populations,
 *  the islands `island1`, `island2` and `island3`, evolve it at the same
 *  time and send each other some of their individuals (migration) in a ring:
 *  \verbatim
 *    island1 ---> island2 ---> island3
 *       ^                         |
 *       +-------------------------+
 *  \endverbatim
 *  The example shows how to build an island model with the Island library:
 *  one Beagle::System per island, a communications component that attaches
 *  the System to a network under the island's name, and migration and
 *  termination operators placed in each island's configuration file.
 *
 *  \par How the program is built
 *  By default the islands are threads of one process. The main routine
 *  creates one Beagle::Island::LocalNetwork, then, for each island, a System
 *  with Beagle::BitStr::Package (125 bits), Beagle::Island::Package and
 *  MaxFctEvalOp, to which it adds a Beagle::Island::CommunicationsLocal named
 *  after the island and attached to the network. Every System is built before
 *  the first thread starts, since the operators check at initialization that
 *  the islands they send to are on the network. Each thread then runs a
 *  Beagle::Evolver on its island with `-OBconf=island_maxfct-island<n>.conf`
 *  followed by the command-line arguments. With `-mpi` (built with the CMake
 *  option `BEAGLE_MPI` only), each island is one MPI process instead, island
 *  \e n on rank \e n - 1, with a Beagle::Island::CommunicationsMPI that maps
 *  the island names to ranks; the configuration files are the same.
 *
 *  \par Configuration
 *  The three files hold the maxfct generational algorithm (one-point
 *  crossover 0.3, bit-flip mutation 0.1, reproduction 0.6, tournament
 *  selection), followed, at each generation, by the migration and
 *  termination operators of the Island library:
 *  -# Island-TransportSendOp sends emigrants to the next island of the ring;
 *  -# Island-CommunicationsOp collects the messages that have arrived;
 *  -# Island-TransportReceiveOp takes the immigrants of the previous island
 *     and puts them in the deme in place of some individuals;
 *  -# MaxFctEvalOp evaluates the immigrants, which have no valid fitness;
 *  -# after `TermMaxGenOp`, Island-TermReceiveOp stops the island when
 *     another island has stopped, and Island-TermSendOp tells the next
 *     island that this one stops.
 *  Migration is synchronous by default (`ec.transport.sync`): each island
 *  sends, then waits for its predecessor's message of the same generation, so
 *  that a seeded run is reproducible; the send must therefore come before the
 *  receive. The files differ by their neighbours, their seed
 *  (`ec.rand.seed` 1, 2 and 3), their log file and milestone prefix, and the
 *  console log level: only island1 writes to the console.
 *
 *  \par Failures
 *  An island that ends on an exception must not look like an island that
 *  stopped normally. In a threaded run, evolveIsland() aborts the network
 *  (Beagle::Island::LocalNetwork::abort()), so that the other islands stop
 *  with an exception instead of waiting; the System stays alive in its
 *  IslandRun until then, so that the island does not detach from the network
 *  first. In an MPI run, the transport sends a normal goodbye to the other
 *  islands when its System is destroyed, including after a failure, and the
 *  neighbours would stop as if the run had ended; evolveIslandMPI() therefore
 *  calls MPI_Abort() before the System is destroyed, which stops every
 *  process.
 */

#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"
#include "Beagle/Island.hpp"
// The evaluation operator is the one of the maxfct example.
#include "../maxfct/MaxFctEvalOp.hpp"

// -mpi mode: built with the CMake option BEAGLE_MPI (library Beagle::IslandMPI).
#ifdef ISLAND_MAXFCT_MPI
#include "Beagle/IslandMPI.hpp"
#include <mpi.h>
#endif

#include <atomic>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace Beagle;

/*!
 *  \brief An island of the program: its name, command line and System.
 *  \ingroup IslandMaxFct
 *
 *  The System is built, with its Communications component (which attaches the island to the
 *  network), before any island starts: the operators check at initialization that the islands
 *  they talk to exist. It is kept here, outside the island's thread and its exception
 *  handler, so that an island that fails does not detach from the network (which its
 *  neighbours would read as a clean stop) before the network is aborted.
 */
struct IslandRun
{
	std::string              mName;                  //!< Name of the island, its address on the network.
	std::vector<std::string> mArgs;     //!< Command line of the island, program name first.
	System::Handle           mSystem;             //!< System of the island.
	std::atomic<bool>        mFailed;          //!< Set if the island ends on an exception.
	bool                     mThrow;                        //!< Make the island fail (test of the failure path).
	//! Constructs an island that has not failed and is not asked to fail.
	IslandRun() :
		mFailed(false),
		mThrow(false)
	{ }
};


/*!
 *  \brief Evolves one island, in the calling thread (threaded mode).
 *  \param inNetwork Network shared by the islands; aborted if the island fails.
 *  \param ioIsland Island to evolve; its System must be built and attached to
 *    \p inNetwork. Its failure flag is set if it ends on an exception.
 *  \ingroup IslandMaxFct
 *
 *  Initializes a new Beagle::Evolver with the island's command line, throws a
 *  std::runtime_error if the island was asked to fail (`-fail`), and evolves
 *  a new Beagle::Vivarium. An exception ends the island only: it is written to
 *  the standard error, prefixed by the island's name, and the network is
 *  aborted, so that the other islands stop with an exception instead of
 *  waiting for this one.
 */
static void evolveIsland(Island::LocalNetwork::Handle inNetwork, IslandRun& ioIsland)
{
	try {
		std::vector<char*> lArgv;
		for(unsigned int i = 0; i < ioIsland.mArgs.size(); ++i) lArgv.push_back(&ioIsland.mArgs[i][0]);
		Evolver::Handle lEvolver = new Evolver;
		lEvolver->initialize(ioIsland.mSystem, int(lArgv.size()), lArgv.data());
		if(ioIsland.mThrow) throw std::runtime_error("island " + ioIsland.mName + " asked to fail (-fail)");
		Vivarium::Handle lVivarium = new Vivarium;
		lEvolver->evolve(lVivarium, ioIsland.mSystem);
	} catch(Exception& inException) {
		ioIsland.mFailed = true;
		inNetwork->abort();
		std::cerr << "Island " << ioIsland.mName << ":" << std::endl;
		inException.explain(std::cerr);
	} catch(std::exception& inException) {
		ioIsland.mFailed = true;
		inNetwork->abort();
		std::cerr << "Island " << ioIsland.mName << ", standard exception caught:" << std::endl
		          << inException.what() << std::endl
		          << std::flush;
	} catch(...) {
		ioIsland.mFailed = true;
		inNetwork->abort();
		std::cerr << "Island " << ioIsland.mName << ", unknown exception caught!" << std::endl
		          << std::flush;
	}
}


#ifdef ISLAND_MAXFCT_MPI
/*!
 *  \brief Evolves the island of this MPI process (`-mpi` mode).
 *  \param ioIslands The islands of the program, with their command lines; island i+1 runs
 *    on rank i, and its System is built here.
 *  \param inNumberOfBits Length of the bit strings.
 *  \return 0 if the island ended normally, 1 if the number of processes is not the number
 *    of islands (rank 0 then prints the expected `mpiexec -n` count).
 *  \ingroup IslandMaxFct
 *
 *  MPI is initialized by the caller. The island runs in the calling thread, the only one
 *  that calls MPI, so MPI_Init is enough. The System gets the same packages and evaluation
 *  operator as in threaded mode and a Beagle::Island::CommunicationsMPI that maps each
 *  island name to its rank. If the island fails, the error is printed and MPI_Abort stops
 *  every process, before the System is destroyed: destroying it would send the other
 *  islands a normal goodbye, and they would stop as if the run had ended. After a normal
 *  end, the System is released here, which closes the transport before the caller's
 *  MPI_Finalize.
 */
static int evolveIslandMPI(std::vector<IslandRun>& ioIslands, unsigned int inNumberOfBits)
{
	int lRank = 0, lSize = 0;
	MPI_Comm_rank(MPI_COMM_WORLD, &lRank);
	MPI_Comm_size(MPI_COMM_WORLD, &lSize);
	if(lSize != int(ioIslands.size())) {
		if(lRank == 0) {
			std::cerr << "island_maxfct -mpi needs " << ioIslands.size() << " MPI processes (one per island), "
			          << "it has " << lSize << ": run it with mpiexec -n " << ioIslands.size() << std::endl;
		}
		return 1;
	}
	IslandRun& lIsland = ioIslands[(unsigned int)lRank];
	try {
		lIsland.mSystem = new System;
		lIsland.mSystem->addPackage(new BitStr::Package(inNumberOfBits));
		lIsland.mSystem->addPackage(new Island::Package);
		lIsland.mSystem->setEvaluationOp("MaxFctEvalOp", new MaxFctEvalOp::Alloc);
		Island::CommunicationsMPI::Handle lComms = new Island::CommunicationsMPI;
		for(unsigned int i = 0; i < ioIslands.size(); ++i) lComms->addAddress(ioIslands[i].mName, int(i));
		lIsland.mSystem->addComponent(lComms);

		std::vector<char*> lArgv;
		for(unsigned int i = 0; i < lIsland.mArgs.size(); ++i) lArgv.push_back(&lIsland.mArgs[i][0]);
		Evolver::Handle lEvolver = new Evolver;
		lEvolver->initialize(lIsland.mSystem, int(lArgv.size()), lArgv.data());
		if(lIsland.mThrow) throw std::runtime_error("island " + lIsland.mName + " asked to fail (-fail)");
		Vivarium::Handle lVivarium = new Vivarium;
		lEvolver->evolve(lVivarium, lIsland.mSystem);
	} catch(Exception& inException) {
		std::cerr << "Island " << lIsland.mName << " (MPI rank " << lRank << "):" << std::endl;
		inException.explain(std::cerr);
		std::cerr << std::flush;
		MPI_Abort(MPI_COMM_WORLD, 1);
	} catch(std::exception& inException) {
		std::cerr << "Island " << lIsland.mName << " (MPI rank " << lRank << "), standard exception caught:"
		          << std::endl
		          << inException.what() << std::endl
		          << std::flush;
		MPI_Abort(MPI_COMM_WORLD, 1);
	} catch(...) {
		std::cerr << "Island " << lIsland.mName << " (MPI rank " << lRank << "), unknown exception caught!"
		          << std::endl
		          << std::flush;
		MPI_Abort(MPI_COMM_WORLD, 1);
	}
	// Destroying the System closes the transport (CommunicationsMPI::close(): goodbye to the
	// other islands, then their messages are taken until theirs arrive), before MPI_Finalize.
	lIsland.mSystem = NULL;
	return 0;
}
#endif


/*!
 *  \brief Main routine of island_maxfct: evolves three islands in threads or MPI processes.
 *  \param argc Number of arguments on the command line.
 *  \param argv Arguments on the command line (see below).
 *  \return 0 if every island ended normally; 1 if an island ended on an exception, an
 *    option is invalid, or `-mpi` is given to a build without MPI. In `-mpi` mode, each
 *    process returns the result of evolveIslandMPI().
 *  \ingroup IslandMaxFct
 *
 *  Each island's command line is the program name, then
 *  `-OBconf=<dir>island_maxfct-island<n>.conf`, where `<dir>` is the directory part of
 *  `argv[0]` (empty when the program is run without a path), then the arguments of the
 *  program's command line, in order. The options of this program are translated:
 *  | Option | Effect |
 *  |---|---|
 *  | `-prefix=<name>` | Each island gets `-OBms.write.prefix=<name>-island<n>` and `-OBlg.file.name=<name>-island<n>.log` (an `-OBms.write.prefix` would give all three the same files). |
 *  | `-restart-island<n>=<file>` | Island \e n gets `-OBrestart=<file>`. |
 *  | `-only-island<n>=<argument>` | Island \e n alone gets `<argument>`, for example `-only-island1=-OBec.term.maxgen=2` to make island1 stop first. |
 *  | `-async` | Every island gets `-OBec.transport.sync=0`: asynchronous migration, where an island takes whatever has arrived. |
 *  | `-fail=island<n>` | Island \e n throws once initialized, to test that the others stop. |
 *  | `-mpi` | One island per MPI process (built with `BEAGLE_MPI` only): `mpiexec -n 3 island_maxfct -mpi`. |
 *  Every other argument goes to the three islands. An unknown island name in an option
 *  throws a std::runtime_error, reported before any island starts. `-OBec.rand.seed` would
 *  give the three islands the same seed; the configuration files set one each.
 *
 *  In threaded mode, the routine builds the three Systems (see the IslandMaxFct group),
 *  attaches them to one Beagle::Island::LocalNetwork, starts one std::thread per island
 *  with evolveIsland(), and waits for all of them. In `-mpi` mode, it initializes MPI,
 *  calls evolveIslandMPI() and finalizes MPI.
 */
int main(int argc, char** argv)
{
	bool lUseMPI = false;
	for(int i = 1; i < argc; ++i) {
		if(std::string(argv[i]) == "-mpi") lUseMPI = true;
	}
#ifdef ISLAND_MAXFCT_MPI
	if(lUseMPI) MPI_Init(&argc, &argv);
#else
	if(lUseMPI) {
		std::cerr << "island_maxfct was built without MPI (CMake option BEAGLE_MPI): -mpi is not available" << std::endl;
		return 1;
	}
#endif
	try {
		// Directory of the configuration files, from argv[0].
		std::string            lProgramName = argv[0];
		std::string::size_type lSlashPos = lProgramName.find_last_of("/\\");
		std::string            lDirectory;
		if(lSlashPos != std::string::npos) lDirectory.assign(lProgramName, 0, lSlashPos + 1);

		const unsigned int           lNumberOfIslands = 3;
		const unsigned int           lNumberOfBits = 125;
		Island::LocalNetwork::Handle lNetwork = new Island::LocalNetwork;
		std::vector<IslandRun>       lIslands(lNumberOfIslands);
		for(unsigned int i = 0; i < lNumberOfIslands; ++i) {
			IslandRun&        lIsland = lIslands[i];
			const std::string lNumber = std::to_string(i + 1);
			lIsland.mName = "island" + lNumber;
			lIsland.mArgs.push_back(lProgramName);
			lIsland.mArgs.push_back("-OBconf=" + lDirectory + "island_maxfct-island" + lNumber + ".conf");
		}

		for(int i = 1; i < argc; ++i) {
			const std::string lArg = argv[i];
			const std::string lPrefix = "-prefix=";
			const std::string lRestart = "-restart-";
			const std::string lFail = "-fail=";
			const std::string lOnly = "-only-";
			if(lArg.compare(0, lPrefix.size(), lPrefix) == 0) {
				const std::string lName = lArg.substr(lPrefix.size());
				for(unsigned int j = 0; j < lNumberOfIslands; ++j) {
					lIslands[j].mArgs.push_back("-OBms.write.prefix=" + lName + "-" + lIslands[j].mName);
					lIslands[j].mArgs.push_back("-OBlg.file.name=" + lName + "-" + lIslands[j].mName + ".log");
				}
			} else if(lArg.compare(0, lRestart.size(), lRestart) == 0) {
				const std::string::size_type lEqual = lArg.find('=');
				const std::string            lTarget = lArg.substr(lRestart.size(),
				                                                   lEqual == std::string::npos ? std::string::npos
				                                                                               : lEqual - lRestart.size());
				bool                         lFound = false;
				for(unsigned int j = 0; j < lNumberOfIslands; ++j) {
					if(lIslands[j].mName != lTarget) continue;
					lFound = true;
					lIslands[j].mArgs.push_back("-OBrestart=" + (lEqual == std::string::npos ? std::string() : lArg.substr(lEqual + 1)));
				}
				if(!lFound) throw std::runtime_error("unknown island in option '" + lArg + "'");
			} else if(lArg.compare(0, lOnly.size(), lOnly) == 0) {
				const std::string::size_type lEqual = lArg.find('=');
				if(lEqual == std::string::npos) throw std::runtime_error("option '" + lArg + "' needs =<argument>");
				const std::string lTarget = lArg.substr(lOnly.size(), lEqual - lOnly.size());
				bool              lFound = false;
				for(unsigned int j = 0; j < lNumberOfIslands; ++j) {
					if(lIslands[j].mName != lTarget) continue;
					lFound = true;
					lIslands[j].mArgs.push_back(lArg.substr(lEqual + 1));
				}
				if(!lFound) throw std::runtime_error("unknown island in option '" + lArg + "'");
			} else if(lArg.compare(0, lFail.size(), lFail) == 0) {
				bool lFound = false;
				for(unsigned int j = 0; j < lNumberOfIslands; ++j) {
					if(lIslands[j].mName == lArg.substr(lFail.size())) {
						lIslands[j].mThrow = true;
						lFound = true;
					}
				}
				if(!lFound) throw std::runtime_error("unknown island in option '" + lArg + "'");
			} else if(lArg == "-mpi") {
				// Handled above.
			} else if(lArg == "-async") {
				for(unsigned int j = 0; j < lNumberOfIslands; ++j) lIslands[j].mArgs.push_back("-OBec.transport.sync=0");
			} else {
				for(unsigned int j = 0; j < lNumberOfIslands; ++j) lIslands[j].mArgs.push_back(lArg);
			}
		}

#ifdef ISLAND_MAXFCT_MPI
		if(lUseMPI) {
			const int lResult = evolveIslandMPI(lIslands, lNumberOfBits);
			MPI_Finalize();
			return lResult;
		}
#endif

		// Every island is built and attached before the first thread starts.
		for(unsigned int i = 0; i < lNumberOfIslands; ++i) {
			IslandRun& lIsland = lIslands[i];
			lIsland.mSystem = new System;
			lIsland.mSystem->addPackage(new BitStr::Package(lNumberOfBits));
			lIsland.mSystem->addPackage(new Island::Package);
			lIsland.mSystem->setEvaluationOp("MaxFctEvalOp", new MaxFctEvalOp::Alloc);
			lIsland.mSystem->addComponent(new Island::CommunicationsLocal(lNetwork, lIsland.mName));
		}

		std::vector<std::thread> lThreads;
		for(unsigned int i = 0; i < lNumberOfIslands; ++i) {
			lThreads.push_back(std::thread(evolveIsland, lNetwork, std::ref(lIslands[i])));
		}
		for(unsigned int i = 0; i < lThreads.size(); ++i) lThreads[i].join();
		for(unsigned int i = 0; i < lNumberOfIslands; ++i) {
			if(lIslands[i].mFailed) return 1;
		}
		return 0;
	} catch(Exception& inException) {
		inException.explain(std::cerr);
	} catch(std::exception& inException) {
		std::cerr << "Standard exception caught:" << std::endl
		          << std::flush;
		std::cerr << inException.what() << std::endl
		          << std::flush;
	}
#ifdef ISLAND_MAXFCT_MPI
	// An error before the islands start (a bad option): every process gets it.
	if(lUseMPI) MPI_Finalize();
#endif
	return 1;
}
