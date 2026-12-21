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
 *  \file   Beagle/Core/System.hpp
 *  \brief  Definition of the class System.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  \author Matthew Walker
 *
 *  Declares Beagle::System, the container of the components shared by an
 *  evolution (factory, logger, randomizer, register and any added component),
 *  and the documentation group \ref Sys.
 */

/*!
 *  \defgroup Sys Evolutionary System
 *  \ingroup Core
 *  \brief The system, its components, the evolutionary context, the register and the logger.
 *
 *  Everything that the operators of an evolution share, other than the
 *  population itself, is reached through one object: the system,
 *  Beagle::System. The system is a map of named components
 *  (Beagle::Component), each a service with its own parameters and its own
 *  part of the configuration file. Four components are always present:
 *  - the **factory** (Beagle::Factory) maps type names to allocators, so that
 *    any registered type can be created by its name, as configuration files and
 *    milestones do. It also maps **concepts** (such as `Individual`, `Fitness`,
 *    `Logger`, `EvaluationOp`) to the type that plays them, so that a
 *    configuration can change, for example, the fitness type without recompiling;
 *  - the **register** (Beagle::Register) is the table of parameters, each a
 *    Beagle::Object under a dotted key (`ec.pop.size`, `lg.console.level`).
 *    Operators and components insert their parameters with defaults; the
 *    configuration file and the `-OB` command-line options then change the values
 *    in place, and the holders of the handles see the new values;
 *  - the **logger** (Beagle::Logger, Beagle::LoggerXML by default) receives every
 *    message with a level and writes it to the console and to a file, each with
 *    its own threshold (see below);
 *  - the **randomizer** (Beagle::Randomizer), the pseudo-random number
 *    generator. Its seed is the register entry `ec.rand.seed`; the default 0
 *    asks for a seed drawn from `/dev/urandom` (or the time), which is written
 *    back to the register and logged so that the run can be repeated. Its full
 *    state is saved in milestones, so a restarted run draws the same numbers as
 *    an uninterrupted one. In an OpenMP build each thread has its own randomizer
 *    (Beagle::RandomizerMulti) and the system also holds the Beagle::OpenMP
 *    component.
 *
 *  Packages (Beagle::PackageAbstract) add to the system the types, concepts and
 *  components of a library (Beagle::EC::Package or Beagle::Coev::Package, for
 *  example). Other
 *  components hold services shared by the operators of a run, such as the
 *  genealogy (Beagle::History) or the data sets of a learning problem
 *  (Beagle::DataSetClassification, Beagle::DataSetRegression).
 *
 *  The state of the evolution at a given moment is the **context**
 *  (Beagle::Context): the system, the vivarium, the current deme and
 *  individual and their indices, the generation, the evaluation counters. It
 *  plays the part of a processor's registers; operators receive it in every call
 *  and reach the system through it. A library can extend it, as
 *  Beagle::GP::Context does with the call stack of tree interpretation. Under
 *  OpenMP each thread works with its own context.
 *
 *  \par Log levels
 *  Each message has one of eight levels (Beagle::Logger::LogLevel). The console
 *  writes the messages of level up to `lg.console.level` (default 2, Stats) and
 *  the file `lg.file.name` (default `beagle.log`) those up to `lg.file.level`
 *  (default 3, Info); 0 disables an output.
 *  | Level | Name | Content |
 *  |---|---|---|
 *  | 0 | Nothing | Nothing is written. |
 *  | 1 | Basic | Essential messages: version, seed, files read and written. |
 *  | 2 | Stats | Plus the statistics of each generation. |
 *  | 3 | Info | Plus general information on the run. |
 *  | 4 | Detailed | Plus the operations as they are applied. |
 *  | 5 | Trace | Plus the inner steps of the algorithms. |
 *  | 6 | Verbose | Plus everything else; compiled out of non-Debug builds (`BEAGLE_NDEBUG`). |
 *  | 7 | Debug | Compiled in only in Debug builds with `BEAGLE_FULL_DEBUG`. |
 *  Levels 1 to 4 suit following a run, 4 and 5 learning how the framework
 *  works, and 5 to 7 debugging an application. Messages logged before the
 *  logger is initialized (while the configuration is read) are kept in a buffer
 *  and written, filtered by level, when it is.
 */


#ifndef Beagle_Core_System_hpp
#define Beagle_Core_System_hpp

