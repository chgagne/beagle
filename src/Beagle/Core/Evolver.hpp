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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Core/Evolver.hpp
 *  \brief  Definition of the class Evolver.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Evolver, which configures a run (configuration files and
 *  command line) and runs the generational loop over the demes.
 */

#ifndef Beagle_Core_Evolver_hpp
#define Beagle_Core_Evolver_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/Core/Operator.hpp"
#include "Beagle/Core/Map.hpp"
#include "Beagle/Core/OperatorMap.hpp"
#include "Beagle/Core/Vivarium.hpp"
#include "Beagle/Core/UInt.hpp"
#include "Beagle/Core/Package.hpp"


namespace Beagle
{

/*!
 *  \class Evolver Beagle/Core/Evolver.hpp "Beagle/Core/Evolver.hpp"
 *  \brief Runs an evolution: reads the configuration, then applies the operator
 *    sets to each deme, generation after generation.
 *  \ingroup Core
 *  \ingroup Op
 *
 *  The evolver holds two lists of operators: the **bootstrap set**, applied to
 *  each deme at generation 0 (typically initialization, evaluation, statistics,
 *  termination check, milestone), and the **main-loop set**, applied to each
 *  deme at every later generation (selection, variation, evaluation,
 *  statistics, termination check, milestone). The algorithm is entirely in these
 *  sets: the evolver itself only sequences them. A program typically does
 *  \code
 *  System::Handle lSystem = new System;
 *  lSystem->addPackage(new BitStr::Package(50));
 *  lSystem->setEvaluationOp("OneMaxEvalOp", new OneMaxEvalOp::Alloc);
 *  Evolver::Handle lEvolver = new Evolver;
 *  lEvolver->initialize(lSystem, argc, argv);
 *  Vivarium::Handle lVivarium = new Vivarium;
 *  lEvolver->evolve(lVivarium, lSystem);
 *  \endcode
 *
 *  \par Configuration (initialize())
 *  The steps, in order, for initialize(System::Handle, int, char**):
 *  -# the System replaces its components by those named by the factory's
 *     concepts, and registers their parameters;
 *  -# configureDefaultAlgorithm() fills the two sets with the factory's
 *     `Algorithm` concept, if one is set (the EC package sets `AlgoSequential`;
 *     other packages, such as ES, SAES, CMA and EMO, set their own);
 *  -# the `<Evolver>` of `beagle.conf`, in the working directory, replaces the
 *     sets it names; a missing or invalid file is only logged;
 *  -# registerParams() registers the evolver's parameters and those of every
 *     operator in the sets;
 *  -# the `<System>` of `beagle.conf` is read (register values, components),
 *     with the same tolerance;
 *  -# the command line is parsed (options below), left to right;
 *  -# the System components are initialized, then every operator not yet
 *     initialized (initOperators()).
 *
 *  The other overload, initialize(System::Handle, const std::string&), does
 *  the same with the given file in place of `beagle.conf` (where a reading error
 *  is not caught) and without a command line.
 *
 *  \par Command-line options
 *  Arguments that start with `-OB` hold one option `name=value`, or several
 *  separated by commas (`-OBec.pop.size=50,ec.term.maxgen=10`). Other arguments
 *  are ignored; `-EC`, the prefix before 4.0, stops the program with a message.
 *  | Option | Effect |
 *  |---|---|
 *  | `conf=file` | Reads the evolver, the System, then the register again from the file, registering the parameters of the new operators and components in between. `ec.conf.file` is a deprecated synonym. |
 *  | `evolver=file` | Reads only the `<Evolver>` of the file. |
 *  | `system=file` | Reads only the `<System>` of the file. |
 *  | `register=file` | Reads only the register entries of the file. |
 *  | `restart=file` | Reads a milestone: evolver, System, and the position (generation and deme) to restart from; evolve() reads its vivarium. `ms.restart.file` is a deprecated synonym. |
 *  | `dump=file` | Writes the evolver and the System as they are at this point of the command line into the file (an existing file is renamed with a `~` suffix), then exits. |
 *  | `help`, `usage` | Prints the long or short usage to the standard error and exits. |
 *  | any register key | Sets the entry (or, for a legacy key, the current keys it maps to) from the value text. |
 *  A malformed option, an unknown key or a key removed in 4.0 prints the usage
 *  to the standard error and exits with status -1; a value that the entry
 *  cannot read throws Beagle::IOException naming the key.
 *
 *  \par Main loop (evolve())
 *  The context starts at the generation and deme index of the milestone (0 and
 *  0 for a new run). For a new run the vivarium is emptied and given one deme
 *  per value of `ec.pop.size`, allocated with the `Deme` concept, empty (the
 *  initialization operator fills them); for a restart it is read from the
 *  milestone and the run goes on at the deme after the one at which the
 *  milestone was written. Then, while the context's continue flag is set:
 *  \verbatim
    for each deme i, from the context's deme index to the last:
        set the context's deme index and handle to deme i
        apply each operator of the set (bootstrap at generation 0, main loop after)
        stop the pass if the continue flag was cleared, or if an operator
          changed the context's deme index or generation
        after the last deme: generation + 1, deme index 0
    \endverbatim
 *  A termination operator ends the run by clearing the continue flag (and,
 *  when the goal is reached, setting the termination as successful). At the end
 *  the halls-of-fame of the demes and of the vivarium are logged at the info
 *  level, then the end message. If an operator makes the evolver read its
 *  sets again (readWithSystem()) while it runs, the new configuration is logged
 *  after that operator.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.pop.size` | UIntArray | 100 | Number of demes (the array's length) and size of each deme. |
 *  | `ec.test.indi` | String | (empty) | When not empty, file of an individual to evaluate instead of evolving (see evolve()). |
 *  The parameters of the operators of both sets are registered at the same time.
 *
 *  \par XML
 *  The evolver is the `<Evolver>` element of a configuration file or milestone,
 *  under the `<Beagle>` root. Each operator is an element named after its
 *  factory name (or an alias), with its own content and attributes:
 *  \code{.xml}
 *  <Evolver>
 *    <BootStrapSet>
 *      <BitStr-InitUniformOp/>
 *      <OneMaxEvalOp/>
 *      <StatsCalcFitnessSimpleOp/>
 *      <TermMaxGenOp/>
 *      <MilestoneWriteOp/>
 *    </BootStrapSet>
 *    <MainLoopSet>
 *      <SelectTournamentOp/>
 *      ...
 *    </MainLoopSet>
 *  </Evolver>
 *  \endcode
 *  A set present in the element replaces the current one; an absent set is
 *  kept. Reading allocates each operator from the factory.
 *
 *  \par Threading and life cycle
 *  The evolver runs in the calling thread; the operators parallelize their own
 *  work under OpenMP. An operator is registered once (registerOperatorParams()
 *  skips those already registered) and initialized once (initOperators()), even
 *  when several configuration files are read.
 *
 *  \sa Beagle::System, Beagle::Vivarium, Beagle::Operator, Beagle::Algorithm,
 *      Beagle::Context
 */
class Evolver : public Object
{

public:

