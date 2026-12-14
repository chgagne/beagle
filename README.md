## Open BEAGLE

Open BEAGLE is a C++ Evolutionary Computation (EC) framework. It provides an high-level software environment to do any kind of EC, with support for tree-based genetic programming; bit string, integer-valued vector, and real-valued vector genetic algorithms; and evolution strategy.

The Open BEAGLE architecture follows strong principles of object oriented programming, where abstractions are represented by loosely coupled objects and where it is common and easy to reuse code. Open BEAGLE is designed to provide an EC environment that is generic, user friendly, portable, efficient, robust, elegant, and free.

## Features

### General features
* Structured object oriented architecture
* Smart pointers for automatic memory allocation management
* Abstract factory, for runtime allocation of objects of any types
* Parameters and algorithms dynamically configurable by files
* Sophisticated logging mechanism with output in XML
* Checkpoint mechanism for evolution recovery and results analysis
* Population composed of multiple demes
* History of best-of-run individuals for the whole population and for each demes
* Population seeding from file
* Master-slave model for parallel fitness evaluation

### Specific representations and algorithms
* Bit string representation with decoder functions (binary and Gray-coded)
* Integer-valued vector representation
* Indices permutation vector representation
* Real-valued vector GA representation
* Anisotropic Self-Adaptive Evolution strategy (SA-ES)
* Covariance Matrix Adaptation ES (CMA-ES)
* Multiobjective optimization (including NSGA-II)
* Complete implementation of tree-based GP
* Automatically defined functions (ADF) for GP
* Constrained GP tree operators with support for strongly-typed GP
* Co-evolution support based on multi-threading (`Beagle::Coev`: one `std::thread` per population, sharing a `Coev::Exchange`; examples `coev_symbreg` and `ipd`)
* Island model (`Beagle::Island`: islands as threads of one program with an in-process transport, synchronous migration by default; an MPI transport, `Beagle::IslandMPI`, with the option `BEAGLE_MPI`; example `island_maxfct`)
* Many examples for the various algorithms

## Download

