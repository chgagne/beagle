# Minimum cmake version
cmake_minimum_required(VERSION 2.4)
if(COMMAND cmake_policy)
		   cmake_policy(SET CMP0003 NEW)
endif(COMMAND cmake_policy)

# Set project variables
project(OpenBEAGLE C CXX)
set(BEAGLE_PACKAGE OpenBEAGLE)
set(BEAGLE_VERSION 4.0.0-alpha1)

# Files to include for testing
include(CheckIncludeFiles)
include(CheckFunctionExists)
include(CheckSymbolExists)
include(CheckLibraryExists)
include(CheckCXXSourceCompiles)

# Check for some headers
check_include_files(inttypes.h BEAGLE_HAVE_INTTYPES_H)
check_include_files(stdint.h   BEAGLE_HAVE_STDINT_H)
check_include_files(stdlib.h   BEAGLE_HAVE_STDLIB_H)
check_include_files(unistd.h   BEAGLE_HAVE_UNISTD_H)

# Check for /dev/urandom
if(EXISTS /dev/urandom)
		  set(BEAGLE_HAVE_DEV_URANDOM 1)
endif(EXISTS /dev/urandom)

# Set debug variable
if(NOT CMAKE_BUILD_TYPE)
	   set(CMAKE_BUILD_TYPE "Debug")
endif(NOT CMAKE_BUILD_TYPE)
message("++ Building in ${CMAKE_BUILD_TYPE} mode")
if(NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
	   add_definitions(-DPACC_NDEBUG)
	   set(BEAGLE_NDEBUG 1)
	   message("++ PACC_NDEBUG variable set")
endif(NOT CMAKE_BUILD_TYPE STREQUAL "Debug")

# Check for PACC
if(NOT PACC_DIR)
    set(PACC_DIR "/usr/local")
    message("++ PACC_DIR set to default /usr/local")
endif(NOT PACC_DIR)
if(NOT PACC_INCLUDE_DIR)
    set(PACC_INCLUDE_DIR "${PACC_DIR}/include")
    message("++ PACC_INCLUDE_DIR set to default ${PACC_DIR}/include")
endif(NOT PACC_INCLUDE_DIR)
if(NOT PACC_LIB_DIR)
    set(PACC_LIB_DIR "${PACC_DIR}/lib")
    message("++ PACC_LIB_DIR set to default ${PACC_DIR}/lib")
endif(NOT PACC_LIB_DIR)
include_directories(${PACC_INCLUDE_DIR})
link_directories(${PACC_LIB_DIR})

# Check for zlib
find_package(ZLIB)
if(ZLIB_FOUND)
    add_definitions(-DPACC_ZLIB)
    message("++ PACC_ZLIB variable set")
    include_directories(${ZLIB_INCLUDE_DIR})
	install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/src/gzstream.h DESTINATION include)
	set(BEAGLE_HAVE_LIBZ 1)
else(ZLIB_FOUND)
    message("++ Cannot find the zlib library") 
endif(ZLIB_FOUND)

# Generate beagle/config.hpp file
CONFIGURE_FILE(${CMAKE_CURRENT_SOURCE_DIR}/src/beagle/config.hpp.in ${CMAKE_CURRENT_BINARY_DIR}/beagle/config.hpp)