#include <set>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/UncountedPointerT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/Genotype.hpp"
#include "Beagle/Core/Individual.hpp"
#include "Beagle/Core/HallOfFame.hpp"
#include "Beagle/Core/Deme.hpp"
#include "Beagle/Core/Randomizer.hpp"
#include "Beagle/Core/Register.hpp"
#include "Beagle/Core/Factory.hpp"
#include "Beagle/Core/Logger.hpp"
#include "Beagle/Core/Component.hpp"
#include "Beagle/Core/ComponentMap.hpp"
#include "Beagle/Core/Package.hpp"

#if defined(BEAGLE_HAVE_STDTR1_UNORDEREDSET)
#include <tr1/unordered_set>
#elif defined(BEAGLE_HAVE_STD_UNORDEREDSET)
#include <unordered_set>
#endif //BEAGLE_HAVE_STDTR1_UNORDEREDSET

#ifdef BEAGLE_HAVE_OPENMP
#include "Beagle/Core/OpenMP.hpp"
#include "Beagle/Core/RandomizerMulti.hpp"
#include <omp.h>
#endif

namespace Beagle
{

/*!
 *  \class System Beagle/Core/System.hpp "Beagle/Core/System.hpp"
 *  \brief Evolutionary system: the map of named components shared by an evolution.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  A System is a Beagle::ComponentMap: each entry is a Beagle::Component under
 *  its name. The constructors install the four basic components, named
 *  `Factory`, `Logger`, `Randomizer` and `Register` (in an OpenMP build, the
 *  randomizer is a Beagle::RandomizerMulti named `RandomizerMulti`, and an
 *  Beagle::OpenMP component named `OpenMP` is added). The system keeps direct
 *  handles to the basic components, returned by getFactory(), getLogger(),
 *  getRandomizer() and getRegister(); the other components are found by name
 *  with getComponent() (which throws when the name is absent) or haveComponent()
 *  (which returns a null handle). See the group \ref Sys for what each component
 *  does.
 *
 *  A program creates one System, adds the packages of the libraries it uses
 *  with addPackage(), and hands it to a Beagle::Evolver. In a co-evolution each
 *  population has its own System.
 *
 *  \par Life cycle
 *  Initialization runs in this order; each step may assume the previous ones.
 *  Beagle::Evolver::initialize() calls the same steps, interleaved with the
 *  evolver's own (it registers the operators' parameters before the system's
 *  part of `beagle.conf` is read, and parses the command line itself):
 *  1. construction, then addComponent() and addPackage() calls. A package is
 *     configured once even if added several times, after the packages it
 *     depends on. Log messages are buffered until step 5;
 *  2. replaceComponentsByConcepts(): if the factory's `Logger` or `Randomizer`
 *     concept names another type than the default one, that component is
 *     replaced by a new instance of the type;
 *  3. registerComponentParams(): each component not yet registered inserts its
 *     parameters into the register (registerParams()), with their defaults;
 *  4. reading of the configuration: the file `beagle.conf` of the current
 *     directory if there is one, then the command line (initialize(int, char**)),
 *     or one given file (initialize(const std::string&)). Each component reads
 *     its own element of the `System` element (Register entries, Factory
 *     concepts...);
 *  5. initComponents(): the logger is initialized first (it then writes the
 *     buffered messages), then the OpenMP component if any, then the randomizer,
 *     which seeds itself from `ec.rand.seed`, then every other component, each
 *     once.
 *  \par
 *  A component added after step 3 needs another registerComponentParams() call
 *  (parseCommandLine() makes one after reading a file given with `-OBsystem`),
 *  and one added after step 5 another initComponents(). Both skip the components
 *  already done, except that initComponents() initializes the logger, the
 *  OpenMP component and the randomizer again at each call.
 *
 *  \par
 *  Since 4.1.0 the system also owns the primitives of the GP primitive sets and
 *  the instructions of the LinGP instruction sets (getUncountedOwner()), which
 *  the trees and programs hold without counting their references. It releases
 *  them when it is destroyed, after its components: the individuals, trees and
 *  programs of a run must be destroyed before the system (keep the system's
 *  handle for as long as they are kept, as the examples' `main()` does). A
 *  Debug build reports a tree or program used after its system was destroyed
 *  (see Beagle::UncountedPointerT). A copy of a system shares its components
 *  and owns the same objects (Beagle::UncountedOwner, Copies), so the objects
 *  live until the last of the two is destroyed.
 *
 *  \par XML
 *  The system is the `System` element, a child of the root `Beagle` element of a
 *  configuration file or milestone. Each child element is read by the component
 *  of the same name; write() writes every component, in name order:
 *  \code{.xml}
 *  <Beagle>
 *    <System>
 *      <Factory>
 *        <Concept name="Fitness" type="FitnessSimpleMin"/>
 *      </Factory>
 *      <Register>
 *        <Entry key="ec.pop.size">100</Entry>
 *      </Register>
 *    </System>
 *  </Beagle>
 *  \endcode
 *  Reading an element whose name is not a component of the system is an error.
 *
 *  \par Threading
 *  A System is shared by every thread of an OpenMP build and has no lock; its
 *  components are set up before the threads start. The only per-thread part is
 *  the randomizer: getRandomizer() and getRandomizerHandle() return the
 *  randomizer of the calling thread (Beagle::OpenMP::getThreadNum()), so that
 *  each thread draws from its own stream.
 *
 *  \sa Beagle::Component, Beagle::Context, Beagle::Evolver, Beagle::Package
 */
class System : public ComponentMap
{

public:

