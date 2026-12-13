# Unit tests (doctest). Characterization tests pin the behaviour of the 2017
# code base, so that later phases detect any change.

add_executable(beagle_unit_tests
  main.cpp
  test_random.cpp
  test_quasirandom.cpp
  test_xml.cpp
  test_beagle_xml.cpp
  test_matrix.cpp
  test_logger.cpp
  test_factory.cpp
  test_register.cpp
  test_breeder.cpp
  test_bitstring.cpp
  test_gp_argument.cpp
  test_gp_usage_stats.cpp
  test_roulette.cpp
  test_object.cpp
  test_perthread.cpp
  test_cmdline.cpp
  test_timer.cpp)
if(BEAGLE_HAVE_OPENMP)
  target_sources(beagle_unit_tests PRIVATE test_openmp.cpp)
endif()
target_include_directories(beagle_unit_tests PRIVATE
  "${PROJECT_SOURCE_DIR}/third_party/doctest")
target_compile_definitions(beagle_unit_tests PRIVATE
  "BEAGLE_TEST_DATA_DIR=\"${PROJECT_SOURCE_DIR}/tests/data\"")
find_package(Threads REQUIRED)
target_link_libraries(beagle_unit_tests PRIVATE Threads::Threads
  Beagle::BitStr Beagle::IntVec Beagle::FltVec Beagle::ES Beagle::SAES Beagle::CMA
  Beagle::EMO Beagle::GP Beagle::STGP Beagle::LinGP)
# test_beagle_xml.cpp checks the output of Beagle::XML with pugixml directly.
target_link_libraries(beagle_unit_tests PRIVATE Beagle::pugixml_internal)
# ... and with the XML tree comparison tool, when Python 3 is available.
find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
  target_compile_definitions(beagle_unit_tests PRIVATE
    "BEAGLE_TEST_PYTHON=\"${Python3_EXECUTABLE}\""
    "BEAGLE_TEST_TOOLS_DIR=\"${PROJECT_SOURCE_DIR}/tests/tools\"")
endif()
beagle_target_warnings(beagle_unit_tests)
set_target_properties(beagle_unit_tests PROPERTIES CXX_EXTENSIONS OFF)

add_test(NAME unit COMMAND beagle_unit_tests)
set_tests_properties(unit PROPERTIES LABELS unit)

# Malformed -OB arguments make the program exit(-1) while parsing, before any
# file is written, so they are checked on an example binary. Each case must print
# its own message: PASS_REGULAR_EXPRESSION decides the result and ignores the exit
# code, so a crash or a different error does not pass. The regular expressions
# are the literal arguments (no regex metacharacter other than the dots, which
# match themselves).
if(TARGET onemax)
  set(cmdline_malformed_args
    "ec.term.maxgen=3=4"
    "ec.term.maxgen=,3"
    "=1"
    "lg.file.name=,lg.file.level=3"
    "no.such.keyword=1")
  set(cmdline_malformed_messages
    "Invalid argument format: '-OBec.term.maxgen=3=4'"
    "Invalid argument format: '-OBec.term.maxgen=,3'"
    "Invalid argument format: '-OB=1'"
    "Invalid argument format: '-OBlg.file.name=,lg.file.level=3'"
    "Keyword 'no.such.keyword' is not a valid command-line option!")
  list(LENGTH cmdline_malformed_args cmdline_count)
  math(EXPR cmdline_last "${cmdline_count}-1")
  foreach(cmdline_index RANGE ${cmdline_last})
    list(GET cmdline_malformed_args ${cmdline_index} cmdline_arg)
    list(GET cmdline_malformed_messages ${cmdline_index} cmdline_message)
    add_test(NAME cmdline_malformed_${cmdline_index} COMMAND onemax "-OB${cmdline_arg}")
    set_tests_properties(cmdline_malformed_${cmdline_index} PROPERTIES
      PASS_REGULAR_EXPRESSION "${cmdline_message}" LABELS unit TIMEOUT 60)
  endforeach()

  # A configuration file that is not well-formed XML (truncated, or a root tag
  # closed by another name) stops the program with a message that names the file
  # and the line. The data files are in tests/data/malformed-conf. (A well-formed
  # file with another root element is not an error: the evolver and system
  # sections are simply not found, as before.)
  set(conf_malformed_dir "${PROJECT_SOURCE_DIR}/tests/data/malformed-conf")
  add_test(NAME conf_malformed_truncated
    COMMAND onemax "-OBconf=${conf_malformed_dir}/truncated.conf")
  set_tests_properties(conf_malformed_truncated PROPERTIES
    PASS_REGULAR_EXPRESSION "truncated\\.conf[^\n]*line 12" LABELS unit TIMEOUT 60)
  add_test(NAME conf_malformed_mismatched_root
    COMMAND onemax "-OBconf=${conf_malformed_dir}/mismatched-root.conf")
  set_tests_properties(conf_malformed_mismatched_root PROPERTIES
    PASS_REGULAR_EXPRESSION "mismatched-root\\.conf[^\n]*line 4" LABELS unit TIMEOUT 60)
endif()
