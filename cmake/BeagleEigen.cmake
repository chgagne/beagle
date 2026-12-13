# Eigen 5 for Open BEAGLE: a system copy or a fetched release.
#
#   BEAGLE_EIGEN = AUTO (default) | SYSTEM | FETCH
#
# AUTO looks for a system Eigen 5.x (CMake package config) and falls
# back to downloading the pinned release below at configure time. SYSTEM
# requires the system copy. FETCH never looks. Either way this defines the
# target Eigen3::Eigen, which Beagle-Core links PUBLIC: Beagle::Matrix and
# Beagle::Vector expose Eigen types, so consumers need Eigen 5 as well.
# Eigen 3.x, as shipped by Ubuntu 24.04, is not accepted. The request is for
# major version 5 only: Eigen's version file reads "5.0" as [5.0, 5.1), while
# "5" accepts [5.0.0, 6.0.0) and needs no CMake version range (3.16).
#
# The network is used only by the fallback. The release is pinned by URL and
# SHA-256 (also recorded in third_party/README.md); to update it, change the
# version, the URL and the hash together.
#
# A fetched Eigen is added as a subproject, so its own install rules run with
# Beagle's: its headers (include/eigen3) and package files
# (share/eigen3/cmake) land in the same prefix as Beagle's, and the
# find_dependency(Eigen3 5) of the installed OpenBEAGLEConfig.cmake finds
# them there. Eigen's tests, documentation, BLAS/LAPACK, demos and pkg-config
# file are switched off; only its CMake package (needed by that
# find_dependency) is on.
#
# Sets BEAGLE_EIGEN_USED to SYSTEM, FETCHED or PARENT (a parent project
# already provided Eigen3::Eigen).

include_guard(GLOBAL)

set(BEAGLE_EIGEN "AUTO" CACHE STRING
  "Eigen 5: AUTO (system copy if found, else a downloaded release), SYSTEM (required) or FETCH (always download)")
set_property(CACHE BEAGLE_EIGEN PROPERTY STRINGS AUTO SYSTEM FETCH)

set(BEAGLE_EIGEN_FETCH_VERSION "5.0.1")
set(BEAGLE_EIGEN_FETCH_URL
  "https://gitlab.com/libeigen/eigen/-/archive/${BEAGLE_EIGEN_FETCH_VERSION}/eigen-${BEAGLE_EIGEN_FETCH_VERSION}.tar.bz2")
set(BEAGLE_EIGEN_FETCH_SHA256
  "e4de6b08f33fd8b8985d2f204381408c660bffa6170ac65b68ae1bd3cd575c0a")

string(TOUPPER "${BEAGLE_EIGEN}" _beagle_eigen_mode)
if(NOT _beagle_eigen_mode MATCHES "^(AUTO|SYSTEM|FETCH)$")
  message(FATAL_ERROR "BEAGLE_EIGEN is '${BEAGLE_EIGEN}'; allowed values: AUTO, SYSTEM, FETCH")
endif()

if(TARGET Eigen3::Eigen)
  # Provided by a parent project (or an earlier find_package): use it as is.
  set(BEAGLE_EIGEN_USED "PARENT")
  message(STATUS "Eigen: Eigen3::Eigen provided by the enclosing project")