	//! System allocator type.
	typedef AllocatorT<System, ComponentMap::Alloc> Alloc;
	//! System handle type.
	typedef PointerT<System, ComponentMap::Handle> Handle;
	//! System bag type.
	typedef ContainerT<System, ComponentMap::Bag> Bag;

	System(void);
	explicit System(Factory::Handle inFactory,
	                Logger::Handle  inLogger,
#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
	                RandomizerMulti::Handle inRandomizer,
	                OpenMP::Handle          inOpenMP,
#else
	                Randomizer::Handle inRandomizer,
#endif
	                Register::Handle inRegister);
	/*!
	 *  \brief Destroys the system: releases its components, then the objects it
	 *    owns, and detaches it from its factory and register.
	 *
	 *  Since 4.1.0, the components are released first (the map is cleared;
	 *  the factory, logger, randomizer and register stay alive until the end of
	 *  the destructor), and then the objects marked as uncounted for the system
	 *  (getUncountedOwner()) are released, so that the trees held by components
	 *  (the module vector of evolutionary module acquisition) are destroyed
	 *  before the primitives they use. The factory and the register keep a
	 *  pointer to the system, to log deprecated names and keys; since they may
	 *  outlive it, the pointer is reset, unless another system sharing them has
	 *  set its own.
	 */
	virtual ~System()
	{
		clear();
		mUncountedOwner.releaseAll();
		// The factory and the register may outlive the system: detach them,
		// unless another system sharing them has taken over
		if((mFactory != NULL) && (mFactory->getSystem() == this)) mFactory->setSystem(NULL);
		if((mRegister != NULL) && (mRegister->getSystem() == this)) mRegister->setSystem(NULL);
	}

	virtual void                    addComponent(Component::Handle inComponent);
	virtual void                    addPackage(PackageAbstract::Handle inPackage);
	virtual const Component::Handle getComponent(const std::string& inName) const;
	virtual Component::Handle       getComponent(const std::string& inName);
	virtual const Component::Handle haveComponent(const std::string& inName) const;
	virtual Component::Handle       haveComponent(const std::string& inName);
	virtual void                    replaceComponentsByConcepts(void);
	virtual void                    initComponents(void);
	virtual void                    initialize(int inArgc, char** inArgv);
	virtual void                    initialize(const std::string& inFileName);
	virtual void                    read(Beagle::XML::ConstIterator inIter);
	virtual void                    readFromFile(const std::string& inFilename);
	virtual void                    registerComponentParams(void);
	virtual void                    setEvaluationOp(const std::string& inName, Allocator::Handle inEvalOpAlloc);
	virtual void                    write(Beagle::XML::Streamer& outStreamer, bool inIndent = true) const;

	//! \return A reference to the factory component.
	inline const Factory& getFactory(void) const
	{
		Beagle_StackTraceBeginM();
		return *mFactory;
		Beagle_StackTraceEndM();
	}

	//! \return A reference to the factory component.
	inline Factory& getFactory(void)
	{
		Beagle_StackTraceBeginM();
		return *mFactory;
		Beagle_StackTraceEndM();
	}

	//! \return A handle to the factory component.
	inline Factory::Handle getFactoryHandle(void)
	{
		Beagle_StackTraceBeginM();
		return mFactory;
		Beagle_StackTraceEndM();
	}

	//! \return A reference to the logger component.
	inline const Logger& getLogger(void) const
	{
		Beagle_StackTraceBeginM();
		return *mLogger;
		Beagle_StackTraceEndM();
	}

	//! \return A reference to the logger component.
	inline Logger& getLogger(void)
	{
		Beagle_StackTraceBeginM();
		return *mLogger;
		Beagle_StackTraceEndM();
	}

	//! \return A handle to the logger component.
	inline Logger::Handle getLoggerHandle(void)
	{
		Beagle_StackTraceBeginM();
		return mLogger;
		Beagle_StackTraceEndM();
	}

