# Unit tests (doctest). Characterization tests pin the behaviour of the 2017
# code base, so that later phases detect any change.

add_executable(beagle_unit_tests
  main.cpp
  test_random.cpp
  test_quasirandom.cpp
  test_xml.cpp
  test_beagle_xml.cpp
  test_matrix.cpp
  test_cma.cpp
  test_logger.cpp
  test_factory.cpp
  test_register.cpp
  test_breeder.cpp
  test_intvec_uniform.cpp
  test_default_algorithm.cpp
  test_migration.cpp
  test_ec_operators.cpp
  test_ec_fixes.cpp
  test_bitstring.cpp
  test_gp_argument.cpp
  test_gp_usage_stats.cpp
  test_gp_bugs.cpp
  test_gp_rulings.cpp
  test_gp_setvalue.cpp
  test_gp_batch.cpp
  test_gp_select.cpp
  test_roulette.cpp
  test_select_best_worst.cpp
  test_object.cpp
  test_perthread.cpp
  test_seeding.cpp
  test_cmdline.cpp
  test_core_io.cpp
  test_timer.cpp
  test_island_core.cpp
  test_core_read.cpp
  test_vectors.cpp
  test_intvec_operators.cpp
  test_fltvec_blend.cpp
  test_emo.cpp
  test_es.cpp
  test_precision.cpp
  test_core_eval_hof.cpp
  test_wrapper_read.cpp
  test_core_run.cpp
  test_core_data.cpp
  test_lingp.cpp
  test_w1_core.cpp
  test_w2_operators.cpp
  test_w3_breeder.cpp
  test_w6_clone_path.cpp
  test_w6_io.cpp)
if(BEAGLE_HAVE_OPENMP)
  target_sources(beagle_unit_tests PRIVATE test_openmp.cpp test_w6_parallel_loop.cpp)
endif()
target_include_directories(beagle_unit_tests PRIVATE
  "${PROJECT_SOURCE_DIR}/third_party/doctest")
target_compile_definitions(beagle_unit_tests PRIVATE
  "BEAGLE_TEST_DATA_DIR=\"${PROJECT_SOURCE_DIR}/tests/data\"")
find_package(Threads REQUIRED)
target_link_libraries(beagle_unit_tests PRIVATE Threads::Threads
  Beagle::BitStr Beagle::IntVec Beagle::FltVec Beagle::ES Beagle::SAES Beagle::CMA
  Beagle::EMO Beagle::GP Beagle::STGP Beagle::LinGP Beagle::Island)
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

# Co-evolution (Beagle::Coev on std threads) in its own executable, so that it
# can be run alone and repeated (ctest -R unit_coev --repeat until-fail:50).
# Every wait in it is bounded; the CTest timeout is a second guard.
add_executable(beagle_coev_tests main.cpp test_coev.cpp)
target_include_directories(beagle_coev_tests PRIVATE
  "${PROJECT_SOURCE_DIR}/third_party/doctest")
target_link_libraries(beagle_coev_tests PRIVATE Threads::Threads Beagle::Coev)
beagle_target_warnings(beagle_coev_tests)
set_target_properties(beagle_coev_tests PROPERTIES CXX_EXTENSIONS OFF)
add_test(NAME unit_coev COMMAND beagle_coev_tests)
set_tests_properties(unit_coev PROPERTIES LABELS unit TIMEOUT 120)

# In-process island model (Beagle::Island on std threads) in its own
# executable, for the same reasons (ctest -R unit_island_local --repeat
# until-fail:50). Every wait in it is bounded; the CTest timeout is a second guard.
add_executable(beagle_island_tests main.cpp test_island_local.cpp)
target_include_directories(beagle_island_tests PRIVATE
  "${PROJECT_SOURCE_DIR}/third_party/doctest")
target_link_libraries(beagle_island_tests PRIVATE Threads::Threads Beagle::Island Beagle::BitStr)
beagle_target_warnings(beagle_island_tests)
set_target_properties(beagle_island_tests PROPERTIES CXX_EXTENSIONS OFF)
add_test(NAME unit_island_local COMMAND beagle_island_tests)
set_tests_properties(unit_island_local PROPERTIES LABELS unit TIMEOUT 120)

# Malformed -OB arguments make the program exit(-1) while parsing, before any
# file is written, so they are checked on an example binary. Each case must exit
# with a nonzero status (not a crash) and print its own message:
# PASS_REGULAR_EXPRESSION alone would ignore the exit code, so the cases run
# through check_exit_message.cmake, which checks both. The regular expressions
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
    add_test(NAME cmdline_malformed_${cmdline_index}
      COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:onemax>" "-DARGUMENT=-OB${cmdline_arg}"
        "-DREGEX=${cmdline_message}"
        -P "${PROJECT_SOURCE_DIR}/tests/check_exit_message.cmake")
    set_tests_properties(cmdline_malformed_${cmdline_index} PROPERTIES LABELS unit TIMEOUT 60)
  endforeach()

  # The usage printed after a malformed option lists -OBconf, the option that
  # loads a configuration file.
  add_test(NAME cmdline_usage_lists_conf
    COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:onemax>" "-DARGUMENT=-OBno.such.keyword=1"
      "-DREGEX=-OBconf=String"
      -P "${PROJECT_SOURCE_DIR}/tests/check_exit_message.cmake")
  set_tests_properties(cmdline_usage_lists_conf PROPERTIES LABELS unit TIMEOUT 60)

  # A configuration file that is not well-formed XML (truncated, or a root tag
  # closed by another name) stops the program with a message that names the file
  # and the line. The data files are in tests/data/malformed-conf. (A well-formed
  # file with another root element is not an error: the evolver and system
  # sections are simply not found, as before.)
  set(conf_malformed_dir "${PROJECT_SOURCE_DIR}/tests/data/malformed-conf")
  add_test(NAME conf_malformed_truncated
    COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:onemax>"
      "-DARGUMENT=-OBconf=${conf_malformed_dir}/truncated.conf"
      "-DREGEX=truncated\\.conf\", at line 12:"
      -P "${PROJECT_SOURCE_DIR}/tests/check_exit_message.cmake")
  set_tests_properties(conf_malformed_truncated PROPERTIES LABELS unit TIMEOUT 60)
  add_test(NAME conf_malformed_mismatched_root
    COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:onemax>"
      "-DARGUMENT=-OBconf=${conf_malformed_dir}/mismatched-root.conf"
      "-DREGEX=mismatched-root\\.conf\", at line 4:"
      -P "${PROJECT_SOURCE_DIR}/tests/check_exit_message.cmake")
  set_tests_properties(conf_malformed_mismatched_root PROPERTIES LABELS unit TIMEOUT 60)
