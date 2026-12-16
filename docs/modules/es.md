---
title: ES
parent: Modules
nav_order: 4
---

# Evolution strategy with the one-fifth rule (ES)

The ES module adds to the [FltVec](fltvec.md) vectors the adaptation of the
Gaussian mutation step by the one-fifth success rule, as in the (1+1)-ES, and
two recombination operators. Target `Beagle::ES`, header `Beagle/ES.hpp`,
namespace `Beagle::ES`. For an evolution strategy whose individuals carry
their own step sizes, see [SAES](saes.md); for CMA-ES, see [CMA](cma.md).

## Package

`ES::Package` depends on the EC and FltVec packages and sets these concepts:

| Concept | Type |
|---|---|
| `Algorithm` | `ES-AlgoOneFifthRule` |
| `Genotype` | `FltVec-FloatVector` |
| `InitializationOp` | `FltVec-InitGaussianOp` |
| `MutationOp` | `FltVec-MutationGaussianOp` |
| `SelectionOp` | `SelectRandomOp` |

`ES::Package` gives the FltVec package its default vector size, 0: add
`FltVec::Package(n)` before it, as the `maxfctfloat` example does, or set
`fltvec.init.vectorsize`.

`ES-AlgoOneFifthRule`, the default algorithm, is a (mu+lambda) strategy: its
main loop is a `MuPlusLambdaOp` whose breeder tree is `ES-AdaptOneFifthRuleOp`
over the evaluation operator, `FltVec-MutationGaussianOp` and `SelectRandomOp`,
followed by migration, statistics, termination and milestone operators.
(Before 4.0.0 it left the `MuPlusLambdaOp` out of the main loop, so a run
relying on it did not breed.) The `maxfctfloat` example loads the CMA-ES
package after this one, so its default algorithm is CMA-ES; its 1+1-es
configurations give this evolver explicitly, as below.

## Operators

| Factory name | Operation |
|---|---|
| `ES-AdaptOneFifthRuleOp` | Breeder operator placed above the mutation in a breeder tree. It counts the mutations of its child and the successes (child fitter than its parent). On a success, once at least `es.adapt.period` mutations have been counted, it divides each `fltvec.mutgauss.sigma` by `es.adapt.alpha` if the success rate is above 1/5, and multiplies it by `es.adapt.alpha` if it is below. The two counts are register entries (`es.adapt.count`, `es.adapt.success`), so they are saved in milestones. |
| `ES-RecombinationOp` | Child equal to the mean of `es.recomb.nbind` individuals of the breeding pool (0: the whole pool) |
| `ES-RecombinationWeightedOp` | The same with a weighted mean, the i-th of the n individuals weighted by log(n+1) - log(i) |
| `ES-AlgoOneFifthRule` | The algorithm of the package (see above) |

## Parameters

| Key | Type | Default | Description | Registered by |
|---|---|---|---|---|
| `es.adapt.alpha` | Double | 0.85 | Sigma adaptation factor | `ES-AdaptOneFifthRuleOp` |
| `es.adapt.count` | UInt | 0 | Internal adaptation parameter | `ES-AdaptOneFifthRuleOp` |
| `es.adapt.period` | UInt | 10 | Sigma adaptation period | `ES-AdaptOneFifthRuleOp` |
| `es.adapt.success` | UInt | 0 | Internal adaptation parameter | `ES-AdaptOneFifthRuleOp` |
| `es.recomb.nbind` | UInt | 0 | Number of individuals recombined | `ES-RecombinationOp`, `ES-RecombinationWeightedOp` |
| `es.recomb.prob` | Double | 0.5 | Individual recombination probability | `ES-RecombinationOp`, `ES-RecombinationWeightedOp` |


`ES-AdaptOneFifthRuleOp` also registers `fltvec.mutgauss.sigma`, which it
changes during the run.

## Example

`maxfctfloat` (see [FltVec](fltvec.md#example)) runs a (1+1)-ES with
`maxfctfloat-1+1-es.conf`, and the same with quasi-random initialization and
mutation with `maxfctfloat-1+1-es-qr.conf`:

```xml
    <MainLoopSet>
      <MuPlusLambdaOp>
        <ES-AdaptOneFifthRuleOp>
          <MaxFctFloatEvalOp>
            <FltVec-MutationGaussianOp>
              <SelectRandomOp/>
            </FltVec-MutationGaussianOp>
          </MaxFctFloatEvalOp>
        </ES-AdaptOneFifthRuleOp>
      </MuPlusLambdaOp>
      <StatsCalcFitnessSimpleOp/>
      <TermMaxGenOp/>
      <TermMaxFitnessOp/>
      <MilestoneWriteOp/>
    </MainLoopSet>
  </Evolver>
  <System>
    <Register>
      <Entry key="ec.term.maxgen">2000</Entry>
      <Entry key="ec.term.maxfitness">1</Entry>
      <Entry key="ec.pop.size">1</Entry>
      <Entry key="ec.mulambda.ratio">1</Entry>
      <Entry key="fltvec.mutgauss.floatpb">1</Entry>
      <Entry key="fltvec.mutgauss.indpb">1</Entry>
      <Entry key="fltvec.initunif.maxvalue">1.0</Entry>
      <Entry key="fltvec.initunif.minvalue">-1.0</Entry>
      <Entry key="fltvec.mutgauss.sigma">0.2</Entry>
      <Entry key="es.adapt.period">5</Entry>
    </Register>
  </System>
```

```
cd build/bin/maxfctfloat
./maxfctfloat -OBconf=maxfctfloat-1+1-es.conf -OBec.rand.seed=1
```

## Reference manual

[Namespace `Beagle::ES`](../refman/namespace_beagle_1_1_e_s.html).