	//! Evolver allocator type.
	typedef AllocatorT<Evolver, Object::Alloc> Alloc;
	//! Evolver handle type.
	typedef PointerT<Evolver, Object::Handle> Handle;
	//! Evolver bag type.
	typedef ContainerT<Evolver, Object::Bag> Bag;

	Evolver(void);
	//! Destructor.
	virtual ~Evolver()
	{ }

	virtual void configureDefaultAlgorithm(System& ioSystem);
	virtual void evolve(Vivarium::Handle ioVivarium, System::Handle ioSystem);
	virtual void initialize(System::Handle ioSystem, int inArgc, char** inArgv);
	virtual void initialize(System::Handle ioSystem, const std::string& inConfigFilename);
	virtual void initOperators(System& ioSystem);
	virtual void read(Beagle::XML::ConstIterator inIter);
	virtual void readFromFile(const std::string& inFileName, System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void registerParams(System& ioSystem);
	virtual void registerOperatorParams(System& ioSystem);
	virtual void write(Beagle::XML::Streamer& outStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the bootstrap operator set, applied to each deme at generation 0.
	 *  \return The bootstrap set.
	 */
	inline const Operator::Bag& getBootStrapSet(void) const
	{
		Beagle_StackTraceBeginM();
		return mBootStrapSet;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the bootstrap operator set, which may be modified before evolve().
	 *  \return The bootstrap set.
	 */
	inline Operator::Bag& getBootStrapSet(void)
	{
		Beagle_StackTraceBeginM();
		return mBootStrapSet;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the main-loop operator set, applied to each deme after generation 0.
	 *  \return The main-loop set.
	 */
	inline const Operator::Bag& getMainLoopSet(void) const
	{
		Beagle_StackTraceBeginM();
		return mMainLoopSet;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the main-loop operator set, which may be modified before evolve().
	 *  \return The main-loop set.
	 */
	inline Operator::Bag& getMainLoopSet(void)
	{
		Beagle_StackTraceBeginM();
		return mMainLoopSet;
		Beagle_StackTraceEndM();
	}

protected:

	void logWelcomeMessages(System& ioSystem);
	void parseCommandLine(System& ioSystem, int inArgc, char** inArgv);
	void readMilestone(const std::string& inFileName, System& ioSystem);
	void readVivarium(const std::string& inFileName, Vivarium& outVivarium, Context& ioContext);
	void showHelp(System&            ioSystem,
	              const std::string& inProgram,
	              std::ostream&      outStream = std::cerr) const;
	void showUsage(System&            ioSystem,
	               const std::string& inProgram,
	               std::ostream&      outStream = std::cerr) const;
	void testIndividual(Vivarium::Handle ioVivarium, Context& ioContext);

	Operator::Bag     mBootStrapSet;      //!< Bootstrap operator set.
	Operator::Bag     mMainLoopSet;       //!< Main-loop operator set.
	UIntArray::Handle mPopSize;           //!< Number and sizes of the demes (`ec.pop.size`).
	String::Handle    mTestIndi;          //!< File of an individual to test instead of evolving (`ec.test.indi`).
	std::string       mVivariumFileName;  //!< Milestone the vivarium is read from on restart; empty for a new run.
	unsigned int      mGeneration;        //!< Generation at which the milestone read was written; 0 for a new run.
	unsigned int      mDemeIndex;         //!< Deme index at which the milestone read was written; 0 for a new run.
	bool              mConfigChanged;     //!< Set when the operator sets are read; the evolver is then logged in evolve().
};

}

#endif // Beagle_Core_Evolver_hpp
