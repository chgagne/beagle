---
title: API example
nav_order: 4
---

# Setting up a run in C++: the onemax_api example

The examples of Open BEAGLE take their algorithm and most of their parameters
from configuration files, as in the [quick start](quick-start.md). The
`onemax_api` example builds the same genetic algorithm as
`onemax-generational.conf` entirely in C++: parameter values, operators,
the run, and the result read from the population. Its source is one file,
[`src/Beagle-Examples/onemax_api/OneMaxApiMain.cpp`](https://github.com/chgagne/beagle/blob/devel/src/Beagle-Examples/onemax_api/OneMaxApiMain.cpp),
and it reuses the evaluation operator of the `onemax` example (`OneMaxEvalOp`,
which counts the ones of a bit string).

The code blocks on this page are quoted from that file.

## Running it

The program needs no argument and no configuration file:

```
cd build/bin/onemax_api
./onemax_api -OBlg.console.level=0
Best individual (found at generation 63): 11111111111111111111111111111111111111111111111111
Fitness: 50 ones out of 50
```

`-OBlg.console.level=0` silences the console log; without it, the program
first prints the same XML log as `onemax`. The last two lines are printed by
the program itself, from the hall of fame of the population. The tests
`example_onemax_api`, `result_onemax_api` and `result_onemax_api_print` run it.

## The program in five steps

`main` does the following:

```cpp
			System::Handle lSystem = new System;
			// The bit string package: 50-bit individuals and the operators that act on them.
			lSystem->addPackage(new BitStr::Package(50));
			lSystem->setEvaluationOp("OneMaxEvalOp", new OneMaxEvalOp::Alloc);
			setParameters(*lSystem);

			// Without an "Algorithm" in the Factory, Evolver::initialize keeps the operator
			// sets built here (otherwise it replaces them with those of the package's
			// default algorithm).
			lSystem->getFactory().removeConcept("Algorithm");
			Evolver::Handle lEvolver = new Evolver;
			buildOperators(*lEvolver);
			// Register the parameters, read the command line, initialize the operators.
			lEvolver->initialize(lSystem, argc, argv);

			// Run the evolution.
			Vivarium::Handle lVivarium = new Vivarium;
			lEvolver->evolve(lVivarium, lSystem);
```

1. Create a `System`, which holds what the run shares: the `Register` of
   parameters, the `Factory` of types, the logger and the random number
   generator.
2. Add the bit string package, `BitStr::Package(50)`: 50-bit individuals and
   the operators that act on them, registered in the factory. Set the
   evaluation operator.
3. Set the parameter values (`setParameters`, below).
4. Remove the `"Algorithm"` concept from the factory, then fill the operator
   sets of a new `Evolver` (`buildOperators`, below).
5. `Evolver::initialize` registers the parameters of every operator, reads the
   command line and initializes the operators; `Evolver::evolve` runs the
   evolution on a new `Vivarium` (the population).

## Parameters: `Register::setEntryDefaultValue`

```cpp
static void setParameters(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Register& lRegister = ioSystem.getRegister();
	// One deme of 100 individuals.
	lRegister.setEntryDefaultValue("ec.pop.size", new UIntArray(1, 100), "100");
	// Stop after 200 generations if the optimum has not been found before.
	lRegister.setEntryDefaultValue("ec.term.maxgen", new UInt(200), "200");
	// Seed of the random number generator, so that every run gives the same result.
	// A sequential build has one seed (ULong); an OpenMP build (BEAGLE_OMP_MODE STATIC or
	// DYNAMIC) has a list of seeds (ULongArray), from which each thread derives its own.
#if defined(BEAGLE_USE_OMP_R) || defined(BEAGLE_USE_OMP_NR)
	lRegister.setEntryDefaultValue("ec.rand.seed", new ULongArray(1, 1), "1");
#else
	lRegister.setEntryDefaultValue("ec.rand.seed", new ULong(1), "1");
#endif
	// Breeding: each new individual comes from crossover, mutation or reproduction (a copy),
	// chosen with these relative probabilities.
	lRegister.setEntryDefaultValue("bitstr.cx1p.prob", new Double(0.3), "0.3");
	lRegister.setEntryDefaultValue("bitstr.mutflip.indpb", new Double(0.1), "0.1");
	lRegister.setEntryDefaultValue("ec.repro.prob", new Double(0.6), "0.6");
	// Probability that the mutation flips each bit of the individual it mutates.
	lRegister.setEntryDefaultValue("bitstr.mutflip.bitpb", new Float(0.1f), "0.1");
	Beagle_StackTraceEndM();
}
```

A parameter is registered by the operator or component that uses it, during
`Evolver::initialize`, with a default value. `setEntryDefaultValue` replaces
that default. It must therefore be called before `Evolver::initialize`: called
for an entry that is already registered, it throws a `RunTimeException` ("Could
not set default value for entry ... as the entry is already registered").
The command line is read after the registration, so `-OB` arguments still
change the values. `-OBhelp` shows the new defaults, for example:

```
  bitstr.cx1p.prob                            <Double> (def: 0.3)
  ...
  ec.term.maxgen                              <UInt> (def: 200)
```

**The value must have the exact type that the operator registers.** The
register does not convert it: most probabilities are `Double`, but
`bitstr.mutflip.bitpb` is a `Float`, and `ec.pop.size` is a `UIntArray` (one
size per deme). With another type, a Debug build stops in
`Evolver::initialize` with a `Beagle::BadCastException` ("Unable to cast
object handle into desired type!", raised from the `registerParams` of the
operator), and a Release build does not detect the error. `-OBhelp` shows the
type named in each parameter's description, which is a good first check, but
the reference is the `registerParams` method of the operator (see the
[reference manual](refman/index.html)): for `ec.repro.prob`, `-OBhelp` says
`Float` while the operators register a `Double`.

**`ec.rand.seed` has a different type with OpenMP.** It is a `ULong` in a build
with `BEAGLE_OMP_MODE=NONE` and a `ULongArray` (one value, or one per thread)
with `STATIC` or `DYNAMIC`. The example selects the type with the macros
`BEAGLE_USE_OMP_R` (`STATIC`) and `BEAGLE_USE_OMP_NR` (`DYNAMIC`), which the
installed `Beagle/config.hpp` defines. See [OpenMP](building.md#openmp) for
how one seed seeds every thread.

Parameter keys renamed since 4.0.0-alpha2 are translated only when they come
from a configuration file or an `-OB` argument. In C++ code, use the current
keys (`bitstr.cx1p.prob`, not `ga.cx1p.prob`).

## Operators: the evolver's bootstrap and main-loop sets

An `Evolver` has two operator sets: the bootstrap set runs once, on generation
0, and the main-loop set on every later generation.

```cpp
static void buildOperators(Evolver& ioEvolver)
{
	Beagle_StackTraceBeginM();
	const float lOptimum = 50.0f;  // fitness of the bit string of 50 ones

	// Bootstrap: random initial population, evaluation, statistics, termination tests.
	Operator::Bag& lBootStrap = ioEvolver.getBootStrapSet();
	lBootStrap.push_back(new BitStr::InitUniformOp);
	lBootStrap.push_back(new OneMaxEvalOp);
	lBootStrap.push_back(new EC::StatsCalcFitnessSimpleOp);
	lBootStrap.push_back(new EC::TermMaxGenOp);
	lBootStrap.push_back(new EC::TermMaxFitnessOp(lOptimum));

	// Main loop. GenerationalOp replaces the population by a new one, each new individual
	// coming from one of the branches of a breeder tree:
	//   evaluation <- one-point crossover <- two tournament selections
	//   evaluation <- bit-flip mutation <- one tournament selection
	//   tournament selection (reproduction)
	// A branch is drawn according to the probabilities set in setParameters.
	BreederNode::Handle lCrossoverSelect1 = new BreederNode(new EC::SelectTournamentOp);
	BreederNode::Handle lCrossoverSelect2 = new BreederNode(new EC::SelectTournamentOp);
	lCrossoverSelect1->setNextSibling(lCrossoverSelect2);
	BreederNode::Handle lCrossover = new BreederNode(new BitStr::CrossoverOnePointOp);
	lCrossover->setFirstChild(lCrossoverSelect1);
	BreederNode::Handle lCrossoverBranch = new BreederNode(new OneMaxEvalOp);
	lCrossoverBranch->setFirstChild(lCrossover);

	BreederNode::Handle lMutation = new BreederNode(new BitStr::MutationFlipBitOp);
	lMutation->setFirstChild(new BreederNode(new EC::SelectTournamentOp));
	BreederNode::Handle lMutationBranch = new BreederNode(new OneMaxEvalOp);
	lMutationBranch->setFirstChild(lMutation);

	BreederNode::Handle lReproductionBranch = new BreederNode(new EC::SelectTournamentOp);

	lCrossoverBranch->setNextSibling(lMutationBranch);
	lMutationBranch->setNextSibling(lReproductionBranch);
	EC::GenerationalOp::Handle lGenerational = new EC::GenerationalOp;
	lGenerational->setRootNode(lCrossoverBranch);

	Operator::Bag& lMainLoop = ioEvolver.getMainLoopSet();
	lMainLoop.push_back(lGenerational);
	lMainLoop.push_back(new EC::StatsCalcFitnessSimpleOp);
	lMainLoop.push_back(new EC::TermMaxGenOp);
	lMainLoop.push_back(new EC::TermMaxFitnessOp(lOptimum));
	Beagle_StackTraceEndM();
}
```

This is the `Evolver` element of `onemax-generational.conf` without its
`MilestoneWriteOp`, so the program writes no milestone. In the configuration
file, the breeder tree is written as nested elements:

```xml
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
```

In code, each node is a `BreederNode` holding an operator, linked to its first
child with `setFirstChild` and to the next node at the same level with
`setNextSibling`. `GenerationalOp::setRootNode` takes the first node of the top
level. With the same seed, the program evolves exactly as `onemax` with
`onemax-generational.conf`: both find the optimum at generation 63 with seed 1
(Apple clang build; the generation can differ between compilers).

### Why remove the `"Algorithm"` concept

`Evolver::initialize` calls `Evolver::configureDefaultAlgorithm`. When the
factory has an `"Algorithm"` concept (the EC package sets one), that method
clears both operator sets and fills them with the operators of that default
algorithm, which would discard the sets built in code. With the concept
removed, it logs "No default algorithm defined, evolver stay empty" (at log
level 4, detailed) and keeps them; see the call to
`removeConcept` in `main` above.

## The result: the hall of fame

`lBestBits`, `lBestFitness` and `lBestGeneration` are declared at the start of
`main`, before the inner block.

```cpp
			HallOfFame::Handle lHallOfFame = lVivarium->getHallOfFame();
			if((lHallOfFame == NULL) || (lHallOfFame->size() == 0)) {
				std::cerr << "The hall of fame of the vivarium is empty (is ec.hof.vivasize 0?)."
				          << std::endl;
				return 1;
			}
			lHallOfFame->sort();  // best first
			const HallOfFame::Entry& lBest = (*lHallOfFame)[0];
			BitStr::BitString::Handle lBits =
			    castHandleT<BitStr::BitString>((*lBest.mIndividual)[0]);
			for(unsigned int i = 0; i < lBits->size(); ++i) lBestBits += ((*lBits)[i] ? '1' : '0');
			lBestFitness = castHandleT<EC::FitnessSimple>(lBest.mIndividual->getFitness())->getValue();
			lBestGeneration = lBest.mGeneration;
```

The evaluation operator keeps copies of the best individuals of the run in the
hall of fame of the vivarium. Its size is the parameter `ec.hof.vivasize`
(default 1); with 0 the hall of fame stays empty, and the program says so:

```
./onemax_api -OBec.hof.vivasize=0,lg.console.level=0
The hall of fame of the vivarium is empty (is ec.hof.vivasize 0?).
```

`HallOfFame::sort` puts the best first. Each entry has the individual
(`mIndividual`) and the generation where it entered the hall of fame
(`mGeneration`). The individual is a vector of genotypes, here one
`BitStr::BitString`, and its fitness is an `EC::FitnessSimple`.

The evolution runs in an inner block, so that the `System`, and with it the
console logger, is destroyed before the result is printed: the XML log is then
closed and the two result lines come after it.

## Command-line arguments still apply

`Evolver::initialize` reads the command line after the code has set its
values, so `-OB` arguments take precedence over them:

```
./onemax_api -OBec.term.maxgen=5,ec.rand.seed=7,lg.console.level=1
...
Best individual (found at generation 3): 01111111011111101110111110110110011111000111111011
Fitness: 38 ones out of 50
```

A configuration file given with `-OBconf` also takes precedence: its
`Register` entries replace the values set in code, and its `Evolver` element
replaces the operator sets. With the steady-state configuration of `onemax`
copied next to the program:

```
./onemax_api -OBconf=onemax-steadystate.conf -OBlg.console.level=3
...
    <Log>Reading file 'onemax-steadystate.conf' for evolver configuration</Log>
    <Log>Reading file 'onemax-steadystate.conf' for system configuration</Log>
...
Best individual (found at generation 55): 11111111111111111111111111111111111111111111111111
Fitness: 50 ones out of 50
```

That run also writes a milestone, `beagle.obm.gz`, because
`onemax-steadystate.conf` has a `MilestoneWriteOp`.

## Building your own program

The example is built by the Open BEAGLE build tree. A program of your own uses
the installed package: see [Using the installed package](building.md#using-the-installed-package).
This one would link `Beagle::BitStr`, which brings `Beagle::EC` and
`Beagle::Core`.
