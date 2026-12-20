---
title: Home
nav_order: 1
---

# Open BEAGLE

Open BEAGLE is a C++ framework for evolutionary computation (EC). It supports
tree-based genetic programming; genetic algorithms on bit strings, integer
vectors and real-valued vectors; evolution strategies, including CMA-ES; and
multi-objective optimization. Its architecture is object oriented: abstractions
are loosely coupled objects, built from a factory and configured at run time,
so that an algorithm can be changed or extended by reusing existing parts.

Version 4 is written in C++17 and built with CMake on Linux and macOS. It no
longer depends on PACC; it uses Eigen 5 for linear algebra and pugixml for XML.
It runs in parallel with OpenMP, which is on by default when the compiler
supports it (see [Building](building.md)).
The source is on GitHub:
[github.com/chgagne/beagle](https://github.com/chgagne/beagle).

## Features

General features:

- Object oriented architecture, with reference-counted smart pointers
- Abstract factory, to allocate objects of any type at run time by name
- Parameters and algorithms configurable by XML files and on the command line
- Logging in XML
- Milestones (checkpoints) to restart a run and analyse its results
- Populations made of several demes, with migration between them
- Hall of fame of the best individuals, for the whole population and each deme
- Population seeding from a file
- Parallel evaluation, selection and variation with OpenMP, reproducible with a
  fixed seed and thread count

Representations and algorithms, one library per module:

- Bit strings, with binary and Gray-coded decoders (`Beagle::BitStr`)
- Integer vectors, including index permutations (`Beagle::IntVec`)
- Real-valued vectors (`Beagle::FltVec`), the (1+1)-ES one-fifth rule
  (`Beagle::ES`), the anisotropic self-adaptive evolution strategy
  (`Beagle::SAES`) and CMA-ES (`Beagle::CMA`)
- Multi-objective optimization, including NSGA-II (`Beagle::EMO`)
- Tree-based genetic programming with automatically defined functions
  (`Beagle::GP`), constrained and strongly-typed GP (`Beagle::STGP`), linear GP
  (`Beagle::LinGP`)
- Co-evolution, one thread per population (`Beagle::Coev`)
- Island model, with islands as threads of one program or, with the
  `BEAGLE_MPI` option, as MPI processes (`Beagle::Island`, `Beagle::IslandMPI`)
- Examples for each of these, in `src/Beagle-Examples`

## Documentation

- [Building and installing](building.md): requirements, build options, OpenMP,
  MPI, installing and using the installed package.
- [Quick start](quick-start.md): running an example with a configuration file,
  parameters, logs, milestones and restart.
- [API example](api-example.md): a run set up entirely in C++ code.
- [User guide](user-guide.md): the rules for application classes, setting up
  a run, parameters, custom algorithms and operators.
- [Architecture](architecture.md): the classes of the framework and how they
  work together.
- [File formats](file-formats.md): configuration files, logs, milestones and
  individual files.
- [Tutorials](tutorials/index.md): a genetic algorithm (onemax) and genetic
  programming (symbreg), step by step.
- [Modules](modules/index.md): one page per module (bit strings, integer and
  real-valued vectors, evolution strategies, CMA-ES, multi-objective, GP,
  co-evolution, island model), with their operators and parameters.
- [Migrating from 3.x](migration-3x.md): what to change in programs and
  configuration files written for earlier versions.
- [Naming convention](naming-convention.md): the C++ naming rules of the code.
- [Reference manual](refman/index.html): the classes and methods, generated
  from the headers by Doxygen.

## Questions, reports and announcements

Everything happens on GitHub:

- [Discussions](https://github.com/chgagne/beagle/discussions): questions
  (Q&A), ideas, and release announcements. Search them before asking.
- [Issues](https://github.com/chgagne/beagle/issues): bugs and build problems,
  with the version, the platform and the commands that show the problem.
- [Releases](https://github.com/chgagne/beagle/releases): to hear about new
  versions, watch the repository with *Custom > Releases*.

## How to cite

If you publish work that uses Open BEAGLE, please cite:

Christian Gagné and Marc Parizeau,
[Genericity in Evolutionary Computation Software Tools: Principles and Case Study](https://doi.org/10.1142/S021821300600262X),
_International Journal on Artificial Intelligence Tools_, vol. 15, no. 2,
p. 173-194, 2006.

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

## License

Open BEAGLE is free software; you can redistribute it and/or modify it under
the terms of version 3 of the GNU Lesser General Public License as published
by the Free Software Foundation (file
[`2-License.txt`](https://github.com/chgagne/beagle/blob/devel/2-License.txt)).
It is distributed in the hope that it will be useful, but without any warranty;
without even the implied warranty of merchantability or fitness for a
particular purpose.

Copyright by [Christian Gagné](https://christiangagne.net) and Marc Parizeau,
with the contributions of many collaborators.

## History

Open BEAGLE has been developed since 1999 at Université Laval.

- Every release, from 0.16.1 to 4.0.0, is on the
  [releases page](https://github.com/chgagne/beagle/releases), with its source
  archive; the sources up to 4.0.0-alpha2 are also on the branch `legacy`, one
  tag per release.
  Some releases carry their manuals: 3.0.0 has the user manual
  (`beagle-manual-3.0.0-r1.pdf`), a compilation how-to and its reference manual
  in HTML.
- The former wiki of the project (Google Code) is kept as Markdown on the
  [`wiki` branch](https://github.com/chgagne/beagle/tree/wiki). It describes
  the 3.x and 4.0.0-alpha versions.
- [Puppy BEAGLE](https://github.com/chgagne/puppy) is a minimalist GP library
  in C++, based on the Open BEAGLE architecture.
