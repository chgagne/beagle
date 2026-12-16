---
title: Not in 4.0
parent: Modules
nav_order: 13
---

# Modules not in 4.0

The following parts of earlier versions are not built, installed or
documented in 4.0. Their sources stay in the repository; they still
use PACC, the library that 4.0 no longer depends on
([Architecture](../architecture.md#what-replaced-pacc)), and porting them is
deferred past 4.0. Their configuration-file names, such as `HPC-*` and
`SwitchTypeOp`, have no replacement.

| Part | Sources | What it was |
|---|---|---|
| HPC | `src/Beagle/HPC`, `src/Beagle/HPC.hpp` | Distribution of an evolution over MPI processes: a supervisor, evolvers and evaluators, with operators that send and receive demes, individuals and fitnesses (`SendDemeToSupervisorOp`, `DistributeDemeToEvaluatorsOp`, ...) and `MPICommunication`. The examples `knapsack-hpc` and `tsp-hpc` used it; they are not built either. |
| Master | `src/Beagle/Master`, `src/Beagle/Master.hpp` | Master-slave distribution over TCP/IP: evaluations sent to client processes ("crunchers") through the DAGS scheduler (`DistribEvalOp`, `EvalClient`, `EvolClient`). |
| DAGS | `src/DAGS` | The scheduler and client library used by Master. |
| Island TCP/IP transport | `src/Beagle/Island/CommunicationsTCPIP*`, `src/Beagle/Island/PackageTCPIP*` | A transport of the island model over sockets. The island model itself is built, with an in-process and an MPI transport ([Island](island.md)). |

The [ChangeLog](https://github.com/chgagne/beagle/blob/devel/3-ChangeLog.txt)
entry "Upgrading from the 2009-2017 build" lists these changes. The 3.x
manuals on the [releases page](https://github.com/chgagne/beagle/releases)
and the [`wiki` branch](https://github.com/chgagne/beagle/tree/wiki) describe
the earlier versions.

## Puppy

BEAGLE Puppy, a small C++ library for tree-based GP built on the Open BEAGLE
design (sub-tree crossover, standard and swap-point mutation, tournament and
roulette selection, ephemeral constants), had a page on the Open BEAGLE wiki.
It is a separate project:
[github.com/chgagne/puppy](https://github.com/chgagne/puppy).
