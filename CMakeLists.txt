cmake_minimum_required(VERSION 3.16...3.31)

project(OpenBEAGLE VERSION 4.1.0 LANGUAGES CXX)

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
# The values of the 2017 build plus AUTO (the default since 4.1.0): STATIC when
# the compiler supports OpenMP, NONE otherwise.
set(BEAGLE_OMP_MODE "AUTO" CACHE STRING
  "OpenMP scheduler mode: AUTO (STATIC if OpenMP is found, else NONE), NONE (no OpenMP), STATIC (reproducible results) or DYNAMIC (non-reproducible results)")
set_property(CACHE BEAGLE_OMP_MODE PROPERTY STRINGS AUTO NONE STATIC DYNAMIC)
option(BEAGLE_USE_ZLIB "Use zlib for compressed milestones and registers, if found" ON)
option(BEAGLE_FULL_DEBUG "Enable Open BEAGLE full debug checks" OFF)
option(BEAGLE_INSTALL "Generate install and export rules" ${BEAGLE_IS_TOP_LEVEL})
option(BEAGLE_BUILD_DOCS "Add the beagle_doc target (Doxygen reference manual); needs Doxygen" OFF)
option(BEAGLE_MPI "Build the MPI island transport (library Beagle::IslandMPI); needs an MPI implementation" OFF)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(BeagleHelpers)
include(BeagleWarnings)
include(BeaglePugixml)
include(BeagleEigen)
include(CheckIncludeFileCXX)

# ---------------------------------------------------------------------------
# config.hpp
# ---------------------------------------------------------------------------
set(BEAGLE_PACKAGE OpenBEAGLE)
# The version string of logs, milestones and the reference manual: the project
# version plus this suffix. The package version file stays numeric
# (PROJECT_VERSION). "-dev" on devel; the
# commits tagged for a release set the default ("-rc1", then empty).
set(BEAGLE_VERSION_SUFFIX "-dev" CACHE STRING
  "Text appended to the version number (-dev on devel, empty for a release)")
set(BEAGLE_VERSION_STRING "${PROJECT_VERSION}${BEAGLE_VERSION_SUFFIX}")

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
# BEAGLE_OMP_MODE_USED is the resolved mode (NONE, STATIC or DYNAMIC); the rest
# of the build reads it (and _beagle_omp_mode, its copy) instead of the option.
string(TOUPPER "${BEAGLE_OMP_MODE}" _beagle_omp_mode)
if(_beagle_omp_mode STREQUAL "AUTO")
  find_package(OpenMP COMPONENTS CXX)
  if(OpenMP_CXX_FOUND)
    set(_beagle_omp_mode "STATIC")
    message(STATUS "BEAGLE_OMP_MODE=AUTO: OpenMP found, building with STATIC. "
      "Evaluation code (fitness functions, user operators) runs on several threads "
      "and must be thread-safe. For a sequential run, set ec.omp.threads=1 at run "
      "time, or configure with -DBEAGLE_OMP_MODE=NONE.")
  else()
    set(_beagle_omp_mode "NONE")
    message(STATUS "BEAGLE_OMP_MODE=AUTO: OpenMP not found, building with NONE (no OpenMP).")
  endif()
endif()
set(BEAGLE_OMP_MODE_USED "${_beagle_omp_mode}")
if(_beagle_omp_mode STREQUAL "NONE")
  set(_beagle_openmp OFF)
elseif(_beagle_omp_mode STREQUAL "STATIC")
  set(_beagle_openmp ON)
  set(BEAGLE_USE_OMP_R 1)
elseif(_beagle_omp_mode STREQUAL "DYNAMIC")
  set(_beagle_openmp ON)
  set(BEAGLE_USE_OMP_NR 1)
else()
  message(FATAL_ERROR "BEAGLE_OMP_MODE is '${BEAGLE_OMP_MODE}'; allowed values: AUTO, NONE, STATIC, DYNAMIC")
