# Tests. Included by the top-level CMakeLists.txt when BEAGLE_BUILD_TESTS is ON,
# after enable_testing().

add_subdirectory(unit)

# Shipped configuration files and example sources use the 4.0 factory names.
add_test(NAME shipped_files_use_current_names
  COMMAND ${CMAKE_COMMAND} "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
          -P "${CMAKE_CURRENT_SOURCE_DIR}/check_shipped_names.cmake")
set_tests_properties(shipped_files_use_current_names PROPERTIES LABELS unit)

# --- Consumer tests ---------------------------------------------------------
# consumer_install: install this build tree into a scratch prefix, then build
# and run tests/consumer against it with find_package(OpenBEAGLE).
# consumer_subdir: build tests/consumer with add_subdirectory() of this tree.
get_property(_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
set(BEAGLE_CONSUMER_PREFIX "${CMAKE_BINARY_DIR}/consumer-prefix")

# Forward compiler and build type / configuration to the consumer builds.
set(_consumer_common_options -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER})
if(CMAKE_CXX_COMPILER_LAUNCHER)
  list(APPEND _consumer_common_options -DCMAKE_CXX_COMPILER_LAUNCHER=${CMAKE_CXX_COMPILER_LAUNCHER})
endif()
if(NOT _multi_config)
  list(APPEND _consumer_common_options -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE})
endif()

# build-and-test runs the test command in the consumer build directory.
set(_consumer_test_command ${CMAKE_CTEST_COMMAND} -C $<CONFIG> --output-on-failure)

if(BEAGLE_INSTALL)
  add_test(NAME consumer_install_setup
    COMMAND ${CMAKE_COMMAND} --install "${CMAKE_BINARY_DIR}"
            --prefix "${BEAGLE_CONSUMER_PREFIX}" --config $<CONFIG>)
  set_tests_properties(consumer_install_setup PROPERTIES
    FIXTURES_SETUP beagle_consumer_prefix
    LABELS consumer)

  add_test(NAME consumer_install
    COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test "${CMAKE_CURRENT_SOURCE_DIR}/consumer" "${CMAKE_CURRENT_BINARY_DIR}/consumer_install"
      --build-generator "${CMAKE_GENERATOR}"
      --build-target consumer
      --build-config $<CONFIG>
      --build-options ${_consumer_common_options}
        -DCONSUMER_MODE=install
        "-DCMAKE_PREFIX_PATH=${BEAGLE_CONSUMER_PREFIX}"
      --test-command ${_consumer_test_command})
  set_tests_properties(consumer_install PROPERTIES
    FIXTURES_REQUIRED beagle_consumer_prefix
    TIMEOUT 600
    LABELS consumer)
endif()

add_test(NAME consumer_subdir
  COMMAND ${CMAKE_CTEST_COMMAND}
    --build-and-test "${CMAKE_CURRENT_SOURCE_DIR}/consumer" "${CMAKE_CURRENT_BINARY_DIR}/consumer_subdir"
    --build-generator "${CMAKE_GENERATOR}"
    --build-target consumer
    --build-config $<CONFIG>
    --build-options ${_consumer_common_options}
      -DCONSUMER_MODE=subdir
      "-DBEAGLE_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
      -DBUILD_SHARED_LIBS=${BUILD_SHARED_LIBS}
      -DBEAGLE_USE_ZLIB=${BEAGLE_USE_ZLIB}
      -DBEAGLE_OMP_MODE=${BEAGLE_OMP_MODE}
    --test-command ${_consumer_test_command})
set_tests_properties(consumer_subdir PROPERTIES
  TIMEOUT 1800
  LABELS "consumer;slow")