endif()

# The ipd example's game (payoffs and strategy bits), on the example's own
# IPDEvalOp source.
set(_ipd "${PROJECT_SOURCE_DIR}/src/Beagle-Examples/ipd")
add_executable(beagle_ipd_tests main.cpp test_ipd.cpp "${_ipd}/IPDEvalOp.cpp")
target_include_directories(beagle_ipd_tests PRIVATE
  "${PROJECT_SOURCE_DIR}/third_party/doctest" "${_ipd}")
target_link_libraries(beagle_ipd_tests PRIVATE Beagle::Coev Beagle::BitStr)
beagle_target_warnings(beagle_ipd_tests)
set_target_properties(beagle_ipd_tests PROPERTIES CXX_EXTENSIONS OFF)
add_test(NAME unit_ipd COMMAND beagle_ipd_tests)
set_tests_properties(unit_ipd PROPERTIES LABELS unit)

# Classes of the ant, knapsack, tsp, spambase and symbreg examples, on the
# examples' own sources.
set(_examples "${PROJECT_SOURCE_DIR}/src/Beagle-Examples")
add_executable(beagle_example_tests main.cpp test_examples.cpp
  "${_examples}/ant/AntSimulator.cpp" "${_examples}/ant/AntEvalOp.cpp"
  "${_examples}/knapsack/KnapsackEvalOp.cpp"
  "${_examples}/tsp/TSPDistanceMap.cpp" "${_examples}/tsp/TSPEvalOp.cpp"
  "${_examples}/spambase/SpambaseEvalOp.cpp" "${_examples}/symbreg/SymbRegEvalOp.cpp")
target_include_directories(beagle_example_tests PRIVATE
  "${PROJECT_SOURCE_DIR}/third_party/doctest"
  "${_examples}/ant" "${_examples}/knapsack" "${_examples}/tsp"
  "${_examples}/spambase" "${_examples}/symbreg")
target_link_libraries(beagle_example_tests PRIVATE Beagle::GP Beagle::BitStr Beagle::EMO Beagle::IntVec)
beagle_target_warnings(beagle_example_tests)
set_target_properties(beagle_example_tests PROPERTIES CXX_EXTENSIONS OFF)
add_test(NAME unit_examples COMMAND beagle_example_tests)
set_tests_properties(unit_examples PROPERTIES LABELS unit)

# An object destroyed while a pointer still counts it: in Debug builds, the
# destructor of Beagle::Object throws, which ends the program (std::terminate)
# with the message. Release builds do not check, so the test is Debug only.
add_executable(beagle_object_refcount_check object_refcount_check.cpp)
target_link_libraries(beagle_object_refcount_check PRIVATE Beagle::Core)
beagle_target_warnings(beagle_object_refcount_check)
set_target_properties(beagle_object_refcount_check PROPERTIES CXX_EXTENSIONS OFF)
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  add_test(NAME object_destroyed_while_referenced
    COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:beagle_object_refcount_check>"
      "-DARGUMENT=stack"
      "-DREGEX=Reference counter of actual object is non-zero \\(value: 1\\)"
      -DALLOW_ABORT=ON
      -P "${PROJECT_SOURCE_DIR}/tests/check_exit_message.cmake")
  set_tests_properties(object_destroyed_while_referenced PROPERTIES LABELS unit TIMEOUT 60)
endif()

add_executable(beagle_gp_lifetime_check gp_lifetime_check.cpp)
target_link_libraries(beagle_gp_lifetime_check PRIVATE Beagle::GP)
beagle_target_warnings(beagle_gp_lifetime_check)
set_target_properties(beagle_gp_lifetime_check PROPERTIES CXX_EXTENSIONS OFF)
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  # A GP tree that outlives its System (4.1.0 lifetime rule): reported in Debug builds.
  foreach(_mode use destroy keepset)
    add_test(NAME gp_lifetime_tree_${_mode}_after_system
      COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:beagle_gp_lifetime_check>"
        "-DARGUMENT=${_mode}"
        "-DREGEX=was used, copied or destroyed after the System"
        -DALLOW_ABORT=ON
        -P "${PROJECT_SOURCE_DIR}/tests/check_exit_message.cmake")
    set_tests_properties(gp_lifetime_tree_${_mode}_after_system PROPERTIES LABELS unit TIMEOUT 60)
  endforeach()
  add_test(NAME gp_lifetime_unrefer_uncounted
    COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:beagle_gp_lifetime_check>"
      "-DARGUMENT=unrefer"
      "-DREGEX=that was never counted"
      -DALLOW_ABORT=ON
      -P "${PROJECT_SOURCE_DIR}/tests/check_exit_message.cmake")
  set_tests_properties(gp_lifetime_unrefer_uncounted PROPERTIES LABELS unit TIMEOUT 60)
endif()
