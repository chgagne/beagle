---
title: SAES
parent: Modules
nav_order: 5
---

# Self-adaptive evolution strategy (SAES)

The SAES module implements an anisotropic self-adaptive evolution strategy:
each individual carries, for each value, its own mutation step (strategy
parameter), which evolves with it. Target `Beagle::SAES`, header
`Beagle/SAES.hpp`, namespace `Beagle::SAES`.

## Package

`SAES::Package(n)` adds the module to a system; `n` is the default size of the
vectors created at initialization (parameter `saes.init.vectorsize`). It
depends on the EC package and sets these concepts:

| Concept | Type |
|---|---|
| `Algorithm` | `SAES-Algorithm` |
| `Genotype` | `SAES-PairVector` |
| `InitializationOp` | `SAES-InitializationOp` |
| `MutationOp` | `SAES-MutationOp` |
| `SelectionOp` | `SelectRandomOp` |

`SAES-Algorithm`, the default algorithm, is a (mu,lambda) strategy: its main
loop is a `MuCommaLambdaOp` whose breeder tree is the evaluation operator over
`SAES-MutationOp` and `SelectRandomOp`, followed by migration, statistics,
termination and milestone operators. (Before 4.0.0 it left the
`MuCommaLambdaOp` out of the main loop, so a run relying on it did not
breed.) The `maxfctes` example run from a directory without `beagle.conf`
uses it, and the `result_maxfctes_default` test checks that it reaches the
optimum.

## Genotype

`SAES::PairVector` is a `Genotype` and a `std::vector<SAES::Pair>`; a `Pair`
holds `mValue`, the value, and `mStrategy`, its mutation step.

## Operators

| Factory name | Operation |
|---|---|
| `SAES-InitializationOp` | Each value drawn from a normal law of mean `saes.init.mean` and deviation `saes.init.strategy`, clamped to `saes.value.min` and `saes.value.max`; each strategy parameter set to `saes.init.strategy` |
| `SAES-InitializationQROp` | The same with a quasi-random (low-discrepancy) sequence |
| `SAES-MutationOp` | For a vector of n pairs: draws N, then for each pair draws N_i, multiplies the strategy parameter by exp(N / sqrt(2n) + N_i / sqrt(2 sqrt(n))), keeps it at least `saes.mut.minstrategy`, adds the new strategy parameter times N_i to the value and clamps the value to `saes.value.min` and `saes.value.max` (N and N_i standard normal deviates) |
| `SAES-MutationQROp` | The same with a quasi-random sequence |
| `SAES-RecombinationOp` | Child equal to the mean of `saes.recomb.nbind` individuals of the breeding pool (0: the whole pool) |
| `SAES-RecombinationWeightedOp` | The same with a weighted mean |
| `SAES-Algorithm` | The algorithm of the package (see above) |

The SA-ES vectors have no crossover operators. The replacement strategies
`MuCommaLambdaOp` and `MuPlusLambdaOp` come from the EC package
([User guide](../user-guide.md#the-operators-of-the-ec-package)); their
ratio lambda/mu is `ec.mulambda.ratio`. The SAES package sets the default of
`ec.elite.keepsize` to 0, so comma selection keeps no parent (until 4.0 the
EC default of 1 kept the best one). The default applies to every operator of
an SA-ES system that reads the key, `GenerationalOp` included; a
configuration can still set it.

## Parameters

| Key | Type | Default | Description | Registered by |
|---|---|---|---|---|
| `saes.init.mean` | DoubleArray | 0 | Mean value for SA-ES initialization | `SAES-InitializationOp`, `SAES-InitializationQROp` |
| `saes.init.strategy` | DoubleArray | 1 | Initial strategy parameter value | `SAES-InitializationOp`, `SAES-InitializationQROp` |
| `saes.init.vectorsize` | UInt | n, the package argument (0 by default) | Initial SA-ES vectors size | `SAES-InitializationOp`, `SAES-InitializationQROp` |
| `saes.mut.minstrategy` | DoubleArray | 0.01 | Minimum SA-ES strategy parameter | `SAES-MutationOp`, `SAES-MutationQROp` |
| `saes.mut.prob` | Double | 1 | Individual ES mutation prob. | `SAES-MutationOp`, `SAES-MutationQROp` |
| `saes.recomb.nbind` | UInt | 0 | Number of individuals recombined | `SAES-RecombinationOp`, `SAES-RecombinationWeightedOp` |
| `saes.recomb.prob` | Double | 0.5 | Individual recombination probability | `SAES-RecombinationOp`, `SAES-RecombinationWeightedOp` |
| `saes.value.max` | DoubleArray | largest double | Maximum SA-ES vector values | `SAES-InitializationOp`, `SAES-InitializationQROp`, `SAES-MutationOp`, `SAES-MutationQROp` |
| `saes.value.min` | DoubleArray | - largest double | Minimum SA-ES vector values | `SAES-InitializationOp`, `SAES-InitializationQROp`, `SAES-MutationOp`, `SAES-MutationQROp` |


## Example

`maxfctes` maximizes a function of five real values in [-200,200]. Its
`beagle.conf`, read at start-up, runs a (mu,lambda) strategy with mu = 15
and lambda = 7 mu:

```xml
  <Evolver>
    <BootStrapSet>
      <SAES-InitializationOp/>
      <MaxFctESEvalOp/>
      <StatsCalcFitnessSimpleOp/>
      <TermMaxGenOp/>
      <MilestoneWriteOp/>
    </BootStrapSet>
    <MainLoopSet>
      <MuCommaLambdaOp>
        <MaxFctESEvalOp>
          <SAES-MutationOp>
            <SelectRandomOp/>
          </SAES-MutationOp>
        </MaxFctESEvalOp>
      </MuCommaLambdaOp>
      <StatsCalcFitnessSimpleOp/>
      <TermMaxGenOp/>
      <TermMaxFitnessOp/>
      <MilestoneWriteOp/>
    </MainLoopSet>
  </Evolver>
  <System>
    <Register>
      <Entry key="ec.term.maxgen">50</Entry>
      <Entry key="ec.term.maxfitness">1</Entry>
      <Entry key="ec.mulambda.ratio">7</Entry>
      <Entry key="ec.pop.size">15</Entry>
      <Entry key="saes.init.strategy">1</Entry>
      <Entry key="saes.mut.minstrategy">0.01</Entry>
      <Entry key="ec.repro.prob">1.0</Entry>
      <Entry key="saes.value.max">200.0</Entry>
      <Entry key="saes.value.min">-200.0</Entry>
    </Register>
  </System>
```

The other configurations are `maxfctes-comma.conf` (the same as
`beagle.conf`), `maxfctes-plus.conf` ((mu+lambda) with `MuPlusLambdaOp`),
`maxfctes-comma-non-breeder.conf` and `maxfctes-plus-non-breeder.conf` (the
same without a breeder tree), `maxfctes-qr.conf` (quasi-random operators) and
`maxfctes-recombination.conf` (with `SAES-RecombinationOp`).

```
cd build/bin/maxfctes
./maxfctes -OBconf=maxfctes-plus.conf -OBec.rand.seed=1
```

## Reference manual

[Namespace `Beagle::SAES`](../refman/namespace_beagle_1_1_s_a_e_s.html).
