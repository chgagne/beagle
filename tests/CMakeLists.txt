# Tests. Included by the top-level CMakeLists.txt when BEAGLE_BUILD_TESTS is ON,
# after enable_testing().

add_subdirectory(unit)
if(BEAGLE_MPI)
  add_subdirectory(mpi)
endif()

# Shipped configuration files and example sources use the 4.0 factory names.
add_test(NAME shipped_files_use_current_names
  COMMAND ${CMAKE_COMMAND} "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
          -P "${CMAKE_CURRENT_SOURCE_DIR}/check_shipped_names.cmake")
set_tests_properties(shipped_files_use_current_names PROPERTIES LABELS unit)

# --- XML tree comparison and legacy milestones -----------------------------
# tests/tools/xml-tree-equal.py compares two XML trees (element names, attribute
# lists in order, stripped text; see its header). Phase 5 replaces the XML layer,
# and these tests show that the new one still reads the files written by the old
# one and writes the same trees. They need Python 3.
find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
  add_test(NAME xml_tree_equal_selftest
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/xml-tree-equal.py" --self-test)
  set_tests_properties(xml_tree_equal_selftest PROPERTIES LABELS unit)

  # legacy_<case>: restart the example from the milestone recorded after
  # generation 3 with the PACC XML code (tests/data/legacy/<case>-gen3.obm.gz),
  # run to generation 5, and compare the milestone with the recorded
  # <case>-gen5.obm.gz. The milestones are gzip files, so zlib is required.
  # Re-record them with tests/tools/record-legacy.sh (the table below must match).
  # Since doubles are written with 17 digits (rulings, section 1), the comparison
  # uses --rounded: a number of the continuation equals the recorded one when it
  # gives the recorded text with the digits PACC wrote (6, 9, 12 or 15).
  # symbreg-gen5 is recorded by 4.0 from the PACC symbreg-gen3: reading a GP tree
  # drew random numbers before ruling 1b (gp-07), so the PACC continuation
  # (kept as pacc-symbreg-gen5.obm.gz for test_beagle_xml.cpp) followed another
  # random stream.
  # Only without OpenMP: the milestones hold a single Randomizer, which an OpenMP
  # build (RandomizerMulti, one generator per thread, the others seeded at random)
  # does not read, and continuations under OpenMP are not reproducible.
  # knapsack-nsga2: since the NSGA-II crowding distance is normalised (Phase 10,
  # ruling 3c), the continuation no longer matches the PACC-era
  # knapsack-nsga2-gen5.obm.gz, which stays for the XML reader test
  # (test_beagle_xml.cpp); it is compared with the -libcxx (Apple clang) and
  # -libstdcxx (g++) continuations recorded by this version from the same gen3.
  # Both were recorded again in 4.1.0 (wave 5, E2): the two-objective sort
  # lists each front after the first in increasing index.
  if(BEAGLE_HAVE_LIBZ AND "${_beagle_omp_mode}" STREQUAL "NONE")
    # <case>:<example>[:<relative tolerance for numbers>|LOAD_ONLY]
    # LOAD_ONLY: the continuation is not compared with a recorded one, only run
    # (maxfctfloat-cmaes: the eigen decomposition changed in 4.0, decision E1;
    # legacy_maxfctfloat-cmaes_load below checks the values it reads).
    # symbreg: fitness is written with 17 digits since Phase 10, and its last
    # digits depend on the math library (exp, log: macOS arm64 and glibc x86-64
    # differ at about 2e-16 relative); the trajectory itself is the same.
    set(_legacy_cases
      onemax:onemax
      symbreg:symbreg:1e-12
      knapsack-nsga2:knapsack
      maxfctfloat-cmaes:maxfctfloat:LOAD_ONLY
      ant:ant)
    foreach(_entry IN LISTS _legacy_cases)
      string(REPLACE ":" ";" _parts "${_entry}")
      list(GET _parts 0 _case)
      list(GET _parts 1 _example)
      set(_rel_tol "")
      set(_load_only OFF)
      list(LENGTH _parts _nparts)
      if(_nparts GREATER 2)
        list(GET _parts 2 _rel_tol)
        if(_rel_tol STREQUAL "LOAD_ONLY")
          set(_rel_tol "")
          set(_load_only ON)
        endif()
      endif()
      if(TARGET ${_example})
        add_test(NAME legacy_${_case}
          COMMAND ${CMAKE_COMMAND}
            "-DPROGRAM=$<TARGET_FILE:${_example}>" -DCASE=${_case}
            "-DDATA_DIR=${CMAKE_CURRENT_SOURCE_DIR}/data/legacy"
            "-DCOMPARE=${CMAKE_CURRENT_SOURCE_DIR}/tools/xml-tree-equal.py"
            "-DPYTHON=${Python3_EXECUTABLE}" "-DREL_TOL=${_rel_tol}" "-DLOAD_ONLY=${_load_only}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/check_legacy_milestone.cmake"
          WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/${_example}")
        set_tests_properties(legacy_${_case} PROPERTIES TIMEOUT 120 LABELS legacy)
      endif()
    endforeach()

    # milestone_gzip: a gzip milestone written by Beagle::XML reads back as its
    # decompressed copy does (see check_milestone_gzip.cmake).
    if(TARGET onemax)
      add_test(NAME milestone_gzip
        COMMAND ${CMAKE_COMMAND}
          "-DPROGRAM=$<TARGET_FILE:onemax>"
          "-DCOMPARE=${CMAKE_CURRENT_SOURCE_DIR}/tools/xml-tree-equal.py"
          "-DPYTHON=${Python3_EXECUTABLE}"
          -P "${CMAKE_CURRENT_SOURCE_DIR}/check_milestone_gzip.cmake"
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/onemax")
      set_tests_properties(milestone_gzip PROPERTIES TIMEOUT 120 LABELS legacy)
    endif()
  else()
    message(STATUS "zlib not found or OpenMP on: the legacy milestone tests are not registered")
  endif()
else()
  message(STATUS "Python 3 not found: the XML tree comparison and legacy milestone tests are not registered")
endif()

# legacy_spambase: load (not restart) the spambase milestone written by the PACC
# XML code, whose tokens "0" and "1" are now FALSE and TRUE with legacy aliases.
# See tests/legacy_spambase_load.cpp.
if(BEAGLE_HAVE_LIBZ)
  set(_spambase "${PROJECT_SOURCE_DIR}/src/Beagle-Examples/spambase")
  add_executable(legacy_spambase_load legacy_spambase_load.cpp
    "${_spambase}/EphemeralPercent.cpp" "${_spambase}/EqualTo.cpp"
    "${_spambase}/IfThenElse.cpp" "${_spambase}/LessThan.cpp")
  target_include_directories(legacy_spambase_load PRIVATE "${_spambase}")
  target_link_libraries(legacy_spambase_load PRIVATE Beagle::STGP)
  beagle_target_warnings(legacy_spambase_load)
  set_target_properties(legacy_spambase_load PROPERTIES CXX_EXTENSIONS OFF)
  add_test(NAME legacy_spambase
    COMMAND legacy_spambase_load "${CMAKE_CURRENT_SOURCE_DIR}/data/legacy/spambase-gen3.obm.gz")
  set_tests_properties(legacy_spambase PROPERTIES TIMEOUT 120 LABELS legacy)
endif()

# legacy_maxfctfloat-cmaes_load: read the CMA-ES strategy values (Beagle::Matrix
# and Beagle::Vector on Eigen) of the maxfctfloat-cmaes milestone written with
# PACC Math, and check them against the file's text. See tests/legacy_cma_load.cpp.
if(BEAGLE_HAVE_LIBZ)
  add_executable(legacy_cma_load legacy_cma_load.cpp)
  target_link_libraries(legacy_cma_load PRIVATE Beagle::CMA)
  beagle_target_warnings(legacy_cma_load)
  set_target_properties(legacy_cma_load PROPERTIES CXX_EXTENSIONS OFF)
  add_test(NAME legacy_maxfctfloat-cmaes_load
    COMMAND legacy_cma_load "${CMAKE_CURRENT_SOURCE_DIR}/data/legacy/maxfctfloat-cmaes-gen3.obm.gz")
  set_tests_properties(legacy_maxfctfloat-cmaes_load PROPERTIES TIMEOUT 120 LABELS legacy)
endif()

# example_maxfct_deme_restart: three demes of 20 with ring migration (the default
# algorithm, no beagle.conf), restarted from the milestone written after the first
# deme of generation 2, when the second deme's migration buffer holds immigrants.
# The restarted run must end as the uninterrupted one (not checked with OpenMP
# DYNAMIC). See tests/check_deme_restart.cmake.
if(TARGET maxfct)
  if("${_beagle_omp_mode}" STREQUAL "DYNAMIC")
    set(_deme_restart_compare OFF)
  else()
    set(_deme_restart_compare ON)
  endif()
  add_test(NAME example_maxfct_deme_restart
    COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:maxfct>" -DPREFIX=example_maxfct_deme_restart
            "-DPROGRAM_ARGS=-OBec.pop.size=20/20/20|-OBec.rand.seed=1" -DCOMPARE=${_deme_restart_compare}
            -P "${CMAKE_CURRENT_SOURCE_DIR}/check_deme_restart.cmake"
    WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/maxfct")
  set_tests_properties(example_maxfct_deme_restart PROPERTIES TIMEOUT 120 LABELS example)
endif()

# example_maxfct_1cladapt_restart: maxfct with OneCommaLambdaAdaptedOp
# (tests/data/ec/maxfct-1cladapt.conf), whose adapted lambda is a register value:
# generation 3 restarted to 6 must equal the uninterrupted run to 6.
# tests/check_omp_seeding.cmake (MODE=restart) does the work; it reads gzip milestones.
if(TARGET maxfct AND BEAGLE_HAVE_LIBZ AND NOT "${_beagle_omp_mode}" STREQUAL "DYNAMIC")
  add_test(NAME example_maxfct_1cladapt_restart
    COMMAND ${CMAKE_COMMAND} -DMODE=restart "-DPROGRAM=$<TARGET_FILE:maxfct>"
            -DPREFIX=example_maxfct_1cladapt_restart
            "-DPROGRAM_ARGS=-OBconf=${CMAKE_CURRENT_SOURCE_DIR}/data/ec/maxfct-1cladapt.conf|-OBec.rand.seed=1"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/check_omp_seeding.cmake"
    WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/maxfct")
  set_tests_properties(example_maxfct_1cladapt_restart PROPERTIES TIMEOUT 120 LABELS example)
endif()

# Restart equals uninterrupted run for configurations whose state holds doubles
# (rulings, section 1): the milestone must write every double with 17 significant
# digits, and reading a GP tree must not draw random numbers. Each entry is
# <test>|<example>|<conf>|<seed>|<restart generation>|<last generation>.
#   example_maxfctfloat_es_restart     1+1-ES, sigma adapted by the 1/5th rule
#                                      (failed at 6 digits: sigma 3.1689 against 3.16891)
#   example_maxfctfloat_cmaes_restart  CMA-ES state (B, D, paths, mean, sigma)
#   example_maxfctes_restart           SA-ES (value, strategy) pairs
#   example_symbreg_restart            GP with ephemeral constants and the regression data set
#   example_symbreg_hfc_restart        GP with hierarchical fair competition on five demes:
#                                      the admission thresholds in the HFC operator's
#                                      element (ruling B3; without them the first
#                                      generation after the restart had no emigration)
#   example_symbreg_ema_restart        GP with evolutionary module acquisition: the module
#                                      trees, written before the primitive super set
#                                      (generations 2 to 4: with 4 OpenMP threads, seed 1
#                                      reaches fitness 1 at generation 5 and stops, and a
#                                      restart from that final milestone goes on)
#   example_spambase_restart           STGP with the classification data set, whose CSV file
#                                      ends with blank lines kept as entries without values
#   example_lingp_symbreg_restart      Linear GP: the instruction super set in the milestone's
#                                      System and the programs read back by instruction name
#   example_symbreg-batch_restart      Batch GP (4.1.0): batch ephemeral constants read back
#                                      from the milestone (GP::EphemeralBatchT)
#   example_symbreg-batch_ema_restart  Batch GP with modules: module trees and their batch
#                                      ARG (GP::ArgumentT on GP::BatchDouble) read back
if(BEAGLE_HAVE_LIBZ AND NOT "${_beagle_omp_mode}" STREQUAL "DYNAMIC")
  foreach(_restart
      "example_maxfctfloat_es_restart|maxfctfloat|maxfctfloat-1+1-es.conf|3|30|60"
      "example_maxfctfloat_cmaes_restart|maxfctfloat|maxfctfloat-cmaes.conf|1|10|20"
      "example_maxfctes_restart|maxfctes|maxfctes-plus.conf|1|10|20"
      "example_symbreg_restart|symbreg|symbreg-generational.conf|1|10|20"
      "example_symbreg_hfc_restart|symbreg|symbreg-hfc.conf|1|2|4"
      "example_symbreg_ema_restart|symbreg|symbreg-ema.conf|1|2|4"
      "example_spambase_restart|spambase|spambase-generational.conf|1|3|6"
      "example_lingp_symbreg_restart|lingp_symbreg|lingp_symbreg-generational.conf|1|10|20"
      "example_symbreg-batch_restart|symbreg-batch|symbreg-generational.conf|1|2|4"
      "example_symbreg-batch_ema_restart|symbreg-batch|symbreg-ema.conf|1|2|4")
    string(REPLACE "|" ";" _restart "${_restart}")
    list(GET _restart 0 _name)
    list(GET _restart 1 _example)
    list(GET _restart 2 _conf)
    list(GET _restart 3 _seed)
    list(GET _restart 4 _half)
    list(GET _restart 5 _full)
    if(TARGET ${_example})
      add_test(NAME ${_name}
        COMMAND ${CMAKE_COMMAND} -DMODE=restart "-DPROGRAM=$<TARGET_FILE:${_example}>" -DPREFIX=${_name}
                "-DPROGRAM_ARGS=-OBconf=${_conf}|-OBec.rand.seed=${_seed}" -DHALF_GEN=${_half} -DFULL_GEN=${_full}
                -DRUN_TIMEOUT=600
                -P "${CMAKE_CURRENT_SOURCE_DIR}/check_omp_seeding.cmake"
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/${_example}")
      # Three runs; a Debug or sanitizer build of the GP examples takes minutes.
      set_tests_properties(${_name} PROPERTIES TIMEOUT 1800 LABELS example)
    endif()
  endforeach()
endif()

# --- OpenMP seeding ----------------------------------------------------------
# With BEAGLE_OMP_MODE=STATIC, one ec.rand.seed fixes the random stream of every
# thread (RandomizerMulti derives the seeds of threads 1 to N-1 from it), and the
# loops give each thread the same share of the work, so a run is reproducible for
# a fixed thread count. DYNAMIC hands the work out in a varying order: no test.
# Each test sets OMP_NUM_THREADS itself. tests/check_omp_seeding.cmake does the work.
#   omp_repeat_<example>  two runs (4 threads, seed 7) write the same milestone and log
#   omp_restart_maxfct    generation 3 restarted to 6 equals an uninterrupted run to 6
#                         (vivarium without its statistics, and randomizer states: a
#                         restart changes the last digit of a Std)
#   omp_restart_threads_maxfct  a 4-thread milestone restarted with ec.omp.threads=2
#                         stops with the message naming both counts
#   omp_onethread_onemax  one thread gives the evolution an OMP NONE build recorded
#                         (tests/data/omp/onemax-seed7-gen5.digest: the whole
#                         vivarium, statistics included, and the randomizer state; re-record it with
#                         an OMP NONE build, see the header of check_omp_seeding.cmake)
#   omp_zero_threads_onemax  ec.omp.threads=0 stops with a message (it divided by zero)
#   omp_serial_<case>     ec.omp.serial=always and ec.omp.serial=never end with the same
#                         vivarium and randomizers (4 threads; maxfct and knapsack NSGA-II
#                         breed in parallel, tsp runs selection, crossover, mutation and
#                         evaluation as operate() loops, spambase is GP)
if("${_beagle_omp_mode}" STREQUAL "STATIC")
  foreach(_case "maxfct|maxfct|-OBec.rand.seed=7|-OBec.term.maxgen=10"
                "tsp|tsp|-OBec.rand.seed=7|-OBec.term.maxgen=10"
                "knapsack_nsga2|knapsack|-OBconf=knapsack-nsga2.conf|-OBec.rand.seed=7|-OBec.term.maxgen=10"
                "spambase|spambase|-OBec.rand.seed=7|-OBec.term.maxgen=5")
    string(REPLACE "|" ";" _fields "${_case}")
    list(GET _fields 0 _name)
    list(GET _fields 1 _example)
    list(REMOVE_AT _fields 0 1)
    string(REPLACE ";" "|" _args "${_fields}")
    if(TARGET ${_example})
      add_test(NAME omp_serial_${_name}
        COMMAND ${CMAKE_COMMAND} -DMODE=serial "-DPROGRAM=$<TARGET_FILE:${_example}>"
                -DPREFIX=omp_serial_${_name} "-DPROGRAM_ARGS=${_args}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/check_omp_seeding.cmake"
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/${_example}")
      set_tests_properties(omp_serial_${_name} PROPERTIES TIMEOUT 300 LABELS "example"
        ENVIRONMENT "OMP_NUM_THREADS=4")
    endif()
  endforeach()
  foreach(_example maxfct spambase)
    if(TARGET ${_example})
      add_test(NAME omp_repeat_${_example}
        COMMAND ${CMAKE_COMMAND} -DMODE=repeat "-DPROGRAM=$<TARGET_FILE:${_example}>"
                -DPREFIX=omp_repeat_${_example} "-DPROGRAM_ARGS=-OBec.rand.seed=7|-OBec.term.maxgen=5"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/check_omp_seeding.cmake"
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/${_example}")
      set_tests_properties(omp_repeat_${_example} PROPERTIES TIMEOUT 120 LABELS "example"
        ENVIRONMENT "OMP_NUM_THREADS=4")
    endif()
  endforeach()
  # The quasi-random mutation in operator mode: its loop runs in one thread, so
  # that the shared sequence is drawn in individual order (4.0.0 drew in the
  # order the threads reached the critical section, and two runs differed).
  if(TARGET maxfctfloat)
    add_test(NAME omp_repeat_maxfctfloat_qr
      COMMAND ${CMAKE_COMMAND} -DMODE=repeat "-DPROGRAM=$<TARGET_FILE:maxfctfloat>"
              -DPREFIX=omp_repeat_maxfctfloat_qr
              "-DPROGRAM_ARGS=-OBconf=maxfctfloat-qr.conf|-OBec.rand.seed=7|-OBec.term.maxgen=5"
              -P "${CMAKE_CURRENT_SOURCE_DIR}/check_omp_seeding.cmake"
      WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/maxfctfloat")
    set_tests_properties(omp_repeat_maxfctfloat_qr PROPERTIES TIMEOUT 120 LABELS "example"
      ENVIRONMENT "OMP_NUM_THREADS=4")
  endif()
  if(TARGET maxfct)
    add_test(NAME omp_restart_maxfct
      COMMAND ${CMAKE_COMMAND} -DMODE=restart "-DPROGRAM=$<TARGET_FILE:maxfct>"
              -DPREFIX=omp_restart_maxfct "-DPROGRAM_ARGS=-OBec.rand.seed=3"
              -P "${CMAKE_CURRENT_SOURCE_DIR}/check_omp_seeding.cmake"
      WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/maxfct")
    set_tests_properties(omp_restart_maxfct PROPERTIES TIMEOUT 120 LABELS "example"
      ENVIRONMENT "OMP_NUM_THREADS=4")
    add_test(NAME omp_restart_threads_maxfct
      COMMAND ${CMAKE_COMMAND} -DMODE=restart_threads "-DPROGRAM=$<TARGET_FILE:maxfct>"
              -DPREFIX=omp_restart_threads_maxfct "-DPROGRAM_ARGS=-OBec.rand.seed=3"
              -P "${CMAKE_CURRENT_SOURCE_DIR}/check_omp_seeding.cmake"
      WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/maxfct")
    set_tests_properties(omp_restart_threads_maxfct PROPERTIES TIMEOUT 120 LABELS "example"
      ENVIRONMENT "OMP_NUM_THREADS=4")
  endif()
  if(TARGET onemax)
    add_test(NAME omp_onethread_onemax
      COMMAND ${CMAKE_COMMAND} -DMODE=reference "-DPROGRAM=$<TARGET_FILE:onemax>"
              -DPREFIX=omp_onethread_onemax "-DPROGRAM_ARGS=-OBec.rand.seed=7|-OBec.term.maxgen=5"
              "-DREFERENCE=${CMAKE_CURRENT_SOURCE_DIR}/data/omp/onemax-seed7-gen5.digest"
              -P "${CMAKE_CURRENT_SOURCE_DIR}/check_omp_seeding.cmake"
      WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/onemax")
    set_tests_properties(omp_onethread_onemax PROPERTIES TIMEOUT 120 LABELS "example"
      ENVIRONMENT "OMP_NUM_THREADS=1")
    add_test(NAME omp_zero_threads_onemax
      COMMAND ${CMAKE_COMMAND} -DMODE=zero_threads "-DPROGRAM=$<TARGET_FILE:onemax>"
              -DPREFIX=omp_zero_threads_onemax "-DPROGRAM_ARGS=-OBec.rand.seed=7"
              -P "${CMAKE_CURRENT_SOURCE_DIR}/check_omp_seeding.cmake"
      WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/onemax")
    set_tests_properties(omp_zero_threads_onemax PROPERTIES TIMEOUT 60 LABELS "example")
  endif()
endif()

# --- Consumer tests ---------------------------------------------------------
# consumer_install: install this build tree into a scratch prefix, then build
# and run tests/consumer against it with find_package(OpenBEAGLE).
# consumer_subdir: build tests/consumer with add_subdirectory() of this tree.
get_property(_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
set(BEAGLE_CONSUMER_PREFIX "${CMAKE_BINARY_DIR}/consumer-prefix")

# Forward compiler and build type / configuration to the consumer builds.
set(_consumer_common_options -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER})
# With BEAGLE_MPI, the consumer also links Beagle::IslandMPI (asked for as a
# package component in install mode).
set(_consumer_subdir_mpi)
if(BEAGLE_MPI)
  list(APPEND _consumer_common_options -DCONSUMER_MPI=ON)
  set(_consumer_subdir_mpi -DBEAGLE_MPI=ON)
endif()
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
      -DBEAGLE_OMP_MODE=${BEAGLE_OMP_MODE_USED}
      -DBEAGLE_PUGIXML=${BEAGLE_PUGIXML}
      -DBEAGLE_EIGEN=${BEAGLE_EIGEN}
      ${_consumer_subdir_mpi}
    --test-command ${_consumer_test_command})
set_tests_properties(consumer_subdir PROPERTIES
  TIMEOUT 1800
  LABELS "consumer;slow")
