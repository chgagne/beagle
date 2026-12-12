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
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
  target_compile_features(${target} PUBLIC cxx_std_17)
  target_link_libraries(${target} PUBLIC ${arg_DEPENDS})
  set_target_properties(${target} PROPERTIES
    CXX_EXTENSIONS OFF
    EXPORT_NAME ${name}
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR})

  if(BEAGLE_INSTALL)
    # All Beagle libraries sit in the same directory: find sibling shared
    # libraries without DYLD_LIBRARY_PATH / LD_LIBRARY_PATH.
    if(APPLE)
      set_property(TARGET ${target} PROPERTY INSTALL_RPATH "@loader_path")
    elseif(UNIX)
      set_property(TARGET ${target} PROPERTY INSTALL_RPATH "$ORIGIN")
    endif()
    install(TARGETS ${target}
      EXPORT OpenBEAGLETargets
      ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
      LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
      RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
  endif()
  # Headers are installed by the top-level CMakeLists.txt.
endfunction()

# beagle_add_example(<name> LIBS <targets...> [SOURCES <files...>] [DATA <files...>]
#                    [CONF_ARGS <stem>:<argument>...])
#
# Builds example <name> from SOURCES (default: every *.cpp in
# ${CMAKE_CURRENT_SOURCE_DIR}/<name>/) into ${PROJECT_BINARY_DIR}/bin/<name>/,
# links LIBS, and copies the DATA files next to it with configure_file(COPYONLY),
# so that editing one in the source tree updates the copy at the next build.
# With BEAGLE_INSTALL, the executable and its data files are installed to
# ${CMAKE_INSTALL_DATADIR}/OpenBEAGLE/examples/<name>/. With BEAGLE_BUILD_TESTS,
# registers the smoke test example_<name> (label "example"): three generations
# with a fixed seed, run in the example's directory. It also registers one test
# conf_<name>_<stem> (label "conf") per <stem>.conf file in DATA, beagle.conf
# included, which runs the example with -OBconf=<stem>.conf in the same way.
# Each CONF_ARGS entry <stem>:<argument> appends <argument> to the command of
# test conf_<name>_<stem> (one entry per argument; <stem> must name a .conf
# file in DATA).
function(beagle_add_example name)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "LIBS;SOURCES;DATA;CONF_ARGS")
  if(arg_UNPARSED_ARGUMENTS)
    message(FATAL_ERROR "beagle_add_example(${name}): unknown arguments ${arg_UNPARSED_ARGUMENTS}")
  endif()
  if(NOT arg_LIBS)
    message(FATAL_ERROR "beagle_add_example(${name}): LIBS is required")
  endif()

  set(sources ${arg_SOURCES})
  if(NOT sources)
    file(GLOB sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${name}/*.cpp")
  endif()

  set(bin_dir "${PROJECT_BINARY_DIR}/bin/${name}")
  add_executable(${name} ${sources})
  target_link_libraries(${name} PRIVATE ${arg_LIBS})
  set_target_properties(${name} PROPERTIES
    CXX_EXTENSIONS OFF
    # The generator expression stops multi-config generators from appending a
    # per-configuration subdirectory: the data files must sit next to the program.
    # On multi-config generators all configurations therefore share bin/<name>/,
    # and the last-built configuration wins.
    RUNTIME_OUTPUT_DIRECTORY "$<1:${bin_dir}>")
  # Shared builds run from the build tree through CMake's default build RPATH,
  # which lists the directories of the linked Beagle libraries.

  foreach(file IN LISTS arg_DATA)
    get_filename_component(file_name "${file}" NAME)
    configure_file("${file}" "${bin_dir}/${file_name}" COPYONLY)
  endforeach()

  if(BEAGLE_INSTALL)
    set(install_dir "${CMAKE_INSTALL_DATADIR}/OpenBEAGLE/examples/${name}")
    if(BUILD_SHARED_LIBS)
      # Find the Beagle shared libraries relative to the installed program.
      file(RELATIVE_PATH rel_libdir
        "${CMAKE_INSTALL_FULL_DATADIR}/OpenBEAGLE/examples/${name}"
        "${CMAKE_INSTALL_FULL_LIBDIR}")
      if(APPLE)
        set_property(TARGET ${name} PROPERTY INSTALL_RPATH "@loader_path/${rel_libdir}")
      elseif(UNIX)
        set_property(TARGET ${name} PROPERTY INSTALL_RPATH "$ORIGIN/${rel_libdir}")
      endif()
    endif()
    install(TARGETS ${name} RUNTIME DESTINATION "${install_dir}")
    if(arg_DATA)
      install(FILES ${arg_DATA} DESTINATION "${install_dir}")
    endif()
  endif()

  if(BEAGLE_BUILD_TESTS)
    add_test(NAME example_${name}
      COMMAND ${name} -OBec.term.maxgen=3 -OBec.rand.seed=1
      WORKING_DIRECTORY "${bin_dir}")
    set_tests_properties(example_${name} PROPERTIES TIMEOUT 60 LABELS example)

    # One smoke test per shipped configuration file, beagle.conf included.
    foreach(file IN LISTS arg_DATA)
      get_filename_component(file_name "${file}" NAME)
      if(file_name MATCHES "^(.+)\\.conf$")
        set(stem "${CMAKE_MATCH_1}")
        set(extra_args "")
        foreach(entry IN LISTS arg_CONF_ARGS)
          if(entry MATCHES "^([^:]+):(.+)$")
            if(CMAKE_MATCH_1 STREQUAL stem)
              list(APPEND extra_args "${CMAKE_MATCH_2}")
            endif()
          endif()
        endforeach()
        set(test_name "conf_${name}_${stem}")
        add_test(NAME ${test_name}
          COMMAND ${name} -OBconf=${file_name} -OBec.term.maxgen=3 -OBec.rand.seed=1
                  ${extra_args}
          WORKING_DIRECTORY "${bin_dir}")
        set_tests_properties(${test_name} PROPERTIES TIMEOUT 120 LABELS conf)
      endif()
    endforeach()
  endif()

  # Check CONF_ARGS even without tests, so that a typo is caught in any build.
  foreach(entry IN LISTS arg_CONF_ARGS)
    if(NOT entry MATCHES "^([^:]+):(.+)$")
      message(FATAL_ERROR "beagle_add_example(${name}): CONF_ARGS entry '${entry}' is not <stem>:<argument>")
    endif()
    set(stem "${CMAKE_MATCH_1}")
    set(found FALSE)
    foreach(file IN LISTS arg_DATA)
      get_filename_component(file_name "${file}" NAME)
      if(file_name STREQUAL "${stem}.conf")
        set(found TRUE)
      endif()
    endforeach()
    if(NOT found)
      message(FATAL_ERROR "beagle_add_example(${name}): CONF_ARGS names '${stem}', which is not a .conf file in DATA")
    endif()
  endforeach()
endfunction()
