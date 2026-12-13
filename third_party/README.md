# Third-party code

## PACC 1.4.1 (`pacc/`)

- Source: https://storage.googleapis.com/google-code-archive-downloads/v2/code.google.com/beagle/pacc-1.4.1-Source.tar.gz
- Copied: `pacc-1.4.1-Source/src/PACC/**` to `pacc/PACC/`; `2-License.txt` to `pacc/LICENSE.txt`.
  The embedded `.hg/` directory and `.DS_Store` files were not copied.
- Status: temporary internal static library (`Beagle::pacc`); removed piece by piece in later phases.
- Deleted in 4.0 (Phase 4): Threading, Socket, SVG, `Util/{Randomizer,MTRand,RandomPermutation,Date,Timer,SignalHandler}`
  and `Math/QRandSequencer`. Beagle now has its own Randomizer, QuasiRandom and Timer, uses strftime in the loggers in place of Date, and uses the
  standard library for threads. The old Socket code stays in git history; Island (Phase 8) decides its networking later.
- Deleted in 4.0 (Phase 5): `XML/` (Document, Node, Iterator, Finder, Streamer, Attribute) and `XML.hpp`, replaced by
  `Beagle::XML` (`src/Beagle/Core/XML*.{hpp,cpp}`) on pugixml. The XML trees PACC built from the reference inputs
  are recorded under `tests/data/xml-expected/`.
- Remaining until Phase 6 (Eigen 5), and why: `Math/` (Matrix, Vector), used by Beagle::Core, and the two utilities
  it needs, `Util/Assert.hpp` and `Util/StringFunc.hpp`. `Util/Tokenizer.*` stays too: `Matrix::parse` uses it, and
  Beagle's own command-line tokenizer (`Beagle/Core/CommandLineTokenizer.hpp`) does not replace that use.

Local modifications:

1. `register` storage-class keyword removed (ill-formed in C++17, a hard error in clang):
   `PACC/Util/Tokenizer.cpp` (2 declarations). Nothing else changed on those lines.
   (The same edit in `MTRand.hpp` and `Timer.cpp` went with those files.)
2. (The `PACC::randomShuffle` helper, which replaced `std::random_shuffle`, went with `PACC/Util/Randomizer.hpp`.)
3. `PACC/Math/Matrix.hpp`: `Matrix(const Matrix&) = default;` declared explicitly (the user-defined
   `operator=` already was), so that the implicit copy constructor no longer triggers `-Wdeprecated-copy`
   at call sites. Same behaviour.
4. PACC's own `CMakeLists.txt` and `CMakeMacros/` are not used. `pacc/CMakeLists.txt` is new and
   generates `PACC/config.hpp` from `PACC/config.hpp.in` into the build directory.
5. `PACC/Math/Matrix.{hpp,cpp}` and `PACC/Math/Vector.{hpp,cpp}`: the XML members are removed (Open BEAGLE
   4.0, Phase 5): `Matrix::read`, `Matrix::write`, `Matrix::throwError`, `Vector::read`, `Vector::write`, and
   the free `operator<<(ostream&, ...)` and `operator>>(XML::Document&, ...)` of both classes. `Beagle::Matrix`
   reads the same markup and writes it with `writeElement()`, through `Beagle::XML`. `Matrix::parse` now throws
   its `std::runtime_error` with the parsed string appended instead of building an `XML::Node`, and
   `Matrix.cpp` includes `PACC/Util/Tokenizer.hpp`, which it used to get through the XML headers. PACC Math no
   longer includes any PACC XML header; the XML directory itself was deleted afterwards.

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

## Fetched dependencies

Not vendored: downloaded at configure time, and only when needed.

### Eigen 5.0.1

- Source: release 5.0.1 of https://gitlab.com/libeigen/eigen (latest 5.x release on 2026-12-13), archive
  https://gitlab.com/libeigen/eigen/-/archive/5.0.1/eigen-5.0.1.tar.bz2,
  SHA-256 `e4de6b08f33fd8b8985d2f204381408c660bffa6170ac65b68ae1bd3cd575c0a`
  (`URL_HASH` in `cmake/BeagleEigen.cmake`; update the version, URL and hash together).
- Used when no system Eigen 5.0 or later is found (`BEAGLE_EIGEN=AUTO`) or with `-DBEAGLE_EIGEN=FETCH`. This is the
  only network access of a configure, and only in that fallback. Eigen 3.x (Ubuntu 24.04) is not accepted.
- Added with `FetchContent_MakeAvailable` as a subproject, with its tests, docs, BLAS/LAPACK, demos and pkg-config
  file off. Eigen's own install rules put its headers and CMake package in the same prefix as Open BEAGLE's, so
  an installed Open BEAGLE finds it with `find_dependency(Eigen3 5.0)`.
- Its `CMakeLists.txt` sets policy CMP0146 to OLD, which CMake 3.27 and later report as a deprecation warning at
  configure time (for project developers; harmless).
