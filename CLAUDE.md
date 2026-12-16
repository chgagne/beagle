# Open BEAGLE: working notes for Claude

Open BEAGLE is a C++ framework for evolutionary computation (GP, GA on bit strings / integer / real vectors, ES, CMA-ES, multi-objective). This repository is public and used by others: **pushing is publishing.**

The current effort is the **4.0 release**: C++17, no external PACC dependency, every example and configuration running, tests and CI. Work happens on `devel`; `master` holds the 2017 code and moves only at the 4.0.0 release.

## Working agreement

- **Validate design choices with the maintainer before implementing them.** Propose options with a recommendation (one round of questions), wait for the answer, then execute. Record decisions in the phase plan.
- **One topic branch and one PR into `devel` per step.** The maintainer reviews and merges. Never merge, never push, never comment on or close issues without an explicit go.
- Plans live in `docs/superpowers/plans/` (untracked, internal). The Phase 1 plan holds the 4.0 roadmap (phases 0 to 9); each later phase gets its own plan file, approved before work starts.
- Larger phases run subagent-driven (implementer + reviewer per task, final whole-branch review). Every behaviour change goes in its commit message and in the 4.0.0 entry of `3-ChangeLog.txt`.

## Where things are

- `src/Beagle/<Module>/`: one library per module, CMake target `Beagle::<Module>`. Built: Core, EC, BitStr, IntVec, FltVec, ES, SAES, CMA, EMO, GP, STGP, LinGP, Coev (std threads and a shared `Coev::Exchange` that the program adds to each population's System; all OMP modes), Island (core and in-process transport), IslandMPI (with `BEAGLE_MPI` only). **Not built:** the Island TCP/IP transport, HPC, Master, and `src/DAGS` (deferred past 4.0).
- `src/Beagle-Examples/<name>/`: examples with their `.conf` and data files. knapsack-hpc and tsp-hpc are not built.
- PACC (the former dependency, vendored in `third_party/pacc/` until Phase 6) is deleted; it stays in git history. Remaining `PACC` mentions in built code, tests and CMake comments are provenance notes. The unbuilt code (HPC, Master, the Island TCP/IP transport, `src/DAGS`, knapsack-hpc, tsp-hpc) and the HPC and Master umbrella headers still use PACC and are not ported. Coev and Island no longer do.
- `third_party/pugixml/`: pugixml 1.16, used when no system pugixml >= 1.11 is found (`BEAGLE_PUGIXML`, `cmake/BeaglePugixml.cmake`); Beagle code links `Beagle::pugixml_internal` PRIVATE and never exposes it in public headers.
- `third_party/doctest/`: unit-test framework (version and checksum in `third_party/README.md`).
- `tests/unit/`: characterization tests that pin current behaviour (random sequences, XML round trip, matrix and eigen results, shuffle order). If one breaks, that is a behaviour change: say so, never just update the literal.
- `tests/consumer/`: builds a downstream project against the installed package and as a subproject.
- Branch `legacy` and tags `v0.16.1` to `v4.0.0-alpha2`: every historical release, one commit each. Branch `wiki`: the old Google Code wiki in Markdown. `stable` is a 2012 ancestor of `devel`, not a release; leave it alone.

## Build and test

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER_LAUNCHER=ccache
cmake --build build --parallel 8
ctest --test-dir build --output-on-failure -LE slow
```

- Test labels: `unit`, `example` (each example runs 3 generations with a fixed seed; also `gp_tree_maxdepth_symbreg`, 50 generations of symbreg checked by `tests/check_max_tree_depth.cmake`: no tree deeper than `gp.tree.maxdepth`), `conf` (one test per shipped .conf, 3 generations), `result` (8 examples reach their known optimum: onemax, onemax_api, zeromin, maxfct, maxfctfloat, parity, island_maxfct, maxfctes with its default algorithm as `result_maxfctes_default`, run from an empty directory so that no beagle.conf is read; 9 tests, onemax_api has two; about 3 s), `consumer`, `slow` (the subproject consumer test, about 2 minutes). With `BEAGLE_OMP_MODE=STATIC` the `example`-labelled `omp_repeat_maxfct`, `omp_repeat_spambase` (two 4-thread runs with one seed, same milestone and log), `omp_restart_maxfct` (restart equals uninterrupted run), `omp_restart_threads_maxfct` (a 4-thread milestone restarted with `ec.omp.threads=2` stops with a message) and `omp_onethread_onemax` (1 thread equals the OMP NONE digest in `tests/data/omp/`) also run; all use `tests/check_omp_seeding.cmake`. CI runs every test but `result` and `slow` everywhere (`-LE 'slow|result'`, so an unlabelled test still runs) except the OpenMP job, which runs `result` too (`-LE slow`), and `result|slow` on ubuntu gcc.
- `beagle_add_example()` registers `conf_<name>_<stem>` for each .conf in DATA; `CONF_ARGS "<stem>:<arg>"` appends an argument to one of them (the two hill-climbing confs bound `ec.term.maxevals`). `NO_CONF_TESTS` skips those generic tests for an example that runs several configurations at once: the Coev examples (`coev_symbreg`, `ipd`) and `island_maxfct` register their own `example_<name>` (3 generations), `example_<name>_repeat` (two runs compared; OMP NONE and STATIC, not DYNAMIC, whose work order is not reproducible) and `example_<name>_restart` (milestones at generation 2, restart both populations). Their confs fix `ec.rand.seed`; do not pass `-OBec.rand.seed`. `island_maxfct` (three islands in a ring, threads on `Island::LocalNetwork`) registers `example_island_maxfct`, `_repeat` (OMP NONE and STATIC), `_async` (completion only), `_fail` (the failing island aborts the others; checked by `tests/check_island_fail.cmake`), `_restart` and `result_island_maxfct` (registered by hand: the three confs carry their own seeds); with `BEAGLE_MPI`, also `example_island_maxfct_mpi`, `_mpi_fail`, `_mpi_early`, `_mpi_repeat`, `_mpi_local`. Island library tests: `unit_island_local`, the Island cases of `unit`, and `unit_island_mpi`, `unit_island_mpi_noinit`.
- Options: `BEAGLE_BUILD_EXAMPLES`, `BEAGLE_BUILD_TESTS`, `BEAGLE_INSTALL` (all default ON when top-level), `BEAGLE_OMP_MODE` = NONE | STATIC | DYNAMIC, `BEAGLE_PUGIXML` = AUTO | SYSTEM | VENDORED, `BEAGLE_EIGEN` = AUTO | SYSTEM | FETCH (Eigen 5.x, `cmake/BeagleEigen.cmake`; AUTO falls back to downloading the pinned release, URL and SHA-256 in `third_party/README.md`; Beagle-Core links `Eigen3::Eigen` PUBLIC, and a fetched Eigen is installed into Beagle's prefix when `BEAGLE_INSTALL` is ON; with it OFF, the archive is only unpacked and `Eigen3::Eigen` is an imported target on its headers), `BEAGLE_USE_ZLIB`, `BEAGLE_FULL_DEBUG`, `BUILD_SHARED_LIBS`, `BEAGLE_BUILD_DOCS` (default OFF; target `beagle_doc`, needs Doxygen), `BEAGLE_VERSION_SUFFIX` (cache string, default `-dev` on devel, set by the release-tag commits; appended to the version in `BEAGLE_VERSION`, logs, milestones and the Doxygen number, not in the package version file, which stays numeric), `BEAGLE_MPI` (default OFF; ON does `find_package(MPI REQUIRED COMPONENTS CXX)` and builds `Beagle::IslandMPI`, the MPI island transport, a separate library so that `Beagle::Island` never depends on MPI; it adds the `-mpi` mode of `island_maxfct` and the tests `example_island_maxfct_mpi*`, `unit_island_mpi`, `unit_island_mpi_noinit`, run with `mpiexec -n 3`; the package config exports `Beagle::IslandMPI` in its own export set and does `find_dependency(MPI)` and imports it only when a consumer asks for the `IslandMPI` component).
- Run an example by hand from its directory in the build tree: `./onemax -OBconf=onemax-generational.conf -OBec.term.maxgen=3 -OBec.rand.seed=1`. Configuration files load with `-OBconf=<file>` (there is no `-c` option).
- Check with both compilers before calling something done: Apple clang and GCC (Homebrew `g++-16`, which also has OpenMP).
- A Debug build turns many crashes into clear `AssertException` messages with a stack (null `Pointer` dereferences in particular). Use it first when an example segfaults.

## Constraints

- C++17, no compiler extensions. CMake: `cmake_minimum_required(VERSION 3.16...3.31)`; use nothing newer than 3.16 without a guard. Target-based CMake only: no `include_directories`, `add_definitions` or global flags.
- Platforms: Linux and macOS. Native Windows (MSVC, MinGW, MSYS2, clang-cl) is deliberately unsupported, and the configure stops with a message pointing to WSL. Remove Win32/MSVC code paths when a phase touches them; never add new ones.
- No network access at configure time; dependencies are vendored or found with `find_package` (the one exception: `BEAGLE_EIGEN=AUTO`/`FETCH` downloads the pinned Eigen 5, approved 2026-12-11).
- Source changes stay minimal and on purpose. List each changed source file in the commit message.
- Keep the intrusive `Object` / `Pointer` design (Phase 3 makes the reference count atomic); don't switch to `std::shared_ptr`.

## CI

- `.github/workflows/ci.yml`: `clang-format` (`scripts/format.sh --check` with the PyPI `clang-format==23.1.5`; keep it in step with `REQUIRED_MAJOR` in the script), Ubuntu gcc (with `-DBEAGLE_PUGIXML=VENDORED`, so that the vendored path stays covered even if a runner image ships pugixml) / clang / gcc shared libs, macOS AppleClang, Ubuntu with CMake pinned to 3.16 (asserts its own version), Ubuntu gcc with a system pugixml (`libpugixml-dev`, `-DBEAGLE_PUGIXML=SYSTEM`; the other jobs use AUTO, which is vendored on the runners), Ubuntu gcc OpenMP (Debug, `BEAGLE_OMP_MODE=STATIC`, `OMP_NUM_THREADS=4`, `-DBEAGLE_WERROR=ON`, `ctest -LE slow -E multiplexer --repeat until-fail:2`; the multiplexer tests are excluded because a Debug OpenMP build exceeds their timeouts on the runners; the result tests run, since one seed fixes every thread). Ubuntu gcc MPI (`libopenmpi-dev openmpi-bin`, `-DBEAGLE_MPI=ON -DBEAGLE_WERROR=ON`, `ctest -LE 'slow|result'`; Open MPI environment variables allow running as root under `act`, oversubscription and no single-copy transfers in containers).
- Eigen: the macOS job installs Homebrew `eigen` and configures with `-DBEAGLE_EIGEN=SYSTEM`. The Ubuntu jobs keep `BEAGLE_EIGEN=AUTO`, which downloads the pinned Eigen at configure time (Ubuntu 24.04 ships Eigen 3.4, which is not accepted). The CMake 3.16 job therefore also exercises `FetchContent_MakeAvailable` on the minimum CMake.
- **Always bound build parallelism in CI** (`--parallel 4`). An unbounded `make -j` exhausted the runners' memory on the first run ("The runner has received a shutdown signal").
- Linux jobs can be run locally with `act` (needs a running Docker; the slim `act` images lack cmake/clang, so use an image with `cmake g++ clang zlib1g-dev` added). `act` does not reproduce runner memory limits.
- `actionlint .github/workflows/ci.yml` after every workflow edit.

## Style

- C++ layout: `scripts/format.sh` (clang-format 23 with the repository's `.clang-format`: tabs, Beagle brace placement, aligned declarations, spaces around binary operators, no column limit, comments and include order untouched). Run it before committing; the CI job `clang-format` runs `scripts/format.sh --check`. Unbuilt code and `third_party/` are out of its scope. The one-time reformat commit is listed in `.git-blame-ignore-revs` (`git config blame.ignoreRevsFile .git-blame-ignore-revs`).
- Commit messages: short imperative subject, body explaining why, list of changed sources when relevant.
- Docs, ChangeLog, PR text: plain and factual, no em dashes, no marketing tone, no claim that the branch doesn't back up (for example, don't say an issue is fixed until the CI job that exercises it has passed).
