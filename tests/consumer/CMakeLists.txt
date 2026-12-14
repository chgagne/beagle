# Standalone consumer project. -DCONSUMER_MODE=install | subdir
cmake_minimum_required(VERSION 3.16...3.31)
project(BeagleConsumer LANGUAGES CXX)

set(CONSUMER_MODE "install" CACHE STRING "install or subdir")
if(CONSUMER_MODE STREQUAL "install")
  find_package(OpenBEAGLE 4 REQUIRED)
elseif(CONSUMER_MODE STREQUAL "subdir")
  set(BEAGLE_SOURCE_DIR "" CACHE PATH "Open BEAGLE source tree")
  # add_subdirectory() must leak no directory-scope settings into this project.
  set(_leak_props INCLUDE_DIRECTORIES COMPILE_DEFINITIONS COMPILE_OPTIONS)
  foreach(_prop IN LISTS _leak_props)
    get_directory_property(_before_${_prop} ${_prop})
  endforeach()
  set(_before_CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
  add_subdirectory("${BEAGLE_SOURCE_DIR}" beagle)
  foreach(_prop IN LISTS _leak_props)
    get_directory_property(_after ${_prop})
    if(NOT "${_after}" STREQUAL "${_before_${_prop}}")
      message(FATAL_ERROR "add_subdirectory(Open BEAGLE) changed directory property ${_prop}: "
        "'${_before_${_prop}}' -> '${_after}'")
    endif()
  endforeach()
  if(NOT "${CMAKE_CXX_FLAGS}" STREQUAL "${_before_CMAKE_CXX_FLAGS}")
    message(FATAL_ERROR "add_subdirectory(Open BEAGLE) changed CMAKE_CXX_FLAGS: "
      "'${_before_CMAKE_CXX_FLAGS}' -> '${CMAKE_CXX_FLAGS}'")
  endif()
  if(TARGET onemax)
    message(FATAL_ERROR "Examples must not be built when Open BEAGLE is not the top-level project")
  endif()
else()
  message(FATAL_ERROR "CONSUMER_MODE must be install or subdir, got '${CONSUMER_MODE}'")
endif()

add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE Beagle::Coev Beagle::Island)
# The public headers must be warning-free for downstream users.
if(CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
  target_compile_options(consumer PRIVATE -Wall -Wextra -Werror)
endif()

enable_testing()
add_test(NAME consumer_run COMMAND consumer)
set_tests_properties(consumer_run PROPERTIES PASS_REGULAR_EXPRESSION "BEAGLE_VERSION [0-9]+\\.[0-9]+\\.[0-9]+")
