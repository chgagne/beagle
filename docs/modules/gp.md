---
title: GP
parent: Modules
nav_order: 8
---

# Tree-based genetic programming (GP)

The GP module evolves programs represented as trees of primitives: the
individuals and trees, the primitive sets, a library of primitives, automatically
defined functions (ADFs), evolutionary module acquisition, and the
initialization, crossover and mutation operators of Koza-style GP. Target
`Beagle::GP`, header `Beagle/GP.hpp`, namespace `Beagle::GP`. The
[GP tutorial](../tutorials/gp.md) writes a complete program (symbolic
regression) and shows how to define a primitive. For typed trees, add the
[STGP](stgp.md) module.

## Package

`GP::PackageBase` adds the module to a system. It takes the primitives to
use: `GP::PackageBase(lSet)` with a `GP::PrimitiveSet`, or
`GP::PackageBase(lSuperSet)` with a `GP::PrimitiveSuperSet`. It depends on the
EC package, adds two components to the system (the primitive super set and
`GP-ModuleVectorComponent`, which holds the modules of evolutionary module
acquisition), sets the default population size `ec.pop.size` to 500 and the
default tournament size `ec.sel.tournsize` to 7, and sets these concepts:

| Concept | Type |
|---|---|
| `Context` | `GP-Context` |
| `Individual` | `GP-Individual` |
| `Genotype` | `GP-Tree` |
| `InitializationOp` | `GP-InitHalfOp` |
| `CrossoverOp` | `GP-CrossoverOp` |
| `MutationOp` | `GP-MutationStandardOp` |
| `StatsCalculateOp` | `GP-StatsCalcFitnessSimpleOp` |
| `GP-PrimitiveSet` | `GP-PrimitiveSet` |
| `GP-PrimitiveSuperSet` | `GP-PrimitiveSuperSet` |

## Individuals, trees and primitives

A `GP::Individual` is a bag of `GP::Tree`. A tree is a `Genotype` and a
vector of `GP::Node`, in prefix order; each node holds a handle to its
primitive (`mPrimitive`) and the size of its subtree (`mSubTreeSize`). In
milestones and logs, a tree is written as nested XML elements named after the
primitives.

A primitive derives from `GP::Primitive` and defines `execute`, which computes
its result into a `GP::Datum` from the values of its arguments
(`getArgument`, `get1stArgument`, ...). Its number of arguments and its name
are given to the constructor. Other virtual methods cover the less common
cases: `giveReference` (what a node gets when the primitive is chosen; an
ephemeral constant returns a new primitive holding a random value), `setValue`
and `getValue` (variables), `getArgType`, `getReturnType` and `validate`
(typing, see [STGP](stgp.md)), `getSelectionWeight`.

The primitives are grouped in sets. A `GP::PrimitiveSet` is the set of
primitives a tree can use; a `GP::PrimitiveSuperSet` holds the sets, one per
tree: the i-th tree of an individual uses the i-th set, or the last set if
there are fewer sets than trees. `PrimitiveSuperSet::addPrimitive` registers a
primitive by name without putting it in a set; the super set already knows the
ADF, module and argument primitives listed below. A configuration file can
replace the sets, naming the primitives and giving each a selection weight
(`bias`), as `parity-adfs.conf` does:

```xml
  <System>
    <GP-PrimitiveSuperSet>
      <GP-PrimitiveSet>
        <GP-Primitive name="AND"  bias="1"/>
        <GP-Primitive name="OR"   bias="1"/>
        <GP-Primitive name="NAND" bias="1"/>
        <GP-Primitive name="NOR"  bias="1"/>
        <GP-Primitive name="ADFB" bias="1"/>
        <GP-Primitive name="IN0"  bias="1"/>
        <GP-Primitive name="IN1"  bias="1"/>
        <GP-Primitive name="IN2"  bias="1"/>
        <GP-Primitive name="IN3"  bias="1"/>
        <GP-Primitive name="ARGB" bias="1"/>
      </GP-PrimitiveSet>
    </GP-PrimitiveSuperSet>
    <Register>
      <Entry key="gp.init.mintree">1</Entry>
      <Entry key="gp.init.maxtree">4</Entry>
      <Entry key="gp.tree.minargs">0/2</Entry>
      <Entry key="gp.tree.maxargs">0/4</Entry>
    </Register>
  </System>
```

