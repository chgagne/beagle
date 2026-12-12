# Third-party code

## PACC 1.4.1 (`pacc/`)

- Source: https://storage.googleapis.com/google-code-archive-downloads/v2/code.google.com/beagle/pacc-1.4.1-Source.tar.gz
- Copied: `pacc-1.4.1-Source/src/PACC/**` to `pacc/PACC/`; `2-License.txt` to `pacc/LICENSE.txt`.
  The embedded `.hg/` directory and `.DS_Store` files were not copied.
- Status: temporary internal static library (`Beagle::pacc`); removed piece by piece in later phases.

Local modifications:

1. `register` storage-class keyword removed (ill-formed in C++17, a hard error in clang):
   `PACC/Util/MTRand.hpp` (22 declarations), `PACC/Util/Timer.cpp` (3) and
   `PACC/Util/Tokenizer.cpp` (2). Nothing else changed on those lines.
2. `std::random_shuffle` (removed from libc++ in C++17) replaced by a new `PACC::randomShuffle` helper
   (same algorithm as libstdc++) added to `PACC/Util/Randomizer.hpp`; used by
   `PACC/Util/RandomPermutation.hpp` and `PACC/Math/QRandSequencer.cpp`.
3. `PACC/Math/Matrix.hpp`: `Matrix(const Matrix&) = default;` declared explicitly (the user-defined
   `operator=` already was), so that the implicit copy constructor no longer triggers `-Wdeprecated-copy`
   at call sites. Same behaviour.
4. PACC's own `CMakeLists.txt` and `CMakeMacros/` are not used. `pacc/CMakeLists.txt` is new and
   generates `PACC/config.hpp` from `PACC/config.hpp.in` into the build directory.

## doctest 2.5.3 (`doctest/`)

- Source: release v2.5.3 of https://github.com/doctest/doctest (latest release on 2026-12-11).
- `doctest/doctest.h`: https://raw.githubusercontent.com/doctest/doctest/v2.5.3/doctest/doctest.h
  (single header), SHA-256 `cfd518a3ef90f67e1f3ba514df23fb3627437de1a2feeba78cf5062a40021421`.
- `doctest/LICENSE.txt`: https://raw.githubusercontent.com/doctest/doctest/v2.5.3/LICENSE.txt
  (MIT), SHA-256 `0fe0b331fa1513dcce8604ff1fa925f32d1cea17d8aeb1c2471fad40d291adc5`.
- Downloaded once at development time; configuring the build never touches the network.
- Status: used only by `tests/unit` (`beagle_unit_tests`). No local modifications.