	//! \return A reference to the randomizer of the calling thread (the only one without OpenMP).
	inline const Randomizer& getRandomizer(void) const
	{
		Beagle_StackTraceBeginM();
#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
		return *((*mRandomizer)[getRandomizerIndex()]);
#else
		return *mRandomizer;
#endif
		Beagle_StackTraceEndM();
	}

	//! \return A reference to the randomizer of the calling thread (the only one without OpenMP).
	inline Randomizer& getRandomizer(void)
	{
		Beagle_StackTraceBeginM();
#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
		return *((*mRandomizer)[getRandomizerIndex()]);
#else
		return *mRandomizer;
#endif
		Beagle_StackTraceEndM();
	}

	//! \return A handle to the randomizer of the calling thread (the only one without OpenMP).
	inline Randomizer::Handle getRandomizerHandle(void)
	{
		Beagle_StackTraceBeginM();
#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
		return (*mRandomizer)[getRandomizerIndex()];
#else
		return mRandomizer;
#endif
		Beagle_StackTraceEndM();
	}

	//! \return A reference to the register component.
	inline const Register& getRegister(void) const
	{
		Beagle_StackTraceBeginM();
		return *mRegister;
		Beagle_StackTraceEndM();
	}

	//! \return A reference to the register component.
	inline Register& getRegister(void)
	{
		Beagle_StackTraceBeginM();
		return *mRegister;
		Beagle_StackTraceEndM();
	}

	//! \return A handle to the register component.
	inline Register::Handle getRegisterHandle(void)
	{
		Beagle_StackTraceBeginM();
		return mRegister;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the owner of the objects that the system's trees and programs
	 *    hold without counting.
	 *  \return The system's Beagle::UncountedOwner.
	 *
	 *  Since 4.1.0. Beagle::GP::PrimitiveSuperSet and
	 *  Beagle::LinGP::InstructionSuperSet record there the primitives and
	 *  instructions of their sets (Beagle::UncountedOwner::own()), so that the
	 *  nodes and programs, which hold them through Beagle::UncountedPointerT, do
	 *  not count their references. The system releases them in its destructor,
	 *  after its components: trees, programs and individuals must therefore be
	 *  destroyed before the system. Call own() only outside parallel regions.
	 */
	inline UncountedOwner& getUncountedOwner()
	{
		return mUncountedOwner;
	}

protected:

	friend class Evolver;

#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
	/*!
	 *  \brief Returns the number of the calling OpenMP thread, which indexes its randomizer.
	 *  \return The thread number.
	 *  \throw Beagle::RunTimeException If the System has no randomizer for that thread
	 *    (a parallel region with more threads than `ec.omp.threads`, for example
	 *    Beagle::Coev::EvaluationOp::evaluateSetParallel() drawing from the System's
	 *    randomizer, or a System evolved in another thread than the one that
	 *    initialized it).
	 */
	inline unsigned int getRandomizerIndex(void) const
	{
		const unsigned int lThread = mOpenMP->getThreadNum();
		if(lThread >= mRandomizer->size()) throwRandomizerOutOfRange(lThread);
		return lThread;
	}
	[[noreturn]] void throwRandomizerOutOfRange(unsigned int inThread) const;
#endif

	void parseCommandLine(int inArgc, char** inArgv);
	void showHelp(const std::string& inProgram, std::ostream& outStream = std::cerr) const;
	void showUsage(const std::string& inProgram, std::ostream& outStream = std::cerr) const;


	//! Set of package names.
#if defined(BEAGLE_HAVE_STDTR1_UNORDEREDSET)
	typedef std::tr1::unordered_set<std::string, HashString> StringSet;
#elif defined(BEAGLE_HAVE_STD_UNORDEREDSET)
	typedef std::unordered_set<std::string, HashString> StringSet;
#else // No unordered_set found
	typedef std::set<std::string> StringSet;
#endif

	StringSet       mPackages;    //!< Names of the packages already added, so that each is configured once.
	Factory::Handle mFactory;     //!< Object factory system component.
	Logger::Handle  mLogger;      //!< Logger system component.

#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
	RandomizerMulti::Handle mRandomizer;  //!< Randomizer system component: one randomizer per thread.
	OpenMP::Handle          mOpenMP;      //!< OpenMP system component: thread count and thread number.
#else
	Randomizer::Handle mRandomizer;  //!< Randomizer system component.
#endif

	Register::Handle mRegister;    //!< Register system component.

	//! Objects whose references are not counted by the handles of the system's trees and programs (see getUncountedOwner()).
	UncountedOwner mUncountedOwner;
};

}

#endif // Beagle_Core_System_hpp