**Lifetime of trees (since 4.1.0).** The nodes of a tree do not count their
references to the primitives of the sets: the `System` owns those primitives
and deletes them when it is destroyed. Trees, and the individuals, demes and
vivaria that hold them, must therefore be destroyed before their `System`:
keep the `System` handle for as long as you keep individuals (declare it
first in `main`, as the examples do), and do not return an individual from a
function that lets its `System` go. When a tree outlives its System, a Debug
build stops with the message "used, copied or destroyed after the System ...
was destroyed" at the tree's first use, copy or destruction (even if the
program kept the primitive set); a Release build reads freed memory when the
tree is used. Change a node's primitive by assigning
`mPrimitive` directly.

When a GP evaluation operator executes a tree, the `GP::Context` counts the
nodes executed and the time spent; `GP::Context::setAllowedNodesExecution` and
`setAllowedExecutionTime` bound them, and exceeding a bound throws
`GP::MaxNodesExecutionException` or `GP::MaxTimeExecutionException`.

## Primitive library

| Class | Name | Datum | Operation |
|---|---|---|---|
| `GP::AddT<T>`, `GP::Add` | `ADD` | any T with `+` (`Add`: `Double`) | x1 + x2 |
| `GP::SubtractT<T>`, `GP::Subtract` | `SUB` | any T with `-` (`Double`) | x1 - x2 |
| `GP::MultiplyT<T>`, `GP::Multiply` | `MUL` | any T with `*` (`Double`) | x1 * x2 |
| `GP::DivideT<T>`, `GP::Divide` | `DIV` | any T with `/` (`Double`) | x1 / x2, or 1 when abs(x2) < 0.001 |
| `GP::AbsT<T>` | `ABS` | any T | abs(x1) |
| `GP::Sin`, `GP::Cos` | `SIN`, `COS` | `Double` | sin(x1), cos(x1), in radians |
| `GP::Exp` | `EXP` | `Double` | exp(x1) |
| `GP::Log` | `LOG` | `Double` | ln(abs(x1)), or 1 when abs(x1) <= 0.000001 |
| `GP::And`, `GP::Or`, `GP::Not`, `GP::Nand`, `GP::Nor`, `GP::Xor` | `AND`, `OR`, `NOT`, `NAND`, `NOR`, `XOR` | `Bool` | Logical operators |
| `GP::BitwiseAnd`, `GP::BitwiseOr`, `GP::BitwiseNot`, `GP::BitwiseNand`, `GP::BitwiseNor`, `GP::BitwiseXor` | `BITWISE-AND`, ... | `Int` | Bitwise operators |
| `GP::IfThenElseT<T,C>` | `IFTE` | T, comparison C | x3 if C(x1, x2) is true, x4 otherwise (4 arguments) |
| `GP::TokenT<T>` | `TOKEN` | any T | Terminal holding a value (a variable, or a constant) |
| `GP::EphemeralT<T>` | `E` | any T | Ephemeral random constant; derive and define the generation of the value |
| `GP::EphemeralDouble` | `E` | `Double` | Ephemeral constant drawn uniformly in [-1,1] |
| `GP::ADF` | `ADF`, `ADFI`, `ADFB` | any | Call of an automatically defined function (another tree of the individual) |
| `GP::Module` | `MODULE`, `MODULEI`, `MODULEB` | any | Call of a module (evolutionary module acquisition) |
| `GP::ArgumentT<T>` | `ARG`, `ARGI`, `ARGB` | `Double`, `Int`, `Bool` | Argument of an ADF or module |

