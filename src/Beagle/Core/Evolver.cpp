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
 *  \file   Beagle/Core/Evolver.cpp
 *  \brief  Source code of class Evolver.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"
#include "Beagle/Core/CommandLineTokenizer.hpp"

#include <set>
#include <cstring>
#include <exception>

#ifdef BEAGLE_HAVE_LIBZ
#include "gzstream.h"
#endif // BEAGLE_HAVE_LIBZ

using namespace Beagle;

namespace
{

/*!
 *  \brief Flushes a system's logger when an exception leaves the scope it guards.
 *
 *  The logger keeps messages in its buffers between flushes (`lg.flush.interval`,
 *  see Beagle::LoggerXML); an exception that leaves Evolver::evolve() may end the
 *  program before the logger is destroyed, so the messages logged before the
 *  error are written out here. Nothing is done on a normal return (the end of
 *  the run is logged at level basic, which flushes).
 */
class LogFlushOnException
{
public:
	//! Guards \p ioSystem's logger; counts the exceptions already in flight.
	explicit LogFlushOnException(System& ioSystem) :
		mSystem(ioSystem),
		mUncaught(std::uncaught_exceptions())
	{ }
	//! Flushes the logger if an exception is leaving the guarded scope; never throws.
	~LogFlushOnException()
	{
		if(std::uncaught_exceptions() > mUncaught) {
			try {
				mSystem.getLogger().flush();
			} catch(...) { }
		}
	}
	LogFlushOnException(const LogFlushOnException&) = delete;
	LogFlushOnException& operator=(const LogFlushOnException&) = delete;

private:
	System& mSystem;    //!< System whose logger is flushed.
	int     mUncaught;  //!< std::uncaught_exceptions() at construction.
};

} // namespace


/*!
 *  \brief Constructs an evolver with empty operator sets, for a new run.
 */
Evolver::Evolver(void) :
	mGeneration(0),
	mDemeIndex(0),
	mConfigChanged(false)
{ }

/*!
 *  \brief Fills the operator sets with the factory's default algorithm.
 *  \param ioSystem Evolutionary system; its factory gives the algorithm.
 *
 *  Allocates the Beagle::Algorithm registered as the factory's `Algorithm`
 *  concept and calls its configure(), which sets the bootstrap and main-loop
 *  sets. Without such a concept the sets are left as they are (a message is
 *  logged at the detailed level).
 */