endif()
if(_beagle_openmp)
  find_package(OpenMP REQUIRED COMPONENTS CXX)
  # The old build's _GLIBCXX_PARALLEL step (parallel STL) stays off.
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
beagle_add_library(Core DEPENDS Threads::Threads Eigen3::Eigen EXCLUDE ${BEAGLE_CORE_EXCLUDE})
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
beagle_add_library(Coev   DEPENDS Beagle::GP)
# Island: the transport-independent core and the in-process transport. The
# TCP/IP transport stays in the tree unbuilt (it still uses PACC). The MPI
# transport is the separate library IslandMPI (option BEAGLE_MPI), so that
# Island never depends on MPI.
set(_beagle_island_dir "${PROJECT_SOURCE_DIR}/src/Beagle/Island")
set(_beagle_island_mpi_sources
  "${_beagle_island_dir}/CommunicationsMPI.cpp"
  "${_beagle_island_dir}/PackageMPI.cpp")
beagle_add_library(Island DEPENDS Beagle::EC EXCLUDE
  "${_beagle_island_dir}/CommunicationsTCPIP.cpp"
  "${_beagle_island_dir}/CommunicationsTCPIPReceiver.cpp"
  "${_beagle_island_dir}/PackageTCPIP.cpp"
  ${_beagle_island_mpi_sources})
if(BEAGLE_MPI)
  # The C++ bindings (deprecated, removed in MPI 3) are not used. Imported
  # targets give their include directories as SYSTEM, so the MPI headers
  # raise no warning in Beagle code or in consumers.
  set(MPI_CXX_SKIP_MPICXX ON CACHE BOOL "Skip the MPI C++ bindings")
  find_package(MPI REQUIRED COMPONENTS CXX)
  # Its own export set: the package config loads it (and looks for MPI) only
  # when a consumer asks for the IslandMPI component.
  beagle_add_library(IslandMPI DEPENDS Beagle::Island MPI::MPI_CXX SOURCES ${_beagle_island_mpi_sources}
    EXPORT OpenBEAGLEIslandMPITargets)
endif()