The names are the defaults of the constructors; give another name to the
constructor to use the same primitive several times in a set (as `TokenT`
does for each variable). The super set registers `ADF` and `MODULE` with
arguments `ARG` (`Double`), `ADFI` and `MODULEI` with `ARGI` (`Int`), and
`ADFB` and `MODULEB` with `ARGB` (`Bool`).

## Automatically defined functions

An individual can hold several trees: `gp.init.mintree` and `gp.init.maxtree`
bound their number at initialization, and `gp.tree.minargs` and
`gp.tree.maxargs` give, for each tree, the number of arguments it takes (the
first tree, the result-producing branch, takes 0). An `ADF` primitive in a
tree calls another tree of the individual, whose `ARG` primitives return the
values of the call's arguments. The `parity` example with `parity-adfs.conf`
evolves individuals of 1 to 4 trees (see the excerpt above): the main tree
and up to three ADFs of 2 to 4 arguments.

## Evolutionary module acquisition

`GP-ModuleCompressOp` takes a subtree of an individual, stores it as a module
in the `GP-ModuleVectorComponent` and replaces it with a `MODULE` primitive
that calls it (Angeline and Pollack, 1993); `GP-ModuleExpandOp` does the
reverse. The primitive set must contain the module primitive named by
`gp.ema.modulename`. `parity-ema.conf` and `symbreg-ema.conf` use them:

```xml
    <MainLoopSet>
      <SelectTournamentOp/>
      <GP-ModuleExpandOp/>
      <GP-ModuleCompressOp/>
      <GP-CrossoverConstrainedOp/>
      ...
```

## Batch evaluation

Since 4.1.0, a program can run once on a block of fitness cases instead of
once per case. The datum of each node then holds the node's values on all the
cases of the block, its lanes, and each primitive computes them in a loop:
the cost of walking the tree (a virtual call, an argument fetch and a cast per
node) is paid once per block. With the same configuration files and the same
trees, `symbreg-batch` executes about half the instructions of `symbreg`, and
`multiplexer-batch` about 90 times fewer than `multiplexer` (one thread).

Datum types:

| Type | Lanes | Use |
|---|---|---|
| `GP::BatchT<T, W>`, `GP::BatchDouble` (`BatchT<double, 32>`) | W values of type T (32 by default) | arithmetic |
| `GP::BitBatchT<W>`, `GP::BitBatch` (`BitBatchT<32>`) | 64 W Booleans packed in W words (2048 by default) | Boolean problems |

Both keep their values inside the object (no allocation per node).

Primitives on batches:

| Primitives | On a batch |
|---|---|
| `GP::AddT`, `GP::SubtractT`, `GP::MultiplyT`, `GP::AbsT`, `GP::TokenT` | unchanged, on `BatchT` |
| `GP::DivideT` | protected lane by lane, with the guard of the scalar `DIV` |
| `GP::SinT`, `GP::CosT`, `GP::ExpT`, `GP::LogT` (`GP::UnaryMathT`) | each lane, with the function the scalar `GP::Sin`, ... apply (guards included) |
| `GP::IfThenElseT` | evaluates all four children and selects lane by lane (on `BatchT` and `BitBatchT`) |
| `GP::AndBatchT`, `GP::OrBatchT`, `GP::NotBatchT`, `GP::NandBatchT`, `GP::NorBatchT`, `GP::XorBatchT` (`GP::LogicalBatchT`) | word operations on `BitBatchT` |
| `GP::EphemeralBatchT` | a `GP::EphemeralDouble` (same draw, XML and mutation) that copies its value to every lane |
| `GP::ArgumentT<B>`, `GP::ADF`, `GP::Module` | ADFs and modules work on batches |

`superSet->addBatchPrimitives<B>()` (a member of `GP::PrimitiveSuperSet`)
puts the batch primitives in the map of the super set under the predefined
names (`ADD`, ..., `E`, `ARG` for `BatchT`; `AND`, ..., `IFTEB`, `ARGB` for
`BitBatchT`). Call it when the program builds its super set, before
`Evolver::initialize()`: the primitive sets of a configuration file such as
`symbreg-adfs.conf` take their primitives, and their `ARG`, from that map. The
replacement holds for the whole super set, so a program that also has scalar
Double trees (a scalar ADF called from a batch tree) gets the batch `ARG` and
`E` in every set read from a file.

