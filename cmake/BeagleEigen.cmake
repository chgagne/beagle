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
# With BEAGLE_INSTALL ON, a fetched Eigen is added as a subproject, so its
# own install rules run with Beagle's: its headers (include/eigen3) and
# package files (share/eigen3/cmake) land in the same prefix as Beagle's, and
# the find_dependency(Eigen3 5) of the installed OpenBEAGLEConfig.cmake finds
# them there. Eigen's tests, documentation, BLAS/LAPACK, demos and pkg-config
# file are switched off; only its CMake package (needed by that
# find_dependency) is on. With BEAGLE_INSTALL OFF (the default when Beagle is
# a subproject), Eigen's CMakeLists does not run, since its install rules
# would put Eigen into the enclosing project's install: the archive is only
# unpacked, and Eigen3::Eigen is an imported target on its headers.
#
# A parent project that wants its own Eigen defines Eigen3::Eigen (Eigen 5)
# before add_subdirectory() of Beagle; Beagle then uses it, and checks
# Eigen3_VERSION when it is set.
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
  # The target carries no version; Eigen3_VERSION is set when the enclosing
  # project found it with find_package(Eigen3). Outside 5.x, Beagle may not
  # compile, and an installed Beagle would not find it (find_dependency(Eigen3
  # 5)). An error under SYSTEM, which promises Eigen 5; otherwise a warning,
  # since the enclosing project owns the target and Beagle cannot replace it.
  if(DEFINED Eigen3_VERSION AND NOT Eigen3_VERSION STREQUAL ""
     AND (Eigen3_VERSION VERSION_LESS 5 OR NOT Eigen3_VERSION VERSION_LESS 6))
    set(_beagle_eigen_parent_level WARNING)
    if(_beagle_eigen_mode STREQUAL "SYSTEM")
      set(_beagle_eigen_parent_level FATAL_ERROR)
    endif()
    message(${_beagle_eigen_parent_level}
      "Open BEAGLE needs Eigen 5.x, but the enclosing project already defines Eigen3::Eigen with Eigen3_VERSION ${Eigen3_VERSION}. "
      "Define Eigen3::Eigen from an Eigen 5.x before add_subdirectory() of Open BEAGLE, or let Open BEAGLE fetch Eigen 5 "
      "(define no Eigen3::Eigen before it, and do not find another Eigen afterwards).")
  endif()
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
    if(BEAGLE_INSTALL)
      # Add Eigen as a subproject, so that its own install rules run.
      FetchContent_Declare(beagle_eigen
        URL "${BEAGLE_EIGEN_FETCH_URL}"
        URL_HASH "SHA256=${BEAGLE_EIGEN_FETCH_SHA256}"
        ${_beagle_eigen_extra})
      # Eigen defaults most of these off in a subproject; set explicitly so
      # that an unusual enclosing configuration cannot turn them on. Normal
      # variables, not cache entries, so that nothing is forced into an
      # enclosing project's cache: Eigen sets policy CMP0077 to NEW, so its
      # option() calls keep them.
      set(_beagle_eigen_options
        EIGEN_BUILD_TESTING EIGEN_BUILD_BLAS EIGEN_BUILD_LAPACK EIGEN_BUILD_DOC
        EIGEN_BUILD_DEMOS EIGEN_BUILD_PKGCONFIG EIGEN_BUILD_CMAKE_PACKAGE)
      foreach(_beagle_eigen_option IN LISTS _beagle_eigen_options)
        set(${_beagle_eigen_option} OFF)
      endforeach()
      # Off in a subproject by default; on, because the installed Beagle
      # package finds Eigen through Eigen3Config.cmake.
      set(EIGEN_BUILD_CMAKE_PACKAGE ON)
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
      foreach(_beagle_eigen_option IN LISTS _beagle_eigen_options)
        unset(${_beagle_eigen_option})
      endforeach()
      if(NOT TARGET Eigen3::Eigen)
        message(FATAL_ERROR "The fetched Eigen ${BEAGLE_EIGEN_FETCH_VERSION} does not define Eigen3::Eigen")
      endif()
      # Mark the build-tree include directory SYSTEM, so that Eigen's own
      # warnings do not reach -Werror builds (FetchContent's SYSTEM option is
      # CMake 3.25). Only for the build tree: the installed package is
      # imported and gets SYSTEM from the importing side.
      get_target_property(_beagle_eigen_aliased Eigen3::Eigen ALIASED_TARGET)
      set_property(TARGET ${_beagle_eigen_aliased} APPEND PROPERTY INTERFACE_SYSTEM_INCLUDE_DIRECTORIES
        "$<BUILD_INTERFACE:${beagle_eigen_SOURCE_DIR}>")
    else()
      # Nothing is installed (Beagle is a subproject with BEAGLE_INSTALL OFF):
      # download Eigen without running its CMakeLists, whose install rules are
      # unconditional and would put Eigen into the enclosing project's
      # install. Eigen is header-only, so an imported interface target is all
      # Beagle needs; imported include directories are SYSTEM. GLOBAL, so that
      # the enclosing project resolves Eigen3::Eigen when it links Beagle.
      if(CMAKE_VERSION VERSION_LESS 3.18)
        # FetchContent_MakeAvailable honours SOURCE_SUBDIR from CMake 3.18.
        FetchContent_Declare(beagle_eigen
          URL "${BEAGLE_EIGEN_FETCH_URL}"
          URL_HASH "SHA256=${BEAGLE_EIGEN_FETCH_SHA256}")
        FetchContent_GetProperties(beagle_eigen)
        if(NOT beagle_eigen_POPULATED)
          FetchContent_Populate(beagle_eigen)
        endif()
      else()
        # A SOURCE_SUBDIR without a CMakeLists.txt makes
        # FetchContent_MakeAvailable populate only, with no add_subdirectory
        # (documented from CMake 3.18; FetchContent_Populate(<name>) is
        # deprecated from CMake 3.30, policy CMP0169).
        FetchContent_Declare(beagle_eigen
          URL "${BEAGLE_EIGEN_FETCH_URL}"
          URL_HASH "SHA256=${BEAGLE_EIGEN_FETCH_SHA256}"
          SOURCE_SUBDIR "beagle-no-cmakelists"
          ${_beagle_eigen_extra})
        FetchContent_MakeAvailable(beagle_eigen)
      endif()
      if(NOT EXISTS "${beagle_eigen_SOURCE_DIR}/Eigen/Core")
        message(FATAL_ERROR "The fetched Eigen ${BEAGLE_EIGEN_FETCH_VERSION} has no Eigen/Core in ${beagle_eigen_SOURCE_DIR}")
      endif()
      add_library(Eigen3::Eigen INTERFACE IMPORTED GLOBAL)
      set_target_properties(Eigen3::Eigen PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${beagle_eigen_SOURCE_DIR}"
        INTERFACE_COMPILE_FEATURES cxx_std_14)
    endif()
    message(STATUS "Eigen: fetched ${BEAGLE_EIGEN_FETCH_VERSION} (${beagle_eigen_SOURCE_DIR})")
  endif()
endif()
