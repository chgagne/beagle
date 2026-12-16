---
title: FltVec
parent: Modules
nav_order: 3
---

# Real-valued vectors (FltVec)

The FltVec module evolves vectors of real numbers: the genotype
`FltVec::FloatVector` (a `Genotype` and a `std::vector<double>`) and its
initialization, crossover and mutation operators. The [ES](es.md) and
[CMA](cma.md) modules build on it. Target `Beagle::FltVec`, header
`Beagle/FltVec.hpp`, namespace `Beagle::FltVec`.

## Package

`FltVec::Package(n)` adds the module to a system; `n` is the default size of
the vectors created at initialization (parameter `fltvec.init.vectorsize`).
It depends on the EC package and sets these concepts:

| Concept | Type |
|---|---|
| `Genotype` | `FltVec-FloatVector` |
| `InitializationOp` | `FltVec-InitUniformOp` |
| `CrossoverOp` | `FltVec-CrossoverSBXOp` |
| `MutationOp` | `FltVec-MutationGaussianOp` |

## Operators

| Factory name | Operation |
|---|---|
| `FltVec-InitUniformOp` | Values drawn uniformly between `fltvec.initunif.minvalue` and `fltvec.initunif.maxvalue` |
| `FltVec-InitUniformQROp` | The same with a quasi-random (low-discrepancy) sequence |
| `FltVec-InitGaussianOp` | Values drawn from a normal law (`fltvec.initgauss.mean`, `fltvec.initgauss.stdev`), clamped to `fltvec.initgauss.minvalue` and `fltvec.initgauss.maxvalue` |
| `FltVec-InitGaussianQROp` | The same with a quasi-random sequence |
| `FltVec-CrossoverOnePointOp` | One-point crossover |
| `FltVec-CrossoverTwoPointsOp` | Two-point crossover |
| `FltVec-CrossoverUniformOp` | Uniform crossover |
| `FltVec-CrossoverBlendOp` | Blend crossover BLX-alpha (`fltvec.cxblend.alpha`) |
| `FltVec-CrossoverSBXOp` | Simulated binary crossover (`fltvec.cxsbx.nu`) |
| `FltVec-MutationGaussianOp` | Adds, with probability `fltvec.mutgauss.floatpb` for each value, a normal deviate (`fltvec.mutgauss.mu`, `fltvec.mutgauss.sigma`), then clamps the value to `fltvec.float.minvalue` and `fltvec.float.maxvalue` |
| `FltVec-MutationGaussianQROp` | The same with a quasi-random sequence |

The bounds, means and deviations are arrays: the i-th value applies to the
i-th position of the vector, and the last value to the positions beyond. With
a non-zero `fltvec.float.inc`, the mutation also rounds each value to a
multiple of that increment.

## Parameters