> **Warning.** A batch tree must hold only batch primitives. A scalar primitive
> over batch data (a scalar `ADD` over a batch token) writes a batch into a
> scalar datum: undefined behaviour in a Release build. Strongly typed
> initialization rejects such trees, plain GP does not, so `runChunks()` checks
> the primitive sets at its first call (`checkBatchPrimitives<B>()`) and stops
> with a message naming the primitive.

The evaluation operator cuts its data set into chunks of the batch width in
`init()`, with `GP::BatchDataT`: named columns are inputs, set on the tokens
of that name, and unnamed columns hold the expected outputs. A data set that
the width does not divide has a last chunk padded with copies of its last
case. `evaluate()` calls `runChunks()`, which sets the inputs of each chunk,
runs the individual once per chunk and passes the result to a reduction:

```cpp
// init(): mData.addColumn(lX, "X"); mTargets = mData.addColumn(lY);
Fitness::Handle SymbRegBatchEvalOp::evaluate(GP::Individual& inIndividual, GP::Context& ioContext)
{
  double lSquareError = 0.;
  runChunks(inIndividual, ioContext, mData,
            [&](const GP::BatchDouble& inResult, unsigned int inChunk, unsigned int inCount) {
              lSquareError += GP::sumSquaredErrors(inResult, mData.getChunk(mTargets, inChunk), inCount);
            });
  return new EC::FitnessSimple(1. / (1. + std::sqrt(lSquareError / mData.getNumberCases())));
}
```

`GP::sumSquaredErrors()` and `GP::countEqual()` skip the padding lanes.

Rules and limits:

- **Equivalent, not bit-identical.** Each lane gets the value the scalar
  primitive computes for its case, but a reduction is a plain sum, which the
  compiler may vectorize or fuse (multiply-add) differently from the scalar
  loop of an evaluation operator: a fitness may differ from the scalar one in
  its last bits, and a run may then diverge from the scalar run. Compare the two
  paths with a tolerance. Counts (`countEqual()`) are exact.
- **Execution limits apply per chunk.** The node-count and time limits of the
  context are reset at each run of a tree, that is at each chunk. A batch run
  executes every node once per chunk, and `IfThenElseT` (or any conditional
  written for batches) executes both branches, where a scalar run executes only
  the branch taken.
