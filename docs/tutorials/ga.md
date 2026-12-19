---
title: Genetic algorithm (onemax)
parent: Tutorials
nav_order: 1
---

# Tutorial: a genetic algorithm on bit strings

This tutorial writes a complete Open BEAGLE program for the OneMax problem,
following the `onemax` example in
[`src/Beagle-Examples/onemax/`](https://github.com/chgagne/beagle/tree/devel/src/Beagle-Examples/onemax):
the representation, the evaluation operator, the `main` routine, the
configuration file, then a run and how to read its results. The code blocks
are quoted from the files of the example, without change. The
[quick start](../quick-start.md) runs the same example and covers the
command-line options in more detail; the [API example](../api-example.md)
builds the same algorithm in C++ instead of a configuration file.

## The problem

OneMax is the simplest test problem for a genetic algorithm: find a bit string
of N bits filled with ones. The fitness of a bit string is its number of ones,
so the optimum is N. The example uses N = 50.

A program for Open BEAGLE provides three things:

- a **representation** of the individuals, here bit strings, which the bit
  string package (`Beagle::BitStr`) already provides with their
  initialization, crossover and mutation operators;
- an **evaluation operator**, which computes the fitness of an individual: the
  only problem-specific code;
- a **`main` routine**, which puts the parts together and starts the run.

A configuration file then chooses the algorithm (which operators, in which
order) and the parameter values, without recompiling.

## The evaluation operator

An evaluation operator is a class derived from `Beagle::EvaluationOp` that
defines the method `evaluate`. In a build with OpenMP (the default with GCC),
`evaluate` is called from several threads at once, on different individuals:
it must not modify shared data (see [OpenMP](../building.md#openmp)). Its
declaration, in `OneMaxEvalOp.hpp`:

```cpp
class OneMaxEvalOp : public Beagle::EvaluationOp
{

public:

	//! OneMaxEvalOp allocator type.
	typedef Beagle::AllocatorT<OneMaxEvalOp,Beagle::EvaluationOp::Alloc>
	Alloc;
	//!< OneMaxEvalOp handle type.
	typedef Beagle::PointerT<OneMaxEvalOp,Beagle::EvaluationOp::Handle>
	Handle;
	//!< OneMaxEvalOp bag type.
	typedef Beagle::ContainerT<OneMaxEvalOp,Beagle::EvaluationOp::Bag>
	Bag;

	explicit OneMaxEvalOp();

	virtual Beagle::Fitness::Handle evaluate(Beagle::Individual& inIndividual,
	        Beagle::Context& ioContext);

};
```

The three `typedef` lines define the nested types `Alloc`, `Handle` and `Bag`
that every Open BEAGLE class declares: an allocator (a factory object that
creates instances of the class), a smart pointer, and a container of smart
pointers. Each one names the class and the corresponding type of its base
class; the [user guide](../user-guide.md#guidelines) explains why.

The definition, in `OneMaxEvalOp.cpp`:

```cpp
OneMaxEvalOp::OneMaxEvalOp() :
		EvaluationOp("OneMaxEvalOp")
{ }


/*!
 *  \brief Evaluate the fitness of the given individual.
 *  \param inIndividual Current individual to evaluate.
 *  \param ioContext Evolutionary context.
 *  \return Handle to the fitness value of the individual.
 */
Fitness::Handle OneMaxEvalOp::evaluate(Individual& inIndividual, Context& /*ioContext*/)
{
	Beagle_AssertM(inIndividual.size() == 1);
	BitStr::BitString::Handle lBitString = castHandleT<BitStr::BitString>(inIndividual[0]);
	unsigned int lCount = 0;
	for(unsigned int i=0; i<lBitString->size(); ++i) {
		if((*lBitString)[i] == true) ++lCount;
	}
	return new EC::FitnessSimple(float(lCount));
}
```

The constructor gives the operator its name, `"OneMaxEvalOp"`: that is the
name the configuration file uses. `evaluate` receives an `Individual`, which is
a container of genotypes. With the bit string package each individual has one
genotype, a `BitStr::BitString` (a `std::vector<bool>` that is also an Open
BEAGLE object), so the method checks the size with `Beagle_AssertM`, casts the
first genotype with `castHandleT`, counts the ones and returns a new
`EC::FitnessSimple`: a single value to maximize. The fitness is allocated with
`new` and returned as a smart pointer, which deletes it when it is no longer
referred to.

`evaluate` is all a problem needs. The base class does the rest: it evaluates
the individuals whose fitness is not valid, counts the evaluations for the
statistics and updates the hall of fame (the best individuals found so far).

## The main routine

`OneMaxMain.cpp`:

```cpp
int main(int argc, char** argv)
{
	try {
		// Build the system
		System::Handle lSystem = new System;
		// Install the GA bit string package
		const unsigned int lNumberOfBits = 50;
		lSystem->addPackage(new BitStr::Package(lNumberOfBits));
		// Add evaluation operator allocator
		lSystem->setEvaluationOp("OneMaxEvalOp", new OneMaxEvalOp::Alloc);
		// Initialize the evolver
		Evolver::Handle lEvolver = new Evolver;
		lEvolver->initialize(lSystem, argc, argv);
		// Create population
		Vivarium::Handle lVivarium = new Vivarium;
		// Launch evolution
		lEvolver->evolve(lVivarium, lSystem);
	} catch(Exception& inException) {
		inException.terminate(cerr);
	} catch(std::exception& inException) {
		cerr << "Standard exception caught:" << endl << flush;
		cerr << inException.what() << endl << flush;
		return 1;
	}
	return 0;
}
```

1. `new System` creates the system: the object that holds what the run
   shares, mainly the register of parameters, the factory of types, the logger
   and the random number generator.
2. `addPackage(new BitStr::Package(lNumberOfBits))` installs the bit string
   package, and with it the packages it depends on (EC and Core). A package
   registers its classes in the factory under a name (for example
   `BitStr-CrossoverOnePointOp`) and sets the default type of some concepts:
   here the genotype concept becomes `BitStr-BitString`. The argument sets the
   default of the parameter `bitstr.init.numberbits`, the length of the bit
   strings.
3. `setEvaluationOp` registers the evaluation operator in the factory under the
   name `"OneMaxEvalOp"` and makes it the `EvaluationOp` concept.
4. `Evolver::initialize` reads the configuration: the default configuration
   file `beagle.conf` if there is one, then the command line, including the
   files given with `-OBconf`. It registers the parameters of every operator
   and initializes them.
5. `Evolver::evolve` creates the population in the `Vivarium` and runs the
   evolution until a termination operator stops it.

The `try` block catches `Beagle::Exception`. Its `terminate` method prints the
exception type, the message and the source file and line where it was thrown,
then ends the program with `abort()`.

## The configuration file

`onemax-generational.conf`:

```xml
<?xml version="1.0" encoding="ISO-8859-1"?>
<Beagle>
  <Evolver>
    <BootStrapSet>
      <BitStr-InitUniformOp/>
      <OneMaxEvalOp/>
      <StatsCalcFitnessSimpleOp/>
      <TermMaxGenOp/>
      <TermMaxFitnessOp fitness="50"/>
      <MilestoneWriteOp/>
    </BootStrapSet>
    <MainLoopSet>
      <GenerationalOp>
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
      </GenerationalOp>
      <StatsCalcFitnessSimpleOp/>
      <TermMaxGenOp/>
      <TermMaxFitnessOp fitness="50"/>
      <MilestoneWriteOp/>
    </MainLoopSet>
  </Evolver>
  <System>
    <Register>
      <Entry key="ec.repro.prob">0.6</Entry>
      <Entry key="bitstr.cx1p.prob">0.3</Entry>
      <Entry key="bitstr.mutflip.indpb">0.1</Entry>
      <Entry key="bitstr.mutflip.bitpb">0.1</Entry>
    </Register>
  </System>
</Beagle>
```

The `Evolver` element is the algorithm. It has two operator sets:

- `BootStrapSet`, applied once, at generation 0: create a random population
  (`BitStr-InitUniformOp`), evaluate it (`OneMaxEvalOp`, the name given in the
  constructor), compute the statistics (`StatsCalcFitnessSimpleOp`), test the
  two termination criteria and write a milestone;
- `MainLoopSet`, applied at every following generation until a termination
  operator stops the run.

The main loop starts with a `GenerationalOp`: it replaces the population by a
new one of the same size, except its best individual, which is kept
(`ec.elite.keepsize`, 1 by default). Each new individual comes from one of the three
branches below it, drawn at random. The first branch selects two individuals
by tournament, crosses them with a one-point crossover and evaluates the
result; the second mutates a selected individual by flipping bits; the third
copies a selected individual (reproduction). The branches are drawn with
relative probabilities `bitstr.cx1p.prob` (0.3), `bitstr.mutflip.indpb` (0.1)
and `ec.repro.prob` (0.6). This tree of operators is a *breeder tree*: the
[user guide](../user-guide.md#customizing-the-evolutionary-algorithm)
describes it.

`TermMaxGenOp` stops the run after `ec.term.maxgen` generations (50 by
default) and `TermMaxFitnessOp` as soon as an individual reaches the fitness
50. `MilestoneWriteOp` writes the state of the run to a file.

The `Register` element of `System` sets parameter values. The other parameters
keep the defaults of the operators that register them: 100 individuals
(`ec.pop.size`), tournaments of 2 (`ec.sel.tournsize`), and so on. `-OBhelp`
lists them all with their default values.

Without `-OBconf`, the program runs the default algorithm of the packages: a
selection, a crossover and a mutation applied to the whole population in turn,
with the uniform crossover of the bit string package. The configuration file
replaces it.

## Building

The example is built with Open BEAGLE (see [building](../building.md)):
`build/bin/onemax/` holds the program and a copy of the two configuration
files. A program of your own, outside the Open BEAGLE source tree, links the
installed package with `find_package(OpenBEAGLE)` and the target
`Beagle::BitStr`, as shown in
[Using the installed package](../building.md#using-the-installed-package).

## Running

From the directory of the program, with the seed 1 for the random number
generator and at most 100 generations:

```
cd build/bin/onemax
./onemax -OBconf=onemax-generational.conf -OBec.term.maxgen=100 -OBec.rand.seed=1
```

The console shows the log, in XML (output of an Apple clang Release build,
trimmed where marked with `...`):

```
<?xml version="1.0"?>
<Beagle version="4.0.0-dev">
  <Logger>
    <Log>Open BEAGLE, version 4.0.0-dev</Log>
    <Log>Setting console log level 2</Log>
    <Log>Setting file log level 3</Log>
    <Log>Logging to file 'beagle.log'</Log>
    <Log>Tried to read Evolver from file 'beagle.conf', got this exception: Could not open file 'beagle.conf'</Log>
    <Log>Tried to read System from file 'beagle.conf', got this exception: Could not open file 'beagle.conf'</Log>
    <Log>Reading file 'onemax-generational.conf' for evolver configuration</Log>
    <Log>Reading file 'onemax-generational.conf' for system configuration</Log>
    <Log>Reading file 'onemax-generational.conf' for system configuration</Log>
    <Log>Randomizer seed used: 1</Log>
    <Log>Starting an evolution</Log>
    <Log>Current date and time: 21:26:35 15 Dec 2026</Log>
    <Log>Evolving generation 0</Log>
    <Log>
      <Stats type="Stats" id="deme0" generation="0" popsize="100">
        <Item key="processed">100</Item>
        <Item key="total-processed">100</Item>
        <Measure id="fitness">
          <Avg>24.71</Avg>
          <Std>3.83048642637</Std>
          <Max>32</Max>
          <Min>16</Min>
        </Measure>
      </Stats>
    </Log>
    <Log>
      <Stats type="Stats" id="vivarium" generation="0" popsize="100">
        <Item key="processed">100</Item>
        <Item key="total-processed">100</Item>
        <Measure id="fitness">
          <Avg>24.71</Avg>
          <Std>3.83048642637</Std>
          <Max>32</Max>
          <Min>16</Min>
        </Measure>
      </Stats>
    </Log>
    ...
    <Log>
      <Stats type="Stats" id="vivarium" generation="63" popsize="100">
        <Item key="processed">39</Item>
        <Item key="total-processed">2584</Item>
        <Measure id="fitness">
          <Avg>47.66</Avg>
          <Std>1.27303026696</Std>
          <Max>50</Max>
          <Min>41</Min>
        </Measure>
      </Stats>
    </Log>
    <Log>Writing milestone file 'beagle.obm.gz'</Log>
    <Log>Current date and time: 21:26:35 15 Dec 2026</Log>
    <Log>End of (successful) evolution</Log>
  </Logger>
</Beagle>
```

The configuration file is reported read twice "for system configuration"
because `-OBconf` reads its `System` element, then reads every `Register`
element of the file again with the register reader. The statistics are logged
twice at each generation, for the deme (`deme0`)
and for the whole population (`vivarium`); with one deme they are the same.
`processed` is the number of individuals evaluated during the generation (the
reproduction branch copies individuals without changing them, so they are not
evaluated again) and `total-processed` the number since the start. The
`fitness` measure gives the average, standard deviation, maximum and minimum
fitness of the population. At generation 63 an individual reaches 50, and
`TermMaxFitnessOp` stops the run: "End of (successful) evolution". A run that
stops on `ec.term.maxgen` ends with "End of (unsuccessful) evolution".

## Reading the results

The run leaves two files in the directory: the log file `beagle.log` and the
milestone `beagle.obm.gz`.

**The log file** has the same format as the console, with more messages (its
level, `lg.file.level`, is 3 against 2 for the console). It ends with the hall
of fame of the population, the best individual found:

```
    <Log>Logging hall-of-fame of the vivarium</Log>
    <Log>
      <HallOfFame type="HallOfFame" size="1">
        <Member generation="63" deme="0">
          <Individual type="Individual">
            <Fitness type="FitnessSimple" valid="yes">50</Fitness>
            <Genotype type="BitStr-BitString" size="50">11111111111111111111111111111111111111111111111111</Genotype>
          </Individual>
        </Member>
      </HallOfFame>
    </Log>
    <Log>Current date and time: 21:26:35 15 Dec 2026</Log>
    <Log>End of (successful) evolution</Log>
  </Logger>
</Beagle>
```

The `Member` element says when the individual entered the hall of fame
(generation 63, deme 0), then gives the individual: its fitness and its
genotype, the 50 bits. The number of individuals kept is the parameter
`ec.hof.vivasize` (1 by default).

**The milestone** holds the whole state of the run at its last generation:
the system (concepts of the factory, state of the random number generator,
value of every parameter), the evolver, the hall of fame, the statistics and
every individual of the population. It is compressed with gzip:

```
gunzip -c beagle.obm.gz | less
```

`-OBrestart=beagle.obm.gz` continues a run from it (see the
[quick start](../quick-start.md#milestones-and-restart)). The
[file formats](../file-formats.md) page describes the log and milestone files.

## Experiments

Each of these runs from `build/bin/onemax` and changes nothing in the code.

**Steady-state algorithm.** `onemax-steadystate.conf` is the same file with a
`SteadyStateOp` in place of the `GenerationalOp`: each new individual replaces
an individual of the current population at once, so that the following
selections of the same generation can already pick it, instead of going into a
new population.

```
./onemax -OBconf=onemax-steadystate.conf -OBec.term.maxgen=100 -OBec.rand.seed=1
```

With the seed 1 it finds the optimum at generation 55.

**Longer bit strings.** The parameter `bitstr.init.numberbits` overrides the
50 bits set in `main`, and `ec.term.maxfitness` the fitness at which
`TermMaxFitnessOp` stops (the `fitness` attribute of the configuration file
sets its default):

```
./onemax -OBconf=onemax-generational.conf -OBbitstr.init.numberbits=100,ec.term.maxfitness=100,ec.term.maxgen=500,ec.rand.seed=1
```

This run does not find the optimum: after 500 generations the best individual
has 98 ones. The mutation flips each bit with the probability
`bitstr.mutflip.bitpb`, 0.1 in the configuration file, so a mutated string of
100 bits has 10 bits flipped on average, which destroys more than it repairs
near the optimum. With `bitstr.mutflip.bitpb=0.01` added to the same command,
the optimum is found at generation 129.

**Other operators.** In a copy of the configuration file, replace
`BitStr-CrossoverOnePointOp` by `BitStr-CrossoverTwoPointsOp` or
`BitStr-CrossoverUniformOp`, or `SelectTournamentOp` by `SelectRouletteOp`.
`-OBusage` then lists the parameters of the new operators. `-OBdump=<file>`
writes the complete configuration of a run, every operator and every
parameter with its value, as a starting point.

## Next

- [Genetic programming tutorial](gp.md): the same steps for tree-based GP.
- [User guide](../user-guide.md): parameters, configuration files, custom
  algorithms and operators of your own.
- The other examples in `src/Beagle-Examples/`, each with a `ReadMe.txt`:
  `zeromin` (bit strings, fitness to minimize), `maxfct` (bit strings decoded
  to real values), `maxfctfloat` (real-valued vectors), `tsp` (integer
  vectors), `knapsack` (multi-objective).
