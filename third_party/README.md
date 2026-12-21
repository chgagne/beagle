# Third-party code

## PACC 1.4.1 (deleted)

PACC was vendored in `third_party/pacc/` as a temporary internal static library and is deleted in 4.0 (Phase 6).
Source was https://storage.googleapis.com/google-code-archive-downloads/v2/code.google.com/beagle/pacc-1.4.1-Source.tar.gz;
the last tree is in git history (the commit before "Delete PACC"). What replaced it:

- Phase 4: Randomizer, QuasiRandom and Timer (Beagle's own), strftime in the loggers, standard threads.
- Phase 5: `XML/`, replaced by `Beagle::XML` on pugixml (the XML trees PACC built from the reference inputs are
  recorded under `tests/data/xml-expected/`).
- Phase 6: `Math/` (Matrix, Vector) on Eigen 5, and `Util/{Assert,StringFunc,Tokenizer}`, which only Math used
  (Matrix parsing now lives in `Beagle/Core/Matrix.cpp`).

- Phase 8: Island core, in-process transport and MPI transport (`Beagle::Island`, `Beagle::IslandMPI`).

Not ported, and still referencing PACC in their sources: the unbuilt modules `src/Beagle/{HPC,Master}`
with their umbrella headers, the Island TCP/IP transport files (`CommunicationsTCPIP*`, `PackageTCPIP`),
`src/DAGS`, and the examples knapsack-hpc and tsp-hpc. HPC, Master, DAGS and the TCP/IP transport are
deferred past 4.0.
Coev was ported in Phase 7 (std threads, no PACC). Comments in built code and tests that cite PACC
(for example "as PACC did") are provenance notes about behaviour kept for compatibility.

## doctest 2.5.3 (`doctest/`)

- Source: release v2.5.3 of https://github.com/doctest/doctest (latest release on 2026-12-11).
- `doctest/doctest.h`: https://raw.githubusercontent.com/doctest/doctest/v2.5.3/doctest/doctest.h
  (single header), SHA-256 `cfd518a3ef90f67e1f3ba514df23fb3627437de1a2feeba78cf5062a40021421`.
- `doctest/LICENSE.txt`: https://raw.githubusercontent.com/doctest/doctest/v2.5.3/LICENSE.txt
  (MIT), SHA-256 `0fe0b331fa1513dcce8604ff1fa925f32d1cea17d8aeb1c2471fad40d291adc5`.
- Downloaded once at development time; configuring the build never touches the network.
- Status: used only by `tests/unit` (`beagle_unit_tests`). No local modifications.

## pugixml 1.16 (`pugixml/`)

- Source: release v1.16 of https://github.com/zeux/pugixml (latest release on 2026-12-12), tarball
  https://github.com/zeux/pugixml/releases/download/v1.16/pugixml-1.16.tar.gz,
  SHA-256 `4cee1ca4aad395170f4c7a07824f3bdd41f28316c6e1e1090a1425b278ec0b4b` (matches the digest GitHub lists).
- Copied from the tarball, with their SHA-256:
  - `pugixml/pugixml.hpp` (`src/pugixml.hpp`): `0b7c94701df3d50981ffafe57f177c77b940e347c6e5d01073e4161f61299212`
  - `pugixml/pugiconfig.hpp` (`src/pugiconfig.hpp`): `e6c51fbc9a765608bd214ea47d229d3bbd6b650036cdffc94b96b498c202495c`
  - `pugixml/pugixml.cpp` (`src/pugixml.cpp`): `bd94cd9ec6ac67c0723422640bb243eab4a7c2d9fd5584dab77305a50fa31ef4`
  - `pugixml/LICENSE.md` (MIT): `90974fbb120e966b452654eaae3ba6ee55f3647db3b28918a7649733ee99da97`
- Downloaded once at development time; configuring the build never touches the network.
- Status: used only when no system pugixml (1.11 or later) is found, or with `-DBEAGLE_PUGIXML=VENDORED`
  (`cmake/BeaglePugixml.cmake`). Built as the internal static library `beagle_pugixml_internal`, without the
  project's warning flags. No local modifications.

## gzstream 1.5 (`src/gzstream.h`)

- Source: gzstream by Deepak Bandyopadhyay and Lutz Kettner (LGPL 2.1 or later), revision 1.5 of 2002-04-26,
  with Matthew Walker's fix for a missing file (see the header comment). It lives in `src/`, not here, and is
  used for compressed milestones when `BEAGLE_USE_ZLIB` is ON.
- Local modification (4.1.0): `gzstreambuf::underflow()` moves the putback characters with `memmove` instead
  of `memcpy`; the two ranges can overlap, which AddressSanitizer reports (`memcpy-param-overlap`) when a
  compressed milestone is read back.

## Fetched dependencies

Not vendored: downloaded at configure time, and only when needed.

### Eigen 5.0.1

- Source: release 5.0.1 of https://gitlab.com/libeigen/eigen (latest 5.x release on 2026-12-13), archive
  https://gitlab.com/libeigen/eigen/-/archive/5.0.1/eigen-5.0.1.tar.bz2,
  SHA-256 `e4de6b08f33fd8b8985d2f204381408c660bffa6170ac65b68ae1bd3cd575c0a`
  (`URL_HASH` in `cmake/BeagleEigen.cmake`; update the version, URL and hash together).
- Used when no system Eigen 5.x is found (`BEAGLE_EIGEN=AUTO`) or with `-DBEAGLE_EIGEN=FETCH`. This is the
  only network access of a configure, and only in that fallback. Eigen 3.x (Ubuntu 24.04) is not accepted.
- With `BEAGLE_INSTALL=ON` (the default for a top-level build): added with `FetchContent_MakeAvailable` as a
  subproject, with its tests, docs, BLAS/LAPACK, demos and pkg-config file off. Eigen's own install rules put its
  headers and CMake package in the same prefix as Open BEAGLE's, so an installed Open BEAGLE finds it with
  `find_dependency(Eigen3 5)`.
- With `BEAGLE_INSTALL=OFF` (the default when Open BEAGLE is a subproject): only downloaded and unpacked; Eigen's
  `CMakeLists.txt` does not run, so nothing of Eigen is added to the enclosing project's install.
  `Eigen3::Eigen` is then an imported interface target on the unpacked headers.
- In the `BEAGLE_INSTALL=ON` case, its `CMakeLists.txt` sets policy CMP0146 to OLD, which CMake 3.27 and later
  report as a deprecation warning at configure time (for project developers; harmless).