- **User primitives** must be rewritten for the batch type: cast the datum to
  the batch type, evaluate every child that any lane needs, and compute all
  lanes. A conditional evaluates both branches and selects lane by lane (see
  `IfBitBatch` in the multiplexer example). Primitives with side effects (the
  ant's moves) cannot be batched.
- Tree XML, milestones and configuration files are the same as on the scalar
  path; only the program's primitive set and evaluation operator change.

## Operators

| Factory name | Operation |
|---|---|
| `GP-InitFullOp` | Full trees: every leaf at the drawn depth, between `gp.init.mindepth` and `gp.init.maxdepth` |
| `GP-InitGrowOp` | Trees grown with functions and terminals mixed, up to the drawn depth (Koza's variant of the method with `gp.init.kozagrow`) |
| `GP-InitHalfOp` | Ramped half-and-half: half full, half grow |
| `GP-CrossoverOp` | Exchanges two subtrees; a crossover point is a branch with probability `gp.cx.distrpb`, a leaf otherwise; offspring deeper than `gp.tree.maxdepth` are rejected, with `gp.try` attempts |
| `GP-MutationStandardOp` | Replaces a subtree by a new random one of depth at most `gp.mutstd.maxdepth` (Koza) |
| `GP-MutationShrinkOp` | Replaces a branch by one of its arguments |
| `GP-MutationSwapOp` | Replaces a primitive by another with the same number of arguments; the point is a branch with probability `gp.mutswap.distrpb` |
| `GP-MutationSwapSubtreeOp` | Exchanges two subtrees of the same tree (external), or rotates three nested points (internal); the kind is drawn with `gp.mutsst.distrpb` |
| `GP-MutationInsertOp` | Inserts a new branch at a random point, with the old subtree as one of its arguments |
| `GP-ModuleCompressOp`, `GP-ModuleExpandOp` | Evolutionary module acquisition (above) |
| `GP-StatsCalcFitnessSimpleOp` | Statistics of a simple fitness and of tree sizes and depths |
| `GP-StatsCalcFitnessKozaOp` | The same for `GP-FitnessKoza` |
| `GP-PrimitiveUsageStatsOp` | Counts how often each primitive is used in the population |
| `GP-TermMaxHitsOp` | Stops when an individual has `gp.term.maxhits` hits (0: never) |

Tree depths count nodes: a single terminal has depth 1, and
`gp.tree.maxdepth` 17 allows 17 levels. This is the depth that the tree
statistics (`treedepth`) and the `depth` attribute of a tree in a milestone
report. Koza's limit of 17 counts the root as depth 0, that is 18 levels.

`GP::FitnessKoza` (factory name `GP-FitnessKoza`) is Koza's fitness, with
normalized, adjusted, standardized and raw values and a number of hits; only
the normalized value is used for selection. Evaluation operators derive from
`GP::EvaluationOp`, which gives `evaluate` a `GP::Context` and provides
`setValue` to set a variable primitive before executing the tree. Since 4.1.0,
`bindInput` resolves a variable once per evaluation into a `GP::InputSlot`, and
`setValue(slot, value, context)` sets it for each fitness case without a lookup
by name; bind again at each call of `evaluate`.

## Parameters

| Key | Type | Default | Description | Registered by |
|---|---|---|---|---|
| `gp.cx.distrpb` | Float | 0.9 | Crossover distribution prob. | `GP-CrossoverOp` |
| `gp.cx.indpb` | Double | 0.8 | Individual crossover probability | `GP-CrossoverOp` |
| `gp.ema.compresspb` | Float | 0.2 | Probability of an individual being compressed | `GP-ModuleCompressOp` |
| `gp.ema.expandpb` | Float | 0.2 | Probability of a module call being expanded | `GP-ModuleExpandOp` |
| `gp.ema.maxargs` | UInt | 4 | Max. number of module arguments | `GP-ModuleCompressOp` |
| `gp.ema.maxmodules` | UInt | 25 | Maximum allowed modules | `GP-ModuleCompressOp` |
| `gp.ema.modulename` | String | MODULE | Module primitive name for EMA | `GP-ModuleCompressOp`, `GP-ModuleExpandOp` |
| `gp.init.kozagrow` | Bool | 0 (false) | Flag for whether the 'grow' method works as defined by Koza | `GP-InitGrowOp`, `GP-InitHalfOp`, `GP-MutationStandardOp` |
| `gp.init.maxdepth` | UInt | 5 | Maximum initial tree depth | `GP-InitFullOp`, `GP-InitGrowOp`, `GP-InitHalfOp`, `GP-MutationStandardOp` |
| `gp.init.maxtree` | UInt | 1 | Maximum number of trees | `GP-InitFullOp`, `GP-InitGrowOp`, `GP-InitHalfOp`, `GP-MutationStandardOp` |
| `gp.init.mindepth` | UInt | 2 | Minimum initial tree depth | `GP-InitFullOp`, `GP-InitGrowOp`, `GP-InitHalfOp`, `GP-MutationStandardOp` |
| `gp.init.mintree` | UInt | 1 | Minimum number of trees | `GP-InitFullOp`, `GP-InitGrowOp`, `GP-InitHalfOp`, `GP-MutationStandardOp` |
| `gp.mutinsert.indpb` | Double | 0.05 | Individual insert mutation prob. | `GP-MutationInsertOp` |
| `gp.mutshrink.indpb` | Double | 0.05 | Individual shrink mutation prob. | `GP-MutationShrinkOp` |
| `gp.mutsst.distrpb` | Float | 0.5 | Swap subtree mut. distrib. prob. | `GP-MutationSwapSubtreeOp` |
| `gp.mutsst.indpb` | Double | 0 | Swap subtree mutation prob. | `GP-MutationSwapSubtreeOp` |
| `gp.mutstd.indpb` | Double | 0.05 | Individual std mutation prob. | `GP-MutationStandardOp` |
| `gp.mutstd.maxdepth` | UInt | 5 | Maximum regeneration depth | `GP-MutationStandardOp` |
| `gp.mutswap.distrpb` | Float | 0.5 | Swap mutation distrib. prob. | `GP-MutationSwapOp` |
| `gp.mutswap.indpb` | Double | 0.05 | Individual swap mutation prob. | `GP-MutationSwapOp` |
| `gp.term.maxhits` | UInt | 0 | Max hits term criterion | `GP-TermMaxHitsOp` |
| `gp.tree.maxargs` | UIntArray | 0/2 | Max. number of tree arguments | `GP-InitFullOp`, `GP-InitGrowOp`, `GP-InitHalfOp`, `GP-MutationStandardOp` |
| `gp.tree.maxdepth` | UInt | 17 | Maximum tree depth | `GP-CrossoverOp`, `GP-MutationInsertOp`, `GP-MutationStandardOp`, `GP-MutationSwapSubtreeOp` |
| `gp.tree.minargs` | UIntArray | 0/2 | Min. number of tree arguments | `GP-InitFullOp`, `GP-InitGrowOp`, `GP-InitHalfOp`, `GP-MutationStandardOp` |
| `gp.try` | UInt | 2 | Max number of attempts | `GP-CrossoverOp`, `GP-MutationInsertOp`, `GP-MutationSwapSubtreeOp` |
| `gp.usage.detail` | Bool | 0 (false) | Flag for whether to detail primitive instances | `GP-PrimitiveUsageStatsOp` |


Array values are written with `/` between the elements, as on the command
line (`0/2`: 0 for the first tree, 2 for the others).

## Examples

| Example | Problem | Configurations |
|---|---|---|
| `symbreg` | Symbolic regression of x^4 + x^3 + x^2 + x ([GP tutorial](../tutorials/gp.md)) | generational, steady-state, ADFs, EMA, hierarchical fair competition, hill climbing |
| `symbreg-batch` | The same problem on `GP::BatchDouble`: each tree runs once per chunk of 32 samples (see [Batch evaluation](#batch-evaluation)) | the `symbreg` configurations |
| `parity` | Even parity of 4 inputs (`ParityFanInM`), Boolean primitives and ADFs | generational, steady-state, elitism, ADFs, EMA |
| `parity-fast` | The same problem with `Int` bitwise primitives, which evaluate several fitness cases at once | the `parity` configurations |
| `multiplexer` | Boolean 11-multiplexer (Koza) | `beagle.conf` |
| `multiplexer-batch` | The same problem on `GP::BitBatch`: each program runs once on the 2048 cases (see [Batch evaluation](#batch-evaluation)) | `beagle.conf` |
| `ant` | Artificial ant on the Santa Fe trail (Koza) | `beagle.conf` |
| `spambase` | Spam classification, strongly typed (see [STGP](stgp.md)) | generational, steady-state, hill climbing |
| `coev_symbreg` | Co-evolution of programs and training sets (see [Coev](coev.md)) | one file per population |

`symbreg`, `parity` and `spambase` also add the STGP package, whose
constrained operators some of their configuration files use. For example:

```
cd build/bin/parity
./parity -OBconf=parity-adfs.conf -OBec.rand.seed=1
```

## Reference manual

[Namespace `Beagle::GP`](../refman/namespace_beagle_1_1_g_p.html).
