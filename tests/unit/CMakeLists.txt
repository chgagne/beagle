# Unit tests (doctest). Characterization tests pin the behaviour of the 2017
# code base, so that later phases detect any change.

add_executable(beagle_unit_tests
  main.cpp
  test_random.cpp
  test_quasirandom.cpp
  test_xml.cpp
  test_matrix.cpp
  test_logger.cpp
  test_factory.cpp
  test_register.cpp
  test_breeder.cpp
  test_bitstring.cpp
  test_gp_argument.cpp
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
beagle_target_warnings(beagle_unit_tests)
set_target_properties(beagle_unit_tests PROPERTIES CXX_EXTENSIONS OFF)

add_test(NAME unit COMMAND beagle_unit_tests)
set_tests_properties(unit PROPERTIES LABELS unit)

# Malformed -OB arguments make the program exit(-1) while parsing, before any
# file is written, so they are checked on an example binary.
if(TARGET onemax)
  set(cmdline_malformed_args
    "ec.term.maxgen=3=4"
    "ec.term.maxgen=,3"
    "=1"
    "lg.file.name=,lg.file.level=3"
    "no.such.keyword=1")
  set(cmdline_index 0)
  foreach(cmdline_arg IN LISTS cmdline_malformed_args)
    add_test(NAME cmdline_malformed_${cmdline_index} COMMAND onemax "-OB${cmdline_arg}")
    set_tests_properties(cmdline_malformed_${cmdline_index} PROPERTIES
      WILL_FAIL TRUE LABELS unit TIMEOUT 60)
    math(EXPR cmdline_index "${cmdline_index}+1")
  endforeach()
endif()
