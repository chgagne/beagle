# Helpers for the Open BEAGLE build.

include_guard(GLOBAL)

# beagle_add_library(<Name> [DEPENDS <targets...>] [EXCLUDE <files...>]
#                    [SOURCES <files...>] [EXPORT <export set>])
#
# Builds every src/Beagle/<Name>/*.cpp into target Beagle-<Name> (alias
# Beagle::<Name>). DEPENDS are linked PUBLIC. EXCLUDE removes source files
# (absolute paths) from the glob. SOURCES replaces the glob (for a library
# whose sources live in another module's directory, as IslandMPI). EXPORT
# names the install export set (default OpenBEAGLETargets).
function(beagle_add_library name)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "EXPORT" "DEPENDS;EXCLUDE;SOURCES")
  if(arg_UNPARSED_ARGUMENTS)
    message(FATAL_ERROR "beagle_add_library(${name}): unknown arguments ${arg_UNPARSED_ARGUMENTS}")
  endif()

  set(target "Beagle-${name}")
  if(NOT arg_EXPORT)
    set(arg_EXPORT OpenBEAGLETargets)
  endif()
  if(arg_SOURCES)
    set(sources ${arg_SOURCES})
  else()
    file(GLOB sources CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/src/Beagle/${name}/*.cpp")
  endif()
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
  beagle_target_warnings(${target})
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
      EXPORT ${arg_EXPORT}
      ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
      LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
      RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
  endif()
  # Headers are installed by the top-level CMakeLists.txt.
endfunction()

# beagle_add_example(<name> LIBS <targets...> [SOURCES <files...>] [DATA <files...>]
#                    [CONF_ARGS <stem>:<argument>...] [NO_CONF_TESTS])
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
# Each test writes its milestone and log file under its own name as prefix
# (ms.write.prefix, lg.file.name), so that tests of one example can run in
# parallel in the same directory.
# With NO_CONF_TESTS, none of these tests is registered (the data files are
# still copied and installed): the example registers its own tests, for example
# because it runs two configuration files at once (coev_symbreg).
# Each CONF_ARGS entry <stem>:<argument> appends <argument> to the command of
# test conf_<name>_<stem> (one entry per argument; <stem> must name a .conf
# file in DATA).
function(beagle_add_example name)
  cmake_parse_arguments(PARSE_ARGV 1 arg "NO_CONF_TESTS" "" "LIBS;SOURCES;DATA;CONF_ARGS")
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
  beagle_target_warnings(${name})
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

  if(BEAGLE_BUILD_TESTS AND NOT arg_NO_CONF_TESTS)
    add_test(NAME example_${name}
      COMMAND ${name} -OBec.term.maxgen=3 -OBec.rand.seed=1
              -OBms.write.prefix=example_${name} -OBlg.file.name=example_${name}.log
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
                  -OBms.write.prefix=${test_name} -OBlg.file.name=${test_name}.log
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

# beagle_add_result_test(<example> MEASURE Max|Min RANGE <lower> <upper>
#                        OPTIMUM <value> SEED <seed> MAXGEN <generations>
#                        [CONF <file>] [SLOW])
#
# Registers test result_<example> (label "result", plus "slow" with SLOW):
# runs example <example> in its directory with the fixed seed and generation
# limit (and -OBconf=<file> with CONF), then checks with
# tests/check_best_fitness.cmake that the fitness <MEASURE> of the last
# vivarium statistics lies in [<lower>, <upper>]. OPTIMUM is the known
# optimum, shown in the test messages. The run writes its milestone and log
# file under the prefix result-<example>, so that it does not share files with
# the smoke tests of the same directory. Call only with BEAGLE_BUILD_TESTS.
function(beagle_add_result_test example)
  cmake_parse_arguments(PARSE_ARGV 1 arg "SLOW" "MEASURE;OPTIMUM;SEED;MAXGEN;CONF" "RANGE")
  if(arg_UNPARSED_ARGUMENTS)
    message(FATAL_ERROR "beagle_add_result_test(${example}): unknown arguments ${arg_UNPARSED_ARGUMENTS}")
  endif()
  foreach(required MEASURE OPTIMUM SEED MAXGEN)
    if(NOT DEFINED arg_${required})
      message(FATAL_ERROR "beagle_add_result_test(${example}): ${required} is required")
    endif()
  endforeach()
  list(LENGTH arg_RANGE range_length)
  if(NOT range_length EQUAL 2)
    message(FATAL_ERROR "beagle_add_result_test(${example}): RANGE takes <lower> <upper>")
  endif()
  list(GET arg_RANGE 0 lower)
  list(GET arg_RANGE 1 upper)

  set(program_args "")
  if(arg_CONF)
    set(program_args "-OBconf=${arg_CONF}|")
  endif()
  string(APPEND program_args
    "-OBec.rand.seed=${arg_SEED}|-OBec.term.maxgen=${arg_MAXGEN}"
    "|-OBms.write.prefix=result-${example}|-OBlg.file.name=result-${example}.log")

  set(labels result)
  if(arg_SLOW)
    list(APPEND labels slow)
  endif()
  add_test(NAME result_${example}
    COMMAND ${CMAKE_COMMAND}
      "-DPROGRAM=$<TARGET_FILE:${example}>"
      "-DPROGRAM_ARGS=${program_args}"
      "-DMEASURE=${arg_MEASURE}" "-DLOWER=${lower}" "-DUPPER=${upper}"
      "-DOPTIMUM=${arg_OPTIMUM}"
      -P "${PROJECT_SOURCE_DIR}/tests/check_best_fitness.cmake"
    WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/${example}")
  set_tests_properties(result_${example} PROPERTIES TIMEOUT 300 LABELS "${labels}")
endfunction()
