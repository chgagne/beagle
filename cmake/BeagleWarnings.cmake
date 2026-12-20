# Warning flags for Open BEAGLE's own targets.

include_guard(GLOBAL)

option(BEAGLE_WERROR "Treat compiler warnings in Open BEAGLE code as errors" OFF)

# beagle_target_warnings(<target>)
#
# Adds -Wall -Wextra to <target> as PRIVATE options (they never reach
# consumers), plus -Werror with BEAGLE_WERROR. Without OpenMP (BEAGLE_OMP_MODE
# NONE, or AUTO resolved to NONE: BEAGLE_OMP_MODE_USED) it
# also adds -Wno-unknown-pragmas: the "#pragma omp" lines stay in the code and
# are meaningless without OpenMP. Apply it to Open BEAGLE libraries, examples
# and tests, never to vendored code (doctest).
function(beagle_target_warnings target)
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    return()
  endif()
  target_compile_options(${target} PRIVATE -Wall -Wextra)
  if(BEAGLE_WERROR)
    target_compile_options(${target} PRIVATE -Werror)
  endif()
  string(TOUPPER "${BEAGLE_OMP_MODE_USED}" _beagle_mode)
  if(_beagle_mode STREQUAL "NONE")
    target_compile_options(${target} PRIVATE -Wno-unknown-pragmas)
  endif()
endfunction()
