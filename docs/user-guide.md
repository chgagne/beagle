---
title: User guide
nav_order: 5
---

# User guide

This page is for programmers who write an application with Open BEAGLE: the
rules the framework expects its classes to follow, how a program sets up a
run, how parameters are registered and set, and how to change the
evolutionary algorithm or add operators of your own. The
[tutorials](tutorials/index.md) show complete programs; the
[architecture](architecture.md) page describes the classes involved.

Code blocks marked *fragment* are written for this page; the others are quoted
from the Open BEAGLE sources or examples, without change.

## Guidelines

Open BEAGLE relies on a few mechanisms (reference-counted objects, allocators,
the factory) that work only if application classes follow these rules.

**1. Classes used with Open BEAGLE derive, directly or not, from
`Beagle::Object`.** The framework handles data through the `Object`
interface: comparison, XML reading and writing, reference counting. This
usually comes for free by deriving from an Open BEAGLE class (an operator, a
genotype, a fitness). A value of your own that has no Open BEAGLE base can be
wrapped with the `WrapperT` template (see
[wrappers](architecture.md#wrappers-and-arrays)); `Double`, `UInt` and the
other wrappers of the C++ types are defined this way.

**2. Objects referred to by smart pointers are allocated on the heap with
`new`, and never deleted by hand.** A smart pointer (`Pointer` and its typed
form `PointerT`, see [smart pointers](architecture.md#smart-pointers)) deletes
the object when the last pointer to it goes away. An object on the stack, or
deleted explicitly, breaks this.

**3. Every class defines the nested types `Handle`, `Alloc` and `Bag`.** They
are the smart pointer, the allocator and the container of the class. Each is a
template that names the class and the same nested type of its direct base
class, as in the `onemax` example (`OneMaxEvalOp.hpp`):

```cpp
	//! OneMaxEvalOp allocator type.
	typedef Beagle::AllocatorT<OneMaxEvalOp,Beagle::EvaluationOp::Alloc>
	Alloc;
	//!< OneMaxEvalOp handle type.
	typedef Beagle::PointerT<OneMaxEvalOp,Beagle::EvaluationOp::Handle>
	Handle;
	//!< OneMaxEvalOp bag type.
	typedef Beagle::ContainerT<OneMaxEvalOp,Beagle::EvaluationOp::Bag>
	Bag;
```

`AllocatorT` is for a concrete class; an abstract class uses `AbstractAllocT`
for its `Alloc`, since an abstract class cannot be allocated.

**4. Casts between Open BEAGLE types use `castHandleT` for smart pointers and
`castObjectT` for references and plain pointers.** For example, in
`OneMaxEvalOp::evaluate`:

```cpp
	BitStr::BitString::Handle lBitString = castHandleT<BitStr::BitString>(inIndividual[0]);
```

In a Debug build these casts check the type at run time (`dynamic_cast`) and
a wrong cast of a handle or a reference throws a `Beagle::BadCastException`;
in other builds they are `static_cast`, without a check (`BEAGLE_NDEBUG` is
defined for every configuration but Debug). Build in Debug when a program
crashes.

**5. Calls to Open BEAGLE run inside a `try` block that catches
`Beagle::Exception`.** Errors are reported by exceptions, all derived from
`Beagle::Exception`, itself derived from `std::exception`. Code throws them
through macros that record the source file and line, for example in the
`symbreg` example (`SymbRegEvalOp::init`):

```cpp
	if(mDataSet == NULL) {
		throw Beagle_RunTimeExceptionM("'DataSetRegression' component not found in System, impossible to proceed further!");
	}
```

The simplest handling is a `try` block around the whole `main`, as in every
example, whose `catch` calls `terminate` on the exception: it prints the
exception type, its message and where it was thrown, then calls `abort()`.
The exception classes are listed in [Exceptions](architecture.md#exceptions).

## Building a system for an evolution

Every example's `main` follows the same steps (see the
[GA tutorial](tutorials/ga.md#the-main-routine) for a commented one):

1. Create a `System`. It holds the register of parameters, the factory, the
   logger and the random number generator, and any component added to it.
2. Add the packages of the representation used, with `System::addPackage`.
   A package adds its classes to the factory, sets default types for
   concepts (genotype, crossover, mutation, ...) and adds the packages it
   depends on. The [module pages](modules/index.md) list the packages.
3. Add the components the problem needs, with `System::addComponent` (a data
   set, a simulator), and set the evaluation operator with
   `System::setEvaluationOp`, which also registers it in the factory under the
   given name.
4. Create an `Evolver` and call `Evolver::initialize` with the system and the
   command-line arguments.
5. Create a `Vivarium` and call `Evolver::evolve`.

The population is not built in `main`. `Evolver::evolve` creates the demes
from the factory concepts `Vivarium`, `Deme`, `Individual`, `Genotype` and
`Fitness`, with the number and size of demes given by `ec.pop.size`, and the
initialization operator fills them. To use other types, set the concepts. The
`tsp` example (`TSPMain.cpp`) does so before `initialize`, to use the
permutation operators of the integer vector package and a fitness to
minimize:

```cpp
		System::Handle lSystem = new System;
		// Install the GA integer vector package
		const unsigned int lNumberOfTowns = 25;
		lSystem->addPackage(new IntVec::Package(lNumberOfTowns-1));
		// Add distance map component
		lSystem->addComponent(new TSPDistanceMap(lNumberOfTowns));
		// Add evaluation operator allocator
		lSystem->setEvaluationOp("TSPEvalOp", new TSPEvalOp::Alloc);
		// Set initialization, crossover and mutation operators to use
		lSystem->getFactory().setConcept("InitializationOp", "IntVec-InitIndicesOp");
		lSystem->getFactory().setConcept("CrossoverOp", "IntVec-CrossoverIndicesOp");
		lSystem->getFactory().setConcept("MutationOp", "IntVec-MutationShuffleOp");
		// Set the use of a minimization fitness
		lSystem->getFactory().setConcept("Fitness", "FitnessSimpleMin");
```

The concepts set by the packages and by the program are written in the
`Factory` element of milestones and configuration dumps (see
[file formats](file-formats.md#the-system-element)).

## Using the register

The register (`Beagle::Register`) holds every parameter of a run. A parameter
is an Open BEAGLE object (a `UInt`, a `Double`, a `String`, an array...)
stored under a key such as `ec.term.maxgen`, with a description.

### Registering parameters

Operators and components register their parameters in their method
`registerParams`, with `Register::insertEntry`. The termination operator
`EC::TermMaxGenOp` (`src/Beagle/EC/TermMaxGenOp.cpp`) registers the maximum
number of generations:

```cpp
void TermMaxGenOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	Beagle::EC::TerminationOp::registerParams(ioSystem);

	std::ostringstream lOSS;
	lOSS << "Maximum number of generations for the evolution.";
	Register::Description lDescription(
	    "Max generation term criterion",
	    "UInt",
	    "50",
	    lOSS.str()
	);
	mMaxGeneration = castHandleT<UInt>(
	                     ioSystem.getRegister().insertEntry("ec.term.maxgen", new UInt(50), lDescription));

	Beagle_StackTraceEndM();
}
```

`insertEntry` takes the key, the default value as a new object, and a
`Register::Description`: a short description, the name of the type, the
default value as text, and a long description. `-OBusage` prints the type and
the short description, `-OBhelp` the type, the default value and the long
description. It returns the object held by the register: the one
given if the key was not registered yet, otherwise the one already there, so
that several operators registering the same key share one value. The operator
keeps that handle (`mMaxGeneration`) and reads the current value through it
when it runs (`mMaxGeneration->getWrappedValue()`). Values set later, from the
command line or a configuration file, change that object in place, so the
handle always sees them.

An overriding `registerParams` calls the `registerParams` of its base class
first, as above.

### Reading a parameter registered by another object

`Register::getEntry` (or `operator[]`) returns the object of a key, as an
`Object::Handle` to cast to its type, and a null handle if the key is not
registered; `isRegistered` tests it first. From `EC::OversizeOp::operate`:

```cpp
		if (!ioContext.getSystem().getRegister().isRegistered("ec.pop.size")) {
			throw Beagle_RunTimeExceptionM(getName()+" requires register variable 'ec.pop.size'");
		}
		UIntArray::Handle lPopSize = castHandleT<UIntArray>
		                             (ioContext.getSystem().getRegister().getEntry("ec.pop.size"));
```

Keys are not translated in code: a key renamed since 4.0.0-alpha2 must be
written with its current name (see [Migrating from 3.x](migration-3x.md#parameter-keys)).

### Default values set by a program

A program can change the default value of a parameter before
`Evolver::initialize` with `Register::setEntryDefaultValue`; the
[API example](api-example.md#parameters-registersetentrydefaultvalue)
explains how, and why the value must have the exact type that the operator
registers.

## Setting parameters

`Evolver::initialize` gives each parameter its value in this order, a later
step overriding an earlier one:

1. the default value, given at registration (or by `setEntryDefaultValue`);
2. the file `beagle.conf` in the current directory, if it exists;
3. the command line, from left to right: each `-OB` parameter sets its value
   when it is read, and each configuration file given with `-OBconf` is read
   at that point.

### On the command line

Open BEAGLE arguments start with `-OB`, followed by a key, `=` and a value.
Several can follow one `-OB`, separated by commas:

```
./onemax -OBconf=onemax-generational.conf -OBec.term.maxgen=100,ec.rand.seed=1
```

Array values (`UIntArray`, `DoubleArray`, ...) are written with commas in
files; on the command line, where the comma separates parameters, use `/` or
`:` instead: `-OBec.pop.size=20/30` makes two demes of 20 and 30 individuals.

A few names are commands rather than parameters:

| Argument | Effect |
|---|---|
| `-OBconf=<file>` | Read the `Evolver`, `System` and `Register` elements of a configuration file. |
| `-OBevolver=<file>` | Read only the `Evolver` element. |
| `-OBsystem=<file>` | Read only the `System` element. |
| `-OBregister=<file>` | Read only the `Register` element. |
| `-OBrestart=<milestone>` | Continue a run from a milestone (see [quick start](quick-start.md#milestones-and-restart)). |
| `-OBdump=<file>` | Write the complete configuration (evolver and system) to a file, then exit. |
| `-OBusage` | Print the arguments and parameters with a short description, then exit. |
| `-OBhelp` | Print every parameter with its type, default value and description, then exit. |

`ec.conf.file` and `ms.restart.file`, the names used by 3.x, still work as
`conf` and `restart`, with a deprecation message. (The file that
`RegisterReadOp` rereads during a run is `ec.conf.reread.file`.) A key that no object
registered stops the program with "Keyword '...' is not a valid command-line
option!" and the usage.

The parameter `ec.test.indi`, given the name of a file holding one individual,
evaluates that individual, logs its fitness and ends the program without
evolving (see [file formats](file-formats.md#individual-files)).

### In a configuration file

A configuration file is an XML file whose `Register` element sets values:

```xml
    <Register>
      <Entry key="ec.repro.prob">0.6</Entry>
      <Entry key="bitstr.cx1p.prob">0.3</Entry>
      <Entry key="bitstr.mutflip.indpb">0.1</Entry>
      <Entry key="bitstr.mutflip.bitpb">0.1</Entry>
    </Register>
```

The [file formats](file-formats.md#configuration-files) page describes the
whole file, and `-OBdump` writes one with every parameter of a run.

## Customizing the evolutionary algorithm

### The evolver

The evolver applies two sets of operators to each deme: the *bootstrap* set
once, at generation 0, and the *main-loop* set at every following generation,
until a termination operator ends the run. Without a configuration file, the
evolver gets the operators of the default algorithm of the packages (the
factory concept `Algorithm`, `AlgoSequential` in the EC package): an
initialization, evaluation, statistics, termination and milestone at
generation 0, then a selection, a crossover, a mutation, an evaluation, a
migration, statistics, termination and milestone. A configuration file with an
`Evolver` element replaces both sets; the operators are named as registered in
the factory (`-OBdump` shows the names). In code, the sets are
`Evolver::getBootStrapSet` and `Evolver::getMainLoopSet`; see the
[API example](api-example.md#operators-the-evolvers-bootstrap-and-main-loop-sets).

Operators that apply to a whole deme, in sequence, give an implicitly
generational algorithm: the selection operator replaces the deme by the
selected individuals, then the crossover and the mutation modify some of them
in place.

### Breeder trees

The breeder model works one individual at a time. A *replacement strategy*
operator in the main loop holds a tree of *breeder* operators. To create each
new individual, it draws one of its direct children; that child asks its own
children for individuals, applies its operation and returns the result. The
leaves of the tree are selection operators. The steady-state algorithm of the
`onemax` example (`onemax-steadystate.conf`):

```xml
      <SteadyStateOp>
        <OneMaxEvalOp>
          <BitStr-CrossoverOnePointOp>
            <SelectTournamentOp/>
            <SelectTournamentOp/>
          </BitStr-CrossoverOnePointOp>
        </OneMaxEvalOp>
        <OneMaxEvalOp>
          <BitStr-MutationFlipBitOp>
            <SelectTournamentOp/>
          </BitStr-MutationFlipBitOp>
        </OneMaxEvalOp>
        <SelectTournamentOp/>
      </SteadyStateOp>
```

The first branch evaluates the individual made by a one-point crossover of two
individuals selected by tournament; the second evaluates a mutated selected
individual; the third selects an individual and copies it unchanged. Each
branch is drawn with its *breeding probability*: the parameter of the
operator at the head of the branch, below the evaluation operator, which
passes the question to its child: `bitstr.cx1p.prob` for the crossover,
`bitstr.mutflip.indpb` for the mutation, `ec.repro.prob` for the selection
alone. The probabilities are relative weights.

The replacement strategies of the EC package are:

| Operator | Algorithm |
|---|---|
| `GenerationalOp` | Creates a new population of the same size from the breeder tree; the best `ec.elite.keepsize` individuals (1 by default) are kept. |
| `SteadyStateOp` | Replaces the individuals of the population one by one with bred ones, in a random order; the new individuals can be selected at once. Same elitism. |
| `MuCommaLambdaOp` | (μ,λ): breeds λ offspring from the μ parents and keeps the μ best offspring. |
| `MuPlusLambdaOp` | (μ+λ): keeps the μ best of the parents and offspring. |
| `OneCommaLambdaAdaptedOp` | (1,λ) where λ is adapted at each generation from the number of offspring better than the parent. |
| `OversizeOp` | Breeds a number of offspring proportional to the deme size and adds them to the deme, which another operator (`DecimateOp`) then reduces. |
| `HierarchicalFairCompetitionOp` | Hierarchical fair competition: a replacement strategy that is also a migration operator, moving individuals between demes ordered by fitness level. |

The EMO module adds `NSGA2Op` (NSGA-II).

An operator in a configuration file may carry attributes. Those of the
breeder operators name the register key of their parameters, so two
operators of the same class can have separate parameters: with
`<BitStr-CrossoverOnePointOp matingpb="my.cx.prob">` the crossover reads
its probability from a new key, `my.cx.prob`, settable like any other.
Termination operators take a threshold, as in
`<TermMaxFitnessOp fitness="50"/>`.

### Writing an operator

An operator derives from `Beagle::Operator` and defines
`operate(Deme& ioDeme, Context& ioContext)`, called on each deme in turn. The
`Context` gives access to the system (`getSystem()`), the vivarium, the deme
and the generation. Most operators derive from a more specific base class that
already defines `operate` and asks for one method:

| Base class | Method to define | Example |
|---|---|---|
| `EvaluationOp` (`GP::EvaluationOp` for GP) | `evaluate(Individual&, Context&)`, returns a fitness | `OneMaxEvalOp` |
| `EC::TerminationOp` | `terminate(const Deme&, Context&)`, true to stop | `EC::TermMaxGenOp` |
| `EC::InitializationOp` | `initIndividual(Individual&, Context&)` | `BitStr::InitUniformOp` |
| `EC::CrossoverOp` | `mate(Individual&, Context&, Individual&, Context&)` | `GP::CrossoverOp` |
| `EC::MutationOp` | `mutate(Individual&, Context&)`, true if changed | `BitStr::MutationFlipBitOp` |
| `EC::SelectionOp` | `selectOneIndividual(Individual::Bag&, Context&)`, returns an index | `EC::SelectTournamentOp` |
| `EC::StatsCalculateOp` | `calculateStatsDeme(Stats&, Deme&, Context&)` | `EC::StatsCalcFitnessSimpleOp` |

The base classes of crossover, mutation and selection are breeder operators:
the same class works in a sequence of operators and in a breeder tree.

Two more methods are called once per run, before the first generation:

- `registerParams(System&)` registers the parameters (see
  [above](#registering-parameters)). The values may still change after it
  (command line, configuration files), and the random number generator is not
  seeded yet: register, and do nothing else.
- `init(System&)` is called after every parameter has its final value and the
  components are initialized. Check values and build internal data here; the
  random number generator can be used. `SymbRegEvalOp::init` samples its data
  set there ([GP tutorial](tutorials/gp.md#the-evaluation-operator)).

An override of `registerParams` or `init` calls the method of its base class
first.

To name the operator in a configuration file, register its allocator in the
factory before `Evolver::initialize` (*fragment*):

```cpp
lSystem->getFactory().insertAllocator("MyOp", new MyOp::Alloc);
```

`System::setEvaluationOp` does this for the evaluation operator. If the
operator reads attributes from its element in the configuration file, it
overrides `readWithSystem`, and writes them back in `writeContent` (or
`write`) so that milestones and dumps keep them.

### The operators of the EC package

These operators come with the EC package, which every representation package
depends on. Module packages add their own (initialization, crossover,
mutation and statistics for their genotype); see the [module pages](modules/index.md) and the
[reference manual](refman/index.html).

| Kind | Operators |
|---|---|
| Selection | `SelectTournamentOp`, `SelectRouletteOp`, `SelectRandomOp`, `SelectBestOp`, `SelectWorstOp`, `SelectWorstTournOp`, `SelectParsimonyTournOp`, `SelectFirstOp` |
| Replacement strategies | `GenerationalOp`, `SteadyStateOp`, `MuCommaLambdaOp`, `MuPlusLambdaOp`, `OneCommaLambdaAdaptedOp`, `OversizeOp`, `HierarchicalFairCompetitionOp` |
| Population | `DecimateOp`, `RandomShuffleDemeOp`, `InvalidateFitnessOp`, `MigrationRingOp`, `MigrationGridOp`, `MigrationMapOp` |
| Termination | `TermMaxGenOp`, `TermMaxEvalsOp`, `TermMaxFitnessOp`, `TermMinFitnessOp` |
| Statistics | `StatsCalcFitnessSimpleOp`, `IndividualSizeFrequencyStatsOp` |
| Control and I/O | `IfThenElseOp`, `RegisterReadOp`, `MilestoneWriteOp`, `AdaptBreedingProbaOp`, `HistoryMarkOp`, `HistoryFlushOp` |

`ec.mig.size` individuals migrate every `ec.mig.interval` generations; with a
single deme the migration operators do nothing and log a warning.
