---
title: Island
parent: Modules
nav_order: 12
---

# Island model (Island)

The Island module runs several populations, the islands, each with its own
System, Evolver and configuration, which send individuals to one another
(migration) and stop together. Target `Beagle::Island`, header
`Beagle/Island.hpp`, namespace `Beagle::Island`. It has two transports:

- **In-process**, in `Beagle::Island`: the islands are threads of one
  program, and their messages stay in memory (`Island::LocalNetwork`,
  `Island::CommunicationsLocal`).
- **MPI**, in the separate library `Beagle::IslandMPI` (header
  `Beagle/IslandMPI.hpp`), built with the CMake option `BEAGLE_MPI`
  ([Building](../building.md#mpi)): one island per MPI process
  (`Island::CommunicationsMPI`). `Beagle::Island` itself never depends on MPI.

The TCP/IP transport of the 2007 sources is not built in 4.0
([Not in 4.0](not-in-4.0.md)). Within one island, the demes of a population
still exchange individuals with the EC migration operators
(`MigrationRingOp`, ...); the Island module is for migration between
programs or threads.

## Package

`Island::Package` depends on the EC package and adds an
`Island-TransportComponent` to the system: the component that records, per
deme, which individuals were sent, so that immigrants can take their places.
It sets no concept. `Island::PackageMPI` (in `Beagle::IslandMPI`) depends on
`Island::Package` and adds an `Island::CommunicationsMPI` named
`Island-Communications` if the system has no component of that name.

## Setting up the islands

Each island's System needs a communications component named
`Island-Communications`. With the in-process transport, the program creates
one `LocalNetwork`, adds one `CommunicationsLocal(network, name)` to each
island's System before any island thread starts (the constructor attaches the
island to the network, and the operators check their partners at
initialization), keeps the Systems alive until all the threads have ended,
and calls `LocalNetwork::abort()` when an island fails, so that the others
stop with an exception instead of waiting. From `island_maxfct`:

```cpp
    // Every island is built and attached before the first thread starts.
    for(unsigned int i=0; i<lNumberOfIslands; ++i) {
      IslandRun& lIsland = lIslands[i];
      lIsland.mSystem = new System;
      lIsland.mSystem->addPackage(new BitStr::Package(lNumberOfBits));
      lIsland.mSystem->addPackage(new Island::Package);
      lIsland.mSystem->setEvaluationOp("MaxFctEvalOp", new MaxFctEvalOp::Alloc);
      lIsland.mSystem->addComponent(new Island::CommunicationsLocal(lNetwork, lIsland.mName));
    }

    std::vector<std::thread> lThreads;
    for(unsigned int i=0; i<lNumberOfIslands; ++i) {
      lThreads.push_back(std::thread(evolveIsland, lNetwork, std::ref(lIslands[i])));
    }
    for(unsigned int i=0; i<lThreads.size(); ++i) lThreads[i].join();
```

With MPI, the program calls `MPI_Init` and `MPI_Finalize` itself, builds the
System of the island of its rank, and maps island names to ranks with
`CommunicationsMPI::addAddress` or with `<Address name="..."><Rank>n</Rank></Address>`
entries in the configuration file:

```cpp
    lIsland.mSystem = new System;
    lIsland.mSystem->addPackage(new BitStr::Package(inNumberOfBits));
    lIsland.mSystem->addPackage(new Island::Package);
    lIsland.mSystem->setEvaluationOp("MaxFctEvalOp", new MaxFctEvalOp::Alloc);
    Island::CommunicationsMPI::Handle lComms = new Island::CommunicationsMPI;
    for(unsigned int i=0; i<ioIslands.size(); ++i) lComms->addAddress(ioIslands[i].mName, int(i));
    lIsland.mSystem->addComponent(lComms);
```

Destroying the System closes the MPI transport (`CommunicationsMPI::close`
says goodbye to the other islands), so do it before `MPI_Finalize`.

## Migration

Migration is done by operators of each island's evolver. Each names the
islands it sends to (`<SendTo address="..."/>`) or receives from
(`<ReceiveFrom address="..."/>`):

| Factory name | Operation |
|---|---|
| `Island-TransportSendOp` | Every `ec.transport.sendinterval` generations, selects `ceil(ec.transport.send` times the deme size`)` individuals (attribute `select`, default `SelectRandomOp`) and sends a copy to every SendTo island. Place it after the evaluation. |
| `Island-TransportReceiveOp` | Every `ec.transport.recvinterval` generations, takes the immigrants, sorts them best first and puts at most `ec.transport.maxreplace` times the deme size of them in the deme: first in the places of the individuals sent (`ec.transport.replacesent`), then in places chosen by a selection operator (`ec.transport.replaceop`, attribute `replace`). Replaced individuals get an invalid fitness, so evaluate after it. |
| `Island-TermSendOp` | After the termination operators: if this island stops, tells its SendTo islands |
| `Island-TermReceiveOp` | Termination operator: stops this island when another one has stopped |
| `Island-CommunicationsOp` | Fills the message queue of the communications component, for asynchronous receives |

Migration is **synchronous** by default (`ec.transport.sync` = 1): at each
migration step an island sends one message to each SendTo island, even an
empty one, then waits for exactly one message from each ReceiveFrom island,
in order. With fixed seeds, two runs give the same results. Place
`TransportSendOp` before `TransportReceiveOp`: in a ring where every island
receives first, every island waits for the others. The send and receive
intervals must be equal, and the in-process transport checks at initialization
that all islands have the same mode, interval and number of demes. A wait
longer than `ec.transport.timeout` seconds throws. In synchronous mode
`TermSendOp` sends its "Terminate" in place of the next migration message, so
the receiving island stops in turn. With `ec.transport.sync` = 0
(asynchronous), an island takes whatever messages have arrived; the runs are
then not reproducible. The [ChangeLog](https://github.com/chgagne/beagle/blob/devel/3-ChangeLog.txt)
(entries "Island migration is synchronous by default" and "MPI island
transport, behind BEAGLE_MPI") gives the details of the protocol and its
limits.

The main loop of the first island of `island_maxfct`:

```xml
    <MainLoopSet>
      <GenerationalOp>
        <MaxFctEvalOp>
          <BitStr-CrossoverOnePointOp>
            <SelectTournamentOp/>
            <SelectTournamentOp/>
          </BitStr-CrossoverOnePointOp>
        </MaxFctEvalOp>
        <MaxFctEvalOp>
          <BitStr-MutationFlipBitOp>
            <SelectTournamentOp/>
          </BitStr-MutationFlipBitOp>
        </MaxFctEvalOp>
        <SelectTournamentOp/>
      </GenerationalOp>
      <!-- Ring island1 -> island2 -> island3 -> island1. In synchronous mode (the
           default) the send must come first: every island waits for the message of
           its predecessor. The immigrants have no fitness: they are evaluated after. -->
      <Island-TransportSendOp>
        <SendTo address="island2"/>
      </Island-TransportSendOp>
      <Island-CommunicationsOp/>
      <Island-TransportReceiveOp>
        <ReceiveFrom address="island3"/>
      </Island-TransportReceiveOp>
      <MaxFctEvalOp/>
      <StatsCalcFitnessSimpleOp/>
      <TermMaxGenOp/>
      <Island-TermReceiveOp/>
      <Island-TermSendOp>
        <SendTo address="island2"/>
      </Island-TermSendOp>
      <MilestoneWriteOp/>
    </MainLoopSet>
```

The 2007 names `DBIM-TransportSendOp`, ... are still accepted, with a
deprecation message.

## Parameters

| Key | Type | Default | Description | Registered by |
|---|---|---|---|---|
| `ec.term.sendonfailure` | Bool | 0 (false) | Flag for sending termination-on-failure | `Island-TermSendOp` |
| `ec.term.sendonsuccess` | Bool | 1 (true) | Flag for sending termination-on-success | `Island-TermSendOp` |
| `ec.transport.maxreplace` | Double | 0.2 | Maximum proportion of the population to replace | `Island-TransportReceiveOp` |
| `ec.transport.recvinterval` | UInt | 1 | Interval between receive transportations | `Island-TransportReceiveOp` |
| `ec.transport.replaceop` | Bool | 0 (false) | Flag for use of replacement selection operator | `Island-TransportReceiveOp` |
| `ec.transport.replacesent` | Bool | 1 (true) | Flag for incoming individuals to replace sent individuals | `Island-TransportReceiveOp` |
| `ec.transport.send` | Float | 0.05 | Proportion to transport | `Island-TransportSendOp` |
| `ec.transport.sendinterval` | UInt | 1 | Interval between send transportations | `Island-TransportSendOp` |
| `ec.transport.sync` | Bool | 1 (true) | Synchronous migration | `Island-TermReceiveOp`, `Island-TermSendOp`, `Island-TransportReceiveOp`, `Island-TransportSendOp` |
| `ec.transport.timeout` | Double | 60 | Migration wait timeout | `Island-Communications` component |


The communications component also registers `ec.transport.sync`.

## Example

`island_maxfct` solves the `maxfct` bit-string problem (see [BitStr](bitstr.md))
on three islands in a ring, island1 to island2 to island3 to island1, each with
its configuration file (`island_maxfct-island1.conf` to `-island3.conf`, seeds
1, 2 and 3). The arguments go to all three islands; `-prefix=<name>`,
`-restart-island<n>=<milestone>`, `-only-island<n>=<argument>` and `-async`
are options of the program, described in its `ReadMe.txt`. Only island1
writes to the console.

```
cd build/bin/island_maxfct
./island_maxfct -OBec.term.maxgen=5
```

In a build with `BEAGLE_MPI`, the same program runs the islands as MPI
processes:

```
mpiexec -n 3 ./island_maxfct -mpi
```

## Reference manual

[Namespace `Beagle::Island`](../refman/namespace_beagle_1_1_island.html).
