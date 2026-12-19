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
 *  \file   Beagle/Core/System.cpp
 *  \brief  Source code of class System.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  \author Matthew Walker
 */

#include <cstring>

#include "Beagle/Core.hpp"
#include "Beagle/Core/CommandLineTokenizer.hpp"

#ifdef BEAGLE_HAVE_LIBZ
#include "gzstream.h"
#else // BEAGLE_HAVE_LIBZ
#include <fstream>
#endif // BEAGLE_HAVE_LIBZ

#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>
#endif

using namespace std;
using namespace Beagle;


/*!
 *  \brief Constructs a system with new default basic components.
 *
 *  Creates a Beagle::Factory, a Beagle::LoggerXML, a Beagle::Randomizer (a
 *  Beagle::RandomizerMulti and a Beagle::OpenMP component in an OpenMP build) and a
 *  Beagle::Register, points the factory and the register to this system, and adds
 *  them as components. The factory is empty until a package is added.
 */
System::System(void) :
	mFactory(new Factory),
	mLogger(new LoggerXML),
#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
	mRandomizer(new RandomizerMulti),
	mOpenMP(new OpenMP),
#else
	mRandomizer(new Randomizer),
#endif
	mRegister(new Register)
{
	Beagle_StackTraceBeginM();
	// The factory and the register log deprecated names and keys through the
	// system's logger
	mFactory->setSystem(this);
	mRegister->setSystem(this);
	// Install basic components
	addComponent(mLogger);
	addComponent(mFactory);
	addComponent(mRandomizer);
	addComponent(mRegister);

#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
	addComponent(mOpenMP);
#endif

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Constructs a system with the given basic components.
 *  \param inFactory Factory component; it is pointed to this system.
 *  \param inLogger Logger component.
 *  \param inRandomizer Randomizer component (a Beagle::RandomizerMulti in an
 *    OpenMP build).
 *  \param inRegister Register component; it is pointed to this system.
 *  \throw Beagle::ObjectException If two of the components have the same name.
 *
 *  In an OpenMP build the constructor also takes, after \p inRandomizer, the
 *  handle `inOpenMP` of the Beagle::OpenMP component. The components are added
 *  under their own names, as by the default constructor. None of the handles may
 *  be null.
 */
System::System(Factory::Handle inFactory,
               Logger::Handle  inLogger,
#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
               RandomizerMulti::Handle inRandomizer,
               OpenMP::Handle          inOpenMP,
#else
               Randomizer::Handle inRandomizer,
#endif
               Register::Handle inRegister) :
	mFactory(inFactory),
	mLogger(inLogger),
	mRandomizer(inRandomizer),
#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
	mOpenMP(inOpenMP),
#endif
	mRegister(inRegister)
{
	Beagle_StackTraceBeginM();
	// The factory and the register log deprecated names and keys through the
	// system's logger
	mFactory->setSystem(this);
	mRegister->setSystem(this);
	// Install basic components
	addComponent(mLogger);
	addComponent(mFactory);
	addComponent(mRandomizer);
	addComponent(mRegister);

#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
	addComponent(mOpenMP);
#endif

	Beagle_StackTraceEndM();
}

namespace
{

// Message for a concept whose type has no allocator in the factory; an empty
// type name means that no package set the concept.
std::string noConceptAllocator(const std::string& inConcept, const std::string& inTypeName)
{
	if(inTypeName.empty())
		return std::string("The factory has no type for the concept '") + inConcept +
			"': add a Beagle::Package to the system before initializing it.";
	return std::string("The factory has no allocator for the type '") + inTypeName +
		"' of the concept '" + inConcept + "'.";
}

}

/*!
 *  \brief Replaces the logger and the randomizer by the types their concepts name.
 *  \throw Beagle::RunTimeException If the type named by the `Logger` or
 *    `Randomizer` concept has no allocator in the factory, or if the concept has no
 *    type (no package added).
 *
 *  Step 2 of the life cycle (see the class description). If the factory's
 *  `Logger` concept names another type than `LoggerXML` (a name whose allocator
 *  is not the one of `LoggerXML`, so that an alias such as `Beagle::LoggerXML`
 *  keeps the logger), a logger of that type is allocated, receives the messages
 *  buffered so far, and replaces the logger component. Likewise, if the
 *  `Randomizer` concept names another type than `Randomizer` (same test), a new
 *  randomizer of that type replaces the randomizer component;
 *  in an OpenMP build the randomizer is never replaced. The factory and register
 *  components are not replaced, whatever their concepts say. Call it before
 *  registerComponentParams(): a replaced component has not registered its
 *  parameters.
 */
void System::replaceComponentsByConcepts(void)
{
	Beagle_StackTraceBeginM();
	const std::string& lLoggerName = mFactory->getConceptTypeName("Logger");
	if(lLoggerName != "LoggerXML") {
		Logger::Alloc::Handle lLoggerAlloc = castHandleT<Logger::Alloc>(mFactory->getAllocator(lLoggerName));
		if(!lLoggerAlloc) throw Beagle_RunTimeExceptionM(noConceptAllocator("Logger", lLoggerName));
		// An alias of LoggerXML (same allocator) keeps the logger.
		if(lLoggerAlloc.getPointer() != mFactory->getAllocator("LoggerXML").getPointer()) {
			Logger::Handle lNewLogger = castHandleT<Logger>(lLoggerAlloc->allocate());
			lNewLogger->copyBuffer(*mLogger);
			mLogger = lNewLogger;
			(*this)["Logger"] = mLogger;
		}
	}
#if !defined(BEAGLE_USE_OMP_NR) && !defined(BEAGLE_USE_OMP_R)
	const std::string& lRandomizerName = mFactory->getConceptTypeName("Randomizer");
	if(lRandomizerName != "Randomizer") {
		Randomizer::Alloc::Handle lRandomizerAlloc = castHandleT<Randomizer::Alloc>(mFactory->getAllocator(lRandomizerName));
		if(!lRandomizerAlloc) throw Beagle_RunTimeExceptionM(noConceptAllocator("Randomizer", lRandomizerName));
		// An alias of Randomizer (same allocator) keeps the randomizer.
		if(lRandomizerAlloc.getPointer() != mFactory->getAllocator("Randomizer").getPointer()) {
			Randomizer::Handle lNewRandomizer = castHandleT<Randomizer>(lRandomizerAlloc->allocate());
			mRandomizer = lNewRandomizer;
			(*this)["Randomizer"] = mRandomizer;
		}
	}
#endif
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Adds a component to the system, under its name.
 *  \param inComponent Component to add; must not be null.
 *  \throw Beagle::ObjectException If a component of the same name is already in
 *    the system.
 *
 *  The component takes part in the next registerComponentParams() and
 *  initComponents(), which skip the components already registered or
 *  initialized. A component added after them must be registered and initialized
 *  by the caller, or by another call to these methods.
 */
void System::addComponent(Component::Handle inComponent)
{
	Beagle_StackTraceBeginM();

	// check that component is valid and not yet added
	Beagle_NonNullPointerAssertM(inComponent);
	if(find(inComponent->getName()) != end())
		throw Beagle_ObjectExceptionM(string("A component named '") + inComponent->getName() +
		                              string("' is already installed in the system!"));

	// add component
	(*this)[inComponent->getName()] = inComponent;
	Beagle_AddToLogBufferM(
		getLogger(),
		Beagle::Logger::eDetailed,
		string("Component '") + inComponent->getName() + string("' added to the system"));

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds a package and, first, the packages it depends on.
 *  \param inPackage Package to add.
 *
 *  A package whose name was already added is skipped, so that shared
 *  dependencies are configured once. Otherwise the package is recorded, each of
 *  its dependencies (Beagle::PackageAbstract::listDependencies()) is added
 *  recursively, in order, and then the package's configure() runs: it typically
 *  inserts allocators, sets concepts and adds components. Packages are added
 *  before initialization (step 1 of the class description).
 */
void System::addPackage(PackageAbstract::Handle inPackage)
{
	Beagle_StackTraceBeginM();

	// Look if package is installed
	StringSet::const_iterator lIterPack = mPackages.find(inPackage->getName());
	if(lIterPack != mPackages.end()) {
		Beagle_AddToLogBufferM(
			getLogger(),
			Beagle::Logger::eDetailed,
			std::string("Not installing package '") + inPackage->getName() +
				std::string("' as it has already been added"));
		return;
	}
	mPackages.insert(inPackage->getName());

	// Look for dependencies of the package
	PackageAbstract::Bag lDependencies = inPackage->listDependencies();
	for(unsigned int i = 0; i < lDependencies.size(); ++i) {
		Beagle_AddToLogBufferM(
			getLogger(),
			Beagle::Logger::eDetailed,
			std::string("Package '") + inPackage->getName() +
				std::string("' depends on package '") + lDependencies[i]->getName() +
				std::string("'"));
		addPackage(lDependencies[i]);
	}

	// Install package itself
	Beagle_AddToLogBufferM(
		getLogger(),
		Beagle::Logger::eDetailed,
		std::string("Installing package '") + inPackage->getName() + std::string("'"));
	inPackage->configure(*this);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns a component by name.
 *  \param inName Name of the component.
 *  \return Handle to the component.
 *  \throw Beagle::RunTimeException If the system has no component of that name.
 */
const Beagle::Component::Handle System::getComponent(const std::string& inName) const
{
	Beagle_StackTraceBeginM();

	const ComponentMap::const_iterator lItr = find(inName);
	if(lItr == end()) {
		throw Beagle_RunTimeExceptionM(string("Could not retrieve component named '") + inName +
		                               string("'. Either the component is not installed, or the name is invalid!"));
	}
	return castHandleT<Component>(lItr->second);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns a component by name.
 *  \param inName Name of the component.
 *  \return Handle to the component.
 *  \throw Beagle::RunTimeException If the system has no component of that name.
 */
Beagle::Component::Handle System::getComponent(const std::string& inName)
{
	Beagle_StackTraceBeginM();

	ComponentMap::iterator lItr = find(inName);
	if(lItr == end()) {
		throw Beagle_RunTimeExceptionM(string("Could not retrieve component named '") + inName +
		                               string("'. Either the component is not installed, or the name is invalid!"));
	}
	return castHandleT<Component>(lItr->second);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns a component by name, or a null handle if it is absent.
 *  \param inName Name of the component.
 *  \return Handle to the component, or a null handle if the system has no
 *    component of that name.
 */
const Beagle::Component::Handle System::haveComponent(const std::string& inName) const
{
	Beagle_StackTraceBeginM();

	const ComponentMap::const_iterator lItr = find(inName);
	if(lItr == end()) return Component::Handle(NULL);
	return castHandleT<Component>(lItr->second);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns a component by name, or a null handle if it is absent.
 *  \param inName Name of the component.
 *  \return Handle to the component, or a null handle if the system has no
 *    component of that name.
 */
Beagle::Component::Handle System::haveComponent(const std::string& inName)
{
	Beagle_StackTraceBeginM();

	const ComponentMap::const_iterator lItr = find(inName);
	if(lItr == end()) return Component::Handle(NULL);
	return castHandleT<Component>(lItr->second);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes the components not yet initialized.
 *
 *  Step 5 of the life cycle (see the class description). The logger is
 *  initialized first, so that it writes the messages buffered until then and logs
 *  what follows; then, in an OpenMP build, the OpenMP component, whose thread count
 *  the randomizers need; then the randomizer, which seeds itself from
 *  `ec.rand.seed`. The logger, OpenMP and randomizer components are initialized at
 *  each call; every other component is initialized only if it is not yet, in the
 *  map's order (unspecified), and then flagged as initialized.
 */
void System::initComponents(void)
{
	Beagle_StackTraceBeginM();

	Beagle_AddToLogBufferM(
		getLogger(),
		Beagle::Logger::eDetailed,
		"Initializing system components");

	// Make sure that the logger is initialized before anything else
	mLogger->init(*this);
	mLogger->setInitializedFlag(true);

#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
	// OpenMP component has to be initialised before the randomizer
	mOpenMP->init(*this);
	mOpenMP->setInitializedFlag(true);
#endif

	// Randomizer should be initialized second
	mRandomizer->init(*this);
	mRandomizer->setInitializedFlag(true);

	// Initialize remaining components
	for(iterator lItr = begin(); lItr != end(); ++lItr) {
		Component::Handle lComponent = castHandleT<Component>(lItr->second);
		if(lComponent->isInitialized() == false) {
			Beagle_LogDetailedM(
				getLogger(),
				string("Initializing component '") + lComponent->getName() + string("'"));
			lComponent->init(*this);
			lComponent->setInitializedFlag(true);
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes the system from `beagle.conf` and the command line.
 *  \param inArgc Number of command-line arguments.
 *  \param inArgv Command-line arguments; `inArgv[0]` is the program name.
 *
 *  Runs the life cycle of the class description: replaceComponentsByConcepts(),
 *  registerComponentParams(), reading of the file `beagle.conf` of the current
 *  directory, parseCommandLine(), initComponents(). A missing or unreadable
 *  `beagle.conf` is not an error: the exception is logged at the Basic level and
 *  ignored. Programs that use an evolver call Beagle::Evolver::initialize()
 *  instead, which runs these steps itself.
 */
void System::initialize(int inArgc, char** inArgv)
{
	Beagle_StackTraceBeginM();

	// replace component by their equivalent factory concept
	replaceComponentsByConcepts();

	// register component parameters.
	registerComponentParams();

	// read default configuration file
	try {
		readFromFile("beagle.conf");
	} catch(const Exception& lExcept) {
		std::ostringstream lOSS;
		lOSS << "Tried to read System from file 'beagle.conf', got this exception: " << lExcept.what();
		Beagle_AddToLogBufferM(
			getLogger(),
			Beagle::Logger::eBasic,
			lOSS.str());
	}

	// parse the command-line
	parseCommandLine(inArgc, inArgv);

	// initialize components.
	initComponents();

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes the system from a configuration file.
 *  \param inFileName Name of the configuration file; it must exist.
 *  \throw Beagle::RunTimeException If the file cannot be opened.
 *
 *  Same as initialize(int, char**), with the given file instead of `beagle.conf`
 *  and the command line.
 */
void System::initialize(const std::string& inFileName)
{
	Beagle_StackTraceBeginM();

	// replace component by their equivalent factory concept
	replaceComponentsByConcepts();

	// register component parameters
	registerComponentParams();

	// read specified configuration file
	readFromFile(inFileName);

	// initialize components
	initComponents();

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Applies the `-OB` options of the command line.
 *  \param inArgc Number of command-line arguments.
 *  \param inArgv Command-line arguments; `inArgv[0]` is the program name.
 *  \throw Beagle::IOException If a value cannot be read by its register entry
 *    (the message names the key, and the legacy key that set it if any).
 *
 *  Only the arguments starting with `-OB` are read; the others are left to the
 *  program. Each one holds options separated by commas,
 *  `-OBname=value` or `-OBname1=value1,name2=value2`; an option given without
 *  `=value` has an empty value. The options are applied from left to right:
 *  | Option | Action |
 *  |---|---|
 *  | `dump=file` | Writes the system (not the evolver) to \e file as a configuration, after renaming an existing \e file to \e file~, and exits with status 0. |
 *  | `help` | Writes the detailed help (showHelp()) to the standard error and exits with status 0. |
 *  | `usage` | Writes the short usage (showUsage()) to the standard error and exits with status 0. |
 *  | `register=file` | Reads the register entries of \e file. |
 *  | `system=file` | Reads \e file with readFromFile(), then calls registerComponentParams(). `ec.conf.file` is a deprecated synonym, logged as such. |
 *  | `key=value` | Sets the register entry \e key, or each current key of a legacy key (Beagle::Register::resolveKey()). |
 *  \par
 *  A malformed argument, a key that is not registered, and a key removed in
 *  Open BEAGLE 4.0 are reported on the standard error with the usage, and the
 *  program exits with status -1, as does the old `-EC` prefix. Beagle::Evolver
 *  has its own parser, with the same format and more options (`conf`).
 */
void System::parseCommandLine(int inArgc, char** inArgv)
{
	Beagle_StackTraceBeginM();

	// process all command-line arguments
	Beagle_LogDetailedM(
		getLogger(),
		"Parsing the command-line");
	for(int i = 1; i < inArgc; i++) {
		if(memcmp(inArgv[i], "-OB", 3) == 0) {
			// process every -OB argument
			std::string                  lParsedString(inArgv[i] + 3);
			detail::CommandLineTokenizer lTokenizer(lParsedString);
			std::string                  lName, lToken, lValue;
			while(lTokenizer.getNextToken(lName)) {
				// process every option; a name given without '=' has an empty value
				lValue.clear();
				if(lTokenizer.getNextToken(lToken)) {
					if(lToken != "=") {
						std::cerr << "Invalid argument format: '" << inArgv[i] << "'" << std::endl;
						showUsage(inArgv[0], std::cerr);
						exit(-1);
					}
					if(lTokenizer.getNextToken(lValue)) {
						if(lValue == "=" || lValue == ",") {
							std::cerr << "Invalid argument format: '" << inArgv[i] << "'" << std::endl;
							showUsage(inArgv[0], std::cerr);
							exit(-1);
						}
					}
					if(lTokenizer.getNextToken(lToken)) {
						if(lToken != ",") {
							std::cerr << "Invalid argument format: '" << inArgv[i] << "'" << std::endl;
							showUsage(inArgv[0], std::cerr);
							exit(-1);
						}
					}
				}
				if(lName == "dump") {
					// dump a configuration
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
					lStreamer.closeTag();
					lStream.close();
					exit(0);
				} else if(lName == "help") {
					// show detailed usage
					showHelp(inArgv[0], std::cerr);
					exit(0);
				} else if(lName == "register") {
					// read register configuration
					getRegister().readFromFile(lValue, *this);
				} else if(lName == "system" || lName == "ec.conf.file") {
					if(lName == "ec.conf.file") {
						Beagle_LogBasicM(getLogger(), "The register variable 'ec.conf.file' is DEPRECATED, please use 'system' instead "
						                              "(the file reread by RegisterReadOp is 'ec.conf.reread.file').");
					}
					// read system configuration
					readFromFile(lValue);
					// register the parameters of any new component
					registerComponentParams();
				} else if(lName == "usage") {
					// show short usage
					showUsage(inArgv[0], std::cerr);
					exit(0);
				} else {
					// update register value; a legacy key sets its current keys
					std::map<std::string, std::string>::const_iterator lIterRemoved =
						getRegister().getRemovedKeys().find(lName);
					if((getRegister().isRegistered(lName) == false) &&
					   (lIterRemoved != getRegister().getRemovedKeys().end())) {
						std::cerr << "Parameter '" << lName << "' was removed in Open BEAGLE 4.0: ";
						std::cerr << lIterRemoved->second << std::endl;
						showUsage(inArgv[0], std::cerr);
						exit(-1);
					}
					const std::vector<std::string> lKeys = getRegister().resolveKey(lName, *this);
					if(lKeys.empty()) {
						std::cerr << "Keyword '" << lName << "' is not a valid command-line option!" << std::endl;
						showUsage(inArgv[0], std::cerr);
						exit(-1);
					}
					for(unsigned int k = 0; k < lKeys.size(); ++k) {
						Beagle::XML::Node lNode(lValue, Beagle::XML::eString);
						try {
							getRegister()[lKeys[k]]->read(Beagle::XML::ConstIterator(&lNode));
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
			showUsage(inArgv[0], std::cerr);
			exit(-1);
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the components' elements of a `System` element.
 *  \param inIter XML node of the `System` element.
 *  \throw Beagle::IOException If the node is not a `System` element.
 *  \throw Beagle::ObjectException If a child element names no component of the
 *    system (the message starts with "WARNING", but reading stops).
 *
 *  Each child element is passed to the readWithSystem() of the component of the
 *  same name, in the order of the file. Components not named keep their state.
 */
void System::read(Beagle::XML::ConstIterator inIter)
{
	Beagle_StackTraceBeginM();

	Beagle_LogDebugM(
		getLogger(),
		"Reading system components");

	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "System"))
		throw Beagle_IOExceptionNodeM(*inIter, "invalid node type or tag name!");

	// read all components.
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if(lChild->getType() == Beagle::XML::eData) {
			if(find(lChild->getValue()) == end())
				throw Beagle_ObjectExceptionM(string("WARNING: unknown component named '") +
				                              string(lChild->getValue()) +
				                              string("'; not read!"));
			(*this)[lChild->getValue()]->readWithSystem(lChild, *this);
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the `System` elements of an XML file.
 *  \param inFileName Name of the file; with `BEAGLE_HAVE_LIBZ` it may be
 *    compressed with gzip.
 *  \throw Beagle::RunTimeException If the file cannot be opened.
 *
 *  Parses the file and reads, with read(), every element at the path
 *  `/Beagle/System`, in order. A file without one is logged as a warning at the
 *  Basic level and changes nothing; a file with several is read in full, with a
 *  warning. Parse errors and the exceptions of read() pass through.
 */
void System::readFromFile(const std::string& inFileName)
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
		getLogger(),
		Beagle::Logger::eBasic,
		std::string("Reading file '") + inFileName + "' for system configuration");
	Beagle::XML::Document lDocument(lStream, inFileName);
	lStream.close();
	Beagle::XML::ConstFinder   lFinder(lDocument.getFirstDataTag());
	Beagle::XML::ConstIterator lPos = lFinder.find("/Beagle/System");
	if(!lPos) {
		Beagle_AddToLogBufferM(
			getLogger(),
			Beagle::Logger::eBasic,
			std::string("File '") + inFileName + "' has no System element: it holds no system configuration");
	} else {
		// read all system instances
		read(lPos);
		if((lPos = lFinder.findNext())) {
			Beagle_AddToLogBufferM(
				getLogger(),
				Beagle::Logger::eBasic,
				"WARNING: file contains multiple systems");
			do {
				read(lPos);
			} while((lPos = lFinder.findNext()));
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the parameters of the components not yet registered.
 *
 *  Step 3 of the life cycle (see the class description). Calls registerParams()
 *  on every component whose parameters are not registered yet, in the map's
 *  order (unspecified), and flags it. Safe to call again after adding
 *  components.
 */
void System::registerComponentParams(void)
{
	Beagle_StackTraceBeginM();

	Beagle_AddToLogBufferM(
		getLogger(),
		Beagle::Logger::eDetailed,
		"Registering system component parameters");

	for(iterator lItr = begin(); lItr != end(); ++lItr) {
		Component::Handle lComponent = castHandleT<Component>(lItr->second);
		if(lComponent->hasRegisteredParams() == false) {
			Beagle_AddToLogBufferM(
				getLogger(),
				Beagle::Logger::eTrace,
				std::string("Registering '") + lComponent->getName() + "' parameters");
			lComponent->registerParams(*this);
			lComponent->setRegisteredFlag(true);
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Inserts an evaluation operator in the factory and makes it the `EvaluationOp` concept.
 *  \param inName Name under which the operator's allocator is inserted.
 *  \param inEvalOpAlloc Allocator of the evaluation operator.
 *
 *  The default algorithms (Beagle::Algorithm subclasses such as
 *  Beagle::EC::AlgoGenerational, set up by Beagle::Evolver::initialize()) and the
 *  evolver's evaluation of a test individual create their evaluation operator from
 *  this concept, so a program calls this method before initializing the evolver.
 */
void System::setEvaluationOp(const std::string& inName, Allocator::Handle inEvalOpAlloc)
{
	Beagle_StackTraceBeginM();
	mFactory->insertAllocator(inName, inEvalOpAlloc);
	mFactory->setConcept("EvaluationOp", inName);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the detailed help: the common options and every register entry with its description.
 *  \param inProgram Program name, shown in the usage lines.
 *  \param outStream Stream written to.
 */
void System::showHelp(const std::string& inProgram, std::ostream& outStream) const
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
	outStream << "-OBdump=String         Dump configuration file" << std::endl;
	outStream << "-OBhelp                Show detailed help" << std::endl;
	outStream << "-OBregister=String     Load register from file" << std::endl;
	outStream << "-OBsystem=String       Load system from file" << std::endl;
	outStream << "-OBusage               Show program usage" << std::endl;
	outStream << std::endl;
	outStream << "Specific options for this program:" << std::endl;
	outStream << "---------------------------------" << std::endl;
	outStream << std::endl;

	mRegister->showHelp(outStream);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the short usage: the common options and the register keys.
 *  \param inProgram Program name, shown in the usage lines.
 *  \param outStream Stream written to.
 */
void System::showUsage(const std::string& inProgram, std::ostream& outStream) const
{
	Beagle_StackTraceBeginM();

	outStream << "usage: " << inProgram << " [-OBparameter=value] ..." << std::endl;
	outStream << "       " << inProgram << " [-OBparam1=value1,param2=value2, ... ,paramN=valueN] ..." << std::endl;
	outStream << std::endl;
	outStream << "Common options:" << std::endl;
	outStream << "--------------" << std::endl;
	outStream << std::endl;
	outStream << "-OBdump=String         Dump configuration file" << std::endl;
	outStream << "-OBhelp                Show detailed help" << std::endl;
	outStream << "-OBregister=String     Load register from file" << std::endl;
	outStream << "-OBsystem=String       Load system from file" << std::endl;
	outStream << "-OBusage               Show program usage" << std::endl;
	outStream << std::endl;
	outStream << "Specific options for this program:" << std::endl;
	outStream << "---------------------------------" << std::endl;
	outStream << std::endl;

	mRegister->showUsage(outStream);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the `System` element, with every component in name order.
 *  \param outStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 *
 *  The components are sorted by name so that the output does not depend on the
 *  map's order; each writes its own element (see the class description).
 */
void System::write(Beagle::XML::Streamer& outStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();

	outStreamer.openTag("System", inIndent);
	std::map<string, Component::Handle> lOrderedMap;
	for(ComponentMap::const_iterator lItr = begin(); lItr != end(); ++lItr) {
		lOrderedMap[lItr->first] = castHandleT<const Component>(lItr->second);
	}
	for(std::map<string, Component::Handle>::const_iterator lItr = lOrderedMap.begin();
	    lItr != lOrderedMap.end(); ++lItr) {
		const Component::Handle lComponent = castHandleT<const Component>(lItr->second);
		lComponent->write(outStreamer, inIndent);
	}
	outStreamer.closeTag();

	Beagle_StackTraceEndM();
}


#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
/*!
 *  \brief Throws the exception of getRandomizerIndex() for a thread without a randomizer.
 *  \param inThread Number of the calling OpenMP thread.
 *  \throw Beagle::RunTimeException Always.
 */
void System::throwRandomizerOutOfRange(unsigned int inThread) const
{
	throw Beagle_RunTimeExceptionM(
		std::string("OpenMP thread ") + uint2str(inThread) + " has no randomizer: the System has " +
		uint2str(mRandomizer->size()) +
		" (ec.omp.threads). A parallel region with more threads than ec.omp.threads must not draw from the "
		"System's randomizer (see Beagle::Coev::EvaluationOp::evaluateSetParallel()), and a System must be "
		"initialized and evolved in the same thread.");
}
#endif