# Define targets subdirectories
file(GLOB BEAGLE_HEADERS    src/beagle/*.hpp)
file(GLOB BEAGLE_SRC        src/beagle/*.cpp)
file(GLOB BEAGLE_GA_HEADERS src/beagle/GA/*.hpp)
file(GLOB BEAGLE_GA_SRC     src/beagle/GA/*.cpp)
file(GLOB BEAGLE_GP_HEADERS src/beagle/GP/*.hpp)
file(GLOB BEAGLE_GP_SRC     src/beagle/GP/*.cpp)

# Include headers required
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src ${CMAKE_CURRENT_BINARY_DIR})

# Create library targets
add_library(openbeagle SHARED ${BEAGLE_SRC})
target_link_libraries(openbeagle pacc)
if(ZLIB_FOUND)
    target_link_libraries(openbeagle ${ZLIB_LIBRARY})
endif(ZLIB_FOUND)
set_target_properties(openbeagle PROPERTIES VERSION ${BEAGLE_VERSION})

add_library(openbeagle-GA SHARED ${BEAGLE_GA_SRC})
add_dependencies(openbeagle-GA openbeagle pacc)
target_link_libraries(openbeagle-GA openbeagle)
set_target_properties(openbeagle-GA PROPERTIES VERSION ${BEAGLE_VERSION})

add_library(openbeagle-GP SHARED ${BEAGLE_GP_SRC})
add_dependencies(openbeagle-GP openbeagle openbeagle-GA)
target_link_libraries(openbeagle-GP openbeagle-GA openbeagle pacc)
set_target_properties(openbeagle-GP PROPERTIES VERSION ${BEAGLE_VERSION})

# Install dependencies
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/beagle/config.hpp ${BEAGLE_HEADERS} DESTINATION include/beagle)
install(FILES ${BEAGLE_GA_HEADERS} DESTINATION include/beagle/GA)
install(FILES ${BEAGLE_GP_HEADERS} DESTINATION include/beagle/GP)

# Install targets
install(TARGETS openbeagle    DESTINATION lib)
install(TARGETS openbeagle-GA DESTINATION lib)
install(TARGETS openbeagle-GP DESTINATION lib)

# ant example
file(GLOB ANT_SRC  examples/ant/*.cpp)
file(GLOB ANT_DATA examples/ant/*.conf examples/ant/*.xml examples/ant/*.trail examples/ant/ReadMe.txt)
add_executable(ant ${ANT_SRC})
add_dependencies(ant openbeagle-GP openbeagle-GA openbeagle pacc)
target_link_libraries(ant openbeagle-GP openbeagle-GA openbeagle pacc)
install(TARGETS ant DESTINATION bin/openbeagle/ant)
install(FILES ${ANT_DATA} DESTINATION bin/openbeagle/ant)

# knapsack example
file(GLOB KNAPSACK_SRC  examples/knapsack/*.cpp)
file(GLOB KNAPSACK_DATA examples/knapsack/*.conf examples/knapsack/ReadMe.txt)
add_executable(knapsack ${KNAPSACK_SRC})
add_dependencies(knapsack openbeagle-GA openbeagle pacc)
target_link_libraries(knapsack openbeagle-GA openbeagle pacc)
install(TARGETS knapsack DESTINATION bin/openbeagle/knapsack)
install(FILES ${KNAPSACK_DATA} DESTINATION bin/openbeagle/knapsack)

# maxfct example
file(GLOB MAXFCT_SRC  examples/maxfct/*.cpp)
file(GLOB MAXFCT_DATA examples/maxfct/*.conf examples/maxfct/ReadMe.txt)
add_executable(maxfct ${MAXFCT_SRC})
add_dependencies(maxfct openbeagle-GA openbeagle pacc)
target_link_libraries(maxfct openbeagle-GA openbeagle pacc)
install(TARGETS maxfct DESTINATION bin/openbeagle/maxfct)
install(FILES ${MAXFCT_DATA} DESTINATION bin/openbeagle/maxfct)

# maxfctes example
file(GLOB MAXFCTES_SRC  examples/maxfctes/*.cpp)
file(GLOB MAXFCTES_DATA examples/maxfctes/*.conf examples/maxfctes/ReadMe.txt)
add_executable(maxfctes ${MAXFCTES_SRC})
add_dependencies(maxfctes openbeagle-GA openbeagle pacc)
target_link_libraries(maxfctes openbeagle-GA openbeagle pacc)
install(TARGETS maxfctes DESTINATION bin/openbeagle/maxfctes)
install(FILES ${MAXFCTES_DATA} DESTINATION bin/openbeagle/maxfctes)

# maxfctfloat example
file(GLOB MAXFCTFLOAT_SRC  examples/maxfctfloat/*.cpp)
file(GLOB MAXFCTFLOAT_DATA examples/maxfctfloat/*.conf examples/maxfctfloat/ReadMe.txt)
add_executable(maxfctfloat ${MAXFCTFLOAT_SRC})
add_dependencies(maxfctfloat openbeagle-GA openbeagle pacc)
target_link_libraries(maxfctfloat openbeagle-GA openbeagle pacc)
install(TARGETS maxfctfloat DESTINATION bin/openbeagle/maxfctfloat)
install(FILES ${MAXFCTFLOAT_DATA} DESTINATION bin/openbeagle/maxfctfloat)

# multiplexer example
file(GLOB MULTIPLEXER_SRC  examples/multiplexer/*.cpp)
file(GLOB MULTIPLEXER_DATA examples/multiplexer/*.conf examples/multiplexer/ReadMe.txt)
add_executable(multiplexer ${MULTIPLEXER_SRC})
add_dependencies(multiplexer openbeagle-GP openbeagle-GA openbeagle pacc)
target_link_libraries(multiplexer openbeagle-GP openbeagle-GA openbeagle pacc)
install(TARGETS multiplexer DESTINATION bin/openbeagle/multiplexer)
install(FILES ${MULTIPLEXER_DATA} DESTINATION bin/openbeagle/multiplexer)

# onemax example
file(GLOB ONEMAX_SRC  examples/onemax/*.cpp)
file(GLOB ONEMAX_DATA examples/onemax/*.conf examples/onemax/ReadMe.txt)
add_executable(onemax ${ONEMAX_SRC})
add_dependencies(onemax openbeagle-GA openbeagle pacc)
target_link_libraries(onemax openbeagle-GA openbeagle pacc)
install(TARGETS onemax DESTINATION bin/openbeagle/onemax)
install(FILES ${ONEMAX_DATA} DESTINATION bin/openbeagle/onemax)

# parity example
set(PARITY_SRC examples/parity/ParityEvalOp.cpp examples/parity/ParityMain.cpp)
set(PARITY_FAST_SRC examples/parity/ParityFastEvalOp.cpp examples/parity/ParityFastMain.cpp)
file(GLOB PARITY_DATA examples/parity/*.conf examples/parity/ReadMe.txt)
add_executable(parity ${PARITY_SRC})
add_dependencies(parity openbeagle-GP openbeagle-GA openbeagle pacc)
target_link_libraries(parity openbeagle-GP openbeagle-GA openbeagle pacc)
add_executable(parity-fast ${PARITY_FAST_SRC})
add_dependencies(parity-fast openbeagle-GP openbeagle-GA openbeagle pacc)
target_link_libraries(parity-fast openbeagle-GP openbeagle-GA openbeagle pacc)
install(TARGETS parity parity-fast DESTINATION bin/openbeagle/parity)
install(FILES ${PARITY_DATA} DESTINATION bin/openbeagle/parity)

# spambase example
file(GLOB SPAMBASE_SRC  examples/spambase/*.cpp)
file(GLOB SPAMBASE_DATA examples/spambase/*.conf examples/spambase/spambase.data examples/spambase/ReadMe.txt)
add_executable(spambase ${SPAMBASE_SRC})
add_dependencies(spambase openbeagle-GP openbeagle-GA openbeagle pacc)
target_link_libraries(spambase openbeagle-GP openbeagle-GA openbeagle pacc)
install(TARGETS spambase DESTINATION bin/openbeagle/spambase)
install(FILES ${SPAMBASE_DATA} DESTINATION bin/openbeagle/spambase)

# symbreg example
file(GLOB SYMBREG_SRC  examples/symbreg/*.cpp)
file(GLOB SYMBREG_DATA examples/symbreg/*.conf examples/symbreg/ReadMe.txt)
add_executable(symbreg ${SYMBREG_SRC})
add_dependencies(symbreg openbeagle-GP openbeagle-GA openbeagle pacc)
target_link_libraries(symbreg openbeagle-GP openbeagle-GA openbeagle pacc)
install(TARGETS symbreg DESTINATION bin/openbeagle/symbreg)
install(FILES ${SYMBREG_DATA} DESTINATION bin/openbeagle/symbreg)

# tsp example
file(GLOB TSP_SRC  examples/tsp/*.cpp)
file(GLOB TSP_DATA examples/tsp/*.conf examples/tsp/ReadMe.txt)
add_executable(tsp ${TSP_SRC})
add_dependencies(tsp openbeagle-GA openbeagle pacc)
target_link_libraries(tsp openbeagle-GA openbeagle pacc)
install(TARGETS tsp DESTINATION bin/openbeagle/tsp)
install(FILES ${TSP_DATA} DESTINATION bin/openbeagle/tsp)

# zeromin example
file(GLOB ZEROMIN_SRC  examples/zeromin/*.cpp)
file(GLOB ZEROMIN_DATA examples/zeromin/*.conf examples/zeromin/ReadMe.txt)
add_executable(zeromin ${ZEROMIN_SRC})
add_dependencies(zeromin openbeagle-GA openbeagle pacc)
target_link_libraries(zeromin openbeagle-GA openbeagle pacc)
install(TARGETS zeromin DESTINATION bin/openbeagle/zeromin)
install(FILES ${ZEROMIN_DATA} DESTINATION bin/openbeagle/zeromin)

# Enable package creation
set(CPACK_PACKAGE_NAME OpenBEAGLE)
set(CPACK_RESOURCE_FILE_README ${CMAKE_CURRENT_SOURCE_DIR}/ReadMe.txt)
set(CPACK_RESOURCE_FILE_LICENSE ${CMAKE_CURRENT_SOURCE_DIR}/License.txt)
set(CPACK_PACKAGE_VERSION ${BEAGLE_VERSION})
set(CPACK_SOURCE_GENERATOR "TGZ" "ZIP")
include(CPack)

