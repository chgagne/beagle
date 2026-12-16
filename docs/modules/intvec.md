---
title: IntVec
parent: Modules
nav_order: 2
---

# Integer vectors (IntVec)

The IntVec module evolves vectors of integers: the genotype
`IntVec::IntegerVector` (a `Genotype` and a `std::vector<int>`), with
operators for vectors of bounded integers and operators for vectors that hold
a permutation of the indices 0 to n-1, as in a travelling salesman tour. Target
`Beagle::IntVec`, header `Beagle/IntVec.hpp`, namespace `Beagle::IntVec`.

## Package

`IntVec::Package(n)` adds the module to a system; `n` is the default size of
the vectors created at initialization (parameter `intvec.init.vectorsize`).
It depends on the EC package and sets these concepts:

| Concept | Type |
|---|---|
| `Genotype` | `IntVec-IntegerVector` |
| `InitializationOp` | `IntVec-InitializationOp` |
| `CrossoverOp` | `IntVec-CrossoverUniformOp` |
| `MutationOp` | `IntVec-MutationUniformOp` |

These defaults are for vectors of bounded integers. For permutations, give the
operators in the configuration file, as the `tsp` example does.

## Operators

For vectors of integers between bounds:

| Factory name | Operation |
|---|---|
| `IntVec-InitializationOp` | Values drawn uniformly between `intvec.init.minvalue` and `intvec.init.maxvalue` |
| `IntVec-InitializationQROp` | The same with a quasi-random (low-discrepancy) sequence |
| `IntVec-CrossoverOnePointOp` | One-point crossover |
| `IntVec-CrossoverTwoPointsOp` | Two-point crossover |
| `IntVec-CrossoverUniformOp` | Uniform crossover |
| `IntVec-MutationUniformOp` | Each value is replaced, with probability `intvec.mutunif.intpb`, by a value drawn uniformly between `intvec.int.minvalue` and `intvec.int.maxvalue` |
| `IntVec-MutationUniformQROp` | The same with a quasi-random sequence |

For permutations of indices (the results are not meaningful on other
vectors):

| Factory name | Operation |
|---|---|
| `IntVec-InitIndicesOp` | A random permutation of 0 to `intvec.init.vectorsize`-1 |
| `IntVec-CrossoverIndicesOp` | Each index, taken in turn from the front of one parent or the other, goes to one of the two children, so both stay permutations |
| `IntVec-CrossoverPMXOp` | Partially matched crossover (Goldberg and Lingle, 1985) |
| `IntVec-CrossoverUPMXOp` | Uniform partially matched crossover (Cicirello and Smith, 2000) |
| `IntVec-CrossoverOrderedOp` | Ordered crossover (Goldberg, 1989) |
| `IntVec-CrossoverNWOXOp` | Non-wrapping ordered crossover (Cicirello, 2006) |
| `IntVec-CrossoverCycleOp` | Cycle crossover (Oliver, Smith and Holland, 1987) |
| `IntVec-CrossoverNonAbelOp` | Non-Abel group crossover (Bac and Perov, 1993) |
| `IntVec-MutationShuffleOp` | Each position is swapped, with probability `intvec.mutshuf.intpb`, with another one |
| `IntVec-MutationReverseSequenceOp` | Reverses a random sequence |
| `IntVec-MutationShuffleSequenceOp` | Shuffles a random sequence |
| `IntVec-MutationMoveSequenceOp` | Moves a random sequence to another place |

## Parameters

