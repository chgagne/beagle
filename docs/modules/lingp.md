---
title: LinGP
parent: Modules
nav_order: 10
---

# Linear genetic programming (LinGP)

The LinGP module provides the parts of a linear GP system: programs that are
sequences of instructions, instruction sets, memories, and the initialization,
crossover and mutation operators of programs. It defines no concrete
instruction: the program defines its own. The example `lingp_symbreg` solves
the symbolic regression of the `symbreg` example with a register machine of
three registers and 36 arithmetic instructions. Target `Beagle::LinGP`, header `Beagle/LinGP.hpp`,
namespace `Beagle::LinGP`.

## Package

`LinGP::Package` depends on the EC package, adds a
`LinGP-InstructionSuperSet` component to the system (unless one is already
there; the program then fetches it with
`getComponent("LinGP-InstructionSuperSet")` and inserts one instruction set per
program of an individual), and sets these concepts:

| Concept | Type |
|---|---|
| `Context` | `LinGP-Context` |
| `Genotype` | `LinGP-Program` |
| `InitializationOp` | `LinGP-InitializationOp` |
| `CrossoverOp` | `LinGP-CrossoverOnePointOp` |
| `MutationOp` | `LinGP-MutationOp` |

## Classes

| Class (factory name) | Role |
|---|---|
| `LinGP::Program` (`LinGP-Program`) | The genotype: a `std::vector` of handles to instructions (`UncountedPointerT` since 4.1.0: programs must be destroyed before their `System`, which owns the instructions) |
| `LinGP::Instruction` | Abstract instruction: derive from it and define `execute(LinGP::Context&)` |
| `LinGP::InstructionSet` (`LinGP-InstructionSet`) | The instructions a program can use; `selectRandomInstruction` draws one |
| `LinGP::InstructionSuperSet` (`LinGP-InstructionSuperSet`) | One instruction set per program of an individual |
| `LinGP::Memory` (`LinGP-Memory`) | A container of objects, for registers or shared memory |
| `LinGP::Context` (`LinGP-Context`) | Execution state: index of the instruction executed, count and limit of instructions executed, shared memories |
| `LinGP::EvaluationOp` | Abstract evaluation operator whose `evaluate` receives a `LinGP::Context` |

## Operators

| Factory name | Operation |
|---|---|
| `LinGP-InitializationOp` | Programs of random instructions, of sizes between `lingp.init.minsize` and `lingp.init.maxsize` |
| `LinGP-CrossoverOnePointOp` | One-point crossover |
| `LinGP-CrossoverTwoPointsOp` | Two-point crossover |
| `LinGP-CrossoverUniformOp` | Uniform crossover |
| `LinGP-MutationOp` | Replaces each instruction, with probability `lingp.mut.instructpb`, by one drawn from the program's instruction set |

## Parameters

| Key | Type | Default | Description | Registered by |
|---|---|---|---|---|
| `lingp.cx1p.prob` | Double | 0.3 | Individual 1-point crossover pb. | `LinGP-CrossoverOnePointOp` |
| `lingp.cx2p.prob` | Double | 0.3 | Individual 2-points crossover pb. | `LinGP-CrossoverTwoPointsOp` |
| `lingp.cxunif.distribprob` | Double | 0.5 | Uniform crossover distribution prob. | `LinGP-CrossoverUniformOp` |
| `lingp.cxunif.prob` | Double | 0.3 | Individual uniform crossover pb. | `LinGP-CrossoverUniformOp` |
| `lingp.init.maxsize` | IntArray | 10 | Max individual init. sizes | `LinGP-InitializationOp` |
| `lingp.init.minsize` | IntArray | 2 | Min individual init. sizes | `LinGP-InitializationOp` |
| `lingp.mut.indpb` | Double | 1 | Individual linear GP mutation prob. | `LinGP-MutationOp` |
| `lingp.mut.instructpb` | Double | 0.05 | Instruction mutation probability | `LinGP-MutationOp` |


`LinGP-InitializationOp` reads the reproduction probability from
`ec.repro.prob`, as the other initialization operators do. Before 4.0.0 it
registered it under the key `LinGP-InitializationOp`; that key is now a
deprecated alias of `ec.repro.prob` in configuration files and on the
command line.

## Reference manual

[Namespace `Beagle::LinGP`](../refman/namespace_beagle_1_1_lin_g_p.html).
