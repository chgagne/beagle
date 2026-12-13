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

# knapsack
file(GLOB _data CONFIGURE_DEPENDS "${_src}/knapsack/*.conf" "${_src}/knapsack/ReadMe.txt")
beagle_add_example(knapsack LIBS Beagle::EMO Beagle::BitStr DATA ${_data})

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
beagle_add_example(multiplexer LIBS Beagle::GP DATA ${_data})

# onemax
file(GLOB _data CONFIGURE_DEPENDS "${_src}/onemax/*.conf" "${_src}/onemax/ReadMe.txt")
beagle_add_example(onemax LIBS Beagle::BitStr DATA ${_data})

# parity and parity-fast share their sources directory and data files.
file(GLOB _data CONFIGURE_DEPENDS "${_src}/parity/*.conf" "${_src}/parity/ReadMe.txt")
beagle_add_example(parity LIBS Beagle::STGP
  SOURCES "${_src}/parity/ParityEvalOp.cpp" "${_src}/parity/ParityMain.cpp"
  DATA ${_data})
beagle_add_example(parity-fast LIBS Beagle::STGP
  SOURCES "${_src}/parity/ParityFastEvalOp.cpp" "${_src}/parity/ParityFastMain.cpp"
  DATA ${_data})

# spambase
file(GLOB _data CONFIGURE_DEPENDS
  "${_src}/spambase/*.conf" "${_src}/spambase/spambase.data" "${_src}/spambase/ReadMe.txt")
beagle_add_example(spambase LIBS Beagle::STGP DATA ${_data}
  CONF_ARGS "spambase-hillclimbing:-OBec.term.maxevals=500")

# symbreg
file(GLOB _data CONFIGURE_DEPENDS "${_src}/symbreg/*.conf" "${_src}/symbreg/ReadMe.txt")
beagle_add_example(symbreg LIBS Beagle::STGP DATA ${_data}
  CONF_ARGS "symbreg-hillclimbing:-OBec.term.maxevals=500")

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
endif()
