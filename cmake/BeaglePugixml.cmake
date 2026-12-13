# pugixml for Open BEAGLE: a system copy or the vendored one.
#
#   BEAGLE_PUGIXML = AUTO (default) | SYSTEM | VENDORED
#
# AUTO looks for a system pugixml (>= 1.11, CMake package config) and falls
# back to the copy in third_party/pugixml. SYSTEM requires the system copy.
# VENDORED never looks. Either way this defines the internal target
# Beagle::pugixml_internal, which Open BEAGLE libraries link PRIVATE. pugixml
# stays out of the public headers, so consumers never see it, except as a
# link dependency of static libraries (see install below).
#
# Sets BEAGLE_PUGIXML_USED to SYSTEM or VENDORED.

include_guard(GLOBAL)

set(BEAGLE_PUGIXML "AUTO" CACHE STRING
  "pugixml: AUTO (system copy if found, else the vendored one), SYSTEM (required) or VENDORED")
set_property(CACHE BEAGLE_PUGIXML PROPERTY STRINGS AUTO SYSTEM VENDORED)

string(TOUPPER "${BEAGLE_PUGIXML}" _beagle_pugixml_mode)
if(NOT _beagle_pugixml_mode MATCHES "^(AUTO|SYSTEM|VENDORED)$")
  message(FATAL_ERROR "BEAGLE_PUGIXML is '${BEAGLE_PUGIXML}'; allowed values: AUTO, SYSTEM, VENDORED")
endif()

set(BEAGLE_PUGIXML_USED "VENDORED")
set(_beagle_pugixml_system_target "")
if(NOT _beagle_pugixml_mode STREQUAL "VENDORED")
  if(_beagle_pugixml_mode STREQUAL "SYSTEM")
    find_package(pugixml 1.11 CONFIG REQUIRED)
  else()
    find_package(pugixml 1.11 CONFIG QUIET)
  endif()
  if(pugixml_FOUND)
    # The config files of 1.11 and later define pugixml::pugixml (an alias of
    # the shared or the static library, as pugixml was built); pugixml::static
    # and the bare name are fallbacks for packages that lack it.
    foreach(_candidate IN ITEMS pugixml::pugixml pugixml::static pugixml)
      if(TARGET ${_candidate})
        set(_beagle_pugixml_system_target ${_candidate})
        break()
      endif()
    endforeach()
    if(_beagle_pugixml_system_target)
      set(BEAGLE_PUGIXML_USED "SYSTEM")
    elseif(_beagle_pugixml_mode STREQUAL "SYSTEM")
      message(FATAL_ERROR "BEAGLE_PUGIXML=SYSTEM: pugixml ${pugixml_VERSION} was found (${pugixml_DIR}) but defines no pugixml::pugixml, pugixml::static or pugixml target")
    endif()
  endif()
endif()

if(BEAGLE_PUGIXML_USED STREQUAL "SYSTEM")
  # An INTERFACE library, so that Beagle::pugixml_internal exists as a normal
  # (non-imported) target and can be exported in static builds.
  add_library(beagle_pugixml_internal INTERFACE)
  target_link_libraries(beagle_pugixml_internal INTERFACE ${_beagle_pugixml_system_target})
  message(STATUS "pugixml: system ${pugixml_VERSION} (${pugixml_DIR}), target ${_beagle_pugixml_system_target}")
else()
  # Vendored copy: compiled with the project's flags but without
  # beagle_target_warnings() (third-party code).
  add_library(beagle_pugixml_internal STATIC
    "${PROJECT_SOURCE_DIR}/third_party/pugixml/pugixml.cpp")
  target_include_directories(beagle_pugixml_internal SYSTEM INTERFACE
    "$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/third_party/pugixml>")
  target_compile_features(beagle_pugixml_internal PRIVATE cxx_std_17)
  set_target_properties(beagle_pugixml_internal PROPERTIES
    CXX_EXTENSIONS OFF
    # Its symbols must not clash with a pugixml of the application when the
    # Beagle libraries are shared.
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON)
  if(BUILD_SHARED_LIBS)
    set_property(TARGET beagle_pugixml_internal PROPERTY POSITION_INDEPENDENT_CODE ON)
  endif()
  message(STATUS "pugixml: vendored 1.16 (third_party/pugixml)")
endif()
set_property(TARGET beagle_pugixml_internal PROPERTY EXPORT_NAME pugixml_internal)
add_library(Beagle::pugixml_internal ALIAS beagle_pugixml_internal)
