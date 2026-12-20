---
title: Architecture
nav_order: 6
---

# Architecture

This page describes the classes that make up Open BEAGLE 4.0 and how they
work together. The [user guide](user-guide.md) explains how to use them in a
program, and the [reference manual](refman/index.html) documents each class.
Code blocks are quoted from the Open BEAGLE sources, without change.

## Layers

![The layers of Open BEAGLE: C++ Standard Template Library, object oriented foundations, generic EC framework, then GA, GP and other EC modules](images/architecture.png)

Open BEAGLE has three layers. At the bottom, the object oriented foundations
(the Core library) extend C++ with reference-counted objects, allocators,
containers, a factory, XML input and output, and exceptions. On them, the
generic evolutionary computation (EC) framework (Core and EC) defines what all
evolutionary algorithms share: populations, fitness, statistics, parameters,
operators and the evolver. On top, independent modules specialize it for one
representation or algorithm. Below the foundations, besides the C++17
standard library, Open BEAGLE uses Eigen for linear algebra, pugixml for XML
(linked privately, not visible in the public headers) and, optionally, zlib for
compressed files.

## Libraries and namespaces

Each module is a library, with a CMake target, a namespace and a header that
includes all of it:

| Target | Namespace | Header | Depends on | Contents |
|---|---|---|---|---|
| `Beagle::Core` | `Beagle` | `Beagle/Core.hpp` | Eigen, threads | Foundations, population, system, evolver |
| `Beagle::EC` | `Beagle::EC` | `Beagle/EC.hpp` | Core | Generic operators, simple fitness, algorithms |
| `Beagle::BitStr` | `Beagle::BitStr` | `Beagle/BitStr.hpp` | EC | Bit strings |
| `Beagle::IntVec` | `Beagle::IntVec` | `Beagle/IntVec.hpp` | EC | Integer vectors and permutations |
| `Beagle::FltVec` | `Beagle::FltVec` | `Beagle/FltVec.hpp` | EC | Real-valued vectors |
| `Beagle::ES` | `Beagle::ES` | `Beagle/ES.hpp` | FltVec | (1+1)-ES, one-fifth rule |
| `Beagle::SAES` | `Beagle::SAES` | `Beagle/SAES.hpp` | EC | Self-adaptive evolution strategy |
| `Beagle::CMA` | `Beagle::CMA` | `Beagle/CMA.hpp` | FltVec | CMA-ES |
| `Beagle::EMO` | `Beagle::EMO` | `Beagle/EMO.hpp` | EC | Multi-objective fitness and algorithms |
| `Beagle::GP` | `Beagle::GP` | `Beagle/GP.hpp` | EC | Tree-based genetic programming |
| `Beagle::STGP` | `Beagle::STGP` | `Beagle/STGP.hpp` | GP | Constrained and strongly typed GP |
| `Beagle::LinGP` | `Beagle::LinGP` | `Beagle/LinGP.hpp` | EC | Linear GP |
| `Beagle::Coev` | `Beagle::Coev` | `Beagle/Coev.hpp` | GP | Co-evolution |
| `Beagle::Island` | `Beagle::Island` | `Beagle/Island.hpp` | EC | Island model |
| `Beagle::IslandMPI` | `Beagle::Island` | `Beagle/IslandMPI.hpp` | Island, MPI | MPI transport of the island model (`BEAGLE_MPI` builds only) |

A program links the targets of the modules it uses; each brings its
dependencies. [Building and installing](building.md) explains the options. The
[module pages](modules/index.md) describe each module.

## What replaced PACC

Open BEAGLE 3.x and the 4.0.0 alphas were built on PACC (Portable Agile C++
Classes), a separate library of XML, mathematics, threading and utility
classes by the same authors. Version 4.0 no longer uses it. Each part was
replaced by Open BEAGLE code or by the C++ standard library:

