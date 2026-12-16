---
title: Modules
nav_order: 10
has_children: true
---

# Modules

Open BEAGLE is split into libraries, one per module. A program links the
CMake targets of the modules it uses, and each target brings the ones it
depends on ([Building and installing](../building.md#using-the-installed-package)).
In the program, a module is set up by adding its package to the system with
`System::addPackage` ([User guide](../user-guide.md#building-a-system-for-an-evolution)).
The package registers the module's classes in the factory, sets the default
types of some concepts (genotype, initialization, crossover, mutation, and
for some modules the algorithm), and adds the packages it depends on.

| Module | CMake target | Package | Provides |
|---|---|---|---|
| [BitStr](bitstr.md) | `Beagle::BitStr` | `BitStr::Package` | Bit strings, with binary and Gray decoding, and their operators |
| [IntVec](intvec.md) | `Beagle::IntVec` | `IntVec::Package` | Integer vectors and index permutations, with permutation crossovers |
| [FltVec](fltvec.md) | `Beagle::FltVec` | `FltVec::Package` | Real-valued vectors: uniform and Gaussian initialization, blend and SBX crossovers, Gaussian mutation |
| [ES](es.md) | `Beagle::ES` | `ES::Package` | Evolution strategy on real-valued vectors with the one-fifth success rule, recombination |
| [SAES](saes.md) | `Beagle::SAES` | `SAES::Package` | Self-adaptive evolution strategy: vectors of (value, strategy parameter) pairs |
| [CMA](cma.md) | `Beagle::CMA` | `CMA::PackageCMAES` | CMA-ES on real-valued vectors |
| [EMO](emo.md) | `Beagle::EMO` | `EMO::PackageMultiObj` | Multi-objective fitness, NSGA-II and NPGA 2, Pareto front |
| [GP](gp.md) | `Beagle::GP` | `GP::PackageBase` | Tree-based genetic programming: primitives, ADFs, modules, operators |
| [STGP](stgp.md) | `Beagle::STGP` | `STGP::PackageConstrained` | Constrained (strongly typed) GP operators |
| [LinGP](lingp.md) | `Beagle::LinGP` | `LinGP::Package` | Linear GP: programs as sequences of instructions |
| [Coev](coev.md) | `Beagle::Coev` | `Coev::Package` | Co-evolution of several populations, one thread each |
| [Island](island.md) | `Beagle::Island`, `Beagle::IslandMPI` | `Island::Package`, `Island::PackageMPI` | Island model: migration between populations in threads or MPI processes |

`Beagle::Core` (foundations, population, system, evolver) and `Beagle::EC`
(generic operators, simple fitness, the default algorithms) are under every
module; the [Architecture](../architecture.md) and the
[User guide](../user-guide.md#the-operators-of-the-ec-package) describe them.
Some modules of earlier versions are not built in 4.0; see
[Not in 4.0](not-in-4.0.md).

## What the module pages give

- The classes of the module and their **factory names**, the names used in
  configuration files and milestones. They are `<Module>-<Class>`
  (`BitStr-CrossoverOnePointOp`), except in EMO, which registers bare names
  (`NSGA2Op`), and STGP, which uses `GP-` names
  (`GP-CrossoverConstrainedOp`); see
  [Factory and concepts](../architecture.md#factory-and-concepts). The full
  C++ name is registered too. The names of 4.0.0-alpha2 and earlier
  (`GA-InitBitStrOp`, for example) are still accepted, with a deprecation
  message; see [Migrating from 3.x](../migration-3x.md#classes-packages-and-the-factory).
- The **concepts** that the package sets.
- The **parameters** that the module's operators register: key, type, default
  value and the brief description that `-OBhelp` prints. The tables were
  produced by adding each package to a system, calling `registerParams` of
  each of its operators and components, and reading the register. The type is
  that of the registered object; for a few keys the type printed by `-OBhelp`
  is `Float` while the object is a `Double`. Keys registered by the EC
  operators (`ec.pop.size`, `ec.repro.prob`, ...) are not repeated.
- The **examples** in `src/Beagle-Examples` that use the module. Each is
  built in `build/bin/<name>/` with its configuration files; run it from that
  directory, as in the [Quick start](../quick-start.md). A `beagle.conf` in
  that directory is read at start-up.
- A link to the module's namespace in the [reference manual](../refman/index.html).