| Key | Type | Default | Description | Registered by |
|---|---|---|---|---|
| `intvec.cx1p.prob` | Double | 0.3 | Individual 1-point crossover pb. | `IntVec-CrossoverOnePointOp` |
| `intvec.cx2p.prob` | Double | 0.3 | Individual 2-points crossover pb. | `IntVec-CrossoverTwoPointsOp` |
| `intvec.cxc.prob` | Double | 0.3 | Individual cycle crossover pb. | `IntVec-CrossoverCycleOp` |
| `intvec.cxind.prob` | Double | 0.3 | Indices int. crossover prob. | `IntVec-CrossoverIndicesOp` |
| `intvec.cxna.prob` | Double | 0.3 | Individual non-Abel group crossover pb. | `IntVec-CrossoverNonAbelOp` |
| `intvec.cxnwo.prob` | Double | 0.3 | Individual non-wrapping ordered crossover pb. | `IntVec-CrossoverNWOXOp` |
| `intvec.cxo.prob` | Double | 0.3 | Individual ordered crossover pb. | `IntVec-CrossoverOrderedOp` |
| `intvec.cxpm.prob` | Double | 0.3 | Individual partialy matched crossover pb. | `IntVec-CrossoverPMXOp` |
| `intvec.cxunif.distribprob` | Double | 0.5 | Uniform crossover distribution prob. | `IntVec-CrossoverUniformOp` |
| `intvec.cxunif.prob` | Double | 0.3 | Individual uniform crossover pb. | `IntVec-CrossoverUniformOp` |
| `intvec.cxupm.distribprob` | Double | 0.25 | Uniform matching distribution prob. | `IntVec-CrossoverUPMXOp` |
| `intvec.cxupm.prob` | Double | 0.3 | Individual uniform partialy mixed crossover pb. | `IntVec-CrossoverUPMXOp` |
| `intvec.init.maxvalue` | IntArray | largest int | Maximum initialization values | `IntVec-InitializationOp`, `IntVec-InitializationQROp` |
| `intvec.init.minvalue` | IntArray | smallest int | Minimum initialization values | `IntVec-InitializationOp`, `IntVec-InitializationQROp` |
| `intvec.init.vectorsize` | UInt | n, the package argument (0 by default) | Initial integer vectors sizes | `IntVec-InitIndicesOp`, `IntVec-InitializationOp`, `IntVec-InitializationQROp` |
| `intvec.int.maxvalue` | IntArray | largest int | Maximum integer values | `IntVec-MutationUniformQROp`, `IntVec-MutationUniformOp` |
| `intvec.int.minvalue` | IntArray | smallest int | Minimum integer values | `IntVec-MutationUniformQROp`, `IntVec-MutationUniformOp` |
| `intvec.mutmov.indpb` | Double | 0.1 | Individual reverse sequence mutation prob. | `IntVec-MutationMoveSequenceOp` |
| `intvec.mutrev.indpb` | Double | 0.1 | Individual reverse sequence mutation prob. | `IntVec-MutationReverseSequenceOp` |
| `intvec.mutshf.indpb` | Double | 0.1 | Individual reverse sequence mutation prob. | `IntVec-MutationShuffleSequenceOp` |
| `intvec.mutshuf.indpb` | Double | 0.1 | Individual shuffle mutation prob. | `IntVec-MutationShuffleOp` |
| `intvec.mutshuf.intpb` | Double | 0.1 | Int shuffle mutation probability | `IntVec-MutationShuffleOp` |
| `intvec.mutunif.indpb` | Double | 0.1 | Individual unif. mutation prob. | `IntVec-MutationUniformQROp`, `IntVec-MutationUniformOp` |
| `intvec.mutunif.intpb` | Double | 0.1 | Int unif. mutation probability | `IntVec-MutationUniformQROp`, `IntVec-MutationUniformOp` |


## Example

`tsp` evolves a tour of a travelling salesman problem. Its `beagle.conf`,
read at start-up, sets the permutation operators:

```xml
  <Evolver>
    <BootStrapSet>
      <IntVec-InitIndicesOp/>
      <TSPEvalOp/>
      <StatsCalcFitnessSimpleOp/>
      <TermMaxGenOp/>
      <MilestoneWriteOp/>
    </BootStrapSet>
    <MainLoopSet>
      <SelectTournamentOp/>
      <IntVec-CrossoverIndicesOp/>
      <IntVec-MutationShuffleOp/>
      <TSPEvalOp/>
      <StatsCalcFitnessSimpleOp/>
      <TermMaxGenOp/>
      <MilestoneWriteOp/>
    </MainLoopSet>
  </Evolver>
  <System>
    <Register>
      <Entry key="ec.sel.tournsize">5</Entry>
      <Entry key="intvec.cxind.prob">0.5</Entry>
      <Entry key="intvec.mutshuf.indpb">0.3</Entry>
    </Register>
  </System>
</Beagle>
```

```
cd build/bin/tsp
./tsp -OBec.rand.seed=1
```

## Reference manual

[Namespace `Beagle::IntVec`](../refman/namespace_beagle_1_1_int_vec.html).