**Releases.** Historical releases, from 0.16.1 to 4.0.0-alpha2, are listed at [github.com/chgagne/beagle/releases](https://github.com/chgagne/beagle/releases). Their sources are on the branch `legacy`, with one tag per release.

**Development version.** The version 4.0.0-dev is on the branch `devel`.

## Building

Building requires [CMake](https://cmake.org) 3.16 or later and a C++17 compiler.

[Eigen](https://eigen.tuxfamily.org) 5.x is required, and is part of Open BEAGLE's public interface (`Beagle::Matrix` and `Beagle::Vector` expose Eigen types), so programs that link Open BEAGLE need it too. CMake looks for a system Eigen 5 with `find_package` (for example Homebrew `eigen`) and otherwise downloads the pinned release 5.0.1 at configure time, which needs network access then; Eigen 3.x, as shipped by Ubuntu 24.04, is not accepted. The `BEAGLE_EIGEN` option chooses: `AUTO` (default), `SYSTEM` (fail if none is found) or `FETCH` (always download). A fetched Eigen is installed with Open BEAGLE, into the same prefix, so that the installed package config finds it; when Open BEAGLE is a subproject with `BEAGLE_INSTALL=OFF` (the default there), a fetched Eigen is used from the build tree and not installed. As a subproject, Open BEAGLE uses an `Eigen3::Eigen` target that the parent project already defines: define it from Eigen 5 before `add_subdirectory()`, or let Open BEAGLE fetch Eigen and do not find another Eigen afterwards. With `BEAGLE_EIGEN=SYSTEM` and an Eigen in a non-default prefix, programs that use the installed Open BEAGLE package must pass the same `Eigen3_DIR` or `CMAKE_PREFIX_PATH`, since the package config does not record where Eigen was found.

XML files (configuration, milestones, logs) are read and written with [pugixml](https://pugixml.org), which is optional to install: CMake looks for a system pugixml 1.11 or later with `find_package` and otherwise builds the copy bundled in `third_party/pugixml` (version 1.16). The `BEAGLE_PUGIXML` option chooses: `AUTO` (default), `SYSTEM` (fail if none is found) or `VENDORED` (never look). A static build with the bundled copy installs `libbeagle_pugixml_internal.a`, which exports the `pugi::` symbols; a downstream static link that also uses another pugixml should build Beagle with `BEAGLE_PUGIXML=SYSTEM`.

Supported platforms: Linux and macOS with a C++17 compiler (GCC, Clang, AppleClang). On Windows, use WSL (Windows Subsystem for Linux); native Windows builds (MSVC, MinGW, MSYS2, clang-cl) are not supported.

Upgrading from the 2009-2017 build? See "Upgrading from the 2009-2017 build" in the 4.0.0 entry of [3-ChangeLog.txt](3-ChangeLog.txt).

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure -LE slow
```

(Set `--parallel` to about your number of cores. Without a number, the Makefile generator starts every compile at once, which can exhaust memory with GCC. `ctest --test-dir` needs CMake 3.20; with an older CMake, run `ctest` from inside the build directory.)

### Running an example

The examples are built in `build/bin/<name>/`, with their configuration files. Run one from that directory. A configuration file is loaded with `-OBconf=<file>`, and any parameter can be set on the command line with `-OB<key>=<value>`:

```
cd build/bin/onemax
./onemax -OBconf=onemax-generational.conf -OBec.term.maxgen=50 -OBec.rand.seed=1
```

`-OBusage` lists the options and `-OBhelp` describes every parameter.

### Tests

The tests carry ctest labels, to run a subset with `-L <label>` or leave one out with `-LE <label>`:

| Label | Tests |
|---|---|
| `unit` | Unit tests, and a check that the shipped configuration files and examples use the current class names and parameter keys |
| `example` | Each example runs 3 generations with a fixed seed |
| `conf` | Each shipped configuration file runs 3 generations with a fixed seed |
| `result` | onemax, zeromin, maxfct and even-4 parity reach their known optimum with a fixed seed (a few seconds) |
| `consumer` | A downstream project builds against the installed package and as a subproject |
| `slow` | The subproject consumer test (about 2 minutes) |

`-LE slow` runs everything else, including `result`.

To install, run `cmake --install build --prefix <dir>`. A downstream project then uses the installed package like this:

```cmake
find_package(OpenBEAGLE 4 REQUIRED)
target_link_libraries(my_program PRIVATE Beagle::GP)
```

When configuring the downstream project, add `<dir>` to `CMAKE_PREFIX_PATH`.

### Options

| Option | Default | Meaning |
|---|---|---|
| `BEAGLE_BUILD_EXAMPLES` | ON when top-level | Build the examples |
| `BEAGLE_BUILD_TESTS` | ON when top-level | Build the tests |
| `BEAGLE_INSTALL` | ON when top-level | Generate install and export rules |
| `BEAGLE_PUGIXML` | `AUTO` | pugixml source: `AUTO` (system pugixml 1.11 or later if found, else the bundled copy), `SYSTEM` (require the system one) or `VENDORED` (always the bundled copy) |
| `BEAGLE_EIGEN` | `AUTO` | Eigen 5 source: `AUTO` (system Eigen 5.x if found, else download the pinned release), `SYSTEM` (require the system one) or `FETCH` (always download) |
| `BEAGLE_USE_ZLIB` | ON | Use zlib for compressed milestones and registers, if found |
| `BEAGLE_OMP_MODE` | `NONE` | OpenMP: `NONE` (off), `STATIC` (reproducible with a fixed thread count and one seed per thread) or `DYNAMIC` (non-reproducible); see "OpenMP" below |
| `BEAGLE_MPI` | OFF | Build the MPI transport of the Island model (`Beagle::IslandMPI`, needs `find_package(MPI)`) and the `-mpi` mode of `island_maxfct`, run with `mpiexec -n 3`. `Beagle::Island` and its in-process transport never depend on MPI |
| `BEAGLE_WERROR` | OFF | Add `-Werror` to Open BEAGLE's own targets (CI uses it) |
| `BEAGLE_FULL_DEBUG` | OFF | Enable Open BEAGLE full debug checks |
| `BUILD_SHARED_LIBS` | OFF | Build shared libraries (standard CMake option) |

### OpenMP

`BEAGLE_OMP_MODE` turns on OpenMP in the parts of a run that process individuals one by one: the evaluation loop (`Beagle::EvaluationOp`), selection (`EC::SelectionOp`), crossover, mutation, and the fitness statistics (`EC` and `EMO` `StatsCalcFitness*`). The values are `NONE` (default, no OpenMP), `STATIC` and `DYNAMIC`.

* **Thread count.** In `STATIC` mode the parameter `ec.omp.threads` sets the number of threads. The parameter does not exist in `DYNAMIC` mode, where the OpenMP runtime chooses (for example with `OMP_NUM_THREADS`).
* **Reproducibility.** `STATIC` with a fixed seed and a fixed thread count gives repeatable results; `DYNAMIC` does not, because the order in which threads receive the work depends on timing. One value `s` in `ec.rand.seed` (for example `-OBec.rand.seed=1`) seeds every thread: thread 0 uses `s` and thread `i` > 0 uses a seed derived from `s` and `i` (`Beagle::deriveThreadSeed`, SplitMix64 cut to 32 bits). A run with one thread therefore evolves like an `OMP NONE` run with the same seed. A list with one value per thread (`<Entry key="ec.rand.seed">1,2,3,4</Entry>` for four threads; on the command line, where commas separate parameters, use another separator, for example `-OBec.rand.seed=1/2/3/4`) is used as given; any other length stops the run with a message that names both counts. Seed 0 draws one seed (`/dev/urandom`, or a time hash) and writes it back to the register, so the seed in the log and in the milestone reruns the run; a 0 inside a per-thread list is drawn and written back the same way. The log has one line, `Randomizer seeds used: s, d1, d2, ...`, with the seed of each thread. Thread 0's generator uses only the low 32 bits of the seed, while the derivation mixes all 64 bits: two seeds that differ only in the high 32 bits give the same stream on thread 0 and different streams on the other threads. A restart from a milestone needs the thread count of the milestone: in `STATIC` mode the milestone restores `ec.omp.threads`, and a different count given after `-OBrestart` stops the run with a message that names both counts; in `DYNAMIC` mode, where `ec.omp.threads` does not exist, a restart with a different `OMP_NUM_THREADS` stops the same way. The quasi-random operators (the `QR` ones) draw from a single sequence shared by all threads, under a critical section: the sequence is not corrupted, but the order in which threads draw from it is not reproducible.
* **GP primitives and evaluators with state.** The values of GP primitives (`GP::TokenT`) and the argument stacks of ADFs and modules are kept per thread, in `Beagle::PerThreadT` (`src/Beagle/Core/PerThreadT.hpp`). `GP::EvaluationOp::operate` resizes them before each parallel evaluation, by calling `Primitive::setNumberOfThreads(unsigned int)` on the primitives and `GP::EvaluationOp::setNumberOfThreads` on the evaluator. The rule for your own code: a GP primitive or a GP evaluator that keeps mutable state used during evaluation must hold that state in a `PerThreadT` and override `setNumberOfThreads` to resize it. `PerThreadT::resize` fills new slots with copies of slot 0; if `T` is a handle, the copies would share one object, so the override must assign a clone to each new slot, as `AntEvalOp::setNumberOfThreads` does. The `ant` example (`src/Beagle-Examples/ant/AntEvalOp.*`) is the reference. An evaluator that overrides `operate` must call `GP::EvaluationOp::operate`. If a slot is used from a thread index beyond the resized count, the program aborts with a message that names `setNumberOfThreads`.
* **Limits.** Do not execute GP trees inside nested parallel regions: the inner threads would share slots with other threads. `setValue` and `setToken` on a token write the value of every thread when called outside a parallel region, and only the calling thread's value when called inside one. `GP::PrimitiveSet::select` runs under a critical section, because the roulette it rebuilds is shared.
* **macOS.** Apple clang has no OpenMP. Install `libomp` with Homebrew and configure with `-DOpenMP_ROOT=$(brew --prefix libomp)`. A downstream project that uses the installed package with OpenMP on macOS needs the same hint, in its environment or CMake cache.
* **Warnings.** `BEAGLE_WERROR` (default OFF) adds `-Werror` to Open BEAGLE's own targets, on top of `-Wall -Wextra`.

The continuous integration has a job on Ubuntu with gcc and OpenMP (Debug, `STATIC`, 4 threads, `-Werror`) that runs the test suite. `example_multiplexer` is excluded there, because a Debug OpenMP build exceeds its 60 s timeout.

## Documentation

* Overview paper [Genericity in Evolutionary Computation Software Tools: Principles and Case Study](http://vision.gel.ulaval.ca/en/publications/Id_605/PublDetails.php) is a good introduction paper on generic EC software in general, and on Open BEAGLE in particular.
* The [Wiki](http://code.google.com/p/beagle/w/list) includes a variety a documents on the framework.
* [Open BEAGLE Reference Manual](http://beagle.gel.ulaval.ca/refmanual/current) is providing specific information on the code.

## Mailing lists

The [Open BEAGLE Users List](https://groups.google.com/forum/#!forum/openbeagle-users) is intended to announce new releases, to ask questions of the framework, and to discuss on the future developments. It is highly suggested to join it, or at least to consult it frequently, if you are interested by the framework. Moreover, if you have problems with the framework, first consult this list to see if any previous discussions can help you, then ask a question on the users list if you still cannot solve it.

The mailing list on [Yahoogroups](http://tech.groups.yahoo.com/group/openbeagle) had been replaced by the [users list on Google Groups](https://groups.google.com/forum/#!forum/openbeagle-users), and so is no more in use. However, it consists in a very complete knowledge base that you can consult.

The [Open BEAGLE Developers List](https://groups.google.com/forum/#!forum/openbeagle-developers) is intended to users interested in contributing to the framework developments. It is more technically oriented and generally has a higher traffic than the users list, with all commits and issues. It also presents the new features added to the bleeding edge version of the framework, available in the Mercurial repository. 

## Other libraries

* [DEAP](http://code.google.com/p/deap): an evolutionary computation framework in Python, for rapid prototyping and testing of ideas. Done by the same team than Open BEAGLE!
* [Puppy BEAGLE](https://github.com/chgagne/puppy): a minimalist GP library in C++, based on the Open BEAGLE architecture.
* [ECJ](http://cs.gmu.edu/~eclab/projects/ecj/): probably the most used generic EC framework in Java.
* [Evolving Objects](http://eodev.sourceforge.net/): another widely used EC framework in C++, but design with a different design philosophy.
* [GPLab](http://gplab.sourceforge.net/): for those who want to do GP in Matlab.

## Contribute

This is free software which we are proud to provide to the community. If you are using Open BEAGLE in your work or studies, and you are gaining some knowledge of it, please consider making your share for improving it. We are always open to get your contribution on the code or the documentation.

## Cite

If you are publishing scientific papers on work using Open BEAGLE please cite the following reference.

Christian Gagné and Marc Parizeau, [Genericity in Evolutionary Computation Software Tools: Principles and Case Study](http://vision.gel.ulaval.ca/en/publications/Id_605/PublDetails.php), _International Journal on Artificial Intelligence Tools_, vol. 15, num. 2, p. 173-194, 2006.

```
@article{Gagne2006,
    author    = { Christian Gagn\'e and Marc Parizeau },
    title     = { Genericity in Evolutionary Computation Software Tools:
		          Principles and Case Study },
    volume    = { 15 },
    number    = { 2 },
    pages     = { 173-194 },
    year      = { 2006 },
    journal   = { International Journal on Artificial Intelligence Tools },
}
```

## Copyright

Copyright © 1999-2015 by [Christian Gagné](http://vision.gel.ulaval.ca/~cgagne) and [Marc Parizeau](http://vision.gel.ulaval.ca/en/people/Id_17/index.php), with the contributions of many collaborators.

This library is free software; you can redistribute it and/or modify it under the terms of the version 3 of the [GNU Lesser General Public License](http://www.gnu.org/licenses/lgpl.html) as published by the Free Software Foundation.

This library is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Lesser General Public License for more details.

