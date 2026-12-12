# Helpers for the Open BEAGLE build.

include_guard(GLOBAL)

# beagle_add_library(<Name> [DEPENDS <targets...>] [EXCLUDE <files...>])
#
# Builds every src/Beagle/<Name>/*.cpp into target Beagle-<Name> (alias
# Beagle::<Name>). DEPENDS are linked PUBLIC. EXCLUDE removes source files
# (absolute paths) from the glob.
function(beagle_add_library name)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "DEPENDS;EXCLUDE")
  if(arg_UNPARSED_ARGUMENTS)
    message(FATAL_ERROR "beagle_add_library(${name}): unknown arguments ${arg_UNPARSED_ARGUMENTS}")
  endif()

  set(target "Beagle-${name}")
  file(GLOB sources CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/src/Beagle/${name}/*.cpp")
  if(arg_EXCLUDE)
    list(REMOVE_ITEM sources ${arg_EXCLUDE})
  endif()

  add_library(${target} ${sources})
  add_library(Beagle::${name} ALIAS ${target})

  target_include_directories(${target} PUBLIC
    "$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/src>"
    "$<BUILD_INTERFACE:${PROJECT_BINARY_DIR}/include>"
    "$<INSTALL_INTERFACE:include>")
  target_compile_features(${target} PUBLIC cxx_std_17)
  target_link_libraries(${target} PUBLIC ${arg_DEPENDS})
  set_target_properties(${target} PROPERTIES
    CXX_EXTENSIONS OFF
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    # The sources carry no dllexport annotations.
    WINDOWS_EXPORT_ALL_SYMBOLS ON)

  # Install rules (headers to include/Beagle/<Name>/, src/Beagle/<Name>.hpp to
  # include/Beagle/, target into the export set) are added by Task 3.
endfunction()