else()
  set(BEAGLE_EIGEN_USED "FETCHED")
  if(NOT _beagle_eigen_mode STREQUAL "FETCH")
    find_package(Eigen3 5 CONFIG QUIET)
    if(_beagle_eigen_mode STREQUAL "SYSTEM" AND NOT TARGET Eigen3::Eigen)
      message(FATAL_ERROR "BEAGLE_EIGEN=SYSTEM: no Eigen 5.x (version 5.0.0 up to, excluding, 6.0.0) found by find_package(Eigen3 5 CONFIG); set CMAKE_PREFIX_PATH or Eigen3_DIR, or use BEAGLE_EIGEN=AUTO or FETCH")
    endif()
    if(TARGET Eigen3::Eigen)
      set(BEAGLE_EIGEN_USED "SYSTEM")
      message(STATUS "Eigen: system ${Eigen3_VERSION} (${Eigen3_DIR})")
    endif()
  endif()

  if(BEAGLE_EIGEN_USED STREQUAL "FETCHED")
    include(FetchContent)
    message(STATUS "Eigen: fetching ${BEAGLE_EIGEN_FETCH_VERSION} (${BEAGLE_EIGEN_FETCH_URL})")
    set(_beagle_eigen_extra)
    if(NOT CMAKE_VERSION VERSION_LESS 3.24)
      # Do not depend on the archive's modification times (CMP0135).
      list(APPEND _beagle_eigen_extra DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    endif()
    FetchContent_Declare(beagle_eigen
      URL "${BEAGLE_EIGEN_FETCH_URL}"
      URL_HASH "SHA256=${BEAGLE_EIGEN_FETCH_SHA256}"
      ${_beagle_eigen_extra})
    # Eigen defaults most of these off in a subproject; set explicitly so
    # that an unusual enclosing configuration cannot turn them on.
    set(EIGEN_BUILD_TESTING OFF CACHE BOOL "" FORCE)
    set(EIGEN_BUILD_BLAS OFF CACHE BOOL "" FORCE)
    set(EIGEN_BUILD_LAPACK OFF CACHE BOOL "" FORCE)
    set(EIGEN_BUILD_DOC OFF CACHE BOOL "" FORCE)
    set(EIGEN_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
    set(EIGEN_BUILD_PKGCONFIG OFF CACHE BOOL "" FORCE)
    # Off in a subproject by default; on, because the installed Beagle package
    # finds Eigen through Eigen3Config.cmake.
    set(EIGEN_BUILD_CMAKE_PACKAGE ON CACHE BOOL "" FORCE)
    # Eigen's CMakeLists turns CMAKE_EXPORT_PACKAGE_REGISTRY on unless it is
    # defined, which would write the build directory into the user's CMake
    # package registry (~/.cmake/packages/Eigen3). Define it OFF for the call.
    set(_beagle_eigen_registry_defined OFF)
    if(DEFINED CMAKE_EXPORT_PACKAGE_REGISTRY)
      set(_beagle_eigen_registry_defined ON)
      set(_beagle_eigen_registry "${CMAKE_EXPORT_PACKAGE_REGISTRY}")
    endif()
    set(CMAKE_EXPORT_PACKAGE_REGISTRY OFF)
    FetchContent_MakeAvailable(beagle_eigen)
    if(_beagle_eigen_registry_defined)
      set(CMAKE_EXPORT_PACKAGE_REGISTRY "${_beagle_eigen_registry}")
    else()
      unset(CMAKE_EXPORT_PACKAGE_REGISTRY)
    endif()
    if(NOT TARGET Eigen3::Eigen)
      message(FATAL_ERROR "The fetched Eigen ${BEAGLE_EIGEN_FETCH_VERSION} does not define Eigen3::Eigen")
    endif()
    # Mark the build-tree include directory SYSTEM, so that Eigen's own
    # warnings do not reach -Werror builds (FetchContent's SYSTEM option is
    # CMake 3.25). Only for the build tree: the installed package is imported
    # and gets SYSTEM from the importing side.
    get_target_property(_beagle_eigen_aliased Eigen3::Eigen ALIASED_TARGET)
    set_property(TARGET ${_beagle_eigen_aliased} APPEND PROPERTY INTERFACE_SYSTEM_INCLUDE_DIRECTORIES
      "$<BUILD_INTERFACE:${beagle_eigen_SOURCE_DIR}>")
    message(STATUS "Eigen: fetched ${BEAGLE_EIGEN_FETCH_VERSION} (${beagle_eigen_SOURCE_DIR})")
  endif()
endif()
