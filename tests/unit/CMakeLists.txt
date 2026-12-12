# Unit tests (doctest). Characterization tests pin the behaviour of the 2017
# code base, so that later phases detect any change.

add_executable(beagle_unit_tests
  main.cpp
  test_random.cpp
  test_xml.cpp
  test_matrix.cpp
  test_logger.cpp)
target_include_directories(beagle_unit_tests PRIVATE
  "${PROJECT_SOURCE_DIR}/third_party/doctest")
target_link_libraries(beagle_unit_tests PRIVATE Beagle::GP Beagle::CMA)
set_target_properties(beagle_unit_tests PROPERTIES CXX_EXTENSIONS OFF)

add_test(NAME unit COMMAND beagle_unit_tests)
set_tests_properties(unit PROPERTIES LABELS unit)
