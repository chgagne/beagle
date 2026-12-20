---
title: Building and installing
nav_order: 2
---

# Building and installing

## Requirements

- Linux or macOS. Native Windows builds (MSVC, MinGW, MSYS2, clang-cl) are not
  supported and the configure stops with a message; on Windows, build in WSL
  (Windows Subsystem for Linux).
- [CMake](https://cmake.org) 3.16 or later.
- A C++17 compiler: GCC, Clang or AppleClang.
- [Eigen](https://eigen.tuxfamily.org) 5.x. CMake uses a system Eigen 5 if it
  finds one (for example Homebrew `eigen`) and otherwise downloads the pinned
  release 5.0.1 at configure time, which then needs network access. Eigen 3.x,
  as shipped by Ubuntu 24.04, is not accepted.
- Optional: [pugixml](https://pugixml.org) 1.11 or later (a copy, version 1.16,
  is bundled in `third_party/pugixml`), zlib (compressed milestones), OpenMP,
  an MPI implementation, Doxygen and LaTeX (reference manual).

## Configure, build, test

From the top of the source tree:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure -LE slow
```

Set `--parallel` to about your number of cores. Without a number, the Makefile
generator starts every compile at once, which can exhaust memory with GCC.
`ctest --test-dir` needs CMake 3.20; with an older CMake, run `ctest` from
inside the build directory.

The examples are built in `build/bin/<name>/`, next to their configuration
files. The [quick start](quick-start.md) shows how to run them.

A Debug build (`-DCMAKE_BUILD_TYPE=Debug`) checks every handle cast and many
assertions, and turns most crashes into an exception message with a stack of
the calls. Use it first when a program of your own crashes.

### Tests

The tests carry ctest labels, to run a subset with `-L <label>` or leave one
out with `-LE <label>`:

| Label | Tests |
|---|---|
| `unit` | Unit tests, and a check that the shipped configuration files and examples use the current class names and parameter keys |
| `example` | Each example runs 3 generations with a fixed seed |
| `conf` | Each shipped configuration file runs 3 generations with a fixed seed |
| `result` | onemax, onemax_api, zeromin, maxfct, maxfctfloat, even-4 parity, island_maxfct and maxfctes with its default algorithm reach their known optimum with a fixed seed (a few seconds) |
| `consumer` | A downstream project builds against the installed package and as a subproject |
| `slow` | The subproject consumer test (about 2 minutes) |

`-LE slow` runs everything else, including `result`.

## Options

Pass options to the first command, for example
`cmake -S . -B build -DBEAGLE_OMP_MODE=NONE`.

| Option | Default | Meaning |
|---|---|---|
| `BEAGLE_BUILD_EXAMPLES` | ON when top-level | Build the examples |
| `BEAGLE_BUILD_TESTS` | ON when top-level | Build the tests |
| `BEAGLE_INSTALL` | ON when top-level | Generate install and export rules |
| `BEAGLE_PUGIXML` | `AUTO` | pugixml source: `AUTO` (system pugixml 1.11 or later if found, else the bundled copy), `SYSTEM` (require the system one) or `VENDORED` (always the bundled copy) |
| `BEAGLE_EIGEN` | `AUTO` | Eigen 5 source: `AUTO` (system Eigen 5.x if found, else download the pinned release), `SYSTEM` (require the system one) or `FETCH` (always download) |
| `BEAGLE_USE_ZLIB` | ON | Use zlib for compressed milestones and registers, if found |
| `BEAGLE_OMP_MODE` | `AUTO` | OpenMP: `AUTO` (`STATIC` if the compiler supports OpenMP, else `NONE`), `NONE` (off), `STATIC` (reproducible with a fixed seed and thread count) or `DYNAMIC` (not reproducible); see [OpenMP](#openmp) |
| `BEAGLE_MPI` | OFF | Build the MPI transport of the island model (`Beagle::IslandMPI`); see [MPI](#mpi) |
| `BEAGLE_BUILD_DOCS` | OFF | Add the `beagle_doc` target, which generates the reference manual with Doxygen; see [Reference manual](#reference-manual) |
| `BEAGLE_WERROR` | OFF | Add `-Werror` to Open BEAGLE's own targets, on top of `-Wall -Wextra` (the continuous integration uses it) |
| `BEAGLE_FULL_DEBUG` | OFF | Enable Open BEAGLE full debug checks |
| `BEAGLE_VERSION_SUFFIX` | `-dev` | Text appended to the version number; see [Version](#version) |
| `BUILD_SHARED_LIBS` | OFF | Build shared libraries (standard CMake option) |

### Version

The version string is the project version (`4.0.0`) followed by
`BEAGLE_VERSION_SUFFIX`. It is the `BEAGLE_VERSION` macro of
`Beagle/config.hpp`, the version printed in logs and written in milestones,
and the `PROJECT_NUMBER` of the reference manual. The default is `-dev` on the development
branch; the commit of each release tag sets it (`-rc1` for a release
candidate, empty for a release). The value is cached: a build directory
configured before a checkout of another version keeps its suffix until it is
reconfigured with `-DBEAGLE_VERSION_SUFFIX=<suffix>` or recreated.
The installed CMake package keeps the numeric version (`OpenBEAGLE_VERSION`
is `4.0.0` whatever the suffix), so `find_package(OpenBEAGLE 4)` and
`find_package(OpenBEAGLE 4.0.0 EXACT)` work the same for every build.

### Eigen

Eigen is part of Open BEAGLE's public interface (`Beagle::Matrix` and
`Beagle::Vector` expose Eigen types), so programs that link Open BEAGLE need it
too. A downloaded Eigen (`FETCH`, or the `AUTO` fallback) is installed with Open
BEAGLE, into the same prefix, so that the installed package finds it; a system
Eigen is not installed again. When Open BEAGLE is a subproject with
`BEAGLE_INSTALL=OFF` (the default there), a downloaded Eigen is used from the
build tree and not installed. As a subproject, Open BEAGLE uses an
`Eigen3::Eigen` target that the parent project already defines: define it from
Eigen 5 before `add_subdirectory()`, or let Open BEAGLE fetch Eigen and do not
find another Eigen afterwards. With `BEAGLE_EIGEN=SYSTEM` and an Eigen in a
non-default prefix, programs that use the installed package must pass the same
`Eigen3_DIR` or `CMAKE_PREFIX_PATH`, since the package config does not record
where Eigen was found.

### pugixml

Configuration files, milestones and logs are read and written with pugixml,
which stays out of Open BEAGLE's public headers. A static build with the
bundled copy installs `libbeagle_pugixml_internal.a`, which exports the `pugi::`
symbols; a downstream static link that also uses another pugixml should build
Open BEAGLE with `BEAGLE_PUGIXML=SYSTEM`.

## OpenMP

`BEAGLE_OMP_MODE` turns on OpenMP in the parts of a run that process
individuals one by one: the evaluation loop (`Beagle::EvaluationOp`), selection
(`EC::SelectionOp`), crossover, mutation, and the fitness statistics (`EC` and
`EMO` `StatsCalcFitness*`). The values are `AUTO` (the default), `NONE` (no
OpenMP), `STATIC` and `DYNAMIC`.

- **Default.** `AUTO` looks for OpenMP: if the compiler supports it, the build
  is `STATIC`, otherwise `NONE`. The configure prints the mode it chose, for
  example `BEAGLE_OMP_MODE=AUTO: OpenMP found, building with STATIC`. GCC on
  Linux gives `STATIC`; Apple clang gives `NONE` unless libomp is found (see
  macOS below). With an explicit `STATIC` or `DYNAMIC`, the configure stops if
  OpenMP is not found. Before 4.1.0 the default was `NONE`.
- **Thread safety.** In an OpenMP build, the evaluation of the individuals,
  selection and variation run on several threads at once. A fitness function,
  an evaluation operator or any other operator of your own must then be
  thread-safe: no unprotected writes to shared state (members, globals, static
  variables) during evaluation or variation. Code that is not thread-safe can
  give wrong results, usually without any error message, or crash. There are two ways out: set
  `ec.omp.threads` to 1 at run time (`-OBec.omp.threads=1`, or in the
  configuration file), or build without OpenMP with `-DBEAGLE_OMP_MODE=NONE`.
- **From a 4.0.0 build.** 4.1.0 keeps the source interface of a 4.0.0 build
  of the same mode. A program written for a 4.0.0 build with the old default
  (`NONE`) and built with 4.1.0 in `STATIC` meets these differences, which
  `-DBEAGLE_OMP_MODE=NONE` removes:
  - The `System` constructor that takes the components takes a
    `RandomizerMulti::Handle` and an `OpenMP::Handle` instead of a
    `Randomizer::Handle` (the default constructor is the same).
  - The system has no component named `Randomizer`: the randomizer is a
    `RandomizerMulti` named `RandomizerMulti`. `getRandomizer()` still returns
    the calling thread's `Randomizer`, but `getComponent("Randomizer")` throws.
  - `ec.rand.seed` is a `ULongArray` (one seed, or one per thread), not a
    `ULong`; a default set in C++ with `new ULong(...)` has the wrong type (set
    it as text, `setEntryDefaultValue("ec.rand.seed", "1")`).
  - A milestone written by a `NONE` build (4.0.0 or 4.1.0) cannot be read: it
    holds a `Randomizer` element, which the system does not have, and the
    restart stops with an `ObjectException` ("unknown component named
    'Randomizer'").
  - A `Randomizer` concept in the factory (a randomizer class of your own) is
    ignored: every thread uses `Beagle::Randomizer`.
  - Seeded runs give other results than in a `NONE` build, unless
    `ec.omp.threads` is 1.
- **Thread count.** In `STATIC` mode the parameter `ec.omp.threads` sets the
  number of threads. Its default is the OpenMP runtime's (`OMP_NUM_THREADS`, or
  the number of cores), except that, when `OMP_NUM_THREADS` is unset, a
  program that evolves k Systems at once (islands on an
  `Island::LocalNetwork`, populations sharing a `Coev::Exchange` built with
  its number of populations) gives each `max(1, cores / k)` threads, so that
  the teams do not oversubscribe the machine. Each System must then be initialized in
  the thread that evolves it, as the shipped examples do (the OpenMP thread
  count is a setting of each thread). A value in a configuration file,
  on the command line or in a milestone always wins. The parameter does not
  exist in `DYNAMIC` mode, where the OpenMP runtime chooses (for example with
  `OMP_NUM_THREADS`).
  A build directory configured before 4.1.0 keeps `BEAGLE_OMP_MODE=NONE` in
  its CMake cache; a new build directory, or `-DBEAGLE_OMP_MODE=AUTO`, gets the
  new default.
- **Reproducibility.** `STATIC` with a fixed seed and a fixed thread count gives
  repeatable results; `DYNAMIC` does not, because the order in which threads
  receive the work depends on timing.
- **Seeding.** In an OpenMP build `ec.rand.seed` is a list (`ULongArray`). One
  value `s` (for example `-OBec.rand.seed=1`) seeds every thread: thread 0 uses
  `s` and thread `i` > 0 uses a seed derived from `s` and `i`
  (`Beagle::deriveThreadSeed`, SplitMix64 cut to 32 bits). A run with one
  thread therefore evolves like an `OMP NONE` run with the same seed. A list
  with one value per thread is used as given: `<Entry
  key="ec.rand.seed">1,2,3,4</Entry>` in a configuration file for four threads,
  or `-OBec.rand.seed=1/2/3/4` on the command line, where commas separate
  parameters. Any other length stops the run with a message that names both
  counts. The log has one line with the seed of each thread:

  ```
  <Log>Randomizer seeds used: 1, 2298633409, 1703865447, 4214379870</Log>
  ```

  (onemax, `STATIC`, `-OBec.omp.threads=4 -OBec.rand.seed=1`.) Seed 0 draws one
  seed (`/dev/urandom`, or a time hash) and writes it back to the register, so
  the seed in the log and in the milestone reruns the run; a 0 inside a
  per-thread list is drawn and written back the same way. Thread 0's generator
  uses only the low 32 bits of the seed, while the derivation mixes all 64
  bits: two seeds that differ only in the high 32 bits give the same stream on
  thread 0 and different streams on the other threads.
- **Restart.** A restart from a milestone needs the thread count of the
  milestone. In `STATIC` mode the milestone restores `ec.omp.threads`, and a
  different count given after `-OBrestart` stops the run with a message that
  names both counts; in `DYNAMIC` mode a restart with a different
  `OMP_NUM_THREADS` stops the same way.
- **Quasi-random operators.** The `QR` operators draw from a single sequence
  shared by all threads. Since 4.1.0 the quasi-random mutations run in one
  thread (in a deme loop and in a breeder tree), so `STATIC` runs that use them
  are reproducible; the initialization operators always ran in one thread.
- **GP primitives and evaluators with state.** The values of GP primitives
  (`GP::TokenT`) and the argument stacks of ADFs and modules are kept per
  thread, in `Beagle::PerThreadT` (`src/Beagle/Core/PerThreadT.hpp`).
  `GP::EvaluationOp::operate` resizes them before each parallel evaluation, by
  calling `Primitive::setNumberOfThreads(unsigned int)` on the primitives and
  `GP::EvaluationOp::setNumberOfThreads` on the evaluator. A GP primitive or a
  GP evaluator of your own that keeps mutable state used during evaluation must
  hold that state in a `PerThreadT` and override `setNumberOfThreads` to resize
  it. `PerThreadT::resize` fills new slots with copies of slot 0; if `T` is a
  handle, the copies would share one object, so the override must assign a
  clone to each new slot, as `AntEvalOp::setNumberOfThreads` does in the `ant`
  example (`src/Beagle-Examples/ant/AntEvalOp.*`). An evaluator that overrides
  `operate` must call `GP::EvaluationOp::operate`. If a slot is used from a
  thread index beyond the resized count, the program aborts with a message that
  names `setNumberOfThreads`.
- **Limits.** Do not execute GP trees inside nested parallel regions: the inner
  threads would share slots with other threads. `setValue` and `setToken` on a
  token write the value of every thread when called outside a parallel region,
  and only the calling thread's value when called inside one.
  `GP::PrimitiveSet::select` runs under a critical section, because the
  roulette it rebuilds is shared.
- **macOS.** Apple clang has no OpenMP, so the default `AUTO` gives `NONE`.
  For an OpenMP build, install `libomp` with Homebrew and configure with
  `-DOpenMP_ROOT=$(brew --prefix libomp)` (with `AUTO` or `STATIC`). A
  downstream project that uses the installed package with OpenMP on macOS
  needs the same hint, in its environment or CMake cache.

## MPI

`-DBEAGLE_MPI=ON` does `find_package(MPI REQUIRED COMPONENTS CXX)` and builds
`Beagle::IslandMPI`, the MPI transport of the island model, as a separate
library: `Beagle::Island` and its in-process transport never depend on MPI. It
also adds the `-mpi` mode of the `island_maxfct` example, which runs the three
islands as three processes (the tests start it with `mpiexec -n 3`), and the
tests `example_island_maxfct_mpi*`, `unit_island_mpi` and
`unit_island_mpi_noinit`.

## Installing

```
cmake --install build --prefix <dir>
```

This installs the headers under `<dir>/include/Beagle`, the libraries under
`<dir>/lib` (or `lib64`), the CMake package under `<dir>/lib/cmake/OpenBEAGLE`,
and the examples with their configuration files under
`<dir>/share/OpenBEAGLE/examples/<name>`.

### Using the installed package

A downstream project finds the package with `find_package(OpenBEAGLE 4)` and
links the `Beagle::` targets, one per module (`Beagle::Core`, `Beagle::EC`,
`Beagle::BitStr`, `Beagle::IntVec`, `Beagle::FltVec`, `Beagle::ES`,
`Beagle::SAES`, `Beagle::CMA`, `Beagle::EMO`, `Beagle::GP`, `Beagle::STGP`,
`Beagle::LinGP`, `Beagle::Coev`, `Beagle::Island`, and `Beagle::IslandMPI` with
`BEAGLE_MPI`). A target brings the modules it depends on. A minimal
`CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.16)
project(my_program LANGUAGES CXX)

find_package(OpenBEAGLE 4 REQUIRED)

add_executable(my_program main.cpp)
target_link_libraries(my_program PRIVATE Beagle::GP)
```

Configure it with `-DCMAKE_PREFIX_PATH=<dir>`. `Beagle::IslandMPI` is exported
only by `BEAGLE_MPI` builds, and only imported when asked for; this is how the
consumer test (`tests/consumer/CMakeLists.txt`) does it:

```cmake
    find_package(OpenBEAGLE 4 REQUIRED COMPONENTS IslandMPI)
```

The package then looks for MPI itself (`find_dependency`). A consumer that does
not ask for the component needs no MPI.

### As a subproject

Open BEAGLE can also be added with `add_subdirectory()`. By default it then builds neither
its examples nor its tests, and `BEAGLE_INSTALL` is OFF by default; see
[Eigen](#eigen) for the `Eigen3::Eigen` target.

## Reference manual

The reference manual is generated from the headers by Doxygen:

```
cmake -S . -B build -DBEAGLE_BUILD_DOCS=ON
cmake --build build --target beagle_doc
```

The HTML is written to `build/doc/html/index.html`, and Doxygen's warnings to
`build/doc/doxygen-warnings.log`. Formulas in the manual are rendered as images
by LaTeX, dvips and Ghostscript, which Doxygen calls (on Debian and Ubuntu:
`texlive-latex-base texlive-latex-recommended texlive-latex-extra
texlive-font-utils ghostscript`; on macOS: MacTeX, or BasicTeX with the
`newunicodechar` package, and Homebrew `ghostscript`). With
`BEAGLE_BUILD_DOCS=ON` and Doxygen or one of these tools missing, the configure
stops with a message. The manual covers the modules built in 4.0.

The pages of this site are the Markdown files in `docs/`. The workflow
`.github/workflows/docs.yml` builds them with GitHub's Jekyll action, adds the
reference manual under `refman/`, and checks the links.