| Function | 4.0 |
|---|---|
| XML parsing and writing | `Beagle::XML` (`Beagle/Core/XML.hpp`): `Document`, `Node`, `ConstIterator`, `ConstFinder` and `Streamer`, on pugixml. The API keeps the names of PACC's XML classes. |
| Matrices and vectors | `Beagle::Matrix` and `Beagle::Vector`, which hold an Eigen matrix and vector, reached with `eigen()`. |
| Random numbers | `Beagle::Randomizer` is a 32-bit Mersenne Twister that computes its words by blocks of 624, as MTRand did (they are the words of `std::mt19937`), with the same sequences and state format as before. |
| Quasi-random sequences | `Beagle::QuasiRandom`. |
| Timing | `Beagle::Timer`, on `std::chrono::steady_clock`. |
| Threads | `std::thread` and `std::mutex` (Coev, Island). Parallel evaluation and variation use OpenMP (`BEAGLE_OMP_MODE`). |

The [migration page](migration-3x.md#pacc-removed) lists what code written for
PACC must change.

**OpenMP.** In a build with `BEAGLE_OMP_MODE` set to `STATIC` or `DYNAMIC`
(the default `AUTO` gives `STATIC` when the compiler supports OpenMP),
the system has an `OpenMP` component, which registers `ec.omp.threads`, and a
`RandomizerMulti` with one random number generator per thread, seeded from
`ec.rand.seed`. State that operators or primitives write during evaluation is
kept per thread in a `PerThreadT`. See [OpenMP](building.md#openmp).

## Foundations

### Objects

Most classes derive from the abstract class `Beagle::Object`
(`Beagle/Core/Object.hpp`), whose interface includes:

```cpp
	Object();
	Object(const Object& inOriginal);
	virtual ~Object();

	Object& operator=(const Object& inOriginal);

	virtual const std::string& getName() const;
	virtual bool               isEqual(const Object& inRightObj) const;
	virtual bool               isLess(const Object& inRightObj) const;
	virtual void               read(Beagle::XML::ConstIterator inIter);
	virtual std::string        serialize(bool inIndent=false, unsigned int inIndentWidth=0) const;
	virtual void               write(Beagle::XML::Streamer& ioStreamer, bool inIndent=true) const;
```

The comparison operators (`==`, `<`, ...) call `isEqual` and `isLess`; `read`
and `write` read and write the object in XML (see [XML](#xml-input-and-output));
`getName` gives its name. An object also has a reference counter, used by the
smart pointers. The counter is atomic, so that objects can be shared between
threads.

### Smart pointers

A smart pointer, class `Beagle::Pointer`, refers to an `Object` and keeps its
reference counter: it increments it when it starts referring to the object
and decrements it when it stops. When the counter reaches 0, the object
deletes itself. An object handled this way must be allocated with `new` and
never deleted explicitly.

![Two pointers sharing an object: the reference counter goes from 1 to 2 when the second pointer is assigned, back to 1 when the first is reset, and the object is destroyed when it reaches 0](images/pointer.png)

`Pointer` does not derive from `Object`. It can be null, has the operators
`*` and `->`, and compares with `==` and `!=` to another pointer or to a plain
pointer. Since it returns `Object` references, the template
`PointerT<T,BaseType>` gives a pointer to `T`: its `*` and `->` return a `T`,
and it derives from `BaseType`, the pointer type of the base class, so that a
`Derived::Handle` converts to a `Base::Handle` without a cast. Every class
declares its pointer type as the nested type `Handle`:
`typedef PointerT<MyClass, BaseClass::Handle> Handle;`.

To go the other way, from a base type to a derived type, use `castHandleT<T>`
on a handle and `castObjectT<T>` on a reference or plain pointer. In a Debug
build they check the type at run time: a wrong cast of a handle or a reference
throws a `BadCastException`, and a wrong cast of a plain pointer returns a null
pointer.

### Allocators

An allocator is an object that creates objects of a given type:

```cpp
	virtual Object* allocate() const;
	virtual Object* clone(const Object& inOriginal) const;
	virtual void    copy(Object& outCopy, const Object& inOriginal) const;
```

`allocate` creates a new object with the default constructor, `clone` a copy
of an object with the copy constructor, and `copy` copies one object into
another. The template `AllocatorT<T,BaseType>` implements these methods for a
concrete class `T`, and `AbstractAllocT<T,BaseType>` is the allocator type of
an abstract class, whose methods cannot be implemented. Every class declares
its allocator type as the nested type `Alloc`. Allocators are what the
[factory](#factory-and-concepts) stores: they let the framework create objects
whose exact type is chosen at run time.

### Containers

`Beagle::Container` is an `Object` that is also a
`std::vector<Object::Handle>`: a vector of smart pointers, usable with the
standard algorithms, and itself an object (a container of containers is
possible). `ContainerT<T,BaseType>` is the typed form, whose elements are
`T::Handle`. Every class declares its container type as the nested type `Bag`:
`Individual::Bag` is a container of individuals. A container may hold objects
of types derived from its element type.

### Factory and concepts

The factory (`Beagle::Factory`) maps type names to allocators. Packages fill
it when they are added to the system, so that the configuration files, the
milestones and the code can create any registered class from its name
(`Factory::getAllocator`). The names are `<Module>-<Class>` for module classes
(`BitStr-CrossoverOnePointOp`) and the bare class name for Core and EC classes
(`SelectTournamentOp`); the full C++ name (`Beagle::EC::SelectTournamentOp`) is
also registered. Two modules are exceptions: EMO registers bare names
(`NSGA2Op`, `NPGA2Op`, `AlgoNSGA2`, `FitnessMultiObj`, `FitnessMultiObjMin`,
`ParetoFrontCalculateOp`, `ParetoFrontHOF`, `StatsCalcFitnessMultiObjOp`,
`PackageMultiObj`; there is no `EMO-NSGA2Op`), and STGP registers its
operators under `GP-` names (`GP-CrossoverConstrainedOp`). `-OBdump` shows
the names a run uses.

The factory also maps *concepts* to type names. A concept names a role, such
as `Genotype`, `CrossoverOp` or `Fitness`; packages and programs set which type
fills it (`Factory::setConcept`), and the framework asks for the type of the
role (`Factory::getConceptAllocator`). The bit string package sets the
`Genotype` concept to `BitStr-BitString`, so the population is made of bit
strings; the default algorithm takes its crossover from the `CrossoverOp`
concept. Changing a concept changes every place that uses it. A milestone
lists the concepts of the run in its `Factory` element:

```xml
    <Factory>
      <Concept name="Algorithm" type="AlgoSequential"/>
      <Concept name="Context" type="Context"/>
      <Concept name="CrossoverOp" type="BitStr-CrossoverUniformOp"/>
      <Concept name="Deme" type="Deme"/>
      <Concept name="EvaluationOp" type="OneMaxEvalOp"/>
      <Concept name="Factory" type="Factory"/>
      ...
```

### XML input and output

Configuration files, logs and milestones are XML. Each class reads itself from
a node of a parsed document and writes itself to a `Beagle::XML::Streamer`.
`EC::FitnessSimple` (`src/Beagle/EC/FitnessSimple.cpp`) reads its element,
checking the tag and attributes:

```cpp
void FitnessSimple::read(Beagle::XML::ConstIterator inIter)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType()!=Beagle::XML::eData) || (inIter->getValue()!="Fitness"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Fitness> expected!");

	const std::string& lValid = inIter->getAttribute("valid");
	if(lValid.empty() || (lValid == "yes")) {

		// Check type of fitness read
		const std::string& lType = inIter->getAttribute("type");
		if((lType.empty() == false) && (lType != getType())) {
			std::ostringstream lOSS;
			lOSS << "type given '" << lType << "' mismatch type of the fitness '";
			lOSS << getType() << "'!";
			throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
		}

		// Read value
		Beagle::XML::ConstIterator lChild = inIter->getFirstChild();
		if(!lChild) throw Beagle_IOExceptionNodeM(*inIter, "no fitness value present!");
		if(lChild->getType() != Beagle::XML::eString)
			throw Beagle_IOExceptionNodeM(*inIter, "no fitness value present!");
		mValue = str2dbl(lChild->getValue());
		setValid();

	} else if(lValid == "no") {
		setInvalid();
	} else {
		throw Beagle_IOExceptionNodeM(*inIter, "bad fitness validity value!");
	}

	Beagle_StackTraceEndM();
}
```

Writing is split in two: `Fitness::write` writes the element and its
attributes, and calls `writeContent`, which the subclass defines:

```cpp
void Fitness::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("Fitness", inIndent);
	ioStreamer.insertAttribute("type", getType());
	if(isValid()) {
		ioStreamer.insertAttribute("valid", "yes");
		writeContent(ioStreamer, inIndent);
	} else {
		ioStreamer.insertAttribute("valid", "no");
	}
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
```

```cpp
void FitnessSimple::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.insertStringContent(dbl2str(mValue));
	Beagle_StackTraceEndM();
}
```

The result is the `Fitness` element seen in logs and milestones:
`<Fitness type="FitnessSimple" valid="yes">50</Fitness>`. Classes whose
reading needs the system (to create objects through the factory, or to look up
a parameter) define `readWithSystem` or `readWithContext` instead of `read`.
The [file formats](file-formats.md) page describes the files.

### Wrappers and arrays

The template `WrapperT<T>` adapts a value type to the `Object` interface,
using its operators and stream operators; `getWrappedValue` and
`setWrappedValue` access the value, and a wrapper converts to and from `T`.
The wrappers of the C++ types:

| C++ type | Wrapper | Array |
|---|---|---|
| `bool` | `Bool` | `BoolArray` |
| `char` | `Char` | |
| `unsigned char` | `UChar` | |
| `short` | `Short` | `ShortArray` |
| `unsigned short` | `UShort` | `UShortArray` |
| `int` | `Int` | `IntArray` |
| `unsigned int` | `UInt` | `UIntArray` |
| `long` | `Long` | `LongArray` |
| `unsigned long` | `ULong` | `ULongArray` |
| `float` | `Float` | `FloatArray` |
| `double` | `Double` | `DoubleArray` |
| `std::string` | `String` | |

The arrays are `ArrayT<T>`, an `Object` that is also a `std::vector<T>`. The
parameters of the register are such objects.

### Exceptions

Open BEAGLE reports errors with exceptions. All derive from
`Beagle::Exception`, which derives from `Object` and `std::exception`, so a
`catch(std::exception&)` also catches them.

| Exception | Used for |
|---|---|
| `Exception` | Base class. `terminate()` prints it and aborts the program. |
| `TargetedException` | Base class of the exceptions that record the source file and line where they were thrown. |
| `AssertException` | A failed assertion (`Beagle_AssertM`, `Beagle_NonNullPointerAssertM`, bound checks); the checks are compiled in Debug builds only. |
| `BadCastException` | A failed `castHandleT` or `castObjectT` (Debug builds). |
| `InternalException` | An unexpected internal state. |
| `IOException` | Errors in XML files or in `read` and `write` methods. |
| `ObjectException` | An error about a given object, whose serialization is printed. |
| `RunTimeException` | Other errors detected at run time. |
| `ValidationException` | An invalid parameter value. It derives from `Exception` directly and records no file and line. Its macro `Beagle_ValidateParameterM` checks only in Debug builds. |
| `GP::ExecutionException` | Base class of the errors raised while interpreting a GP tree. |
| `GP::ResourcesExceededExecutionException` | Base class of the resource limits of GP tree interpretation. |
| `GP::MaxNodesExecutionException`, `GP::MaxTimeExecutionException` | A GP tree interpretation exceeded its number of nodes or its time. |

Most concrete exceptions have a macro that fills in the file and line, for
example `throw Beagle_RunTimeExceptionM("message");` (*fragment*).

## The EC framework

The framework has three parts: the population, the system that holds the
state of a run, and the operators applied by the evolver.

### Population

![Vivarium, Deme, Individual and Genotype: each is a bag of the next](images/popstruct.png)

The population has four levels, each a container of the next:

- `Vivarium`: the whole population, a bag of demes;
- `Deme`: a population that evolves on its own; demes exchange individuals
  through migration operators;
- `Individual`: a bag of genotypes, with a fitness;
- `Genotype`: the representation, defined by the modules
  (`BitStr::BitString`, `GP::Tree`, `FltVec::FloatVector`, ...).

Vivarium, demes and individuals also hold *members*, named objects of type
`Member`: the vivarium and each deme have a hall of fame (`HallOfFame`, copies
of the best individuals found, `ec.hof.vivasize` and `ec.hof.demesize`) and
statistics (`Stats`). The types are factory concepts (`Vivarium`, `Deme`,
`Individual`, `Genotype`), so packages and programs choose them without
changing the framework.

### Fitness and statistics

The fitness of an individual is an object of a class derived from `Fitness`,
returned by the evaluation operator. The classes provided:
`EC::FitnessSimple` (one value to maximize), `EC::FitnessSimpleMin` (one value
to minimize), `EMO::FitnessMultiObj` and `EMO::FitnessMultiObjMin` (several
objectives, Pareto dominance in `isDominated`), `GP::FitnessKoza` (Koza's
fitness measures with hits). A fitness can be invalid: the evaluation operator
evaluates only the individuals whose fitness is invalid.

`Stats` holds the statistics of a deme or of the vivarium for a generation:
*measures*, each with an average, standard deviation, maximum and minimum of a
value over the population (the fitness, the tree size...), and *items*, single
named values (`processed`, `total-processed`). They are computed by an operator
derived from `EC::StatsCalculateOp`, specific to the fitness type: a new
fitness type needs a companion statistics operator that defines
`calculateStatsDeme`.

### The system

The system (`Beagle::System`) is the entry point to the state of a run. It is
a map of named *components* (`Component`), objects that operators look up by
name and that are written to the `System` element of milestones. It always
holds four:

- the **register** (`Register`): the parameters, by key (see
  [Using the register](user-guide.md#using-the-register));
- the **factory** (`Factory`): the allocators and concepts;
- the **logger** (`Logger`, implemented by `LoggerXML`): every message of the
  framework goes through it. Each message has a level; the console and the
  log file show the messages up to their level, `lg.console.level` and
  `lg.file.level`:

  | Level | Name | Messages |
  |---|---|---|
  | 0 | Nothing | none |
  | 1 | Basic | essential information |
  | 2 | Stats | evolution statistics (console default) |
  | 3 | Info | general information (file default) |
  | 4 | Detailed | details on operations |
  | 5 | Trace | trace of the algorithms |
  | 6 | Verbose | details on everything (Debug builds only) |
  | 7 | Debug | debug (Debug builds with `BEAGLE_FULL_DEBUG` only) |

- the **randomizer** (`Randomizer`): the random number generator, a Mersenne
  Twister. Its seed is `ec.rand.seed`; when it is 0 (the default), the seed is
  drawn from `/dev/urandom`. Its state is saved in milestones, so that a
  restarted run continues the same sequence.

Packages and programs add other components: the GP primitive sets
(`GP-PrimitiveSuperSet`), a data set (`DataSetRegression`), the `OpenMP`
component, and so on. The logger and randomizer types are factory concepts
too, so a program can replace them.

The **context** (`Context`) gives the state of the evolution while operators
run: the system, the evolver, the vivarium, the current deme and individual
and their indices, the generation, and the counts of processed individuals.
Every operator receives it. A module can extend it: `GP::Context` adds the
call stack and the execution limits used to interpret trees.

### Packages and algorithms

A **package** (derived from `PackageAbstract`) configures a system for a
module: `configure` adds the classes of the module to the factory, sets
concepts and default parameter values, and `listDependencies` names the
packages it needs, which `System::addPackage` adds first. Each package is
added once. For example `BitStr::Package` depends on `EC::Package`, which
depends on the Core package.

An **algorithm** (derived from `Algorithm`) fills the operator sets of an
evolver from the concepts of the factory. The EC package provides
`EC::AlgoSequential` (its default, the `Algorithm` concept),
`EC::AlgoGenerational` and `EC::AlgoSteadyState`; modules add others (for
example NSGA-II in EMO). `Evolver::initialize` applies the default algorithm,
then a configuration file can replace the operator sets.

### Operators and evolver

An operator (derived from `Operator`) is one step of an evolutionary
algorithm: initialization, evaluation, selection, crossover, statistics,
termination test, milestone writing... Its interface:

```cpp
	virtual void operate(Deme& ioDeme, Context& ioContext) = 0;

	virtual void init(System& ioSystem);
	virtual void read(Beagle::XML::ConstIterator);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void registerParams(System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent=true) const;
```

`registerParams` registers its parameters, `init` prepares it once the
parameters are final, and `operate` applies it to a deme. `readWithSystem`
and `write` read and write it in the `Evolver` element of configuration files
and milestones.

The evolver (`Evolver`) holds two operator sets, the bootstrap set
(`getBootStrapSet`), applied to each deme at generation 0, and the main-loop
set (`getMainLoopSet`), applied to each deme at every following generation.
`Evolver::evolve` loops until a termination operator clears the continue flag
of the context, then logs the halls of fame. This is the Strategy design
pattern applied to evolutionary algorithms: the algorithm is a sequence of
interchangeable operator objects, chosen at run time.

### Breeder model

The breeder model applies operators to one individual at a time. A
`BreederOp` can, besides `operate`, *breed* one individual:

```cpp
	virtual Individual::Handle breed(Individual::Bag& inBreedingPool,
	                                 BreederNode::Handle inChild,
	                                 Context& ioContext) = 0;

	/*!
	 *  \return Return selection probability of breeder operator.
	 *  \param inChild Child node in the breeder tree.
	 */
	virtual double getBreedingProba(BreederNode::Handle inChild) = 0;
```

Breeder operators form a tree of `BreederNode` objects, each holding an
operator, a first child and a next sibling. The root of the tree is held by a
*replacement strategy* (`ReplacementStrategyOp`), an operator of the main
loop: to create each individual of the next generation, it draws one of its
children with probabilities given by their `getBreedingProba`, and calls its
`breed`. The leaves are selection operators. The
[user guide](user-guide.md#breeder-trees) shows a breeder tree in a
configuration file and lists the replacement strategies.

### Evaluation and termination

`EvaluationOp` evaluates the individuals of a deme whose fitness is invalid,
by calling `evaluate`, which a problem defines:

```cpp
	virtual Fitness::Handle evaluate(Individual& inIndividual, Context& ioContext) = 0;
```

It also updates the halls of fame and the counts of evaluated individuals.
`GP::EvaluationOp` is its form for GP, with a `GP::Individual` and a
`GP::Context`.

`EC::TerminationOp` decides when to stop, with `terminate`:

```cpp
	virtual bool terminate(const Beagle::Deme& inDeme, Beagle::Context& ioContext) = 0;
```

The EC package provides `TermMaxGenOp` (number of generations), `TermMaxEvalsOp`
(number of evaluations), `TermMaxFitnessOp` and `TermMinFitnessOp` (a fitness
threshold); GP adds `GP::TermMaxHitsOp` (a number of hits of
`GP::FitnessKoza`).
