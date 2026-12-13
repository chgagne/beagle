cmake_minimum_required(VERSION 3.16...3.31)

project(OpenBEAGLE VERSION 4.0.0 LANGUAGES CXX)

if(WIN32 AND NOT CYGWIN)
  message(FATAL_ERROR "Open BEAGLE 4 does not support native Windows builds. On Windows, build it in WSL (Windows Subsystem for Linux).")
endif()

# Top-level detection (PROJECT_IS_TOP_LEVEL is CMake 3.21+).
if(DEFINED PROJECT_IS_TOP_LEVEL)
  set(BEAGLE_IS_TOP_LEVEL ${PROJECT_IS_TOP_LEVEL})
elseif(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
  set(BEAGLE_IS_TOP_LEVEL ON)
else()
  set(BEAGLE_IS_TOP_LEVEL OFF)
endif()

# Default to Release on single-config generators, unless a parent project decides.
get_property(BEAGLE_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(BEAGLE_IS_TOP_LEVEL AND NOT BEAGLE_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
  set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)
endif()

option(BUILD_SHARED_LIBS "Build shared libraries" OFF)
option(BEAGLE_BUILD_EXAMPLES "Build the Open BEAGLE examples" ${BEAGLE_IS_TOP_LEVEL})
option(BEAGLE_BUILD_TESTS "Build the Open BEAGLE tests" ${BEAGLE_IS_TOP_LEVEL})
# Same option and values as the 2017 build.
set(BEAGLE_OMP_MODE "NONE" CACHE STRING
  "OpenMP scheduler mode: NONE (no OpenMP), STATIC (reproducible results) or DYNAMIC (non-reproducible results)")
set_property(CACHE BEAGLE_OMP_MODE PROPERTY STRINGS NONE STATIC DYNAMIC)
option(BEAGLE_USE_ZLIB "Use zlib for compressed milestones and registers, if found" ON)
option(BEAGLE_FULL_DEBUG "Enable Open BEAGLE full debug checks" OFF)
option(BEAGLE_INSTALL "Generate install and export rules" ${BEAGLE_IS_TOP_LEVEL})

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(BeagleHelpers)
include(BeagleWarnings)
include(BeaglePugixml)
include(BeagleEigen)
include(CheckIncludeFileCXX)

# Temporary internal PACC (Beagle::pacc); removed in later phases.
add_subdirectory(third_party/pacc)

# ---------------------------------------------------------------------------
# config.hpp
# ---------------------------------------------------------------------------
set(BEAGLE_PACKAGE OpenBEAGLE)
set(BEAGLE_VERSION_STRING "${PROJECT_VERSION}-dev")

check_include_file_cxx(inttypes.h BEAGLE_HAVE_INTTYPES_H)
check_include_file_cxx(unistd.h BEAGLE_HAVE_UNISTD_H)
if(EXISTS /dev/urandom)
  set(BEAGLE_HAVE_DEV_URANDOM 1)
endif()

if(BEAGLE_USE_ZLIB)
  find_package(ZLIB)
  if(ZLIB_FOUND)
    set(BEAGLE_HAVE_LIBZ 1)
  endif()
endif()

# BEAGLE_USE_OMP_R / BEAGLE_USE_OMP_NR are derived from BEAGLE_OMP_MODE only:
# drop any cache entries passed by hand, so that at most one is ever defined.
unset(BEAGLE_USE_OMP_R CACHE)
unset(BEAGLE_USE_OMP_NR CACHE)
unset(BEAGLE_USE_OMP_R)
unset(BEAGLE_USE_OMP_NR)
string(TOUPPER "${BEAGLE_OMP_MODE}" _beagle_omp_mode)
if(_beagle_omp_mode STREQUAL "NONE")
  set(_beagle_openmp OFF)
elseif(_beagle_omp_mode STREQUAL "STATIC")
  set(_beagle_openmp ON)
  set(BEAGLE_USE_OMP_R 1)
elseif(_beagle_omp_mode STREQUAL "DYNAMIC")
  set(_beagle_openmp ON)
  set(BEAGLE_USE_OMP_NR 1)
else()
  message(FATAL_ERROR "BEAGLE_OMP_MODE is '${BEAGLE_OMP_MODE}'; allowed values: NONE, STATIC, DYNAMIC")
endif()
if(_beagle_openmp)
  find_package(OpenMP REQUIRED COMPONENTS CXX)
  # The old build's _GLIBCXX_PARALLEL step required a PACC built with the
  # parallel STL; the internal PACC is not, so it stays off.
  set(BEAGLE_HAVE_OPENMP 1)
endif()

configure_file(
  "${PROJECT_SOURCE_DIR}/src/Beagle/config.hpp.in"
  "${PROJECT_BINARY_DIR}/include/Beagle/config.hpp")

# ---------------------------------------------------------------------------
# Libraries
# ---------------------------------------------------------------------------
set(BEAGLE_CORE_EXCLUDE)
if(NOT _beagle_openmp)
  list(APPEND BEAGLE_CORE_EXCLUDE
    "${PROJECT_SOURCE_DIR}/src/Beagle/Core/OpenMP.cpp"
    "${PROJECT_SOURCE_DIR}/src/Beagle/Core/RandomizerMulti.cpp")
endif()

# Core uses std::mutex and std::atomic, which need the thread library on some platforms.
find_package(Threads REQUIRED)
beagle_add_library(Core DEPENDS Beagle::pacc Threads::Threads Eigen3::Eigen EXCLUDE ${BEAGLE_CORE_EXCLUDE})
# Per configuration, so multi-config generators get it right.
target_compile_definitions(Beagle-Core PUBLIC $<$<NOT:$<CONFIG:Debug>>:BEAGLE_NDEBUG>)
# pugixml is an implementation detail: never in the public headers. In static
# builds the export set still carries it as a link-only dependency.
target_link_libraries(Beagle-Core PRIVATE Beagle::pugixml_internal)
if(BEAGLE_HAVE_LIBZ)
  target_link_libraries(Beagle-Core PUBLIC ZLIB::ZLIB)
endif()
if(_beagle_openmp)
  target_link_libraries(Beagle-Core PUBLIC OpenMP::OpenMP_CXX)
endif()

# Dependencies as in the 2017 CMakeLists.txt, except ES and CMA: they call
# FltVec code, which the 2017 static-only build never had to declare.
beagle_add_library(EC     DEPENDS Beagle::Core)
beagle_add_library(BitStr DEPENDS Beagle::EC)
beagle_add_library(IntVec DEPENDS Beagle::EC)
beagle_add_library(FltVec DEPENDS Beagle::EC)
beagle_add_library(ES     DEPENDS Beagle::FltVec)
beagle_add_library(SAES   DEPENDS Beagle::EC)
beagle_add_library(CMA    DEPENDS Beagle::FltVec)
beagle_add_library(EMO    DEPENDS Beagle::EC)
beagle_add_library(GP     DEPENDS Beagle::EC)
beagle_add_library(STGP   DEPENDS Beagle::GP)
beagle_add_library(LinGP  DEPENDS Beagle::EC)

# ---------------------------------------------------------------------------
# Install and export rules. The targets themselves are installed into the
# OpenBEAGLETargets export set by beagle_add_library() and third_party/pacc.
# ---------------------------------------------------------------------------
if(BEAGLE_INSTALL)
  # OpenMP.hpp and RandomizerMulti.hpp are installed only with OpenMP (as in 2017).
  set(BEAGLE_INSTALL_EXCLUDE_OMP)
  if(NOT _beagle_openmp)
    set(BEAGLE_INSTALL_EXCLUDE_OMP PATTERN "OpenMP.hpp" EXCLUDE PATTERN "RandomizerMulti.hpp" EXCLUDE)
  endif()
  # Headers of the built modules only. Coev, HPC, Island and Master are not
  # built in 4.0 Phase 1 (Coev and Island return in later phases), so neither
  # their directories nor their umbrella headers are installed.
  # config.hpp.in is not matched by "*.hpp". CommandLineTokenizer.hpp is
  # internal (Beagle::detail); so is XMLNames.hpp (Beagle::XML::detail).
  install(DIRECTORY "${PROJECT_SOURCE_DIR}/src/Beagle"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    FILES_MATCHING PATTERN "*.hpp"
    PATTERN "Coev" EXCLUDE
    PATTERN "HPC" EXCLUDE
    PATTERN "Island" EXCLUDE
    PATTERN "Master" EXCLUDE
    PATTERN "Coev.hpp" EXCLUDE
    PATTERN "HPC.hpp" EXCLUDE
    PATTERN "Island.hpp" EXCLUDE
    PATTERN "Master.hpp" EXCLUDE
    PATTERN "CommandLineTokenizer.hpp" EXCLUDE
    PATTERN "XMLNames.hpp" EXCLUDE
    ${BEAGLE_INSTALL_EXCLUDE_OMP})
  install(FILES "${PROJECT_BINARY_DIR}/include/Beagle/config.hpp"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/Beagle")

  # pugixml is a PRIVATE dependency, so only static Beagle libraries need it
  # again at the consumer's link step: they are exported with it, as with
  # beagle_pacc. A vendored copy is installed as a static library; a system one
  # is found again by the package config. Shared builds export neither.
  if(NOT BUILD_SHARED_LIBS)
    install(TARGETS beagle_pugixml_internal
      EXPORT OpenBEAGLETargets
      ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}")
  endif()

  set(BEAGLE_INSTALL_CMAKEDIR "${CMAKE_INSTALL_LIBDIR}/cmake/OpenBEAGLE")
  install(EXPORT OpenBEAGLETargets
    NAMESPACE Beagle::
    DESTINATION "${BEAGLE_INSTALL_CMAKEDIR}")

  # Which optional dependencies the exported targets link, so that the package
  # config file can find_dependency() exactly those.
  set(BEAGLE_PACKAGE_FIND_ZLIB 0)
  get_target_property(_beagle_link_libs Beagle-Core INTERFACE_LINK_LIBRARIES)
  get_target_property(_beagle_pacc_link_libs beagle_pacc INTERFACE_LINK_LIBRARIES)
  foreach(_beagle_libs IN ITEMS "${_beagle_link_libs}" "${_beagle_pacc_link_libs}")
    if("${_beagle_libs}" MATCHES "ZLIB::ZLIB")
      set(BEAGLE_PACKAGE_FIND_ZLIB 1)
    endif()
  endforeach()
  set(BEAGLE_PACKAGE_FIND_PUGIXML 0)
  if(BEAGLE_PUGIXML_USED STREQUAL "SYSTEM" AND NOT BUILD_SHARED_LIBS)
    set(BEAGLE_PACKAGE_FIND_PUGIXML 1)
  endif()
  set(BEAGLE_PACKAGE_FIND_OPENMP 0)
  if(_beagle_openmp)
    set(BEAGLE_PACKAGE_FIND_OPENMP 1)
  endif()

  configure_package_config_file(
    "${PROJECT_SOURCE_DIR}/cmake/OpenBEAGLEConfig.cmake.in"
    "${PROJECT_BINARY_DIR}/OpenBEAGLEConfig.cmake"
    INSTALL_DESTINATION "${BEAGLE_INSTALL_CMAKEDIR}")
  write_basic_package_version_file(
    "${PROJECT_BINARY_DIR}/OpenBEAGLEConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)
  install(FILES
    "${PROJECT_BINARY_DIR}/OpenBEAGLEConfig.cmake"
    "${PROJECT_BINARY_DIR}/OpenBEAGLEConfigVersion.cmake"
    DESTINATION "${BEAGLE_INSTALL_CMAKEDIR}")
endif()

# ---------------------------------------------------------------------------
# Examples (BEAGLE_BUILD_EXAMPLES) and tests (BEAGLE_BUILD_TESTS). Testing is
# enabled first so that the examples can register their smoke tests.
# ---------------------------------------------------------------------------
if(BEAGLE_BUILD_TESTS)
  enable_testing()
endif()
if(BEAGLE_BUILD_EXAMPLES)
  add_subdirectory(src/Beagle-Examples)
endif()
if(BEAGLE_BUILD_TESTS)
  add_subdirectory(tests)
endif()
