---
title: Migrating from 3.x
nav_order: 11
---

# Migrating from 3.x

This page lists what a user of Open BEAGLE 3.0.3 (2007), or of the 4.0.0-alpha
releases and the 2009-2017 development code, has to change for 4.0. It is a
condensed guide; the complete list of changes, with the reasons, is the 4.0.0
entry of
[`3-ChangeLog.txt`](https://github.com/chgagne/beagle/blob/devel/3-ChangeLog.txt),
in particular its section "Upgrading from the 2009-2017 build". The section
names quoted below are those of that entry.

## Build and package

- **CMake replaces the autotools** of 3.x, and the CMake build of the 4.0.0
  alphas is rewritten. It needs CMake 3.16 or later and a C++17 compiler; see
  [Building and installing](building.md).
- **Platforms.** Linux and macOS. Native Windows builds (MSVC, MinGW, MSYS2,
  clang-cl) are no longer supported; use WSL.
- **Dependencies.** Eigen 5 is required (system or downloaded at configure
  time), because `Beagle::Matrix` and `Beagle::Vector` expose Eigen types in
  the public headers. pugixml is used for XML, from the system or bundled.
  PACC is no longer needed (next section).
- **Options.** `LIBRARY_TYPE=shared` is now `BUILD_SHARED_LIBS=ON`. Removed:
  `BEAGLE_MSVC_NOWARNINGS`, `BEAGLE_USE_C0x`, `CMAKE_FAST_COMPILATION` (use the
  standard `CMAKE_UNITY_BUILD`), `BEAGLE_CREATE_*`, `PACC_DIR`,
  `BUILD_STATIC_LIB`, `BEAGLE_NO_HPC`, `BEAGLE_NO_ISLAND`,
  `BEAGLE_HAVE_GNUCXX_HASHMAP`, `BEAGLE_HAVE_GNUCXX_HASHSET`.
  `BEAGLE_OMP_MODE` keeps its meaning (`NONE`, `STATIC`, `DYNAMIC`), but the
  configure now stops when OpenMP is not found instead of falling back to
  `NONE`. Since 4.1.0 the default is `AUTO`: `STATIC` when the compiler
  supports OpenMP, `NONE` otherwise (see [From 4.0 to 4.1](#from-40-to-41)).
- **Using the library.** Downstream projects use `find_package(OpenBEAGLE 4)`
  and the `Beagle::` targets (for example `Beagle::GP`) instead of pkg-config
  files or include and library paths; see
  [Using the installed package](building.md#using-the-installed-package).
- **Installed files.** Examples are installed under
  `share/OpenBEAGLE/examples/<name>/` (were `bin/<name>/`). `gzstream.h` is no
  longer installed. `Beagle/Core/OpenMP.hpp` and
  `Beagle/Core/RandomizerMulti.hpp` are installed only when `BEAGLE_OMP_MODE`
  is not `NONE`.
- **Modules not in 4.0.** HPC, Master (master-slave evaluation), the TCP/IP
  transport of the island model and `src/DAGS` are not built and their headers
  are not installed. Coev and Island are built (see below).

## PACC removed

3.x bundled PACC, and the 4.0.0 alphas needed PACC 1.4.1 installed beforehand.
4.0 neither needs nor installs it: there is no `include/PACC`, no PACC library
and no `Beagle::pacc` target. Code that includes a PACC header or uses a
`PACC::` class must use the replacement below, or bring its own copy of PACC
1.4.1 (it stays in the git history).

| PACC | 4.0 | Notes |
|---|---|---|
| `PACC::XML` (`PACC/XML.hpp`) | `Beagle::XML` (`Beagle/Core/XML.hpp`, included by `Beagle/Core.hpp`) | Same class and method names; the Node getters are const only, and part of the tree-editing API is not provided. The ChangeLog gives a `sed` line for the port and the list of differences ("Upgrading", the `PACC::XML` bullet). |
| `PACC::Matrix`, `PACC::Vector` | `Beagle::Matrix`, `Beagle::Vector` on Eigen | Call Eigen on `eigen()`. The ChangeLog has a table from each PACC method to its Eigen form ("Upgrading", the `Beagle::Matrix` bullet). The XML format is unchanged. |
| `PACC::Randomizer` base of `Beagle::Randomizer` | `Beagle::Randomizer` is a 32-bit Mersenne Twister (the words of `std::mt19937`) | Same method names, sequences and state format, so seeded runs and old milestones keep their random state. |
| `PACC::randomShuffle` | `Beagle::randomShuffle` (`Beagle/Core/Randomizer.hpp`) | Same draws. |
| `PACC::QRandSequencer` | `Beagle::QuasiRandom` | Same sequences; vectors and matrices are Eigen types. |
| `PACC::Timer` | `Beagle::Timer` (`Beagle/Core/Timer.hpp`) | `getValue()`, `reset()`, `getCountPeriod()` kept; `getCount()` removed. Returned by `GP::Context::getExecutionTimer()`. |
| `PACC::Threading` | `std::thread`, `std::mutex` | See Coev below. |

Beagle headers no longer include `PACC/Util.hpp`, `PACC/Math.hpp` or
`PACC/Threading.hpp`.

## Classes, packages and the factory

The 4.0.0 alphas replaced the specific evolvers of 3.x (for example
`GA::EvolverBitString`, `GP::Evolver`) by one `Evolver` and module packages
added to the `System`, and a 2015 refactoring moved the classes into one
namespace per module. In 3.0.3 the `onemax` program read:

```cpp
int main(int argc, char** argv) {
  try {
    // 1. Build the system.
    System::Handle lSystem = new System;
    // 2. Build evaluation operator.
    OneMaxEvalOp::Handle lEvalOp = new OneMaxEvalOp;
    // 3. Instanciate the evolver.
    const unsigned int lNumberOfBits = 50;
    GA::EvolverBitString::Handle lEvolver = new GA::EvolverBitString(lEvalOp, lNumberOfBits);
    // 4. Initialize the vivarium for bit string GA population.
    GA::BitString::Alloc::Handle lBSAlloc = new GA::BitString::Alloc;
    Vivarium::Handle lVivarium = new Vivarium(lBSAlloc);
    // 5. Initialize the evolver and evolve the vivarium.
    lEvolver->initialize(lSystem, argc, argv);
    lEvolver->evolve(lVivarium);
    ...
```

(Excerpt of `examples/GA/onemax/onemax/OneMaxMain.cpp` at the tag `v3.0.3`.)

In 4.0 (`src/Beagle-Examples/onemax/OneMaxMain.cpp`):

```cpp
int main(int argc, char** argv)
{
	try {
		// Build the system
		System::Handle lSystem = new System;
		// Install the GA bit string package
		const unsigned int lNumberOfBits = 50;
		lSystem->addPackage(new BitStr::Package(lNumberOfBits));
		// Add evaluation operator allocator
		lSystem->setEvaluationOp("OneMaxEvalOp", new OneMaxEvalOp::Alloc);
		// Initialize the evolver
		Evolver::Handle lEvolver = new Evolver;
		lEvolver->initialize(lSystem, argc, argv);
		// Create population
		Vivarium::Handle lVivarium = new Vivarium;
		// Launch evolution
		lEvolver->evolve(lVivarium, lSystem);
		...
```

A class registered in the factory under the short name `<Module>-<Class>` is
`Beagle::<Module>::<Class>`, declared by `Beagle/<Module>.hpp`; bare short
names are Core classes (`Beagle::<Class>`, `Beagle/Core.hpp`) or EC classes
(`Beagle::EC::<Class>`, `Beagle/EC.hpp`). For example
`Beagle::GA::PackageBitString` is now `Beagle::BitStr::Package`
(`BitStr-Package`), `Beagle::GA::ESVector` is now `Beagle::SAES::PairVector`
(`SAES-PairVector`), and `Beagle::FitnessSimple` is now
`Beagle::EC::FitnessSimple` (`FitnessSimple`).

**Old factory names still work.** Configuration files written for 4.0.0-alpha2
and earlier use names such as `GA-InitBitStrOp` or `PackageBase`. These names
resolve to the current class and log a deprecation message once, at level 1
(basic):

```
<Log>Name 'GA-InitBitStrOp' is deprecated since Open BEAGLE 4.0; use 'BitStr-InitUniformOp'.</Log>
```

Files and milestones written by 4.0 use the new names. The full table of old
and new names is in the ChangeLog ("Upgrading", "Pre-2015 factory names").
Names of classes that no longer exist (`GA-AlgoSAESPlus`, the SA-ES crossover
operators, `HPC-*`, `SwitchTypeOp`) raise an error that says why.

**Island.** The island model (`Beagle::Island`, was `Beagle::Distrib::Island`
in the 2007 sources and never released) registers its classes as `Island-X`;
the 2007 names `DBIM-X` (for example `DBIM-TermSendOp`) are aliases with a
deprecation message. Islands run as threads of one program with
`Island::LocalNetwork` and `Island::CommunicationsLocal`, or as MPI processes
with `Beagle::IslandMPI`. Migration is synchronous by default
(`ec.transport.sync` = 1). See the `island_maxfct` example and the ChangeLog
entries "Beagle::Island is built again" and "Island migration is synchronous
by default".

**Coev.** Co-evolution threads are `std::thread` instead of
`PACC::Threading::Thread` subclasses, and the shared state moves into a
`Coev::Exchange` that the program creates with the trigger and adds to the
`System` of every population before `Evolver::initialize`. The trigger is no
longer an argument of `Coev::EvaluationOp` or `Coev::GPEvaluationOp`. Give each
population a distinct set ID (`EvalSet::mID`). The ChangeLog has a sample
program ("Upgrading", the Coev bullet); see also the `coev_symbreg` and `ipd`
examples.

## Parameter keys

Register keys were renamed by the 2015 refactoring: `ga.cx1p.prob` is now
`bitstr.cx1p.prob` (or `intvec.cx1p.prob`, `fltvec.cx1p.prob`),
`ga.mutgauss.*` is now `fltvec.mutgauss.*`, the SA-ES `es.*` keys are now
`saes.*`, the `ga.cmaes.*` keys are now `cma.*`, and so on. An old key in a
configuration file or in an `-OB` argument sets the current key and logs a
deprecation message once:

```
<Log>Parameter 'ga.cx1p.prob' is deprecated since Open BEAGLE 4.0; use 'bitstr.cx1p.prob'.</Log>
```

The full table is in the ChangeLog ("Upgrading", "Pre-2015 register parameter
keys"). Removed keys (`es.cx*` of the SA-ES, `lg.show.class`, `lg.show.type`)
are ignored with a message in a configuration file and stop the program on the
command line.

**Keys in C++ code are not translated.** A key passed to the `Register` in code
(`operator[]`, `getEntry`, `isRegistered`, `insertEntry`,
`setEntryDefaultValue`) must be the current one: an old key there names a
separate entry that no operator reads. `insertEntry` and
`setEntryDefaultValue` log a warning for a known old key.

## Configuration files and milestones

A 3.0.3 configuration file needs a few edits before 4.0 reads it. The
`onemax-generational.conf` of 3.0.3 shows them:

- The bootstrap set of 3.x configurations starts with an `IfThenElseOp` on
  `ms.restart.file` whose negative branch is a `MilestoneReadOp`. That operator
  no longer exists (the 4.0.0-alpha1 entry of the ChangeLog, "Redesign of
  mechanism for restarting evolution from a milestone"), and 4.0 stops with
  "Operator 'MilestoneReadOp' not found in factory!". Keep the operators of
  the positive branch and remove the `IfThenElseOp`; restart a run with
  `-OBrestart=<milestone>` (see the [quick start](quick-start.md#milestones-and-restart)).
- `MigrationRandomRingOp` is now `MigrationRingOp`.

With those two edits, the 3.0.3 file runs: its old operator names and keys are
translated with the messages shown above, and its `Register` element, at the
top level instead of inside `System`, is read. A `-OBdump` of that run writes
the file with the 4.0 names and keys.

The XML layer changed from PACC to pugixml. Files written by earlier versions
load: files declared ISO-8859-1 are converted to UTF-8, and element names that
are not valid XML names (a GP primitive named `0`) are accepted. Files written
by 4.0 differ in layout (UTF-8 declaration, two-space indentation, text on the
element's line, invalid element names escaped as `_xHHHH_`). Milestones written
by the 4.0 development code before the switch to pugixml are tested to restart
and continue (the `legacy_*` tests); milestones written by 3.0.3 itself are not
tested.

A milestone written by a Coev population contains a `Coev-Exchange` element and
can only be read by a `System` that has a `Coev::Exchange`.

## OpenMP seeding

With OpenMP, `ec.rand.seed` used to seed thread 0 only, and the other threads
drew their seeds from `/dev/urandom`, so two runs with the same seed differed.
In 4.0, one value seeds every thread (the other seeds are derived from it), a
list gives one seed per thread, `STATIC` runs are reproducible for a fixed seed
and thread count, and a restart needs the thread count of the milestone. A
plain `Randomizer` initialised under OpenMP now throws: `RandomizerMulti` owns
`ec.rand.seed`. A `Randomizer` subclass of your own is seeded through
`Randomizer::initWithSeed`, now virtual. See [OpenMP](building.md#openmp) and
the ChangeLog entry "Per-thread seeding with OpenMP".

GP primitives and evaluation operators of your own that keep state written
during evaluation must keep it per thread (`Beagle::PerThreadT`) and override
`setNumberOfThreads`; the protected member `GP::TokenT::mToken` is now a
`PerThreadT<T>`, so subclasses use `getToken()` and `setToken()`.

## Behaviour changes

These change results or errors for code or configurations that worked before.
Each has its own entry in the ChangeLog.

- `explicit` is no longer defined as an empty macro by `Beagle/macros.hpp`.
  Implicit conversions through a constructor declared `explicit` compiled
  before and no longer do; write `T(x)`.
- `SelectBestOp` and `SelectWorstOp`, selecting several individuals at once,
  returned the worst (respectively best) ones; they now return the right ones.
- An operator name unknown to the factory inside a breeder tree is now an error.
  It was skipped without a message, with the operators below it.
- The shuffles follow the libstdc++ draw order on every platform, so seeded
  runs of older macOS (libc++) builds differ.
- CMA-ES uses Eigen's eigen decomposition: seeded CMA-ES runs follow other
  trajectories than with PACC, with equivalent results. Other seeded runs are
  unchanged.
- Coev evaluation sets reach `evaluateSets()` sorted by ID, and a failed Coev
  evaluation stops the other populations instead of leaving them waiting.
- `Factory::getAllocator` throws a `RunTimeException` for a removed name (it
  returned NULL).
- The spambase example's tokens are `FALSE` and `TRUE` (were `0` and `1`); its
  old milestones still load (`GP::PrimitiveSet::addAlias`).
- The shipped configuration files use the 4.0 names and keys. Their old keys
  were ignored before ("unknown parameter"), so several examples ran with the
  default crossover and mutation probabilities; they now run with the values
  the files state, which changes their results.
- The default algorithms of the ES and SAES packages (`ES-AlgoOneFifthRule`,
  `SAES-Algorithm`) now breed: their main loop lacked the replacement
  strategy. Runs whose configuration file gives the evolver are unchanged.
- `GP::MutationStandardOp` keeps trees within `gp.tree.maxdepth` (it allowed
  one level more). Seeded GP runs change from the first standard mutation of
  a node deeper than `gp.tree.maxdepth - gp.mutstd.maxdepth + 1`.
- `LinGP::InitializationOp` reads `ec.repro.prob`. Its old key,
  `LinGP-InitializationOp`, is a deprecated alias of `ec.repro.prob`, which
  every selection and initialization operator reads.
- `IntVec::InitializationOp` and `IntVec::MutationUniformOp` stay within
  their bounds when max - min exceeds the range of `int` (GCC builds drew
  values out of range). Bounds whose difference fits in an `int` draw the
  same values as before.

The 4.0 code review (ChangeLog: "Defects found by the 4.0 code review",
"Algorithms corrected", "Seeded results change", "Other behaviour and format
changes") adds these:

- **Register values are read strictly.** A number must be one number of its
  type, in range ("abc", "12abc", "-1" for a UInt stop with an error naming
  the key); they were read as 0, 12 and 4294967295. A String value is read
  whole (it was cut at the first blank). Parameter checks that only Debug
  builds made run in every build, and `ec.pop.size` must give demes of size
  at least 1.
- **Milestones hold 17 significant digits**, so restarts reproduce
  uninterrupted runs; logs print longer numbers (0.1 as
  0.10000000000000001).
- **Algorithms corrected, seeded results change:** SA-ES recombination and
  mutation, the ES 1/5th success rule, the first CMA-ES update, weighted
  recombination, NSGA-II crowding distance and NPGA2, GP modules, STGP
  constrained crossover, IntVec PMX, multi-genotype one- and two-point
  crossover, the CSV data sets (blank lines skipped), TSP distances (clamped
  at 0), and GP initialization with modules.
- **CMA-ES and SA-ES comma selection keep no parent by default**
  (`ec.elite.keepsize` 0); set it to 1 for the former elitist behaviour.
- **OpenMP:** crossover pairs are shared among all threads and statistics are
  added in thread order, so multi-thread STATIC runs change but are
  reproducible to the last digit.
- `UChar` is written as a number, `Matrix::parse` throws
  `Beagle::IOException`, and the 3.x genotype names `GA-BitString`,
  `GA-FloatVector` and `GA-IntegerVector` are read.
- LinGP runs (it could not before) and has an example, `lingp_symbreg`.

## From 4.0 to 4.1

4.1.0 keeps the source interface of 4.0.0, compared with a 4.0.0 build of the
same OpenMP mode; programs are recompiled, not changed. One default changes:
`BEAGLE_OMP_MODE` is `AUTO`, so a build with a compiler that supports OpenMP
(GCC on Linux, for example) is now a `STATIC` build, where 4.0.0 built
without OpenMP by default. In such a build:

- Evaluation and variation run on several threads, so a fitness function or
  operator of your own must be thread-safe. Otherwise, set `ec.omp.threads`
  to 1 at run time or configure with `-DBEAGLE_OMP_MODE=NONE`.
- The `System` constructor that takes the components takes a
  `RandomizerMulti` and an `OpenMP` component instead of a `Randomizer`.
- There is no component named `Randomizer` (it is `RandomizerMulti`), and a
  `Randomizer` concept of your own in the factory is ignored.
- `ec.rand.seed` is a `ULongArray`, not a `ULong`.
- Milestones written by a build without OpenMP (4.0.0 by default) cannot be
  read.

`-DBEAGLE_OMP_MODE=NONE` gives the 4.0.0 default build back, with none of
these differences. [OpenMP](building.md#openmp) has the details.
