---
title: CMA
parent: Modules
nav_order: 6
---

# CMA-ES (CMA)

The CMA module implements the covariance matrix adaptation evolution strategy
(CMA-ES) of Hansen and Ostermeier (Evolutionary Computation 9(2), 2001) on the
[FltVec](fltvec.md) vectors. Target `Beagle::CMA`, header `Beagle/CMA.hpp`,
namespace `Beagle::CMA`.

## Package

`CMA::PackageCMAES(n)` adds the module to a system for vectors of size `n`.
It depends on the EC package and on `FltVec::Package(n)`, adds a
`CMA-CMAHolder` component to the system (the component that keeps the CMA-ES
matrices and vectors, one set per deme, saved in milestones), and sets these
concepts:

| Concept | Type |
|---|---|
| `Algorithm` | `CMA-AlgoCMAES` |
| `InitializationOp` | `CMA-InitCMAFltVecOp` |
| `MutationOp` | `CMA-MutationCMAFltVecOp` |
| `TerminationOp` | `CMA-TermCMAOp` |

It also sets default values: `fltvec.init.vectorsize` to `n`, `ec.pop.size`
to mu = ceil((lambda - 1) / 2) with lambda = 4 + floor(3 ln n), and
`cma.mulambdaratio` to 2.

## Operators

| Factory name | Operation |
|---|---|
| `CMA-InitCMAFltVecOp` | Creates a single individual in each deme (CMA-ES starts from one point), initialized as `FltVec-InitGaussianOp` does |
| `CMA-MuWCommaLambdaCMAFltVecOp` | Replacement strategy (mu_W,lambda): breeds lambda = `cma.mulambdaratio` times mu children with its breeder tree, keeps the mu best and updates the CMA-ES state (mean, covariance, step size) in the `CMAHolder` |
| `CMA-MutationCMAFltVecOp` | Mutation from the current CMA-ES state, for use under the replacement strategy above; values clamped to `fltvec.float.minvalue` and `fltvec.float.maxvalue` |
| `CMA-MutationQRCMAFltVecOp` | The same with a quasi-random (low-discrepancy) sequence |
| `CMA-TermCMAOp` | Stops the run when the CMA-ES state stops making progress: condition number of the covariance above `cma.tolcond`, all standard deviations and the evolution path below `cma.tolval`, or no change of the mean along the principal axes or the coordinates |
| `CMA-AlgoCMAES` | The algorithm of the package |

Without a configuration file, `CMA-AlgoCMAES` builds this evolver (from
`-OBdump` of the `maxfctfloat` example):

```xml
  <Evolver>
    <BootStrapSet>
      <CMA-InitCMAFltVecOp repropb="ec.repro.prob" />
      <MaxFctFloatEvalOp />
      <StatsCalcFitnessSimpleOp />
      <CMA-TermCMAOp />
      <MilestoneWriteOp />
    </BootStrapSet>
    <MainLoopSet>
      <CMA-MuWCommaLambdaCMAFltVecOp ratio_name="cma.mulambdaratio">
        <MaxFctFloatEvalOp>
          <CMA-MutationCMAFltVecOp mutationpb="cma.mutpb">
            <SelectRandomOp repropb="ec.repro.prob" />
          </CMA-MutationCMAFltVecOp>
        </MaxFctFloatEvalOp>
      </CMA-MuWCommaLambdaCMAFltVecOp>
      <MigrationRingOp select="SelectRandomOp" />
      <StatsCalcFitnessSimpleOp />
      <CMA-TermCMAOp />
      <MilestoneWriteOp />
    </MainLoopSet>
  </Evolver>
```

## Parameters

| Key | Type | Default | Description | Registered by |
|---|---|---|---|---|
| `cma.mulambdaratio` | Float | 2 | (Lambda / Mu) ratio | `CMA-MuWCommaLambdaCMAFltVecOp` |
| `cma.mutpb` | Double | 0.1 | Individual mutation probability | `CMA-MutationCMAFltVecOp`, `CMA-MutationQRCMAFltVecOp` |
| `cma.sigma` | Double | 0.5 | CMA-ES sigma value | `CMA-MuWCommaLambdaCMAFltVecOp`, `CMA-TermCMAOp` |
| `cma.tolcond` | Double | 1e+14 | CMA-ES tolerance on condition | `CMA-TermCMAOp` |
| `cma.tolval` | Double | 1e-12 | CMA-ES tolerance on values | `CMA-TermCMAOp` |


`CMA-MuWCommaLambdaCMAFltVecOp` also registers `ec.elite.keepsize`, the
number of best parents kept from one generation to the next, with default 0:
pure comma selection, as in Hansen's (mu/mu_w, lambda)-CMA-ES. Until 4.0 the
key had the EC default of 1, which made CMA-ES elitist. A configuration can
still set it. When another operator registers the key first (for example a
`GenerationalOp` in a `beagle.conf` read before the configuration file), its
default of 1 applies.

## Example

`maxfctfloat` (see [FltVec](fltvec.md#example)) adds the CMA package last,
so its default algorithm is CMA-ES. Its configurations for this module are
`maxfctfloat-cmaes.conf` (with `TermMaxFitnessOp` and a population of 10),
`maxfctfloat-cmaes-qr.conf` (quasi-random mutation) and
`maxfctfloat-cmaes-non-breeder.conf` (without a breeder tree). The
`beagle.conf` of the example directory, read at start-up, replaces the
default evolver with a FltVec algorithm, so give one of these files:

```
cd build/bin/maxfctfloat
./maxfctfloat -OBconf=maxfctfloat-cmaes.conf -OBec.rand.seed=1
```

## Reference manual

[Namespace `Beagle::CMA`](../refman/namespace_beagle_1_1_c_m_a.html).
