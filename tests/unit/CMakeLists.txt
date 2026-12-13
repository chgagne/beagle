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
  test_perthread.cpp)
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
