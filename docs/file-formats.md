---
title: File formats
nav_order: 7
---

# File formats

Open BEAGLE reads and writes XML files: configuration files, logs and
milestones, plus small files that hold individuals. This page describes them
as Open BEAGLE 4.0 writes them. The excerpts come from the `onemax` and
`symbreg` examples ([GA tutorial](tutorials/ga.md),
[GP tutorial](tutorials/gp.md)), run with an Apple clang Release build;
`...` marks a cut.

## Common structure

Every file has a root element `Beagle`. Files written by Open BEAGLE carry its
version in the attribute `version`; the readers do not need it, and the
configuration files shipped with the examples mostly omit it. Files are
written in UTF-8 with the declaration `<?xml version="1.0"?>`. Files written by
earlier versions, declared ISO-8859-1, are converted when read (see
[Migrating from 3.x](migration-3x.md#configuration-files-and-milestones)).

Under the root, three elements may appear, each read by the part of the
program it configures:

- `Evolver`: the algorithm, the operators of the evolver;
- `System`: the components of the system, among them the `Factory`, the
  `Randomizer` and the `Register` of parameters;
- `Vivarium`: a population (in milestones).

Most values are written as element content (`<Entry key="ec.pop.size">100</Entry>`);
attributes hold names, types and sizes. Arrays are written with commas
(`20,30`). When Open BEAGLE is built with zlib (option `BEAGLE_USE_ZLIB`, on by
default, used when zlib is found), configuration files, milestones and vivarium
files are read through a gzip stream, so they may be compressed or not.

## Configuration files

A configuration file sets the algorithm and the parameters of a run. It is
given with `-OBconf=<file>` (the [user guide](user-guide.md#setting-parameters)
lists the other options that read part of a file), and the file `beagle.conf`
in the current directory is read when it exists. The configuration of the
`onemax` example is shown in full in the
[GA tutorial](tutorials/ga.md#the-configuration-file).

### The `Evolver` element

```xml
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
```

`BootStrapSet` lists the operators applied to each deme at generation 0,
`MainLoopSet` those applied at every following generation, in order. Each
operator is an element named after its factory name (`-OBdump` writes the
names the factory knows for the operators of a run). Elements nested in an
operator form a breeder tree (here under `GenerationalOp`; see
[breeder trees](user-guide.md#breeder-trees)). Some operators read attributes:
`TermMaxFitnessOp` its threshold `fitness`, the breeder operators the register
keys of their probabilities. An operator name unknown to the factory stops the
program with an error.

When a file has no `Evolver` element, the operator sets stay as they were (the
default algorithm of the packages, or the `Evolver` of an earlier file), and
the log says "File '...' has no Evolver element".

### The `System` element

```xml
  <System>
    <Register>
      <Entry key="ec.repro.prob">0.6</Entry>
      <Entry key="bitstr.cx1p.prob">0.3</Entry>
      <Entry key="bitstr.mutflip.indpb">0.1</Entry>
      <Entry key="bitstr.mutflip.bitpb">0.1</Entry>
    </Register>
  </System>
```

Each child of `System` is a component of the system, by name, and is read by
that component. The common ones:

- `Register`: one `Entry` per parameter, `key` the parameter key and the
  content its value. A key that no operator or component registered is
  ignored with "WARNING: unknown parameter '...'; not registered!". Keys
  renamed since 4.0.0-alpha2 are accepted with a deprecation message.
- `Factory`: one `Concept` per concept, with the attributes `name` and `type`
  (see [factory and concepts](architecture.md#factory-and-concepts)). For
  example `<Concept name="Fitness" type="FitnessSimpleMin"/>` (*fragment*).
  The type must be known to the factory.
- `Randomizer`: the state of the random number generator; see
  [milestones](#milestones).
- components of the modules or of the program, such as the
  `GP-PrimitiveSuperSet` of GP or the `DataSetRegression` of `symbreg` (the
  [GP tutorial](tutorials/gp.md#experimenting-with-the-example) gives a data
  set this way).

A child that names no component of the system stops the program with
"unknown component named '...'". A `Register` element directly under `Beagle`,
outside `System`, as in 3.x files, is also read from files given with
`-OBconf` or `-OBregister`, but not from `beagle.conf`, for which only the
`Evolver` and `System` elements are read.

### Writing a configuration file: `-OBdump`

`-OBdump=<file>` writes the complete configuration of a run, after reading the
arguments before it, and exits. The file starts:

```xml
<?xml version="1.0"?>
<Beagle version="4.0.0-dev">
  <!--This file is the result of a configuration dump-->
  <Evolver>
    ...
```

It contains the `Evolver` element with every operator and its attributes, and
the `System` element with the factory concepts, the randomizer state and every
parameter with its value. It is a starting point to edit. The randomizer state
it holds does not fix the random sequence of a run that loads the file: the
generator is seeded again from `ec.rand.seed` when the run starts (from
`/dev/urandom` when it is 0, the default). Set `ec.rand.seed` to repeat a run.

## Logs

The logger writes the same XML to the console and to the log file
(`lg.file.name`, default `beagle.log`; an empty name means no file), each
showing the messages up to its own level (`lg.console.level`, default 2, and
`lg.file.level`, default 3; the levels are listed in
[the system](architecture.md#the-system)). A log is a `Logger` element of
`Log` elements, each holding a text message or an object:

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
```

"Reading file '...' for system configuration" appears twice for one
`-OBconf`: the `System` element is read first, then the register reader reads
every `Register` element of the file (the one in `System` included).

Objects are logged in the format they have in a milestone: the statistics of
each deme and of the vivarium at each generation (`Stats`) and, at the end of
the run, the halls of fame (`HallOfFame`, at level 3, so in the file only by
default). In a `Stats` element, `generation` and `popsize` identify the
generation and the number of individuals, `Item` elements hold single values
(`processed`: individuals evaluated in the generation; `total-processed`:
since the start), and each `Measure` gives the average, standard deviation,
maximum and minimum of a value over the population. GP adds the measures
`treedepth` and `treesize`.

Four parameters add attributes to each `Log` element: `lg.show.level` (the
level of the message), `lg.show.time` (the time), `lg.show.file` and
`lg.show.function` (where in the source the message comes from). With the
first two:

```
<?xml version="1.0"?>
<Beagle version="4.0.0-dev">
  <Logger>
    <Log level="1" time="21:24:53">Open BEAGLE, version 4.0.0-dev</Log>
    <Log level="1" time="21:24:53">Setting console log level 1</Log>
    <Log level="1" time="21:24:53">Setting file log level 3</Log>
    ...
```

Since 4.1.0, the log is not flushed after every message. A message of level
1 (version, seed, start and end of the run, warnings, milestone written) is
written out at once; any other message is written out by the first message
logged at least `lg.flush.interval` milliseconds (default 100) after the last
flush, or at the end of the run. The log is also
flushed when an error stops the evolution. A run killed without a chance to
clean up (SIGKILL, a crash, a power loss) can therefore lose the last
messages, those logged within one interval after the last flush. Set
`lg.flush.interval=0` to flush after every message, as 4.0 did.

## Milestones

A milestone holds the state of a run, enough to restart it with
`-OBrestart=<milestone>` (see the
[quick start](quick-start.md#milestones-and-restart)) or to analyse its
population. The operator `MilestoneWriteOp` writes it, and these parameters
control it:

| Parameter | Default | Effect |
|---|---|---|
| `ms.write.prefix` | `beagle` | Name of the file, before the suffix. Empty: no milestone. |
| `ms.write.interval` | 0 | Write every this many generations; 0: only at the end of the run. |
| `ms.write.over` | 1 | 1: each milestone replaces the previous one (`beagle.obm.gz`); 0: each has its generation in its name (`beagle_g10.obm.gz`). |
| `ms.write.compress` | 1 | Compress with gzip (`.obm.gz`); 0: plain XML (`.obm`). |
| `ms.write.perdeme` | 0 | 1: write after each deme rather than after the whole population. |

For example, `-OBms.write.interval=10,ms.write.over=0,ms.write.compress=0`
with 20 generations writes `beagle_g0.obm`, `beagle_g10.obm` and
`beagle_g20.obm`. A file already present under the name of a new milestone is
renamed with a `~` suffix.

`gunzip -c beagle.obm.gz` shows a compressed milestone. It starts with the
generation and the deme where it was written, then the `System` element:

```xml
<?xml version="1.0"?>
<Beagle version="4.0.0-dev" generation="63" deme="0">
  <!--Created by MilestoneWriteOp operator-->
  <!--System: configuration of the system-->
  <System>
    <Factory>
      <Concept name="Algorithm" type="AlgoSequential"/>
      ...
```

The `System` element has the same form as in a configuration file, with every
component of the run: the factory concepts, the `Randomizer` (attribute
`seed`, the seed used, and as content the state of the generator: 624 numbers,
then the count of numbers not yet drawn), and the `Register` with every parameter. Then comes the
`Evolver` element, as in a dump, and the `Vivarium`:

```xml
  <!--Vivarium: evolved population-->
  <Vivarium type="Vivarium">
    <HallOfFame type="HallOfFame" size="1">
      <Member generation="63" deme="0">
        <Individual type="Individual">
          <Fitness type="FitnessSimple" valid="yes">50</Fitness>
          <Genotype type="BitStr-BitString" size="50">11111111111111111111111111111111111111111111111111</Genotype>
        </Individual>
      </Member>
    </HallOfFame>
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
    <Population size="1">
      <Deme type="Deme">
        <Stats type="Stats" id="deme0" generation="63" popsize="100">
          <Item key="processed">39</Item>
          <Item key="total-processed">2584</Item>
          <Measure id="fitness">
            <Avg>47.66</Avg>
            <Std>1.27303026696</Std>
            <Max>50</Max>
            <Min>41</Min>
          </Measure>
        </Stats>
        <Population size="100">
          <Individual type="Individual">
            <Fitness type="FitnessSimple" valid="yes">48</Fitness>
            <Genotype type="BitStr-BitString" size="50">11111111011111111111111111011111111111111111111111</Genotype>
          </Individual>
          ...
        </Population>
      </Deme>
    </Population>
  </Vivarium>
</Beagle>

```

The vivarium holds its hall of fame (each `Member` with the generation and
deme where the individual entered it), its statistics and its `Population` of
demes. Each deme holds its own statistics, its hall of fame when
`ec.hof.demesize` is not 0, and its `Population` of individuals. An
`Individual` has a `Fitness` (with `valid="no"` and no value when it has not
been evaluated) and one or more `Genotype` elements, whose content depends on
the representation: a string of `0` and `1` for a bit string, and for a GP
tree one element per node, named after its primitive, in prefix order:

```xml
<Genotype type="GP-Tree" size="61" depth="17" primitSetId="0" nbArgs="0"><MUL><X/><ADD><MUL><MUL><ADD><SIN><X/></SIN><COS> ...
```

(excerpt of the `symbreg` run of the GP tutorial). Modules may add components
to the system (the GP primitive sets, a Coev exchange) and members to the
individuals; they appear in the milestone in the same way.

## Individual files

Two parameters read individuals from small files.

**Seeds.** `ec.init.seedsfile` names a file of individuals placed in the
initial population by the initialization operator; the rest of the population
is random. The individuals are in a `Seeds` element:

```xml
<?xml version="1.0"?>
<Beagle>
  <Seeds>
    <Individual>
      <Genotype type="BitStr-BitString">11111111111111111111111110000000000000000000000000</Genotype>
    </Individual>
  </Seeds>
</Beagle>
```

The log then says "Reading seeds file 'seeds.xml' to initialize the 1st
deme". Each deme receives the same seeds; seeds beyond the size of the deme
are ignored.

**A test individual.** `ec.test.indi` names a file holding one individual,
whose root element is the `Individual`:

```xml
<?xml version="1.0"?>
<Individual>
  <Genotype type="BitStr-BitString">11111111111111111111111110000000000000000000000000</Genotype>
</Individual>
```

The program then evaluates that individual, logs its fitness and stops,
without evolving:

```
./onemax -OBconf=onemax-generational.conf -OBec.test.indi=indi.xml,lg.console.level=3
...
    <Log>Testing the following individual:<Individual type="Individual"><Fitness valid="no"/><Genotype type="BitStr-BitString" size="50">11111111111111111111111110000000000000000000000000</Genotype></Individual></Log>
    <Log>New fitness of the individual: <Fitness type="FitnessSimple" valid="yes">25</Fitness></Log>
...
```

An `Individual` element copied from a milestone or a log, with its `Fitness`,
also works as a test individual: it is evaluated again.
