---
title: Quick start
nav_order: 3
---

# Quick start

This page runs the `onemax` example: a genetic algorithm on bit strings of 50
bits whose fitness is the number of ones, so the optimum is 50. It assumes a
build made as in [Building and installing](building.md). The outputs below
come from an Apple clang Release build without OpenMP (the default with Apple
clang), trimmed where marked with `...`. A default build with GCC uses OpenMP
(see [OpenMP](#openmp) below): its log gives one seed per thread, and its
results for a given seed differ unless `-OBec.omp.threads=1` is added.

## Run an example with a configuration file

Each example is built in `build/bin/<name>/`, together with its configuration
files. Run it from that directory:

```
cd build/bin/onemax
./onemax -OBconf=onemax-generational.conf -OBec.term.maxgen=50 -OBec.rand.seed=1
```

The configuration file `onemax-generational.conf` describes the algorithm (the
operators of the evolver) and sets some parameters. The two other arguments set
parameters on the command line: at most 50 generations, and the seed 1 for the
random number generator, so that the run gives the same result every time. The
program writes its log to the console as XML:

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
    ...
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
    ...
    <Log>
      <Stats type="Stats" id="vivarium" generation="50" popsize="100">
        <Item key="processed">40</Item>
        <Item key="total-processed">2066</Item>
        <Measure id="fitness">
          <Avg>47.14</Avg>
          <Std>1.98489243532</Std>
          <Max>48</Max>
          <Min>40</Min>
        </Measure>
      </Stats>
    </Log>
    <Log>Writing milestone file 'beagle.obm.gz'</Log>
    ...
    <Log>End of (unsuccessful) evolution</Log>
  </Logger>
</Beagle>
```

Each generation logs the fitness statistics of each deme and of the whole
population (the vivarium). After 50 generations the best individual has 48
ones: the run stopped on its generation limit before reaching the optimum, hence
"unsuccessful". The two lines about `beagle.conf` are normal: the program first
looks for a configuration file of that name and goes on without it.

## Parameters

Every parameter has a key, such as `ec.term.maxgen`, and a value. A parameter
starts with the default of the operator or component that registers it (or a
default set by the program, see the [API example](api-example.md)). The
command-line arguments are then applied from left to right: `-OB<key>=<value>`
sets one value, and `-OBconf=<file>` reads the file at that point, so its
entries replace the values set by the arguments before it. Put `-OBconf` first
and the parameters you want to change after it, as above.

Several parameters can be given in one argument, separated by commas:

```
./onemax -OBconf=onemax-generational.conf,ec.rand.seed=1,lg.console.level=1,ms.write.prefix=run3,lg.file.name=run3.log
```

Because the comma separates parameters, a list value on the command line uses
another separator, for example `-OBec.rand.seed=1/2/3/4`.

In a configuration file, the parameters are `Entry` elements of the
`Register`. This is the end of `onemax-generational.conf`:

```xml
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

Its first part, the `Evolver` element, lists the operators applied at
generation 0 (`BootStrapSet`) and at every later generation (`MainLoopSet`).
The [file formats](file-formats.md#configuration-files) page describes both
parts.

Three options list what a program accepts:

- `-OBusage` prints the options and the parameter keys with their types, one
  per line;
- `-OBhelp` prints every parameter with its type, default value and a
  description;
- `-OBdump=<file>` writes the complete configuration of the run (every operator
  with its attributes and every parameter with its value) to a configuration
  file, then exits. It is a starting point for a configuration file of your own.

```
./onemax -OBusage
usage: ./onemax [-OBparameter=value] ...
       ./onemax [-OBparam1=value1,param2=value2, ... ,paramN=valueN] ...
...
 -OBec.pop.size=<UIntArray>                   Vivarium and demes sizes
 -OBec.rand.seed=<ULong>                      Randomizer seed
...
 -OBec.term.maxgen=<UInt>                     Max generation term criterion
...
```

```
./onemax -OBhelp
...
  ec.term.maxgen                              <UInt> (def: 50)
    Maximum number of generations for the evolution.
...
```

Parameter keys renamed since 4.0.0-alpha2 (for example `ga.cx1p.prob`, now
`bitstr.cx1p.prob`) are still accepted in configuration files and on the
command line, with a deprecation message; see
[Migrating from 3.x](migration-3x.md).

## Logs

The console shows the messages up to the level `lg.console.level` (default 2:
statistics), and the log file `lg.file.name` (default `beagle.log`) those up to
`lg.file.level` (default 3). The levels go from 0 (nothing) to 7 (debug;
`-OBhelp` lists them). With `lg.console.level=1`, the run above prints one
line per generation:

```
    ...
    <Log>Evolving generation 49</Log>
    <Log>Evolving generation 50</Log>
    <Log>Writing milestone file 'run3.obm.gz'</Log>
    ...
```

A file that is in the way of a new log or milestone is renamed with a `~`
suffix (`beagle.log~`), so the previous run's files are kept once.

## Milestones and restart

The `MilestoneWriteOp` operator of the configuration writes a milestone: the
whole state of the run (configuration, parameters, random generator state and
population) in one XML file, compressed with gzip when Open BEAGLE is built
with zlib. Its name is `ms.write.prefix` (default `beagle`) followed by
`.obm.gz`. With the default `ms.write.interval` of 0, only the milestone of the
last generation is kept.

`-OBrestart=<milestone>` continues a run from a milestone. The milestone holds
the configuration, so no `-OBconf` is needed; parameters given on the command
line still apply. The first run above stopped at generation 50; this continues
it up to generation 100:

```
./onemax -OBrestart=beagle.obm.gz -OBec.term.maxgen=100
...
    <Log>Reading evolver and system configuration from milestone file 'beagle.obm.gz'</Log>
    <Log>Randomizer seed used: 1</Log>
    <Log>Starting an evolution</Log>
    ...
    <Log>Reading vivarium from milestone file 'beagle.obm.gz'</Log>
    <Log>Evolving generation 51</Log>
    ...
      <Stats type="Stats" id="vivarium" generation="63" popsize="100">
        ...
          <Max>50</Max>
        ...
    <Log>Writing milestone file 'beagle.obm.gz'</Log>
    ...
    <Log>End of (successful) evolution</Log>
```

The optimum is found at generation 63 and the `TermMaxFitnessOp` operator stops
the run. An uninterrupted run with `-OBec.term.maxgen=100` and the same seed
logs the same generations 51 to 63, apart from the time stamps.

## OpenMP

By default (`BEAGLE_OMP_MODE=AUTO`), Open BEAGLE is built with OpenMP in
`STATIC` mode when the compiler supports it (GCC on Linux, for example), and
without OpenMP otherwise (Apple clang without libomp); the configure prints
which. In a `STATIC` build the parameter `ec.omp.threads` sets the number of
threads (by default all the cores, shared among the islands or populations of
a program that runs several at once), and one seed in `ec.rand.seed` fixes the
seed of every thread, so
`-OBec.omp.threads=4 -OBec.rand.seed=1` repeats the same run. A restart needs
the thread count of the milestone.

Your own evaluation code (the fitness function, and any operator you write)
then runs on several threads at once and must be thread-safe. If it is not,
run with `-OBec.omp.threads=1`, or build with `-DBEAGLE_OMP_MODE=NONE`. A
program written for a 4.0.0 build without OpenMP may need small changes in an
OpenMP build (the `System` constructor, the `Randomizer` component, milestones
of a build without OpenMP). See [OpenMP](building.md#openmp) for the details.

## Next

- [API example](api-example.md): the same algorithm set up in C++ code, without
  a configuration file.
- The other examples in `src/Beagle-Examples/`, each with a `ReadMe.txt` and
  its configuration files.
