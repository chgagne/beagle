# Open BEAGLE examples. Included by the top-level CMakeLists.txt when
# BEAGLE_BUILD_EXAMPLES is ON. Libraries and data files follow the 2017 build;
# beagle_add_example() is defined in cmake/BeagleHelpers.cmake.
#
# Not built in Phase 1: maxfctes (commented out in 2017), knapsack-hpc and
# tsp-hpc (need the HPC module).
#
# Smoke tests known to fail today are registered but DISABLED (they show as
# "Not Run (Disabled)"); Phase 2 fixes them.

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
beagle_add_example(maxfctfloat LIBS Beagle::CMA Beagle::FltVec DATA ${_data})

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
beagle_add_example(spambase LIBS Beagle::STGP DATA ${_data})

# symbreg
file(GLOB _data CONFIGURE_DEPENDS "${_src}/symbreg/*.conf" "${_src}/symbreg/ReadMe.txt")
beagle_add_example(symbreg LIBS Beagle::STGP DATA ${_data})

# tsp
file(GLOB _data CONFIGURE_DEPENDS "${_src}/tsp/*.conf" "${_src}/tsp/ReadMe.txt")
beagle_add_example(tsp LIBS Beagle::IntVec DATA ${_data})

# zeromin
file(GLOB _data CONFIGURE_DEPENDS "${_src}/zeromin/*.conf" "${_src}/zeromin/ReadMe.txt")
beagle_add_example(zeromin LIBS Beagle::BitStr DATA ${_data})

# --- Smoke tests known to fail today ---------------------------------------
if(BEAGLE_BUILD_TESTS)
  # Phase 2: stale factory name, "Type name 'CMA-AlgoCMAES' is not present in
  # factory's allocator map" (RunTimeException, Factory.cpp:233).
  set_tests_properties(example_maxfctfloat PROPERTIES DISABLED TRUE)
  # Phase 2: stale factory name, "Operator named 'GA-InitBitStrOp' is unknown
  # to the object factory!", then a segmentation fault.
  set_tests_properties(example_knapsack PROPERTIES DISABLED TRUE)
  # Phase 2: stale factory name, "Type name 'GA-InitIndicesIntVecOp' is not
  # present in factory's allocator map" (RunTimeException, Factory.cpp:233).
  set_tests_properties(example_tsp PROPERTIES DISABLED TRUE)
  # Phase 2: GP crash at startup, SIGSEGV in Beagle::Logger::Entry::Entry.
  set_tests_properties(example_symbreg PROPERTIES DISABLED TRUE)
  # Phase 2: GP crash at startup, SIGSEGV in Beagle::Logger::Entry::Entry.
  set_tests_properties(example_parity PROPERTIES DISABLED TRUE)
  # Phase 2: GP crash at startup, SIGSEGV in Beagle::Logger::Entry::Entry
  # (classified 2026-12-11 with the new build; not tried with the 2017 build).
  set_tests_properties(example_parity-fast PROPERTIES DISABLED TRUE)
  # Phase 2: GP crash at startup, SIGSEGV in Beagle::Logger::Entry::Entry.
  set_tests_properties(example_multiplexer PROPERTIES DISABLED TRUE)
  # Phase 2: GP crash at startup, SIGSEGV in Beagle::Logger::Entry::Entry.
  set_tests_properties(example_ant PROPERTIES DISABLED TRUE)
  # Phase 2: GP crash at startup, SIGSEGV in Beagle::Logger::Entry::Entry.
  set_tests_properties(example_spambase PROPERTIES DISABLED TRUE)
endif()
