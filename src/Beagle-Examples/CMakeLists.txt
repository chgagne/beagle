# Open BEAGLE examples. Included by the top-level CMakeLists.txt when
# BEAGLE_BUILD_EXAMPLES is ON. Libraries and data files follow the 2017 build;
# beagle_add_example() is defined in cmake/BeagleHelpers.cmake.
#
# Not built: knapsack-hpc and tsp-hpc (need the HPC module).
#
# Each example gets a smoke test (example_<name>) and one per .conf file in
# its DATA (conf_<name>_<stem>), both run with -OBec.term.maxgen=3. A test
# that cannot run is registered, then DISABLED with a one-line cause here, by
# set_tests_properties(<test> PROPERTIES DISABLED TRUE) placed inside
# if(BEAGLE_BUILD_TESTS) (the tests do not exist otherwise, and
# set_tests_properties on a missing test stops the configure). It then shows
# as "Not Run (Disabled)". None is disabled today.
#
# Exception: spambase-hillclimbing.conf and symbreg-hillclimbing.conf end only
# on ec.term.maxevals (25000), so ec.term.maxgen has no effect and the
# spambase run takes over a minute. Their conf tests add
# -OBec.term.maxevals=500 (CONF_ARGS), about 40 generations and under 2 s.
# Only those two: the other programs do not register ec.term.maxevals, and an
# unknown key on the command line stops the program.

set(_src "${CMAKE_CURRENT_SOURCE_DIR}")

# ant
file(GLOB _data CONFIGURE_DEPENDS
  "${_src}/ant/*.conf" "${_src}/ant/*.xml" "${_src}/ant/*.trail" "${_src}/ant/ReadMe.txt")
