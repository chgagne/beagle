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
* Parallel evaluation, selection and variation with OpenMP, reproducible with a fixed seed and thread count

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
* Linear GP (`Beagle::LinGP`: programs as sequences of instructions; example `lingp_symbreg`)
* Co-evolution support based on multi-threading (`Beagle::Coev`: one `std::thread` per population, sharing a `Coev::Exchange`; examples `coev_symbreg` and `ipd`)
* Island model (`Beagle::Island`: islands as threads of one program with an in-process transport, synchronous migration by default; an MPI transport, `Beagle::IslandMPI`, with the option `BEAGLE_MPI`; example `island_maxfct`)
* Many examples for the various algorithms

## Download

**Releases.** Historical releases, from 0.16.1 to 4.0.0-alpha2, are listed at [github.com/chgagne/beagle/releases](https://github.com/chgagne/beagle/releases). Their sources are on the branch `legacy`, with one tag per release.

**Development version.** The version 4.0.0-dev is on the branch `devel`.

## Building

Building requires [CMake](https://cmake.org) 3.16 or later, a C++17 compiler (GCC, Clang, AppleClang) and [Eigen](https://eigen.tuxfamily.org) 5.x, which CMake downloads at configure time if no system Eigen 5 is found. Supported platforms: Linux and macOS; on Windows, use WSL.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure -LE slow
```

The [building page](https://christiangagne.net/beagle/building.html) ([source](docs/building.md)) lists the options (OpenMP, MPI, pugixml, Eigen, shared libraries), the test labels, how to install, and how a downstream project uses the installed package with `find_package(OpenBEAGLE 4)`. Upgrading from an earlier version? See [Migrating from 3.x](https://christiangagne.net/beagle/migration-3x.html) ([source](docs/migration-3x.md)).

To run an example, go to its directory in the build tree and load a configuration file with `-OBconf`; any parameter can be set with `-OB<key>=<value>`:

```
cd build/bin/onemax
./onemax -OBconf=onemax-generational.conf -OBec.term.maxgen=50 -OBec.rand.seed=1
```

## Documentation

The documentation is at [christiangagne.net/beagle](https://christiangagne.net/beagle/). Its pages are the Markdown files in [`docs/`](docs/):

* [Building and installing](https://christiangagne.net/beagle/building.html) ([source](docs/building.md))
* [Quick start](https://christiangagne.net/beagle/quick-start.html) ([source](docs/quick-start.md)): running an example, parameters, logs, milestones and restart
* [API example](https://christiangagne.net/beagle/api-example.html) ([source](docs/api-example.md)): a run set up entirely in C++ code (example `onemax_api`)
* [Migrating from 3.x](https://christiangagne.net/beagle/migration-3x.html) ([source](docs/migration-3x.md))
* [Naming convention](https://christiangagne.net/beagle/naming-convention.html) ([source](docs/naming-convention.md))
* [Reference manual](https://christiangagne.net/beagle/refman/index.html), generated from the headers by Doxygen (`-DBEAGLE_BUILD_DOCS=ON`, target `beagle_doc`)

The paper [Genericity in Evolutionary Computation Software Tools: Principles and Case Study](https://doi.org/10.1142/S021821300600262X) is an introduction to generic EC software in general, and to Open BEAGLE in particular.

The former wiki, written for versions 3.x and 4.0.0-alpha, is kept on the branch [`wiki`](https://github.com/chgagne/beagle/tree/wiki), and the 3.0.0 user manual is attached to the [3.0.0 release](https://github.com/chgagne/beagle/releases/tag/v3.0.0).

## Mailing lists

The [Open BEAGLE Users List](https://groups.google.com/forum/#!forum/openbeagle-users) is intended to announce new releases, to ask questions of the framework, and to discuss on the future developments. It is highly suggested to join it, or at least to consult it frequently, if you are interested by the framework. Moreover, if you have problems with the framework, first consult this list to see if any previous discussions can help you, then ask a question on the users list if you still cannot solve it.

The [Open BEAGLE Developers List](https://groups.google.com/forum/#!forum/openbeagle-developers) is intended to users interested in contributing to the framework developments. It is more technically oriented than the users list. 

## Other libraries

* [DEAP](https://github.com/DEAP/deap): an evolutionary computation framework in Python, for rapid prototyping and testing of ideas. Done by the same team than Open BEAGLE!
* [Puppy BEAGLE](https://github.com/chgagne/puppy): a minimalist GP library in C++, based on the Open BEAGLE architecture.
* [ECJ](https://github.com/GMUEClab/ecj): probably the most used generic EC framework in Java.
* [Evolving Objects](http://eodev.sourceforge.net/): another widely used EC framework in C++, but design with a different design philosophy.
* [GPLab](http://gplab.sourceforge.net/): for those who want to do GP in Matlab.

## Contribute

This is free software which we are proud to provide to the community. If you are using Open BEAGLE in your work or studies, and you are gaining some knowledge of it, please consider making your share for improving it. We are always open to get your contribution on the code or the documentation.

## Cite

If you are publishing scientific papers on work using Open BEAGLE please cite the following reference.

Christian Gagné and Marc Parizeau, [Genericity in Evolutionary Computation Software Tools: Principles and Case Study](https://doi.org/10.1142/S021821300600262X), _International Journal on Artificial Intelligence Tools_, vol. 15, num. 2, p. 173-194, 2006.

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

Copyright © 1999-2015 by [Christian Gagné](https://christiangagne.net) and Marc Parizeau, with the contributions of many collaborators.

This library is free software; you can redistribute it and/or modify it under the terms of the version 3 of the [GNU Lesser General Public License](http://www.gnu.org/licenses/lgpl.html) as published by the Free Software Foundation.

This library is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Lesser General Public License for more details.

