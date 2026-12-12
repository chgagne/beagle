# Standalone consumer project. -DCONSUMER_MODE=install | subdir
cmake_minimum_required(VERSION 3.16...3.31)
project(BeagleConsumer LANGUAGES CXX)

set(CONSUMER_MODE "install" CACHE STRING "install or subdir")
if(CONSUMER_MODE STREQUAL "install")
  find_package(OpenBEAGLE 4 REQUIRED)
elseif(CONSUMER_MODE STREQUAL "subdir")
  set(BEAGLE_SOURCE_DIR "" CACHE PATH "Open BEAGLE source tree")
  add_subdirectory("${BEAGLE_SOURCE_DIR}" beagle)
  if(TARGET onemax)
    message(FATAL_ERROR "Examples must not be built when Open BEAGLE is not the top-level project")
  endif()
else()
  message(FATAL_ERROR "CONSUMER_MODE must be install or subdir, got '${CONSUMER_MODE}'")
endif()

add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE Beagle::GP)

enable_testing()
add_test(NAME consumer_run COMMAND consumer)
set_tests_properties(consumer_run PROPERTIES PASS_REGULAR_EXPRESSION "BEAGLE_VERSION [0-9]+\\.[0-9]+\\.[0-9]+")