beagle_add_example(ant LIBS Beagle::GP DATA ${_data})
if(BEAGLE_BUILD_TESTS)
  # A milestone written at generation 3 restarted to 6 equals the uninterrupted
  # run to 6 (check_omp_seeding.cmake, restart mode, which needs no OpenMP).
  # With seeds 6 and 9 the ant of the last evaluation stands on the piece it
  # ate last, which AntSimulator::write covers with the ant: the read used to
  # stop on the count of eaten pieces. Not with OMP DYNAMIC, whose work order
  # changes from run to run, as the other restart tests.
  if(("${_beagle_omp_mode}" STREQUAL "NONE") OR ("${_beagle_omp_mode}" STREQUAL "STATIC"))
    foreach(_seed 6 9)
      add_test(NAME example_ant_restart_seed${_seed}
        COMMAND ${CMAKE_COMMAND} -DMODE=restart "-DPROGRAM=$<TARGET_FILE:ant>"
                -DPREFIX=example_ant_restart_seed${_seed} "-DPROGRAM_ARGS=-OBec.rand.seed=${_seed}"
                -P "${PROJECT_SOURCE_DIR}/tests/check_omp_seeding.cmake"
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/ant")
      set_tests_properties(example_ant_restart_seed${_seed} PROPERTIES TIMEOUT 120 LABELS example)
    endforeach()
  endif()
  # A trail file that does not exist stops with a message naming it (it used
  # to end with a segmentation fault).
  add_test(NAME example_ant_no_trail
    COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:ant>" "-DARGUMENT=-OBant.trail.filename=nofile.trail"
            "-DREGEX=nofile\\.trail" -DALLOW_ABORT=ON
            -P "${PROJECT_SOURCE_DIR}/tests/check_exit_message.cmake"
    WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/ant")
  set_tests_properties(example_ant_no_trail PROPERTIES TIMEOUT 60 LABELS example)
endif()

# coev_symbreg: two populations (GP expressions and float vector training sets)
# evolved by two std::threads that exchange evaluation sets. The program runs two
# configuration files at once, so it has no default or per-conf test here; its
# tests are registered below.
file(GLOB _data CONFIGURE_DEPENDS "${_src}/coev_symbreg/*.conf" "${_src}/coev_symbreg/ReadMe.txt")
beagle_add_example(coev_symbreg LIBS Beagle::Coev Beagle::FltVec DATA ${_data} NO_CONF_TESTS)
if(BEAGLE_BUILD_TESTS)
  # The program gives each population its own milestone prefix and log file
  # (-prefix=<name> becomes <name>-symgp and <name>-trainset), because an
  # -OBms.write.prefix would reach both. The confs set the seeds (1 and 2), so
  # the tests pass none (an -OBec.rand.seed would give both the same seed).
  # A trigger that does not match the number of populations would hang the
  # run: every test has a timeout.
  set(_coev_dir "${PROJECT_BINARY_DIR}/bin/coev_symbreg")
  add_test(NAME example_coev_symbreg
    COMMAND coev_symbreg -OBec.term.maxgen=3 -prefix=example_coev_symbreg
    WORKING_DIRECTORY "${_coev_dir}")
  set_tests_properties(example_coev_symbreg PROPERTIES TIMEOUT 60 LABELS example)
  # Two runs write identical files (Coev sorts the evaluation sets by ID). Not
  # with BEAGLE_OMP_MODE=DYNAMIC, whose parallel loops hand the work to threads in
  # an order that changes from run to run. In a STATIC build the seed of a
  # population's configuration file fixes the stream of each of its threads
  # (RandomizerMulti derives them), and the test sets 4 threads.
  if(("${_beagle_omp_mode}" STREQUAL "NONE") OR ("${_beagle_omp_mode}" STREQUAL "STATIC"))
    add_test(NAME example_coev_symbreg_repeat
      COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:coev_symbreg>"
              -DPREFIX=example_coev_symbreg_repeat "-DPROGRAM_ARGS=-OBec.term.maxgen=3"
              -P "${PROJECT_SOURCE_DIR}/tests/check_coev_repeat.cmake"
      WORKING_DIRECTORY "${_coev_dir}")
    set_tests_properties(example_coev_symbreg_repeat PROPERTIES TIMEOUT 120 LABELS example
      ENVIRONMENT "OMP_NUM_THREADS=4")
  endif()
  # Milestones written at generation 2 restart both populations up to generation 3.
  add_test(NAME example_coev_symbreg_restart
    COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:coev_symbreg>"
            -DPREFIX=example_coev_symbreg_restart "-DPOPULATIONS=symgp|trainset"
            -P "${PROJECT_SOURCE_DIR}/tests/check_coev_restart.cmake"
    WORKING_DIRECTORY "${_coev_dir}")
  set_tests_properties(example_coev_symbreg_restart PROPERTIES TIMEOUT 120 LABELS example)
endif()

# ipd: two populations of iterated prisoner's dilemma players, evolved by two
# std::threads that exchange evaluation sets (same layout and tests as
# coev_symbreg; the milestone prefix and log names are <name>-thread1 and
# <name>-thread2, the confs seed the populations with 1 and 2).
file(GLOB _data CONFIGURE_DEPENDS "${_src}/ipd/*.conf" "${_src}/ipd/ReadMe.txt")
beagle_add_example(ipd LIBS Beagle::Coev Beagle::BitStr DATA ${_data} NO_CONF_TESTS)
if(BEAGLE_BUILD_TESTS)
  set(_coev_dir "${PROJECT_BINARY_DIR}/bin/ipd")
  add_test(NAME example_ipd
    COMMAND ipd -OBec.term.maxgen=3 -prefix=example_ipd
    WORKING_DIRECTORY "${_coev_dir}")
  set_tests_properties(example_ipd PROPERTIES TIMEOUT 60 LABELS example)
  # Not with OMP DYNAMIC, as example_coev_symbreg_repeat.
  if(("${_beagle_omp_mode}" STREQUAL "NONE") OR ("${_beagle_omp_mode}" STREQUAL "STATIC"))
    add_test(NAME example_ipd_repeat
      COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:ipd>"
              -DPREFIX=example_ipd_repeat "-DPROGRAM_ARGS=-OBec.term.maxgen=3"
              -P "${PROJECT_SOURCE_DIR}/tests/check_coev_repeat.cmake"
      WORKING_DIRECTORY "${_coev_dir}")
    set_tests_properties(example_ipd_repeat PROPERTIES TIMEOUT 120 LABELS example
      ENVIRONMENT "OMP_NUM_THREADS=4")
  endif()
  add_test(NAME example_ipd_restart
    COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:ipd>"
            -DPREFIX=example_ipd_restart "-DPOPULATIONS=thread1|thread2"
            -P "${PROJECT_SOURCE_DIR}/tests/check_coev_restart.cmake"
    WORKING_DIRECTORY "${_coev_dir}")
  set_tests_properties(example_ipd_restart PROPERTIES TIMEOUT 120 LABELS example)
endif()

# island_maxfct: the maxfct problem on three islands (std::threads in one
# program) with ring migration over an in-process Island::LocalNetwork. The
# evaluation operator is compiled from the maxfct sources (shared, not copied).
# Like the Coev examples, the program runs three configuration files at once
# (the seeds 1, 2 and 3 are in the confs), so its tests are registered here and
# pass no seed. Only island1 logs to the console.
# With BEAGLE_MPI, the program also has the -mpi mode (one island per MPI
# process, Beagle::IslandMPI).
file(GLOB _data CONFIGURE_DEPENDS "${_src}/island_maxfct/*.conf" "${_src}/island_maxfct/ReadMe.txt")
set(_island_libs Beagle::Island Beagle::BitStr)
if(BEAGLE_MPI)
  list(APPEND _island_libs Beagle::IslandMPI)
endif()
beagle_add_example(island_maxfct LIBS ${_island_libs}
  SOURCES "${_src}/island_maxfct/IslandMaxFctMain.cpp" "${_src}/maxfct/MaxFctEvalOp.cpp"
  DATA ${_data} NO_CONF_TESTS)
if(BEAGLE_MPI)
  target_compile_definitions(island_maxfct PRIVATE ISLAND_MAXFCT_MPI)
endif()
if(BEAGLE_BUILD_TESTS)
  set(_island_dir "${PROJECT_BINARY_DIR}/bin/island_maxfct")
  # Synchronous migration (the default): each island waits for the message of
  # its predecessor at every generation.
  add_test(NAME example_island_maxfct
    COMMAND island_maxfct -OBec.term.maxgen=3 -prefix=example_island_maxfct
    WORKING_DIRECTORY "${_island_dir}")
  set_tests_properties(example_island_maxfct PROPERTIES TIMEOUT 60 LABELS example)
  # Asynchronous migration only has to complete (the outputs depend on timing,
  # so the prefix is not example_*: the seeded-output collection must not take them).
  add_test(NAME example_island_maxfct_async
    COMMAND island_maxfct -async -OBec.term.maxgen=3 -prefix=async_island_maxfct
    WORKING_DIRECTORY "${_island_dir}")
  set_tests_properties(example_island_maxfct_async PROPERTIES TIMEOUT 60 LABELS example)
  # An island that throws aborts the network: the others stop with an error
  # instead of waiting for it. The script checks the exit status, the message
  # of the failing island, the abort reported by the other two and the time
  # taken. The log files depend on timing: prefix fail_*, not example_*.
  add_test(NAME example_island_maxfct_fail
    COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:island_maxfct>"
            "-DPROGRAM_ARGS=-fail=island2|-OBec.term.maxgen=3|-prefix=fail_island_maxfct"
            "-DMESSAGE=asked to fail \\(-fail\\)" -DMAX_SECONDS=20
            -P "${PROJECT_SOURCE_DIR}/tests/check_island_fail.cmake"
    WORKING_DIRECTORY "${_island_dir}")
  set_tests_properties(example_island_maxfct_fail PROPERTIES TIMEOUT 60 LABELS example)
  # Two runs write identical files: in synchronous mode every island processes
  # its immigrants in ReceiveFrom order. Not with OMP DYNAMIC, as the Coev tests.
  if(("${_beagle_omp_mode}" STREQUAL "NONE") OR ("${_beagle_omp_mode}" STREQUAL "STATIC"))
    add_test(NAME example_island_maxfct_repeat
      COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:island_maxfct>"
              -DPREFIX=example_island_maxfct_repeat "-DPROGRAM_ARGS=-OBec.term.maxgen=10"
              -P "${PROJECT_SOURCE_DIR}/tests/check_coev_repeat.cmake"
      WORKING_DIRECTORY "${_island_dir}")
    set_tests_properties(example_island_maxfct_repeat PROPERTIES TIMEOUT 120 LABELS example
      ENVIRONMENT "OMP_NUM_THREADS=4")
  endif()
  # Milestones written at generation 2 restart the three islands up to generation 3.
  add_test(NAME example_island_maxfct_restart
    COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:island_maxfct>"
            -DPREFIX=example_island_maxfct_restart "-DPOPULATIONS=island1|island2|island3"
            -P "${PROJECT_SOURCE_DIR}/tests/check_coev_restart.cmake"
    WORKING_DIRECTORY "${_island_dir}")
  set_tests_properties(example_island_maxfct_restart PROPERTIES TIMEOUT 120 LABELS example)
  # -mpi mode: the three islands as three MPI processes (mpiexec -n 3).
  if(BEAGLE_MPI AND NOT MPIEXEC_EXECUTABLE)
    message(WARNING "BEAGLE_MPI is ON but FindMPI found no mpiexec (MPIEXEC_EXECUTABLE): "
                    "the MPI tests of island_maxfct are not registered.")
  elseif(BEAGLE_MPI)
    set(_mpiexec ${MPIEXEC_EXECUTABLE} ${MPIEXEC_NUMPROC_FLAG} 3 ${MPIEXEC_PREFLAGS})
    add_test(NAME example_island_maxfct_mpi
      COMMAND ${_mpiexec} $<TARGET_FILE:island_maxfct> ${MPIEXEC_POSTFLAGS}
              -mpi -OBec.term.maxgen=3 -prefix=example_island_maxfct_mpi
      WORKING_DIRECTORY "${_island_dir}")
    set_tests_properties(example_island_maxfct_mpi PROPERTIES TIMEOUT 120 LABELS example)
    # A failing island stops every process (MPI_Abort) promptly; the other
    # islands report nothing (OTHERS NONE). Prefix fail_*, as the threaded test.
    string(REPLACE ";" "|" _mpiexec_args "${_mpiexec}")
    string(REPLACE ";" "|" _mpiexec_post "${MPIEXEC_POSTFLAGS}")
    add_test(NAME example_island_maxfct_mpi_fail
      COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:island_maxfct>" "-DLAUNCHER=${_mpiexec_args}"
              "-DPROGRAM_ARGS=${_mpiexec_post}|-mpi|-fail=island2|-OBec.term.maxgen=3|-prefix=fail_island_maxfct_mpi"
              "-DMESSAGE=asked to fail \\(-fail\\)" -DMAX_SECONDS=30 -DOTHERS=NONE
              -P "${PROJECT_SOURCE_DIR}/tests/check_island_fail.cmake"
      WORKING_DIRECTORY "${_island_dir}")
    set_tests_properties(example_island_maxfct_mpi_fail PROPERTIES TIMEOUT 120 LABELS example)
    # island1 stops first (generation 2); island2 and island3 stop one and two
    # generations later, and island3 still sends its emigrants (all 400
    # individuals, about 180 KB, beyond the eager limit of MPI's shared memory
    # transports) to island1. island1 keeps taking them until island3 says
    # goodbye, so every send completes and the run ends at once, well before
    # ec.transport.timeout (60 s), with no warning from close().
    add_test(NAME example_island_maxfct_mpi_early
      COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:island_maxfct>" "-DLAUNCHER=${_mpiexec_args}"
              "-DPROGRAM_ARGS=${_mpiexec_post}|-mpi|-OBec.term.maxgen=6|-only-island1=-OBec.term.maxgen=2|-OBec.transport.send=1|-OBec.pop.size=400|-OBec.transport.timeout=60|-prefix=early_island_maxfct_mpi"
              -DMAX_SECONDS=20 "-DFORBID=Warning: CommunicationsMPI"
              -P "${PROJECT_SOURCE_DIR}/tests/check_run_time.cmake"
      WORKING_DIRECTORY "${_island_dir}")
    set_tests_properties(example_island_maxfct_mpi_early PROPERTIES TIMEOUT 120 LABELS example)
    if("${_beagle_omp_mode}" STREQUAL "NONE")
      # Two MPI runs write identical files.
      add_test(NAME example_island_maxfct_mpi_repeat
        COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:island_maxfct>" "-DLAUNCHER=${_mpiexec_args}"
                -DPREFIX=example_island_maxfct_mpi_repeat
                "-DPROGRAM_ARGS=${_mpiexec_post}|-mpi|-OBec.term.maxgen=10"
                -P "${PROJECT_SOURCE_DIR}/tests/check_coev_repeat.cmake"
        WORKING_DIRECTORY "${_island_dir}")
      set_tests_properties(example_island_maxfct_mpi_repeat PROPERTIES TIMEOUT 180 LABELS example)
      # The MPI run writes the same files as the threaded one, except the
      # Island-Communications component in the milestones: CommunicationsMPI
      # writes its addresses (name and rank), CommunicationsLocal has none.
      add_test(NAME example_island_maxfct_mpi_local
        COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:island_maxfct>"
                -DLAUNCHER_A= "-DLAUNCHER_B=${_mpiexec_args}"
                -DPREFIX=example_island_maxfct_mpi_local "-DPROGRAM_ARGS=-OBec.term.maxgen=10"
                "-DARGS_B=${_mpiexec_post}|-mpi"
                "-DIGNORE_REGEX=<Island-Communications( />|>.*</Island-Communications>)"
                -P "${PROJECT_SOURCE_DIR}/tests/check_coev_repeat.cmake"
        WORKING_DIRECTORY "${_island_dir}")
      set_tests_properties(example_island_maxfct_mpi_local PROPERTIES TIMEOUT 180 LABELS example)
    endif()
  endif()
endif()

# knapsack
file(GLOB _data CONFIGURE_DEPENDS "${_src}/knapsack/*.conf" "${_src}/knapsack/ReadMe.txt")
beagle_add_example(knapsack LIBS Beagle::EMO Beagle::BitStr DATA ${_data})
if(BEAGLE_BUILD_TESTS)
  # Object values and weights of different sizes stop the program with a
  # message that names the two parameters by their keys (the message is wrapped
  # at the spaces, hence the dots). Exception::terminate() aborts.
  add_test(NAME example_knapsack_size_mismatch
    COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:knapsack>" "-DARGUMENT=-OBks.object.values=1/2/3"
            "-DREGEX='ks\\.object\\.values'.and.'ks\\.object\\.weights'" -DALLOW_ABORT=ON
            -P "${PROJECT_SOURCE_DIR}/tests/check_exit_message.cmake"
    WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/knapsack")
  set_tests_properties(example_knapsack_size_mismatch PROPERTIES TIMEOUT 60 LABELS example)
endif()

# lingp_symbreg: the symbreg problem with linear GP on a register machine
file(GLOB _data CONFIGURE_DEPENDS "${_src}/lingp_symbreg/*.conf" "${_src}/lingp_symbreg/ReadMe.txt")
beagle_add_example(lingp_symbreg LIBS Beagle::LinGP DATA ${_data})

# maxfct
file(GLOB _data CONFIGURE_DEPENDS "${_src}/maxfct/*.conf" "${_src}/maxfct/ReadMe.txt")
beagle_add_example(maxfct LIBS Beagle::BitStr DATA ${_data})

# maxfctfloat
file(GLOB _data CONFIGURE_DEPENDS "${_src}/maxfctfloat/*.conf" "${_src}/maxfctfloat/ReadMe.txt")
beagle_add_example(maxfctfloat LIBS Beagle::CMA Beagle::ES Beagle::FltVec DATA ${_data})

# maxfctes
file(GLOB _data CONFIGURE_DEPENDS "${_src}/maxfctes/*.conf" "${_src}/maxfctes/ReadMe.txt")
beagle_add_example(maxfctes LIBS Beagle::SAES DATA ${_data})

# multiplexer
file(GLOB _data CONFIGURE_DEPENDS "${_src}/multiplexer/*.conf" "${_src}/multiplexer/ReadMe.txt")
beagle_add_example(multiplexer LIBS Beagle::GP
  SOURCES "${_src}/multiplexer/IfBoolean.cpp" "${_src}/multiplexer/MultiplexerEvalOp.cpp"
          "${_src}/multiplexer/MultiplexerMain.cpp"
  DATA ${_data})
# multiplexer-batch: the same program on GP::BitBatch values, each program run
# once on the 2048 cases packed 64 per word (batch GP, since 4.1.0).
beagle_add_example(multiplexer-batch LIBS Beagle::GP
  SOURCES "${_src}/multiplexer/IfBitBatch.cpp" "${_src}/multiplexer/MultiplexerBatchEvalOp.cpp"
          "${_src}/multiplexer/MultiplexerBatchMain.cpp"
  DATA ${_data})

# onemax
file(GLOB _data CONFIGURE_DEPENDS "${_src}/onemax/*.conf" "${_src}/onemax/ReadMe.txt")
beagle_add_example(onemax LIBS Beagle::BitStr DATA ${_data})
if(BEAGLE_BUILD_TESTS)
  # A deme size of 0 (one deme, or the second of two: demes are separated by '/'
  # on the command line) stops at initialization with a message on ec.pop.size;
  # it used to stop on ec.elite.keepsize, or crash after generation 0.
  foreach(_case "zero:0" "second:20/0")
    string(REPLACE ":" ";" _parts "${_case}")
    list(GET _parts 0 _name)
    list(GET _parts 1 _value)
    add_test(NAME example_onemax_popsize_${_name}
      COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:onemax>" "-DARGUMENT=-OBec.pop.size=${_value}"
              "-DREGEX=parameter.ec\\.pop\\.size.is.invalid" -DALLOW_ABORT=ON
              -P "${PROJECT_SOURCE_DIR}/tests/check_exit_message.cmake"
      WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/onemax")
    set_tests_properties(example_onemax_popsize_${_name} PROPERTIES TIMEOUT 60 LABELS example)
  endforeach()
endif()

# onemax_api: onemax set up through API calls (Register values, operator sets
# built in code), no configuration file; it reuses the evaluation operator of
# onemax. It has no milestone operator, so ms.write.prefix is not a valid key
# and its smoke test is registered here. The program sets its own seed (1);
# the test passes none.
beagle_add_example(onemax_api LIBS Beagle::BitStr
  SOURCES "${_src}/onemax_api/OneMaxApiMain.cpp" "${_src}/onemax/OneMaxEvalOp.cpp"
  DATA "${_src}/onemax_api/ReadMe.txt" NO_CONF_TESTS)
if(BEAGLE_BUILD_TESTS)
  add_test(NAME example_onemax_api
    COMMAND onemax_api -OBec.term.maxgen=3 -OBlg.file.name=example_onemax_api.log
    WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/onemax_api")
  set_tests_properties(example_onemax_api PROPERTIES TIMEOUT 60 LABELS example)
endif()

# parity and parity-fast share their sources directory and data files.
file(GLOB _data CONFIGURE_DEPENDS "${_src}/parity/*.conf" "${_src}/parity/ReadMe.txt")
beagle_add_example(parity LIBS Beagle::STGP
  SOURCES "${_src}/parity/ParityEvalOp.cpp" "${_src}/parity/ParityMain.cpp"
  DATA ${_data})
beagle_add_example(parity-fast LIBS Beagle::STGP
  SOURCES "${_src}/parity/ParityFastEvalOp.cpp" "${_src}/parity/ParityFastMain.cpp"
  DATA ${_data})
if(BEAGLE_BUILD_TESTS)
  # parity-ema.conf with the plain GP-MutationStandardOp: the mutation used to
  # initialize its subtree with an empty tree in the context and the call stack
  # of the original tree, and the EMA module primitive read past that empty
  # tree (crash within 3 generations with seed 1). Run from an empty directory,
  # so that the parity beagle.conf (Koza's settings) is not read first.
  set(_ema_dir "${PROJECT_BINARY_DIR}/bin/parity/mutation-standard-ema")
  file(MAKE_DIRECTORY "${_ema_dir}")
  add_test(NAME gp_mutation_standard_ema_parity
    COMMAND parity "-OBconf=${PROJECT_SOURCE_DIR}/tests/data/gp/parity-ema-standard.conf"
            -OBec.term.maxgen=3 -OBec.rand.seed=1
            -OBms.write.prefix=gp_mutation_standard_ema_parity
            -OBlg.file.name=gp_mutation_standard_ema_parity.log
    WORKING_DIRECTORY "${_ema_dir}")
  set_tests_properties(gp_mutation_standard_ema_parity PROPERTIES TIMEOUT 120 LABELS example)
endif()

# spambase
file(GLOB _data CONFIGURE_DEPENDS
  "${_src}/spambase/*.conf" "${_src}/spambase/spambase.data" "${_src}/spambase/ReadMe.txt")
beagle_add_example(spambase LIBS Beagle::STGP DATA ${_data}
  CONF_ARGS "spambase-hillclimbing:-OBec.term.maxevals=500")
if(BEAGLE_BUILD_TESTS)
  # A data file of 50 rows, fewer than the 400 test cases sampled at each
  # evaluation: the evaluation used to read past the sampled indices. Run from
  # its own directory, which holds that spambase.data (the program reads it from
  # the working directory).
  set(_short_dir "${PROJECT_BINARY_DIR}/bin/spambase/short-data")
  file(MAKE_DIRECTORY "${_short_dir}")
  file(STRINGS "${_src}/spambase/spambase.data" _rows LIMIT_COUNT 50)
  string(REPLACE ";" "\n" _rows "${_rows}")
  file(WRITE "${_short_dir}/spambase.data" "${_rows}\n")
  add_test(NAME example_spambase_short_data
    COMMAND spambase "-OBconf=${_src}/spambase/spambase-generational.conf"
            -OBec.term.maxgen=2 -OBec.rand.seed=1
            -OBms.write.prefix=example_spambase_short_data
            -OBlg.file.name=example_spambase_short_data.log
    WORKING_DIRECTORY "${_short_dir}")
  set_tests_properties(example_spambase_short_data PROPERTIES TIMEOUT 120 LABELS example)
  # An empty data file stops with a message (the fitness used to be 0/0, NaN).
  set(_empty_dir "${PROJECT_BINARY_DIR}/bin/spambase/empty-data")
  file(MAKE_DIRECTORY "${_empty_dir}")
  file(WRITE "${_empty_dir}/spambase.data" "")
  add_test(NAME example_spambase_empty_data
    COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:spambase>" "-DARGUMENT=-OBec.term.maxgen=1"
            "-DREGEX=data set is empty" -DALLOW_ABORT=ON
            -P "${PROJECT_SOURCE_DIR}/tests/check_exit_message.cmake"
    WORKING_DIRECTORY "${_empty_dir}")
  set_tests_properties(example_spambase_empty_data PROPERTIES TIMEOUT 60 LABELS example)
endif()

# symbreg
file(GLOB _data CONFIGURE_DEPENDS "${_src}/symbreg/*.conf" "${_src}/symbreg/ReadMe.txt")
beagle_add_example(symbreg LIBS Beagle::STGP
  SOURCES "${_src}/symbreg/SymbRegEvalOp.cpp" "${_src}/symbreg/SymbRegMain.cpp"
  DATA ${_data}
  CONF_ARGS "symbreg-hillclimbing:-OBec.term.maxevals=500")
# symbreg-batch: the same program on GP::BatchDouble values, each tree run once
# per chunk of 32 samples (batch GP, since 4.1.0); every configuration file of
# symbreg, the ADF and module ones included.
beagle_add_example(symbreg-batch LIBS Beagle::STGP
  SOURCES "${_src}/symbreg/SymbRegEvalOp.cpp" "${_src}/symbreg/SymbRegBatchEvalOp.cpp"
          "${_src}/symbreg/SymbRegBatchMain.cpp"
  DATA ${_data}
  CONF_ARGS "symbreg-hillclimbing:-OBec.term.maxevals=500")
if(BEAGLE_BUILD_TESTS)
  # No tree deeper than gp.tree.maxdepth (17) in 50 generations of
  # symbreg-generational.conf (crossover, standard, shrink and swap
  # mutations); the statistics used to report depth 18, from
  # GP-MutationStandardOp. About 0.2 s.
  add_test(NAME gp_tree_maxdepth_symbreg
    COMMAND ${CMAKE_COMMAND}
      "-DPROGRAM=$<TARGET_FILE:symbreg>"
      "-DPROGRAM_ARGS=-OBconf=symbreg-generational.conf|-OBec.rand.seed=1|-OBec.term.maxgen=50|-OBms.write.prefix=gp_tree_maxdepth_symbreg|-OBlg.file.name=gp_tree_maxdepth_symbreg.log"
      -DLIMIT=17
      -P "${PROJECT_SOURCE_DIR}/tests/check_max_tree_depth.cmake"
    WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/symbreg")
  set_tests_properties(gp_tree_maxdepth_symbreg PROPERTIES TIMEOUT 120 LABELS example)
endif()

# tsp
file(GLOB _data CONFIGURE_DEPENDS "${_src}/tsp/*.conf" "${_src}/tsp/ReadMe.txt")
beagle_add_example(tsp LIBS Beagle::IntVec DATA ${_data})

# zeromin
file(GLOB _data CONFIGURE_DEPENDS "${_src}/zeromin/*.conf" "${_src}/zeromin/ReadMe.txt")
beagle_add_example(zeromin LIBS Beagle::BitStr DATA ${_data})

# Result checks (label "result"): examples with a known optimum run with a
# fixed seed and enough generations, then the best fitness of the last
# generation must be within a stated tolerance of the optimum. Generations and
# tolerances come from seeded runs with clang and GCC; the observed values are
# in the comments. onemax, zeromin and parity stop on reaching the optimum
# (TermMaxFitnessOp), so the generation limit is only a ceiling.
if(BEAGLE_BUILD_TESTS)
  # 50 bits, optimum 50 ones. Seed 1 reaches it at generation 63 (clang) and
  # 31 (GCC).
  beagle_add_result_test(onemax CONF onemax-generational.conf SEED 1 MAXGEN 300
    MEASURE Max OPTIMUM 50 RANGE 50 50)
  # 50 bits, optimum 0 ones. Seed 1 reaches it at generation 70 (clang) and
  # 40 (GCC).
  beagle_add_result_test(zeromin CONF zeromin-generational.conf SEED 1 MAXGEN 300
    MEASURE Min OPTIMUM 0 RANGE 0 0)
  # f(x) = 161.8 / (sum_k (x_k^2 + u_k^2) + u_5^2) has its maximum
  # 161.8 / (100 p_0) = 1.0000139, where p_5 = 1, p_k = 1 + p_{k+1} / (1 + p_{k+1})
  # (a linear-quadratic control problem). There is no stopping criterion: the
  # run lasts 1000 generations. Seed 1 starts at 0.01865 (best of
  # generation 0, both compilers) and ends at 0.99967 (clang) and 0.99962
  # (GCC); it is within 0.005 by generation 500 on both. Tolerance 0.005
  # below the optimum; the upper bound leaves room for rounding.
  beagle_add_result_test(maxfct CONF maxfct-generational.conf SEED 1 MAXGEN 1000
    MEASURE Max OPTIMUM 1.0000139 RANGE 0.995 1.0001)
  # maxfctfloat with CMA-ES (maxfctfloat-cmaes.conf), same function as maxfct.
  # Pins the CMA strategy and its eigen decomposition across the PACC Math to
  # Eigen switch. With PACC, seed 1 first got within 0.005 of the optimum at
  # generation 19 (clang) and the ceiling was set to 19 plus 50 percent
  # (generation 29 gave 0.99996 on both clang and GCC). With Eigen (4.0), it
  # first gets there at generation 21 (clang) and 20 (GCC), and generation 29
  # gives 0.99971 (clang) and 0.99991 (GCC). The upper bound leaves room for
  # rounding.
  beagle_add_result_test(maxfctfloat CONF maxfctfloat-cmaes.conf SEED 1 MAXGEN 29
    MEASURE Max OPTIMUM 1.0000139 RANGE 0.995 1.0001)
  # Even-4 parity with Koza's settings (beagle.conf, 4000 individuals):
  # fitness is the fraction of the 16 cases right, optimum 1. Seed 1 reaches
  # it at generation 29 on both compilers; the ceiling of 200 leaves room
  # for other platforms.
  beagle_add_result_test(parity SEED 1 MAXGEN 200
    MEASURE Max OPTIMUM 1 RANGE 1 1)
  # island_maxfct: the maxfct problem (125 bits, same optimum as maxfct) on
  # three islands with synchronous ring migration, seeds 1, 2 and 3 from the
  # confs. The test reads the console, where only island1 reports. Island1
  # first gets within 0.005 of the optimum at generation 208 (clang) and 177
  # (GCC); the other islands are within 5 generations of it. The ceiling is 208
  # plus 50 percent, 312 (beagle_add_result_test would give every island the
  # seed 1, so the test is registered here).
  add_test(NAME result_island_maxfct
    COMMAND ${CMAKE_COMMAND}
      "-DPROGRAM=$<TARGET_FILE:island_maxfct>"
      "-DPROGRAM_ARGS=-OBec.term.maxgen=312|-prefix=result-island_maxfct"
      -DMEASURE=Max -DLOWER=0.995 -DUPPER=1.0001 -DOPTIMUM=1.0000139
      -P "${PROJECT_SOURCE_DIR}/tests/check_best_fitness.cmake"
    WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/island_maxfct")
  set_tests_properties(result_island_maxfct PROPERTIES TIMEOUT 300 LABELS result)
  # onemax_api: the algorithm of onemax-generational.conf built in code, with
  # its own seed (1) and the same random sequence: it reaches 50 ones at
  # generation 63 (clang) and 31 (GCC), as result_onemax. The ceiling is 63
  # plus 50 percent, 95 (registered here: the program sets its own seed,
  # beagle_add_result_test would pass one).
  add_test(NAME result_onemax_api
    COMMAND ${CMAKE_COMMAND}
      "-DPROGRAM=$<TARGET_FILE:onemax_api>"
      "-DPROGRAM_ARGS=-OBec.term.maxgen=95|-OBlg.file.name=result-onemax_api.log"
      -DMEASURE=Max -DLOWER=50 -DUPPER=50 -DOPTIMUM=50
      -P "${PROJECT_SOURCE_DIR}/tests/check_best_fitness.cmake"
    WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/onemax_api")
  set_tests_properties(result_onemax_api PROPERTIES TIMEOUT 120 LABELS result)
  # The plain run (the program's own parameters, 200 generations at most)
  # reads the best individual from the vivarium hall of fame and prints it:
  # 50 ones and its fitness. PASS_REGULAR_EXPRESSION ignores the exit code, so
  # FAIL_REGULAR_EXPRESSION catches the messages of main's catch blocks
  # (Exception::terminate prints "Beagle::<Name>Exception:" and aborts).
  add_test(NAME result_onemax_api_print
    COMMAND onemax_api -OBlg.file.name=result-onemax_api_print.log
    WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/onemax_api")
  set_tests_properties(result_onemax_api_print PROPERTIES TIMEOUT 120 LABELS result
    PASS_REGULAR_EXPRESSION "\\): 11111111111111111111111111111111111111111111111111\nFitness: 50 ones out of 50\n"
    FAIL_REGULAR_EXPRESSION "Beagle::[A-Za-z]*Exception:;Standard exception caught")
  # maxfctes with the default SAES algorithm: run from an empty directory, so
  # that no beagle.conf sets the operators. Same function and optimum as
  # maxfct. Seed 1 first gets within 0.005 of the optimum at generation 13
  # (clang and GCC); the ceiling is 13 plus 50 percent, 20.
  set(_default_dir "${PROJECT_BINARY_DIR}/bin/maxfctes/default-algorithm")
  file(MAKE_DIRECTORY "${_default_dir}")
  add_test(NAME result_maxfctes_default
    COMMAND ${CMAKE_COMMAND}
      "-DPROGRAM=$<TARGET_FILE:maxfctes>"
      "-DPROGRAM_ARGS=-OBec.rand.seed=1|-OBec.term.maxgen=20|-OBms.write.prefix=result-maxfctes_default|-OBlg.file.name=result-maxfctes_default.log"
      -DMEASURE=Max -DLOWER=0.995 -DUPPER=1.0001 -DOPTIMUM=1.0000139
      -P "${PROJECT_SOURCE_DIR}/tests/check_best_fitness.cmake"
    WORKING_DIRECTORY "${_default_dir}")
  set_tests_properties(result_maxfctes_default PROPERTIES TIMEOUT 120 LABELS result)
endif()

# Shared cores among concurrent Systems (4.1.0, decision V6), OpenMP STATIC
# only. With OMP_NUM_THREADS unset, the islands of island_maxfct (3) and the
# populations of coev_symbreg and ipd (2) each default to
# max(1, omp_get_max_threads() / k) threads; onemax gives omp_get_max_threads().
# tests/check_omp_share.cmake removes OMP_NUM_THREADS from the environment of
# the programs it runs, so these tests check the shared default even under
# OMP_NUM_THREADS=4 ctest, and also that an explicit ec.omp.threads and a
# restart keep their count. The prefixes are not example_*: the seeded-output
# collection must not take these files.
if(BEAGLE_BUILD_TESTS AND ("${_beagle_omp_mode}" STREQUAL "STATIC") AND TARGET onemax)
  foreach(_case "island_maxfct|island1,island2,island3|3" "coev_symbreg|symgp,trainset|2" "ipd|thread1,thread2|2")
    string(REPLACE "|" ";" _case "${_case}")
    list(GET _case 0 _program)
    list(GET _case 1 _populations)
    list(GET _case 2 _systems)
    string(REPLACE "," "|" _populations "${_populations}")
    if(TARGET ${_program})
      add_test(NAME omp_share_${_program}
        COMMAND ${CMAKE_COMMAND} "-DREFERENCE=$<TARGET_FILE:onemax>" "-DPROGRAM=$<TARGET_FILE:${_program}>"
                -DPREFIX=share_${_program} "-DPOPULATIONS=${_populations}" -DSYSTEMS=${_systems}
                -P "${PROJECT_SOURCE_DIR}/tests/check_omp_share.cmake"
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/bin/${_program}")
      set_tests_properties(omp_share_${_program} PROPERTIES TIMEOUT 300 LABELS example)
    endif()
  endforeach()
endif()