| Key | Type | Default | Description | Registered by |
|---|---|---|---|---|
| `fltvec.cx1p.prob` | Double | 0.3 | Individual 1-point crossover pb. | `FltVec-CrossoverOnePointOp` |
| `fltvec.cx2p.prob` | Double | 0.3 | Individual 2-points crossover pb. | `FltVec-CrossoverTwoPointsOp` |
| `fltvec.cxblend.alpha` | Double | 0.5 | Blend crossover alpha value | `FltVec-CrossoverBlendOp` |
| `fltvec.cxblend.prob` | Double | 0.3 | Individual blend crossover prob. | `FltVec-CrossoverBlendOp` |
| `fltvec.cxsbx.nu` | Double | 2 | SBX crossover nu value | `FltVec-CrossoverSBXOp` |
| `fltvec.cxsbx.prob` | Double | 0.3 | Individual SBX crossover prob. | `FltVec-CrossoverSBXOp` |
| `fltvec.cxunif.distribprob` | Double | 0.5 | Uniform crossover distribution prob. | `FltVec-CrossoverUniformOp` |
| `fltvec.cxunif.prob` | Double | 0.3 | Individual uniform crossover pb. | `FltVec-CrossoverUniformOp` |
| `fltvec.float.inc` | DoubleArray | 0 | Increments of valid values | `FltVec-CrossoverBlendOp`, `FltVec-InitGaussianOp`, `FltVec-InitGaussianQROp`, `FltVec-InitUniformOp`, `FltVec-InitUniformQROp`, `FltVec-MutationGaussianOp`, `FltVec-MutationGaussianQROp` |
| `fltvec.float.maxvalue` | DoubleArray | largest double | Maximum vector values | `FltVec-CrossoverBlendOp`, `FltVec-CrossoverSBXOp`, `FltVec-MutationGaussianOp`, `FltVec-MutationGaussianQROp` |
| `fltvec.float.minvalue` | DoubleArray | - largest double | Minimum values | `FltVec-CrossoverBlendOp`, `FltVec-CrossoverSBXOp`, `FltVec-MutationGaussianOp`, `FltVec-MutationGaussianQROp` |
| `fltvec.init.vectorsize` | UInt | n, the package argument (0 by default) | Initial float vectors sizes | `FltVec-InitGaussianOp`, `FltVec-InitGaussianQROp`, `FltVec-InitUniformOp`, `FltVec-InitUniformQROp` |
| `fltvec.initgauss.maxvalue` | DoubleArray | largest double | Maximum initialization values | `FltVec-InitGaussianOp`, `FltVec-InitGaussianQROp` |
| `fltvec.initgauss.mean` | DoubleArray | 0 | Gaussian mean initialization values | `FltVec-InitGaussianOp`, `FltVec-InitGaussianQROp` |
| `fltvec.initgauss.minvalue` | DoubleArray | - largest double | Minimum initialization values | `FltVec-InitGaussianOp`, `FltVec-InitGaussianQROp` |
| `fltvec.initgauss.stdev` | DoubleArray | 1 | Gaussian stdev initialization values | `FltVec-InitGaussianOp`, `FltVec-InitGaussianQROp` |
| `fltvec.initunif.maxvalue` | DoubleArray | 1 | Maximum initialization values | `FltVec-InitUniformOp`, `FltVec-InitUniformQROp` |
| `fltvec.initunif.minvalue` | DoubleArray | -1 | Minimum initialization values | `FltVec-InitUniformOp`, `FltVec-InitUniformQROp` |
| `fltvec.mutgauss.floatpb` | Float | 0.1 | Value's Gaussian mutation prob. | `FltVec-MutationGaussianOp`, `FltVec-MutationGaussianQROp` |
| `fltvec.mutgauss.indpb` | Double | 1 | Indiv. Gaussian mutation prob. | `FltVec-MutationGaussianOp`, `FltVec-MutationGaussianQROp` |
| `fltvec.mutgauss.mu` | DoubleArray | 0 | Gaussian mutation mean | `FltVec-MutationGaussianOp`, `FltVec-MutationGaussianQROp` |
| `fltvec.mutgauss.sigma` | DoubleArray | 0.1 | Gaussian mutation std deviation | `FltVec-MutationGaussianOp`, `FltVec-MutationGaussianQROp` |


## Example

`maxfctfloat` maximizes a function of five real values in [-200,200]. Its
main adds the FltVec, ES and CMA packages, so one program runs the
configurations of the three modules. Those for FltVec:

| Configuration | Algorithm |
|---|---|
| `beagle.conf` (read at start-up) | Tournament selection, blend crossover, Gaussian mutation |
| `maxfctfloat-generational.conf` | Generational breeder with blend crossover and Gaussian mutation |
| `maxfctfloat-steadystate.conf` | Steady-state breeder, same operators |
| `maxfctfloat-sbx.conf` | SBX crossover and Gaussian mutation |
| `maxfctfloat-qr.conf` | Quasi-random initialization and mutation |

```
cd build/bin/maxfctfloat
./maxfctfloat -OBconf=maxfctfloat-sbx.conf -OBec.rand.seed=1
```

## Reference manual

[Namespace `Beagle::FltVec`](../refman/namespace_beagle_1_1_flt_vec.html).
