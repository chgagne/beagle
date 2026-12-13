# Third-party code

## PACC 1.4.1 (`pacc/`)

- Source: https://storage.googleapis.com/google-code-archive-downloads/v2/code.google.com/beagle/pacc-1.4.1-Source.tar.gz
- Copied: `pacc-1.4.1-Source/src/PACC/**` to `pacc/PACC/`; `2-License.txt` to `pacc/LICENSE.txt`.
  The embedded `.hg/` directory and `.DS_Store` files were not copied.
- Status: temporary internal static library (`Beagle::pacc`); removed piece by piece in later phases.
- Deleted in 4.0 (Phase 4): Threading, Socket, SVG, `Util/{Randomizer,MTRand,RandomPermutation,Date,Timer,SignalHandler}`
  and `Math/QRandSequencer`. Beagle now has its own Randomizer, QuasiRandom and Timer, uses strftime in the loggers in place of Date, and uses the
  standard library for threads. The old Socket code stays in git history; Island (Phase 8) decides its networking later.
- Remaining, and why:
  - `XML/`: used by Beagle::Core for configuration and result files until Phase 5 (pugixml).
  - `Math/` (Matrix, Vector): used by Beagle::Core until Phase 6 (Eigen 5).
  - `Util/Assert.hpp`, `Util/StringFunc.hpp`, `Util/Tokenizer.*`: still included by PACC XML and Math, so they go with them.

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

## doctest 2.5.3 (`doctest/`)

- Source: release v2.5.3 of https://github.com/doctest/doctest (latest release on 2026-12-11).
- `doctest/doctest.h`: https://raw.githubusercontent.com/doctest/doctest/v2.5.3/doctest/doctest.h
  (single header), SHA-256 `cfd518a3ef90f67e1f3ba514df23fb3627437de1a2feeba78cf5062a40021421`.
- `doctest/LICENSE.txt`: https://raw.githubusercontent.com/doctest/doctest/v2.5.3/LICENSE.txt
  (MIT), SHA-256 `0fe0b331fa1513dcce8604ff1fa925f32d1cea17d8aeb1c2471fad40d291adc5`.
- Downloaded once at development time; configuring the build never touches the network.
- Status: used only by `tests/unit` (`beagle_unit_tests`). No local modifications.