void Evolver::configureDefaultAlgorithm(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Algorithm::Alloc::Handle lAlgoAlloc =
		castHandleT<Algorithm::Alloc>(ioSystem.getFactory().getConceptAllocator("Algorithm"));
	if(lAlgoAlloc == NULL) {
		Beagle_LogDetailedM(
			ioSystem.getLogger(),
			"No default algorithm defined, evolver stay empty");
		return;
	}
	Algorithm::Handle lAlgo = castHandleT<Algorithm>(lAlgoAlloc->allocate());
	Beagle_LogDetailedM(
		ioSystem.getLogger(),
		std::string("Configuring evolver with default algorithm '") +
			ioSystem.getFactory().getConceptTypeName("Algorithm") + "'");
	lAlgo->configure(*this, ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Runs the evolution of a vivarium until a termination operator stops it.
 *  \param ioVivarium Vivarium to evolve; its demes are replaced (new run) or
 *    read from the milestone (restart).
 *  \param ioSystem Evolutionary system, initialized by initialize().
 *
 *  Allocates the evolution context (`Context` concept) with the system,
 *  evolver and vivarium, then runs the main loop described in the class
 *  description. When `ec.test.indi` is not empty, evaluates that individual
 *  (testIndividual()) and returns without evolving.
 *
 *  On a restart, the milestone's position is that of the deme just processed
 *  when it was written: the loop starts at the next deme, or at deme 0 of the
 *  next generation after the last deme. For a milestone written within a
 *  generation, the vivarium's evaluation counters of the context are rebuilt
 *  from the deme statistics (the vivarium statistics in such a milestone are
 *  invalid): the count of the generation is the sum of the `processed` items of
 *  the demes already done in this generation, the total the sum of the deme
 *  `total-processed` items. The vivarium statistics of that generation then
 *  count every evaluation, as in an uninterrupted run.
 *
 *  When an exception leaves this method, the system's logger is flushed
 *  (Beagle::Logger::flush()) before the exception is passed on, so that the
 *  messages logged before the error are written out whatever
 *  `lg.flush.interval`.
 */
void Evolver::evolve(Vivarium::Handle ioVivarium, System::Handle ioSystem)
{
	Beagle_StackTraceBeginM();
	LogFlushOnException lFlushGuard(*ioSystem);

	// Initialize the evolution context.
	Context::Alloc::Handle lContextAlloc =
		castHandleT<Context::Alloc>(ioSystem->getFactory().getConceptAllocator("Context"));
	Context::Handle lEvolContext = castHandleT<Context>(lContextAlloc->allocate());
	lEvolContext->setSystemHandle(ioSystem);
	lEvolContext->setEvolverHandle(this);
	lEvolContext->setVivariumHandle(ioVivarium);
	lEvolContext->setDemeIndex(mDemeIndex);
	lEvolContext->setGeneration(mGeneration);
	lEvolContext->setContinueFlag(true);
	lEvolContext->setTerminationSuccessful(false);

	// Check if an individual as been provided for evaluation
	if(!mTestIndi->getWrappedValue().empty()) {
		testIndividual(ioVivarium, *lEvolContext);
		return;
	}

	logWelcomeMessages(*ioSystem);

	if(mVivariumFileName.empty()) {
		Beagle_LogTraceM(
			ioSystem->getLogger(),
			std::string("Vivarium resized to ") + uint2str(mPopSize->size()) + " demes");
		const Factory&      lFactory = ioSystem->getFactory();
		Deme::Alloc::Handle lDemeAlloc =
			castHandleT<Deme::Alloc>(lFactory.getConceptAllocator("Deme"));
		ioVivarium->clear();
		for(unsigned int i = 0; i < mPopSize->size(); ++i) {
			ioVivarium->push_back(castHandleT<Deme>(lDemeAlloc->allocate()));
		}
	} else {
		Beagle_LogTraceM(
			ioSystem->getLogger(),
			std::string("Reading vivarium from file '") + mVivariumFileName + "'");
		readVivarium(mVivariumFileName, *ioVivarium, *lEvolContext);
		unsigned int lDemeIndex = mDemeIndex + 1;
		unsigned int lGeneration = mGeneration;
		if(lDemeIndex == ioVivarium->size()) {
			++lGeneration;
			lDemeIndex = 0;
		}
		lEvolContext->setDemeIndex(lDemeIndex);
		lEvolContext->setGeneration(lGeneration);
		// A milestone written within a generation: the evaluation counts of the
		// vivarium are kept in the context, not in the milestone (whose vivarium
		// statistics, invalidated by the first deme's evaluation operator, are written
		// empty). They are rebuilt from the deme statistics: the count of the
		// generation is the sum of the counts of the demes already done in it, and the
		// vivarium total is the sum of the deme totals (each evaluation adds one to
		// its deme's total and to the vivarium's). The vivarium statistics of the
		// generation then count every evaluation, as in an uninterrupted run.
		if(lDemeIndex != 0) {
			unsigned int lProcessed = 0, lTotal = 0;
			for(unsigned int i = 0; i < ioVivarium->size(); ++i) {
				Stats::Handle lDemeStats = (*ioVivarium)[i]->getStats();
				if((lDemeStats == NULL) || (lDemeStats->isValid() == false)) continue;
				if(lDemeStats->existItem("total-processed")) {
					lTotal += (unsigned int)lDemeStats->getItem("total-processed");
				}
				if((i < lDemeIndex) && (lDemeStats->getGeneration() == lGeneration) && lDemeStats->existItem("processed")) {
					lProcessed += (unsigned int)lDemeStats->getItem("processed");
				}
			}
			lEvolContext->setProcessedVivarium(lProcessed);
			lEvolContext->setTotalProcessedVivarium(lTotal);
		}
	}

	while(lEvolContext->getContinueFlag()) {
		unsigned int lGeneration = lEvolContext->getGeneration();
		lEvolContext->setSelectionIndex(0);

		Beagle_LogBasicM(
			ioSystem->getLogger(),
			std::string("Evolving generation ") + uint2str(lGeneration));
		if(lGeneration == 0) {
			for(unsigned int i = lEvolContext->getDemeIndex(); i < ioVivarium->size(); i++) {
				lEvolContext->setDemeIndex(i);
				lEvolContext->setDemeHandle((*ioVivarium)[i]);

				Beagle_LogInfoM(
					ioSystem->getLogger(),
					std::string("Applying bootstrap operators to the ") + uint2ordinal(i + 1) +
						std::string(" deme"));
				for(unsigned int j = 0; j < mBootStrapSet.size(); j++) {
					Beagle_LogDetailedM(
						ioSystem->getLogger(),
						std::string("Applying '") + mBootStrapSet[j]->getName() + std::string("'"));
					mBootStrapSet[j]->operate(*(*ioVivarium)[i], *lEvolContext);
					// Check if config changed, log Evolver if it has.
					if(mConfigChanged) {
						Beagle_LogBasicM(
							ioSystem->getLogger(),
							"Evolver configuration changed after applying '" << mBootStrapSet[j]->getName() << "' operator from bootstrap set");
						Beagle_LogDetailedM(ioSystem->getLogger(), (*this));
						mConfigChanged = false;
					}
				}
				if(lEvolContext->getContinueFlag() == false) break;
				if(i != lEvolContext->getDemeIndex()) break;
				if(lGeneration != lEvolContext->getGeneration()) break;
				if(i == (ioVivarium->size() - 1)) {
					lEvolContext->setGeneration(lGeneration + 1);
					lEvolContext->setDemeIndex(0);
				}
			}
		} else {
			for(unsigned int i = lEvolContext->getDemeIndex(); i < ioVivarium->size(); i++) {
				lEvolContext->setDemeIndex(i);
				lEvolContext->setDemeHandle((*ioVivarium)[i]);
				Beagle_LogInfoM(
					ioSystem->getLogger(),
					std::string("Applying main-loop operators to the ") + uint2ordinal(i + 1) +
						std::string(" deme"));
				for(unsigned int j = 0; j < mMainLoopSet.size(); j++) {
					Beagle_LogDetailedM(
						ioSystem->getLogger(),
						std::string("Applying '") + mMainLoopSet[j]->getName() + std::string("'"));
					mMainLoopSet[j]->operate(*(*ioVivarium)[i], *lEvolContext);

					// Check if config changed, log Evolver if it has.
					if(mConfigChanged) {
						Beagle_LogBasicM(
							ioSystem->getLogger(),
							"Evolver configuration changed after applying '" << mMainLoopSet[j]->getName() << "' operator from main-loop set");
						Beagle_LogDetailedM(ioSystem->getLogger(), (*this));
						mConfigChanged = false;
					}
				}
				if(lEvolContext->getContinueFlag() == false) break;
				if(i != lEvolContext->getDemeIndex()) break;
				if(lGeneration != lEvolContext->getGeneration()) break;
				if(i == (ioVivarium->size() - 1)) {
					lEvolContext->setGeneration(lGeneration + 1);
					lEvolContext->setDemeIndex(0);
				}
			}
		}
	}

	// Log hall-of-fames of the population.
	for(unsigned int i = 0; i < ioVivarium->size(); ++i) {
		HallOfFame::Handle lDemeHoF = (*ioVivarium)[i]->getHallOfFame();
		if((lDemeHoF != NULL) && (lDemeHoF->size() > 0)) {
			Beagle_LogInfoM(ioSystem->getLogger(), "Logging hall-of-fame of the " << uint2ordinal(i + 1) << " deme");
			Beagle_LogInfoM(ioSystem->getLogger(), *lDemeHoF);
		}
	}
	HallOfFame::Handle lVivaHoF = ioVivarium->getHallOfFame();
	if((lVivaHoF != NULL) && (lVivaHoF->size() > 0)) {
		Beagle_LogInfoM(
			ioSystem->getLogger(),
			"Logging hall-of-fame of the vivarium");
		Beagle_LogInfoM(ioSystem->getLogger(), *lVivaHoF);
	}

	// Log date, time, and ending message.
	ioSystem->getLogger().logCurrentTime(Logger::eBasic);
	Beagle_LogBasicM(
		ioSystem->getLogger(),
		((lEvolContext->isTerminationSuccessful()) ? ("End of (successful) evolution") : ("End of (unsuccessful) evolution")));

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Configures the evolver and the System from `beagle.conf` and the
 *    command line, then initializes them.
 *  \param ioSystem System of the evolution, with its packages already added.
 *  \param inArgc Number of elements of \p inArgv.
 *  \param inArgv Command line, program name first.
 *
 *  Follows the steps listed in the class description. Errors while reading
 *  `beagle.conf` (including its absence) are written to the log buffer at the
 *  basic level and do not stop the run; errors in the files named on the
 *  command line propagate. Some command-line options end the program
 *  (`help`, `usage`, `dump`, malformed options).
 */
void Evolver::initialize(System::Handle ioSystem, int inArgc, char** inArgv)
{
	Beagle_StackTraceBeginM();

	// replace system components by factory concepts
	ioSystem->replaceComponentsByConcepts();

	// register system component parameters
	ioSystem->registerComponentParams();

	// Configure evolver with default evolutionary algorithm
	configureDefaultAlgorithm(*ioSystem);

	// read default configuration file
	try {
		readFromFile("beagle.conf", *ioSystem);
	} catch(const Exception& lExcept) {
		std::ostringstream lOSS;
		lOSS << "Tried to read Evolver from file 'beagle.conf', got this exception: " << lExcept.what();
		Beagle_AddToLogBufferM(
			ioSystem->getLogger(),
			Beagle::Logger::eBasic,
			lOSS.str());
	}

	// register evolver parameters
	registerParams(*ioSystem);

	// read default configuration file
	try {
		ioSystem->readFromFile("beagle.conf");
	} catch(const Exception& lExcept) {
		std::ostringstream lOSS;
		lOSS << "Tried to read System from file 'beagle.conf', got this exception: " << lExcept.what();
		Beagle_AddToLogBufferM(
			ioSystem->getLogger(),
			Beagle::Logger::eBasic,
			lOSS.str());
	}

	// read configuration file
	parseCommandLine(*ioSystem, inArgc, inArgv);

	// initialize system components
	ioSystem->initComponents();

	// initialize evolver operators
	initOperators(*ioSystem);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Configures the evolver and the System from one file, then
 *    initializes them.
 *  \param ioSystem System of the evolution, with its packages already added.
 *  \param inFilename Configuration file holding an `<Evolver>` and a `<System>`;
 *    when empty, only the default algorithm is used.
 *  \throw Beagle::RunTimeException If the file cannot be opened.
 *
 *  Same steps as the command-line overload, with \p inFilename in place of
 *  `beagle.conf` and no command line; `beagle.conf` is not read, and reading
 *  errors are not caught.
 */
void Evolver::initialize(System::Handle ioSystem, const std::string& inFilename)
{
	Beagle_StackTraceBeginM();

	// replace system components by factory concepts
	ioSystem->replaceComponentsByConcepts();

	// register system component parameters
	ioSystem->registerComponentParams();

	// Configure evolver with default evolutionary algorithm
	configureDefaultAlgorithm(*ioSystem);

	if(inFilename.empty() == false) {
		readFromFile(inFilename, *ioSystem);
	}

	// register evolver parameters
	registerParams(*ioSystem);

	// Reading specified configuration file
	if(inFilename.empty() == false) {
		ioSystem->readFromFile(inFilename);
	}

	// initialize system components
	ioSystem->initComponents();

	// initialize evolver operators
	initOperators(*ioSystem);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes the operators of both sets that are not initialized yet.
 *  \param ioSystem System passed to each operator's init().
 *
 *  Checks first that `ec.pop.size` gives at least one deme and no deme of size
 *  0, before any operator reads it. Then calls init() on each bootstrap
 *  operator, then each main-loop operator, whose initialized flag is not set,
 *  and sets the flag.
 *  \throw Beagle::ValidationException If `ec.pop.size` is empty or holds a 0.
 */
void Evolver::initOperators(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	// A deme of size 0 (or no deme) cannot evolve; operators that read
	// ec.pop.size would report a misleading parameter or fail later.
	if(mPopSize != NULL) {
		Beagle_ValidateParameterM(mPopSize->empty() == false, "ec.pop.size", "it gives no deme");
		for(unsigned int i = 0; i < mPopSize->size(); ++i) {
			Beagle_ValidateParameterM((*mPopSize)[i] > 0,
			                          "ec.pop.size",
			                          std::string("the size of the ") + uint2ordinal(i + 1) + " deme is 0");
		}
	}

	// initializing the bootstrap operator set
	Beagle_LogDetailedM(
		ioSystem.getLogger(),
		"Initializing the bootstrap operator set");
	for(unsigned int i = 0; i < mBootStrapSet.size(); i++) {
		if(mBootStrapSet[i]->isInitialized() == false) {
			Beagle_LogTraceM(
				ioSystem.getLogger(),
				std::string("Initializing '") + mBootStrapSet[i]->getName() + "'");
			mBootStrapSet[i]->init(ioSystem);
			mBootStrapSet[i]->setInitializedFlag(true);
		}
	}

	// initializing the main-loop operator set
	Beagle_LogDetailedM(
		ioSystem.getLogger(),
		"Initializing the main-loop operator set");
	for(unsigned int i = 0; i < mMainLoopSet.size(); i++) {
		if(mMainLoopSet[i]->isInitialized() == false) {
			Beagle_LogTraceM(
				ioSystem.getLogger(),
				std::string("Initializing '") + mMainLoopSet[i]->getName() + "'");
			mMainLoopSet[i]->init(ioSystem);
			mMainLoopSet[i]->setInitializedFlag(true);
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Logs the start of a run: message and time (basic level), then the
 *    register and the evolver (detailed level).
 *  \param ioSystem Evolutionary system, whose logger and register are used.
 *
 *  Also clears the configuration-changed flag, since the configuration is
 *  logged here.
 */
void Evolver::logWelcomeMessages(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	Beagle_LogBasicM(
		ioSystem.getLogger(),
		"Starting an evolution");

	ioSystem.getLogger().logCurrentTime(Logger::eBasic);
	Beagle_LogDetailedM(ioSystem.getLogger(), ioSystem.getRegister());
	Beagle_LogDetailedM(ioSystem.getLogger(), (*this));

	mConfigChanged = false;

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Applies the `-OB` options of the command line, left to right.
 *  \param ioSystem Evolutionary system, configured by the options.
 *  \param inArgc Number of elements of \p inArgv.
 *  \param inArgv Command line, program name first.
 *  \throw Beagle::IOException If a register value cannot be read; the message
 *    names the key (and the legacy key used, if any).
 *
 *  An argument `-OBname=value` or `-OBname1=value1,name2=value2,...` holds one
 *  or more options; an option without `=` has an empty value. The options are
 *  listed in the class description. The command line is written to the log
 *  buffer at the detailed level. The method exits the program, after printing
 *  the usage to the standard error, on a malformed option, an unknown key, a
 *  key removed in 4.0 or the old `-EC` prefix (status -1), and after `help`,
 *  `usage` or `dump` (status 0). Errors from the files read propagate.
 */
void Evolver::parseCommandLine(System& ioSystem, int inArgc, char** inArgv)
{
	Beagle_StackTraceBeginM();

	// process all command-line arguments
	std::string lCommandLine = inArgv[0];
	for(int i = 1; i < inArgc; ++i) lCommandLine += std::string(" ") + inArgv[i];
	Beagle_AddToLogBufferM(
		ioSystem.getLogger(),
		Beagle::Logger::eDetailed,
		std::string("Parsing command-line: ") + lCommandLine);
	for(int i = 1; i < inArgc; i++) {
		if(memcmp(inArgv[i], "-OB", 3) == 0) {
			// process every -OB argument
			std::string                  lParsedString(inArgv[i] + 3);
			detail::CommandLineTokenizer lTokenizer(lParsedString);
			std::string                  lName, lToken, lValue;
			while(lTokenizer.getNextToken(lName)) {
				// process every option; an option without '=' has an empty value
				lValue.clear();
				if(lTokenizer.getNextToken(lToken)) {
					if(lToken != "=") {
						std::cerr << "Invalid argument format: '" << inArgv[i] << "'" << std::endl;
						showUsage(ioSystem, inArgv[0], std::cerr);
						exit(-1);
					}
					if(lTokenizer.getNextToken(lValue)) {
						if(lValue == "=" || lValue == ",") {
							std::cerr << "Invalid argument format: '" << inArgv[i] << "'" << std::endl;
							showUsage(ioSystem, inArgv[0], std::cerr);
							exit(-1);
						}
					}
					if(lTokenizer.getNextToken(lToken)) {
						if(lToken != ",") {
							std::cerr << "Invalid argument format: '" << inArgv[i] << "'" << std::endl;
							showUsage(ioSystem, inArgv[0], std::cerr);
							exit(-1);
						}
					}
				}
				if(lName == "conf" || lName == "ec.conf.file") {
					if(lName == "ec.conf.file") {
						Beagle_AddToLogBufferM(
							ioSystem.getLogger(),
							Beagle::Logger::eBasic,
							"The register variable 'ec.conf.file' is DEPRECATED, please use 'conf' instead "
							"(the file reread by RegisterReadOp is 'ec.conf.reread.file').");
					}
					// read evolver configuration
					readFromFile(lValue, ioSystem);
					// register the parameters of any new operator
					registerOperatorParams(ioSystem);
					// read system configuration
					ioSystem.readFromFile(lValue);
					// register the parameters of any new component
					ioSystem.registerComponentParams();
					// read register configuration only
					ioSystem.getRegister().readFromFile(lValue, ioSystem);
				} else if(lName == "dump") {
					// dump a configuration; rename old file
					std::string lFilenameBak = lValue + "~";
					std::remove(lFilenameBak.c_str());
					std::rename(lValue.c_str(), lFilenameBak.c_str());
					std::cerr << "Dumping a configuration file named '" << lValue << "'" << std::endl
					          << std::flush;
					std::ofstream         lStream(lValue.c_str());
					Beagle::XML::Streamer lStreamer(lStream);
					lStreamer.insertHeader();
					lStreamer.openTag("Beagle");
					lStreamer.insertAttribute("version", BEAGLE_VERSION);
					lStreamer.insertComment("This file is the result of a configuration dump");
					write(lStreamer);
					ioSystem.write(lStreamer);
					lStreamer.closeTag();
					lStream.close();
					exit(0);
				} else if(lName == "evolver") {
					// read evolver configuration
					readFromFile(lValue, ioSystem);
					// register the parameters of any new operator
					registerOperatorParams(ioSystem);
				} else if(lName == "help") {
					// show detailed usage
					showHelp(ioSystem, inArgv[0], std::cerr);
					exit(0);
				} else if((lName == "restart") || (lName == "ms.restart.file")) {
					if(lName == "ms.restart.file") {
						Beagle_AddToLogBufferM(
							ioSystem.getLogger(),
							Beagle::Logger::eBasic,
							"The register variable 'ms.restart.file' is DEPRECATED, please use 'restart' instead.");
					}
					// read milestone configuration
					readMilestone(lValue, ioSystem);
				} else if(lName == "register") {
					// read register configuration only
					ioSystem.getRegister().readFromFile(lValue, ioSystem);
				} else if(lName == "system") {
					// read system configuration only
					ioSystem.readFromFile(lValue);
					// register the parameters of any new component
					ioSystem.registerComponentParams();
				} else if(lName == "usage") {
					// show short usage
					showUsage(ioSystem, inArgv[0], std::cerr);
					exit(0);
				} else {
					// update register value; a legacy key sets its current keys
					const Register&                                    lRegister = ioSystem.getRegister();
					std::map<std::string, std::string>::const_iterator lIterRemoved =
						lRegister.getRemovedKeys().find(lName);
					if((lRegister.isRegistered(lName) == false) && (lIterRemoved != lRegister.getRemovedKeys().end())) {
						std::cerr << "Parameter '" << lName << "' was removed in Open BEAGLE 4.0: ";
						std::cerr << lIterRemoved->second << std::endl;
						showUsage(ioSystem, inArgv[0], std::cerr);
						exit(-1);
					}
					const std::vector<std::string> lKeys = lRegister.resolveKey(lName, ioSystem);
					if(lKeys.empty()) {
						std::cerr << "Keyword '" << lName << "' is not a valid command-line option!" << std::endl;
						showUsage(ioSystem, inArgv[0], std::cerr);
						exit(-1);
					}
					for(unsigned int k = 0; k < lKeys.size(); ++k) {
						Beagle::XML::Node lNode(lValue, Beagle::XML::eString);
						try {
							ioSystem.getRegister()[lKeys[k]]->read(Beagle::XML::ConstIterator(&lNode));
						} catch(Beagle::IOException& inException) {
							// Name the key, as Register::readWithSystem does for a file.
							std::string lWhere = std::string("Register entry '") + lKeys[k] + "'";
							if(lKeys[k] != lName) lWhere += std::string(" (set by legacy key '") + lName + "')";
							inException.setMessage(lWhere + " on the command line: " + inException.getMessage());
							throw;
						}
					}
				}
			}
		} else if(memcmp(inArgv[i], "-EC", 3) == 0) {
			// deprecated -EC option
			std::cerr << "The -EC command-line option prefix is DEPRECATED, please use -OB instead." << std::endl;
			showUsage(ioSystem, inArgv[0], std::cerr);
			exit(-1);
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Always throws: an evolver is read with readWithSystem().
 *  \param inIter Not used.
 *  \throw Beagle::InternalException Always (undefined method).
 */
void Evolver::read(Beagle::XML::ConstIterator)
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("read", "Evolver", "Evolver");
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the configuration and restart position of a milestone.
 *  \param inFileName Milestone file, compressed with gzip when Open BEAGLE is
 *    built with zlib.
 *  \param ioSystem Evolutionary system, configured from the milestone.
 *  \throw Beagle::RunTimeException If the file cannot be opened.
 *  \throw Beagle::IOException If the file has no `<Beagle>` root element, if its
 *    `generation` or `deme` attribute is not a non-negative integer, or if its
 *    content cannot be read.
 *
 *  Takes the `generation` and `deme` attributes of the `<Beagle>` root as the
 *  restart position and remembers the file name, so that evolve() reads the
 *  vivarium from it. Then reads every `/Beagle/Evolver` element (the operator
 *  sets) and registers the parameters of the new operators, reads every
 *  `/Beagle/System` element (register values and components) and registers the
 *  parameters of the new components. A missing or repeated `<Evolver>` or
 *  `<System>` is reported as a warning in the log buffer.
 */
void Evolver::readMilestone(const std::string& inFileName, System& ioSystem)
{
	Beagle_StackTraceBeginM();

	// Reading milestone file
#ifdef BEAGLE_HAVE_LIBZ
	igzstream lStream(inFileName.c_str());
#else // BEAGLE_HAVE_LIBZ
	std::ifstream lStream(inFileName.c_str());
#endif // BEAGLE_HAVE_LIBZ
	if(lStream.good() == false) {
		throw Beagle_RunTimeExceptionM(std::string("Could not open file '") + inFileName + "'");
	}
	std::ostringstream lOSS;
	lOSS << "Reading evolver and system configuration from milestone file '" << inFileName << "'";
	Beagle_AddToLogBufferM(
		ioSystem.getLogger(),
		Beagle::Logger::eBasic,
		lOSS.str());
	Beagle::XML::Document lDocument(lStream, inFileName);
	lStream.close();

	// read milestone data
	Beagle::XML::ConstFinder   lFinderMS(lDocument.getFirstDataTag());
	Beagle::XML::ConstIterator lPosMS = lFinderMS.find("/Beagle");
	if(!lPosMS) {
		throw Beagle_IOExceptionMessageM(std::string("Milestone file '") + inFileName + "' has no <Beagle> root element!");
	}
	// Read strictly: a negative or malformed value would wrap or read as 0.
	const char*   lAttributes[2] = {"generation", "deme"};
	unsigned int* lValues[2] = {&mGeneration, &mDemeIndex};
	for(unsigned int i = 0; i < 2; ++i) {
		const std::string& lValueStr = lPosMS->getAttribute(lAttributes[i]);
		if(lValueStr.empty()) continue;
		if(!detail::parseWrappedValue(lValueStr, *lValues[i])) {
			throw Beagle_IOExceptionMessageM(std::string("Milestone file '") + inFileName + "' has an invalid " +
			                                 lAttributes[i] + " attribute '" + lValueStr +
			                                 "' (a non-negative integer is expected)!");
		}
	}
	mVivariumFileName = inFileName;

	// read evolver configuration
	Beagle::XML::ConstFinder   lFinderEvol(lDocument.getFirstDataTag());
	Beagle::XML::ConstIterator lPosEvol = lFinderEvol.find("/Beagle/Evolver");
	if(!lPosEvol) {
		Beagle_AddToLogBufferM(
			ioSystem.getLogger(),
			Beagle::Logger::eBasic,
			std::string("WARNING: milestone '") + inFileName + "' has no Evolver element: the evolver is not restored");
	} else {
		// read all evolver instances
		readWithSystem(lPosEvol, ioSystem);
		if((lPosEvol = lFinderEvol.findNext())) {
			Beagle_AddToLogBufferM(
				ioSystem.getLogger(),
				Beagle::Logger::eBasic,
				"WARNING: milestone contains multiple evolvers");
			do {
				readWithSystem(lPosEvol, ioSystem);
			} while((lPosEvol = lFinderEvol.findNext()));
		}
	}

	// register the parameters of any new operator
	registerOperatorParams(ioSystem);

	// read system configuration
	Beagle::XML::ConstFinder   lFinderSys(lDocument.getFirstDataTag());
	Beagle::XML::ConstIterator lPosSys = lFinderSys.find("/Beagle/System");
	if(!lPosSys) {
		Beagle_AddToLogBufferM(
			ioSystem.getLogger(),
			Beagle::Logger::eBasic,
			std::string("WARNING: milestone '") + inFileName + "' has no System element: the system is not restored");
	} else {
		// read all system instances
		ioSystem.read(lPosSys);
		if((lPosSys = lFinderSys.findNext())) {
			Beagle_AddToLogBufferM(
				ioSystem.getLogger(),
				Beagle::Logger::eBasic,
				"WARNING: milestone contains multiple systems");
			do {
				ioSystem.read(lPosSys);
			} while((lPosSys = lFinderSys.findNext()));
		}
	}

	// register the parameters of any new component
	ioSystem.registerComponentParams();

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator sets from the `<Evolver>` elements of a file.
 *  \param inFileName Configuration file, compressed with gzip when Open BEAGLE
 *    is built with zlib.
 *  \param ioSystem Evolutionary system; its factory allocates the operators.
 *  \throw Beagle::RunTimeException If the file cannot be opened.
 *  \throw Beagle::IOException If an `<Evolver>` element cannot be read.
 *
 *  Reads every `/Beagle/Evolver` element with readWithSystem(), in order; a
 *  later one replaces the sets read before it. A file without `<Evolver>`, or
 *  with several, is reported as a warning in the log buffer. The parameters of
 *  the operators read are not registered here.
 */
void Evolver::readFromFile(const std::string& inFileName, System& ioSystem)
{
	Beagle_StackTraceBeginM();

#ifdef BEAGLE_HAVE_LIBZ
	igzstream lStream(inFileName.c_str());
#else // BEAGLE_HAVE_LIBZ
	std::ifstream lStream(inFileName.c_str());
#endif // BEAGLE_HAVE_LIBZ
	if(lStream.good() == false) {
		throw Beagle_RunTimeExceptionM(std::string("Could not open file '") + inFileName + "'");
	}
	Beagle_AddToLogBufferM(
		ioSystem.getLogger(),
		Beagle::Logger::eBasic,
		std::string("Reading file '") + inFileName + "' for evolver configuration");
	Beagle::XML::Document lDocument(lStream, inFileName);
	lStream.close();
	Beagle::XML::ConstFinder   lFinder(lDocument.getFirstDataTag());
	Beagle::XML::ConstIterator lPos = lFinder.find("/Beagle/Evolver");
	if(!lPos) {
		Beagle_AddToLogBufferM(ioSystem.getLogger(), Beagle::Logger::eBasic, std::string("File '") + inFileName + "' has no Evolver element: it holds no evolver configuration");
	} else {
		// read all evolver instances
		readWithSystem(lPos, ioSystem);
		if((lPos = lFinder.findNext())) {
			Beagle_AddToLogBufferM(ioSystem.getLogger(), Beagle::Logger::eBasic, "WARNING: file contains multiple evolvers");
			do {
				readWithSystem(lPos, ioSystem);
			} while((lPos = lFinder.findNext()));
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the vivarium of a milestone.
 *  \param inFileName Milestone file, compressed with gzip when Open BEAGLE is
 *    built with zlib.
 *  \param outVivarium Vivarium whose content is replaced.
 *  \param ioContext Evolutionary context used to read the vivarium.
 *  \throw Beagle::RunTimeException If the file cannot be opened.
 *  \throw Beagle::IOException If the vivarium cannot be read.
 *
 *  Reads every `/Beagle/Vivarium` element, in order. A file without a vivarium
 *  leaves \p outVivarium unchanged; both that case and a file with several are
 *  logged as warnings at the basic level.
 */
void Evolver::readVivarium(const std::string& inFileName, Vivarium& outVivarium, Context& ioContext)
{
	Beagle_StackTraceBeginM();

#ifdef BEAGLE_HAVE_LIBZ
	igzstream lStream(inFileName.c_str());
#else // BEAGLE_HAVE_LIBZ
	std::ifstream lStream(inFileName.c_str());
#endif // BEAGLE_HAVE_LIBZ
	if(lStream.good() == false) {
		throw Beagle_RunTimeExceptionM(std::string("Could not open file '") + inFileName + "'");
	}
	Beagle_LogBasicM(
		ioContext.getSystem().getLogger(),
		"Reading vivarium from milestone file '" << inFileName << "'");
	Beagle::XML::Document lDocument(lStream, inFileName);
	lStream.close();
	Beagle::XML::ConstFinder   lFinder(lDocument.getFirstDataTag());
	Beagle::XML::ConstIterator lPos = lFinder.find("/Beagle/Vivarium");
	if(!lPos) {
		Beagle_LogBasicM(
			ioContext.getSystem().getLogger(),
			"WARNING: file does not contain any valid vivarium");
	} else {
		// read all vivarium instances
		outVivarium.readWithContext(lPos, ioContext);
		if((lPos = lFinder.findNext())) {
			Beagle_LogBasicM(
				ioContext.getSystem().getLogger(),
				"WARNING: file contains multiple vivarium");
			do {
				outVivarium.readWithContext(lPos, ioContext);
			} while((lPos = lFinder.findNext()));
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator sets from an `<Evolver>` element.
 *  \param inIter The `<Evolver>` element (format in the class description).
 *  \param ioSystem Evolutionary system; its factory allocates the operators.
 *  \throw Beagle::IOException If \p inIter is not an `<Evolver>` element, if an
 *    operator name is unknown to the factory or names an object that is not an
 *    operator, or if an operator cannot read its element.
 *
 *  Each `<BootStrapSet>` or `<MainLoopSet>` child replaces the corresponding
 *  set; other children are ignored. For each operator element, the operator is
 *  allocated from the factory by the element's tag, named with that tag while
 *  it reads its element (so that it recognizes the tag), then renamed with the
 *  factory's resolved name, so that an alias or a legacy name in a
 *  configuration file gives the operator its current name. Sets the
 *  configuration-changed flag.
 */
void Evolver::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();

	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Evolver"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Evolver> expected!");

	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if(lChild->getType() == Beagle::XML::eData) {
			if(lChild->getValue() == "BootStrapSet") {
				mBootStrapSet.clear();
				for(Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild(); lChild2; ++lChild2) {
					if(lChild2->getType() == Beagle::XML::eData) {
						std::string       lOpName = lChild2->getValue();
						Allocator::Handle lOpAlloc = ioSystem.getFactory().getAllocator(lOpName);
						if(lOpAlloc == NULL) {
							std::ostringstream lOSS;
							lOSS << "Operator named '" << lOpName << "' is unknown ";
							lOSS << "to the object factory!";
							throw Beagle_IOExceptionNodeM(*lChild2, lOSS.str());
						}
						// Checked here: castHandleT does not check the type in a Release build.
						Object::Handle lObject = lOpAlloc->allocate();
						if(dynamic_cast<Operator*>(lObject.getPointer()) == NULL) {
							std::ostringstream lOSS;
							lOSS << "Object '" << lOpName << "' is not an operator!";
							throw Beagle_IOExceptionNodeM(*lChild2, lOSS.str());
						}
						Operator::Handle lOp = castHandleT<Operator>(lObject);
						lOp->setName(lOpName);
						mBootStrapSet.push_back(lOp);
						lOp->readWithSystem(lChild2, ioSystem);
						// Read under the name as written, keep the current name
						lOp->setName(ioSystem.getFactory().resolveTypeName(lOpName));
						mConfigChanged = true;
					}
				}
			} else if(lChild->getValue() == "MainLoopSet") {
				mMainLoopSet.clear();
				for(Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild(); lChild2; ++lChild2) {
					if(lChild2->getType() == Beagle::XML::eData) {
						std::string       lOpName = lChild2->getValue();
						Allocator::Handle lOpAlloc = ioSystem.getFactory().getAllocator(lOpName);
						if(lOpAlloc == NULL) {
							std::ostringstream lOSS;
							lOSS << "Operator named '" << lOpName << "' is unknown ";
							lOSS << "to the object factory!";
							throw Beagle_IOExceptionNodeM(*lChild2, lOSS.str());
						}
						// Checked here: castHandleT does not check the type in a Release build.
						Object::Handle lObject = lOpAlloc->allocate();
						if(dynamic_cast<Operator*>(lObject.getPointer()) == NULL) {
							std::ostringstream lOSS;
							lOSS << "Object '" << lOpName << "' is not an operator!";
							throw Beagle_IOExceptionNodeM(*lChild2, lOSS.str());
						}
						Operator::Handle lOp = castHandleT<Operator>(lObject);
						lOp->setName(lOpName);
						mMainLoopSet.push_back(lOp);
						lOp->readWithSystem(lChild2, ioSystem);
						// Read under the name as written, keep the current name
						lOp->setName(ioSystem.getFactory().resolveTypeName(lOpName));
						mConfigChanged = true;
					}
				}
			}
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the parameters of the operators that are not registered yet.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls registerParams() on each bootstrap operator, then each main-loop
 *  operator, whose registered flag is not set, and sets the flag. Called again
 *  after each configuration read, so that operators added by a file get their
 *  parameters before the file's register values are read.
 */
void Evolver::registerOperatorParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	// registering the bootstrap operator set parameters
	Beagle_AddToLogBufferM(
		ioSystem.getLogger(),
		Beagle::Logger::eDetailed,
		"Registering the evolver bootstrap operator set parameters");
	for(unsigned int i = 0; i < mBootStrapSet.size(); i++) {
		if(mBootStrapSet[i]->hasRegisteredParams() == false) {
			std::ostringstream lOSS;
			lOSS << "Registering '" << mBootStrapSet[i]->getName() << "' parameters";
			Beagle_AddToLogBufferM(
				ioSystem.getLogger(),
				Beagle::Logger::eTrace,
				lOSS.str());
			mBootStrapSet[i]->registerParams(ioSystem);
			mBootStrapSet[i]->setRegisteredFlag(true);
		}
	}

	// registering the main-loop operator set parameters
	Beagle_AddToLogBufferM(
		ioSystem.getLogger(),
		Beagle::Logger::eDetailed,
		"Registering the evolver main-loop operator set parameters");
	for(unsigned int i = 0; i < mMainLoopSet.size(); i++) {
		if(mMainLoopSet[i]->hasRegisteredParams() == false) {
			std::ostringstream lOSS;
			lOSS << "Registering '" << mMainLoopSet[i]->getName() << "' parameters";
			Beagle_AddToLogBufferM(
				ioSystem.getLogger(),
				Beagle::Logger::eTrace,
				lOSS.str());
			mMainLoopSet[i]->registerParams(ioSystem);
			mMainLoopSet[i]->setRegisteredFlag(true);
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the evolver's parameters, then those of its operators.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers `ec.pop.size` (UIntArray, default one deme of 100) and
 *  `ec.test.indi` (String, default empty), then calls registerOperatorParams().
 *  The command-line options such as `conf` or `restart` are not register
 *  entries: parseCommandLine() handles them.
 */
void Evolver::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	// register evolver parameters
	{
		Register::Description lDescription;

		lDescription = Register::Description(
			"Vivarium and demes sizes",
			"UIntArray",
			"100",
			"Number of demes and size of each deme of the population. The format of an UIntArray is S1:S2:...:Sn, where Si is the ith value. The size of the UIntArray is the number of demes present in the vivarium, while each value of the vector is the size of the corresponding deme.");
		mPopSize = castHandleT<UIntArray>(ioSystem.getRegister().insertEntry("ec.pop.size", new UIntArray(1, 100), lDescription));
	}

	// Add test individual parameter
	{
		Register::Description lDescription;
		lDescription = Register::Description(
			"File name containing individual to test",
			"String",
			"",
			"Name of file containing individual to test.  Providing such a file will mean that it is parsed, the individual will be evaluated, its fitness will be displayed, and OpenBeagle will terminate.");
		mTestIndi = castHandleT<String>(ioSystem.getRegister().insertEntry("ec.test.indi", new String(""), lDescription));
	}

	// register bootstrap and main-loop operator set parameters
	registerOperatorParams(ioSystem);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the long usage: the common options, then the help of every
 *    register entry.
 *  \param ioSystem Evolutionary system whose register is described.
 *  \param inProgram Program name, shown in the usage lines.
 *  \param outStream Output stream (the standard error by default).
 */
void Evolver::showHelp(System& ioSystem, const std::string& inProgram, std::ostream& outStream) const
{
	Beagle_StackTraceBeginM();

	outStream << "Open BEAGLE detailed help  (package: ";
	outStream << BEAGLE_PACKAGE << ", version: " << BEAGLE_VERSION << ")" << std::endl
	          << std::endl;
	outStream << "usage: " << inProgram << " [-OBparameter=value] ..." << std::endl;
	outStream << "       " << inProgram << " [-OBparam1=value1,param2=value2, ... ,paramN=valueN] ..." << std::endl;
	outStream << std::endl;
	outStream << "Common options:" << std::endl;
	outStream << "--------------" << std::endl;
	outStream << std::endl;
	outStream << "-OBconf=String         Read configuration file" << std::endl;
	outStream << "-OBdump=String         Dump configuration file" << std::endl;
	outStream << "-OBevolver=String      Load evolver from file" << std::endl;
	outStream << "-OBhelp                Show detailed help" << std::endl;
	outStream << "-OBregister=String     Load register from file" << std::endl;
	outStream << "-OBrestart=String      Restart evolution from file" << std::endl;
	outStream << "-OBsystem=String       Load system from file" << std::endl;
	outStream << "-OBusage               Show program usage" << std::endl;
	outStream << std::endl;
	outStream << "Specific options for this program:" << std::endl;
	outStream << "---------------------------------" << std::endl;
	outStream << std::endl;

	ioSystem.getRegister().showHelp(outStream);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the short usage: the common options, then one line per
 *    register key with its type and brief description.
 *  \param ioSystem Evolutionary system whose register is listed.
 *  \param inProgram Program name, shown in the usage lines.
 *  \param outStream Output stream (the standard error by default).
 */
void Evolver::showUsage(System& ioSystem, const std::string& inProgram, std::ostream& outStream) const
{
	Beagle_StackTraceBeginM();

	outStream << "usage: " << inProgram << " [-OBparameter=value] ..." << std::endl;
	outStream << "       " << inProgram << " [-OBparam1=value1,param2=value2, ... ,paramN=valueN] ..." << std::endl;
	outStream << std::endl;
	outStream << "Common options:" << std::endl;
	outStream << "--------------" << std::endl;
	outStream << std::endl;
	outStream << "-OBconf=String         Read configuration file" << std::endl;
	outStream << "-OBdump=String         Dump configuration file" << std::endl;
	outStream << "-OBevolver=String      Load evolver from file" << std::endl;
	outStream << "-OBhelp                Show detailed help" << std::endl;
	outStream << "-OBregister=String     Load register from file" << std::endl;
	outStream << "-OBrestart=String      Restart evolution from file" << std::endl;
	outStream << "-OBsystem=String       Load system from file" << std::endl;
	outStream << "-OBusage               Show program usage" << std::endl;
	outStream << std::endl;
	outStream << "Specific options for this program:" << std::endl;
	outStream << "---------------------------------" << std::endl;
	outStream << std::endl;

	ioSystem.getRegister().showUsage(outStream);

	Beagle_StackTraceEndM();
}

/*!
 *  \brief Reads the individual of the file named by `ec.test.indi` and
 *    evaluates it.
 *  \param ioVivarium Not used.
 *  \param ioContext Evolution context; the individual handle is set to the
 *    individual read.
 *  \throw Beagle::RunTimeException If the file cannot be opened, or if the
 *    factory has no `EvaluationOp` concept.
 *  \throw Beagle::IOException If the file holds no element.
 *
 *  The individual is allocated with the `Individual` concept and read from the
 *  first element of the file (an `<Individual>` element as in a milestone; the
 *  file is not decompressed). A new evaluation operator is allocated from the
 *  `EvaluationOp` concept, registered, initialized, and its
 *  Beagle::EvaluationOp::test() logs the individual and its fitness.
 */
void Evolver::testIndividual(Vivarium::Handle /*ioVivarium*/, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_LogDetailedM(
		ioContext.getSystem().getLogger(),
		"Evaluating individual in file '" << mTestIndi->getWrappedValue() << "'");

	// Allocate individual
	const Factory&            lFactory = ioContext.getSystem().getFactory();
	Individual::Alloc::Handle lIndiAlloc =
		castHandleT<Individual::Alloc>(lFactory.getConceptAllocator("Individual"));
	Individual::Handle lIndi = castHandleT<Individual>(lIndiAlloc->allocate());

	// Parse individual
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Reading and parsing XML from file '" << *mTestIndi << "'");
	std::ifstream lInFile(mTestIndi->getWrappedValue().c_str());
	if(lInFile.good() == false) {
		throw Beagle_RunTimeExceptionM(std::string("Could not open file '") + mTestIndi->getWrappedValue() + "'");
	}
	Beagle::XML::Document lXML;
	lXML.parse(lInFile, mTestIndi->getWrappedValue());
	if(!lXML.getFirstDataTag()) {
		throw Beagle_IOExceptionMessageM(std::string("File '") + mTestIndi->getWrappedValue() + "' contains no individual!");
	}
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Reading individual from XML");
	ioContext.setIndividualHandle(lIndi);
	lIndi->readWithContext(lXML.getFirstDataTag(), ioContext);

	// Evaluate individual
	EvaluationOp::Alloc::Handle lEvalOpAlloc =
		castHandleT<EvaluationOp::Alloc>(ioContext.getSystem().getFactory().getConceptAllocator("EvaluationOp"));
	if(lEvalOpAlloc == NULL)
		throw Beagle_RunTimeExceptionM("Individual cannot be evaluated because no evaluation operator has been specified.  Consider your call to Evolver's constructor.");
	EvaluationOp::Handle lEvalOp = castHandleT<EvaluationOp>(lEvalOpAlloc->allocate());
	lEvalOp->registerParams(ioContext.getSystem());
	lEvalOp->init(ioContext.getSystem());
	lEvalOp->test(lIndi, ioContext.getSystemHandle());

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the evolver as an `<Evolver>` element with its two operator sets.
 *  \param ioStreamer XML streamer in which the evolver is written.
 *  \param inIndent Whether XML output should be indented.
 */
void Evolver::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();

	ioStreamer.openTag("Evolver", inIndent);
	ioStreamer.openTag("BootStrapSet", inIndent);
	for(unsigned int i = 0; i < mBootStrapSet.size(); i++) {
		mBootStrapSet[i]->write(ioStreamer, inIndent);
	}
	ioStreamer.closeTag();
	ioStreamer.openTag("MainLoopSet", inIndent);
	for(unsigned int j = 0; j < mMainLoopSet.size(); j++) {
		mMainLoopSet[j]->write(ioStreamer, inIndent);
	}
	ioStreamer.closeTag();
	ioStreamer.closeTag();

	Beagle_StackTraceEndM();
}
