---
title: Coev
parent: Modules
nav_order: 11
---

# Co-evolution (Coev)

The Coev module evolves several populations at once, each in its own thread
with its own System and Evolver, and evaluates their individuals together: the
fitness of an individual of one population depends on individuals of the
others. Target `Beagle::Coev`, header `Beagle/Coev.hpp`, namespace
`Beagle::Coev`. The threads are `std::thread`; the module runs in every
`BEAGLE_OMP_MODE`.

## Setting up a co-evolution

The program does, for each population, what a single-population program does
in `main` (system, packages, evaluation operator, evolver, vivarium), in a
function run by one thread per population. The populations share one
`Coev::Exchange`, a component that the program creates and adds, the same
handle, to the System of every population before `Evolver::initialize`. The
constructor of the Exchange takes the *trigger*: the number of evaluation sets
that start an evaluation. In `coev_symbreg`:

```cpp
    // One exchange shared by the two populations: 4 sets (2 per population) start an evaluation.
    Coev::Exchange::Handle lExchange = new Coev::Exchange(4);
    std::atomic<bool> lFailed1(false);
    std::atomic<bool> lFailed2(false);
    std::thread lThread1(evolvePopulation, buildSymGPSystem, lExchange, lArgs1,
                         std::string("symgp"), std::ref(lFailed1));
    std::thread lThread2(evolvePopulation, buildTrainSetSystem, lExchange, lArgs2,
                         std::string("trainset"), std::ref(lFailed2));
    lThread1.join();
    lThread2.join();
```

and in the function of each thread:

```cpp
    System::Handle lSystem = inBuild();
    lSystem->addComponent(inExchange);
    std::vector<char*> lArgv;
    for(unsigned int i=0; i<inArgs.size(); ++i) lArgv.push_back(&inArgs[i][0]);
    Evolver::Handle lEvolver = new Evolver;
    lEvolver->initialize(lSystem, int(lArgv.size()), lArgv.data());
    Vivarium::Handle lVivarium = new Vivarium;
    lEvolver->evolve(lVivarium, lSystem);
    // A population that ends releases the others: a misconfigured run (for example one
    // configuration without Coev-TermBroadcastOp) ends with an error instead of hanging.
    inExchange->abort();
```

Each System adds `Coev::Package` (with the package of its representation),
which registers `Coev-TermBroadcastOp`. A milestone written by a population
contains an empty `Coev-Exchange` element, so a System without an Exchange
cannot read it back.

## Evaluation

The evaluation operator of each population derives from
`Coev::EvaluationOp` (or `Coev::GPEvaluationOp` for a GP population) and
defines two methods:

- `makeSets` is called once per generation with the individuals of the deme.
  It groups them into evaluation sets (`EvalSet`: individuals, context and an
  ID) and adds each with `addSet`, blocking (the call returns once the set is
  evaluated) or not.
- `evaluateSets` is called when the number of pending sets reaches the
  trigger. It receives the sets of all the populations, sorted by ID, in the
  thread of the population that added the last set, and gives each individual
  its fitness with `assignFitness`.

Give each kind of set a distinct ID, so that the order of the sets, and a
seeded run, do not depend on which thread arrives first. In `coev_symbreg`
each population adds two sets per generation (IDs 0 and 1 for the programs,
2 and 3 for the training sets), hence the trigger 4.

## Termination and errors

`Coev-TermBroadcastOp`, placed after the other termination operators of each
population, waits until every population has checked its termination, and
stops all of them if any has reached its criterion. If `evaluateSets` throws,
or if a thread calls `Exchange::abort()`, every population waiting in the
Exchange, and every later call, throws a `RunTimeException`; the examples call
`abort()` when a population ends, normally or on an error, so that the others
do not wait for it.

## Parameters

The module registers no parameter.

## Examples

| Example | Populations |
|---|---|
| `coev_symbreg` | GP programs (`symgp-thread.conf`) and real-valued training sets (`trainset-thread.conf`) for symbolic regression |
| `ipd` | Two populations of 3-bit strategies for the iterated prisoner's dilemma (`ipd-thread1.conf`, `ipd-thread2.conf`) |

The program reads the configuration file of each population from its own
directory. The other arguments of the command line go to both populations;
each configuration file sets its own seed, milestone prefix and log file, so
do not pass `-OBec.rand.seed`. The program options `-prefix=<name>` and
`-restart-<population>=<milestone>` replace `-OBms.write.prefix` and
`-OBrestart`; the example's `ReadMe.txt` gives the details.

```
cd build/bin/coev_symbreg
./coev_symbreg -OBec.term.maxgen=5
```

## Reference manual

[Namespace `Beagle::Coev`](../refman/namespace_beagle_1_1_coev.html).
