---
title: BitStr
parent: Modules
nav_order: 1
---

# Bit strings (BitStr)

The BitStr module evolves bit strings: the genotype `BitStr::BitString`, its
initialization, crossover and mutation operators, and decoders that turn a bit
string into real values. Target `Beagle::BitStr`, header `Beagle/BitStr.hpp`,
namespace `Beagle::BitStr`. The [GA tutorial](../tutorials/ga.md) builds a
complete program with it, and the [API example](../api-example.md) sets one up
in code.

## Package

`BitStr::Package(n)` adds the module to a system; `n` is the default number of
bits of the strings created at initialization (parameter
`bitstr.init.numberbits`). It depends on the EC package and sets these concepts:

| Concept | Type |
|---|---|
| `Genotype` | `BitStr-BitString` |
| `InitializationOp` | `BitStr-InitUniformOp` |
| `CrossoverOp` | `BitStr-CrossoverUniformOp` |
| `MutationOp` | `BitStr-MutationFlipBitOp` |

The `Algorithm` concept stays that of the EC package (`AlgoSequential`).

## Genotype

`BitStr::BitString` is a `Genotype` and a `std::vector<bool>`: a program that
works on the bits reads them as a vector. To use the bits as numbers, describe
each value with a `BitString::DecodingKey` (lower bound, upper bound, number of
bits) and call `decode` (plain binary) or `decodeGray` (Gray code). The
`maxfct` example encodes five values in [-200,200] on 25 bits each:

```cpp
	for(unsigned int i=0; i<5; i++) {
		BitStr::BitString::DecodingKey lKey(-200.0, 200.0, 25);
		mDecodingKeys.push_back(lKey);
	}
```

```cpp
	BitStr::BitString::Handle lBitString = castHandleT<BitStr::BitString>(inIndividual[0]);
	Beagle::DoubleArray lX;
	lBitString->decodeGray(mDecodingKeys, lX);
```

## Operators

| Factory name | Operation |
|---|---|
| `BitStr-InitUniformOp` | Random bit strings: each bit is 1 with probability `bitstr.init.bitpb` |
| `BitStr-InitRampedOp` | Random bit strings whose number of ones is drawn uniformly, then the positions of the ones |
| `BitStr-CrossoverOnePointOp` | One-point crossover |
| `BitStr-CrossoverTwoPointsOp` | Two-point crossover |
| `BitStr-CrossoverUniformOp` | Uniform crossover |
| `BitStr-MutationFlipBitOp` | Flips each bit with probability `bitstr.mutflip.bitpb` |

## Parameters

| Key | Type | Default | Description | Registered by |
|---|---|---|---|---|
| `bitstr.cx1p.prob` | Double | 0.3 | Individual 1-point crossover pb. | `BitStr-CrossoverOnePointOp` |
| `bitstr.cx2p.prob` | Double | 0.3 | Individual 2-points crossover pb. | `BitStr-CrossoverTwoPointsOp` |
| `bitstr.cxunif.distribprob` | Double | 0.5 | Uniform crossover distribution prob. | `BitStr-CrossoverUniformOp` |
| `bitstr.cxunif.prob` | Double | 0.3 | Individual uniform crossover pb. | `BitStr-CrossoverUniformOp` |
| `bitstr.init.bitpb` | Float | 0.5 | Initial bit distribution prob. | `BitStr-InitUniformOp` |
| `bitstr.init.numberbits` | UInt | n, the package argument (0 by default) | Initial number of bits in strings | `BitStr-InitRampedOp`, `BitStr-InitUniformOp` |
| `bitstr.mutflip.bitpb` | Float | 0.01 | Flip mutation probability | `BitStr-MutationFlipBitOp` |
| `bitstr.mutflip.indpb` | Double | 1 | Individual flip mutation prob. | `BitStr-MutationFlipBitOp` |


## Examples

| Example | Problem |
|---|---|
| `onemax` | Maximize the number of ones in 50 bits ([GA tutorial](../tutorials/ga.md)) |
| `onemax_api` | The same, set up in C++ ([API example](../api-example.md)) |
| `zeromin` | Minimize the number of ones (a fitness to minimize) |
| `maxfct` | Maximize a function of 5 real values, Gray-coded on 125 bits |
| `knapsack` | Multi-objective knapsack, with the [EMO](emo.md) module |
| `ipd` | Iterated prisoner's dilemma, with the [Coev](coev.md) module |
| `island_maxfct` | `maxfct` on three islands, with the [Island](island.md) module |

`onemax`, `zeromin` and `maxfct` each have a generational and a steady-state
configuration. For example:

```
cd build/bin/maxfct
./maxfct -OBconf=maxfct-generational.conf -OBec.rand.seed=1
```

## Reference manual

[Namespace `Beagle::BitStr`](../refman/namespace_beagle_1_1_bit_str.html).