# ---------------------------------------------------------------------------
# Install and export rules. The targets themselves are installed into the
# OpenBEAGLETargets export set by beagle_add_library().
# ---------------------------------------------------------------------------
if(BEAGLE_INSTALL)
  # OpenMP.hpp and RandomizerMulti.hpp are installed only with OpenMP (as in 2017).
  set(BEAGLE_INSTALL_EXCLUDE_OMP)
  if(NOT _beagle_openmp)
    set(BEAGLE_INSTALL_EXCLUDE_OMP PATTERN "OpenMP.hpp" EXCLUDE PATTERN "RandomizerMulti.hpp" EXCLUDE)
  endif()
  set(BEAGLE_INSTALL_EXCLUDE_MPI)
  if(NOT BEAGLE_MPI)
    set(BEAGLE_INSTALL_EXCLUDE_MPI
      PATTERN "CommunicationsMPI.hpp" EXCLUDE
      PATTERN "PackageMPI.hpp" EXCLUDE
      PATTERN "IslandMPI.hpp" EXCLUDE)
  endif()
  # Headers of the built modules only. HPC and Master are not built, so
  # neither their directories nor their umbrella headers are installed; nor
  # are the headers of the unbuilt TCP/IP Island transport, nor those of the
  # MPI one without BEAGLE_MPI.
  # config.hpp.in is not matched by "*.hpp". CommandLineTokenizer.hpp is
  # internal (Beagle::detail); so is XMLNames.hpp (Beagle::XML::detail).
  install(DIRECTORY "${PROJECT_SOURCE_DIR}/src/Beagle"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    FILES_MATCHING PATTERN "*.hpp"
    PATTERN "HPC" EXCLUDE
    PATTERN "Master" EXCLUDE
    PATTERN "HPC.hpp" EXCLUDE
    PATTERN "CommunicationsTCPIP*.hpp" EXCLUDE
    PATTERN "PackageTCPIP.hpp" EXCLUDE
    PATTERN "Master.hpp" EXCLUDE
    PATTERN "CommandLineTokenizer.hpp" EXCLUDE
    PATTERN "XMLNames.hpp" EXCLUDE
    ${BEAGLE_INSTALL_EXCLUDE_OMP}
    ${BEAGLE_INSTALL_EXCLUDE_MPI})
  install(FILES "${PROJECT_BINARY_DIR}/include/Beagle/config.hpp"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/Beagle")

  # pugixml is a PRIVATE dependency, so only static Beagle libraries need it
  # again at the consumer's link step: they are exported with it. A vendored copy is installed as a static library; a system one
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
  if(BEAGLE_MPI)
    install(EXPORT OpenBEAGLEIslandMPITargets
      NAMESPACE Beagle::
      DESTINATION "${BEAGLE_INSTALL_CMAKEDIR}")
  endif()

  # Which optional dependencies the exported targets link, so that the package
  # config file can find_dependency() exactly those.
  set(BEAGLE_PACKAGE_FIND_ZLIB 0)
  get_target_property(_beagle_link_libs Beagle-Core INTERFACE_LINK_LIBRARIES)
  if("${_beagle_link_libs}" MATCHES "ZLIB::ZLIB")
    set(BEAGLE_PACKAGE_FIND_ZLIB 1)
  endif()
  set(BEAGLE_PACKAGE_FIND_PUGIXML 0)
  if(BEAGLE_PUGIXML_USED STREQUAL "SYSTEM" AND NOT BUILD_SHARED_LIBS)
    set(BEAGLE_PACKAGE_FIND_PUGIXML 1)
  endif()
  set(BEAGLE_PACKAGE_FIND_OPENMP 0)
  if(_beagle_openmp)
    set(BEAGLE_PACKAGE_FIND_OPENMP 1)
  endif()
  # Only a build with BEAGLE_MPI exports Beagle::IslandMPI (export set
  # OpenBEAGLEIslandMPITargets); the package config then looks for MPI and
  # loads that set only if the consumer asks for the IslandMPI component.
  set(BEAGLE_PACKAGE_HAVE_ISLANDMPI 0)
  if(BEAGLE_MPI)
    set(BEAGLE_PACKAGE_HAVE_ISLANDMPI 1)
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

# ---------------------------------------------------------------------------
# Reference manual: cmake --build <dir> --target beagle_doc
# The HTML lands in <dir>/doc/html. The target is not part of ALL, and Doxygen
# is only looked for when BEAGLE_BUILD_DOCS is ON. A missing Doxygen is a fatal
# error then: the user asked for the manual, and a silent skip would leave the
# docs workflow green with no reference manual in the site.
# ---------------------------------------------------------------------------
if(BEAGLE_BUILD_DOCS)
  find_package(Doxygen)
  if(NOT DOXYGEN_FOUND)
    message(FATAL_ERROR "BEAGLE_BUILD_DOCS is ON but Doxygen was not found. Install Doxygen or configure with -DBEAGLE_BUILD_DOCS=OFF.")
  endif()
  # Formulas (\f$ ... \f$ in the comments) are rendered as images by LaTeX,
  # dvips and Ghostscript, which Doxygen runs itself. Without them the formulas
  # are missing from the pages, so they are required like Doxygen.
  foreach(_beagle_doc_tool latex dvips gs)
    find_program(BEAGLE_DOC_${_beagle_doc_tool} ${_beagle_doc_tool})
    if(NOT BEAGLE_DOC_${_beagle_doc_tool})
      message(FATAL_ERROR "BEAGLE_BUILD_DOCS is ON but '${_beagle_doc_tool}' was not found: "
        "the reference manual renders its formulas with LaTeX, dvips and Ghostscript "
        "(Debian/Ubuntu: texlive-latex-base texlive-latex-recommended texlive-latex-extra "
        "texlive-font-utils ghostscript; macOS: MacTeX or BasicTeX with the newunicodechar package, "
        "and Homebrew ghostscript). Install them or configure with -DBEAGLE_BUILD_DOCS=OFF.")
    endif()
  endforeach()
  set(BEAGLE_DOXYGEN_OUTPUT_DIR "${PROJECT_BINARY_DIR}/doc")
  configure_file("${PROJECT_SOURCE_DIR}/Doxyfile.in" "${PROJECT_BINARY_DIR}/Doxyfile" @ONLY)
  add_custom_target(beagle_doc
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${BEAGLE_DOXYGEN_OUTPUT_DIR}"
    COMMAND "${DOXYGEN_EXECUTABLE}" "${PROJECT_BINARY_DIR}/Doxyfile"
    WORKING_DIRECTORY "${PROJECT_BINARY_DIR}"
    COMMENT "Generating the Open BEAGLE reference manual with Doxygen"
    VERBATIM)
endif()
