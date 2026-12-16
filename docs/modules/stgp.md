---
title: STGP
parent: Modules
nav_order: 9
---

# Constrained and strongly typed GP (STGP)

The STGP module adds to [GP](gp.md) the operators that respect constraints on
the trees: each one checks, after building or changing a tree, that every node
is valid, and keeps only valid trees. The usual constraint is strong typing:
each primitive declares the type it returns and the types of its arguments,
and a node may only be the argument of a node that accepts its type. Target
`Beagle::STGP`, header `Beagle/STGP.hpp`, namespace `Beagle::STGP`. The
classes are in the `Beagle::STGP` namespace, but their factory names begin
with `GP-` (`GP-CrossoverConstrainedOp`), and so does the full name the
package registers (`Beagle::GP::CrossoverConstrainedOp`).

## Package

`STGP::PackageConstrained` takes the primitives as `GP::PackageBase` does
(no argument, a `GP::PrimitiveSet` or a `GP::PrimitiveSuperSet`) and depends
on the EC package and on `GP::PackageBase`. Its concepts replace those of the
GP package for the variation operators:

| Concept | Type |
|---|---|
| `InitializationOp` | `GP-InitHalfConstrainedOp` |
| `CrossoverOp` | `GP-CrossoverConstrainedOp` |
| `MutationOp` | `GP-MutationStandardConstrainedOp` |

A program either gives its primitives to `STGP::PackageConstrained`, as
`spambase` does, or adds `GP::PackageBase` with its primitives first and then
`STGP::PackageConstrained` with no argument, as `symbreg` and `parity` do.

## Operators

Each constrained operator is the counterpart of a GP operator and uses the
same parameters:

| Factory name | Counterpart of |
|---|---|
| `GP-InitFullConstrainedOp` | `GP-InitFullOp` |
| `GP-InitGrowConstrainedOp` | `GP-InitGrowOp` |
| `GP-InitHalfConstrainedOp` | `GP-InitHalfOp` |
| `GP-CrossoverConstrainedOp` | `GP-CrossoverOp` |
| `GP-MutationStandardConstrainedOp` | `GP-MutationStandardOp` |
| `GP-MutationShrinkConstrainedOp` | `GP-MutationShrinkOp` |
| `GP-MutationSwapConstrainedOp` | `GP-MutationSwapOp` |
| `GP-MutationSwapSubtreeConstrainedOp` | `GP-MutationSwapSubtreeOp` |
| `GP-MutationInsertConstrainedOp` | `GP-MutationInsertOp` |
| `GP-ValidateOp` | (none) Checks that every individual of the deme is valid and throws otherwise; for debugging |

The initialization operators choose, for each argument, a primitive whose
return type is the one the parent asks for; the crossover exchanges subtrees
whose roots return the same type. All of them retry an operation whose result
is not valid, up to `gp.try` attempts.

## Typing the primitives

A typed primitive overrides `getReturnType` and `getArgType`, which return a
`std::type_info` pointer (the `typeid` of the datum type). The `spambase`
example compares two `Double` values and returns a `Bool`:

```cpp
const std::type_info* LessThan::getArgType([[maybe_unused]] unsigned int inN, Beagle::GP::Context& /*ioContext*/) const
{
	Beagle_AssertM(inN < 2);
	return &typeid(Double);
}
```

```cpp
const std::type_info* LessThan::getReturnType(Beagle::GP::Context& /*ioContext*/) const
{

	return &typeid(Bool);
}
```

The type of the root of a tree is given to the constructor of its primitive
set:

```cpp
		GP::PrimitiveSet::Handle lSet = new GP::PrimitiveSet(&typeid(Bool));
```

`GP::Primitive::validate` does the check. Below the root, a node is valid when
its return type is the argument type its parent asks for, or when either of
the two is null. At the root, it is valid when the set has no root type, or
when its return type is the root type. Override `validate` to impose other
constraints on the trees.

## Parameters

The constrained operators register the same keys as their GP counterparts
(see [GP](gp.md#parameters)), with the same defaults. The constrained
initialization, shrink and swap operators also register `gp.try`, which
their GP counterparts do not.

## Examples

`spambase` classifies e-mail as spam with `Bool` and `Double` primitives;
all its configuration files use the constrained operators. `symbreg` and
`parity` add the package too; their ADF and EMA configurations use the
constrained operators, the others the GP ones.

```
cd build/bin/spambase
./spambase -OBconf=spambase-generational.conf -OBec.rand.seed=1 -OBec.term.maxgen=5
```

## Reference manual

[Namespace `Beagle::STGP`](../refman/namespace_beagle_1_1_s_t_g_p.html).
