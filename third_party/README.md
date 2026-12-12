# Third-party code

## PACC 1.4.1 (`pacc/`)

- Source: https://storage.googleapis.com/google-code-archive-downloads/v2/code.google.com/beagle/pacc-1.4.1-Source.tar.gz
- Copied: `pacc-1.4.1-Source/src/PACC/**` to `pacc/PACC/`; `2-License.txt` to `pacc/LICENSE.txt`.
  The embedded `.hg/` directory and `.DS_Store` files were not copied.
- Status: temporary internal static library (`Beagle::pacc`); removed piece by piece in later phases.

Local modifications:

1. `register` storage-class keyword removed (ill-formed in C++17, a hard error in clang):
   `PACC/Util/MTRand.hpp` (21 declarations; the brief expected 13), `PACC/Util/Timer.cpp` (3) and
   `PACC/Util/Tokenizer.cpp` (2). Nothing else changed on those lines.
2. `std::random_shuffle` (removed from libc++ in C++17) replaced by a new `PACC::randomShuffle` helper
   (same algorithm as libstdc++) added to `PACC/Util/Randomizer.hpp`; used by
   `PACC/Util/RandomPermutation.hpp` and `PACC/Math/QRandSequencer.cpp`.
3. PACC's own `CMakeLists.txt` and `CMakeMacros/` are not used. `pacc/CMakeLists.txt` is new and
   generates `PACC/config.hpp` from `PACC/config.hpp.in` into the build directory
   (this also avoids upstream issue #21).
