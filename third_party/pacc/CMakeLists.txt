# Temporary internal copy of PACC 1.4.1 (see ../README.md). Phases 2-6 remove it
# piece by piece. PACC's own build system is not used.
#
# Defines the target and, when BEAGLE_INSTALL is set, installs it into the
# OpenBEAGLETargets export set (installed as Beagle::pacc).

find_package(Threads REQUIRED)
# BEAGLE_USE_ZLIB=OFF means no zlib anywhere, PACC included.
set(BEAGLE_PACC_ZLIB OFF)
if(BEAGLE_USE_ZLIB)
  find_package(ZLIB QUIET)
  if(ZLIB_FOUND)
    set(BEAGLE_PACC_ZLIB ON)
  endif()
endif()

if(WIN32)
  set(PACC_USE_WINDOWS 1)
  set(PACC_THREADS_WIN32 1)
  set(PACC_SOCKET_WIN32 1)
else()
  set(PACC_USE_UNIX 1)
  set(PACC_THREADS_POSIX 1)
  set(PACC_SOCKET_UNIX 1)
endif()
if(BEAGLE_PACC_ZLIB)
  set(PACC_ZLIB 1)
endif()

# Generated into the binary dir so the source tree stays clean.
set(BEAGLE_PACC_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/PACC/config.hpp.in"
  "${BEAGLE_PACC_GEN_DIR}/PACC/config.hpp"
  @ONLY)

file(GLOB_RECURSE BEAGLE_PACC_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/PACC/*.cpp")

add_library(beagle_pacc STATIC ${BEAGLE_PACC_SOURCES})
add_library(Beagle::pacc ALIAS beagle_pacc)

target_include_directories(beagle_pacc PUBLIC
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
  "$<BUILD_INTERFACE:${BEAGLE_PACC_GEN_DIR}>"
  "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
target_compile_features(beagle_pacc PUBLIC cxx_std_17)
set_target_properties(beagle_pacc PROPERTIES
  CXX_EXTENSIONS OFF
  EXPORT_NAME pacc
  POSITION_INDEPENDENT_CODE ON)
# Upstream PACC defined PACC_NDEBUG in every non-Debug build type, compiling its
# asserts out. A per-configuration generator expression (not config.hpp) keeps
# this correct for multi-config generators such as Visual Studio.
target_compile_definitions(beagle_pacc PUBLIC $<$<NOT:$<CONFIG:Debug>>:PACC_NDEBUG>)
target_link_libraries(beagle_pacc PUBLIC Threads::Threads)
if(WIN32)
  target_link_libraries(beagle_pacc PUBLIC ws2_32)
endif()
if(BEAGLE_PACC_ZLIB)
  target_link_libraries(beagle_pacc PUBLIC ZLIB::ZLIB)
endif()

if(BEAGLE_INSTALL)
  install(TARGETS beagle_pacc
    EXPORT OpenBEAGLETargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}")
  # config.hpp.in is not matched by "*.hpp"; the generated config.hpp is.
  install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/PACC"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    FILES_MATCHING PATTERN "*.hpp")
  install(FILES "${BEAGLE_PACC_GEN_DIR}/PACC/config.hpp"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/PACC")
endif()
