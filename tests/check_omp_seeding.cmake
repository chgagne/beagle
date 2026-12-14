# Checks of the OpenMP seeding (STATIC builds), on a single-population example.
#
#   cmake -DMODE=repeat|restart|reference -DPROGRAM=<executable> -DPREFIX=<name>
#         [-DPROGRAM_ARGS=<arg>|<arg>|...] [-DREFERENCE=<file>] -P check_omp_seeding.cmake
#
# Run in the example's directory. The caller sets OMP_NUM_THREADS (the test
# property ENVIRONMENT). Every run is silent (-OBlg.console.level=0) and writes
# its milestone and log under its own prefix.
#
# MODE=repeat: two runs with PROGRAM_ARGS (which carry the seed, and no prefix)
#   write the same milestone and log, once the prefix and the date are normalized.
#   Under OpenMP one seed must fix the stream of every thread (the 2017 code
#   seeded only thread 0 from the command line).
# MODE=restart: a run to generation 6 and a run to generation 3 that is restarted
#   (-OBrestart=) to generation 6 must end with the same hall of fame, the same
#   population and the same state of every randomizer. The statistics are left out:
#   they are written with 14 digits, and the last digit of a standard deviation
#   changes when the previous generation's values are read back from the milestone.
# MODE=reference: one run (the example is run with one thread) ends with the
#   hall of fame, population, statistics and randomizer state recorded in REFERENCE
#   (tests/data/omp/onemax-seed7-gen5.digest), which an OMP NONE build wrote: a
#   one-thread OpenMP run gives the same evolution as a run without OpenMP.
#   To re-record it, run this script with an OMP NONE build of the example and an
#   empty REFERENCE file; the failure leaves the digest in <PREFIX>.digest.

foreach(_var MODE PROGRAM PREFIX)
  if(NOT DEFINED ${_var} OR "${${_var}}" STREQUAL "")
    message(FATAL_ERROR "${_var} not set")
  endif()
endforeach()
string(REPLACE "|" ";" _args "${PROGRAM_ARGS}")
find_program(_gzip gzip REQUIRED)

# Runs PROGRAM with ARGN and the output names <prefix>.obm.gz, <prefix>.log.
function(run_program prefix)
  file(REMOVE "${prefix}.obm.gz" "${prefix}.log")
  execute_process(COMMAND "${PROGRAM}" ${ARGN} "-OBms.write.prefix=${prefix}"
      "-OBlg.file.name=${prefix}.log" -OBlg.console.level=0
    OUTPUT_QUIET ERROR_VARIABLE _err RESULT_VARIABLE _rc TIMEOUT 100)
  if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "${PROGRAM} ${ARGN} (prefix ${prefix}) exited with '${_rc}'.\nstderr:\n${_err}")
  endif()
  if(NOT EXISTS "${prefix}.obm.gz" OR NOT EXISTS "${prefix}.log")
    message(FATAL_ERROR "${PROGRAM} wrote no ${prefix}.obm.gz or ${prefix}.log")
  endif()
endfunction()

function(read_milestone outvar prefix)
  execute_process(COMMAND "${_gzip}" -dc "${prefix}.obm.gz"
    OUTPUT_VARIABLE _text RESULT_VARIABLE _rc)
  if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "gzip could not decompress ${prefix}.obm.gz")
  endif()
  set(${outvar} "${_text}" PARENT_SCOPE)
endfunction()

# The text of <text> from the <from>-th occurrence of <tag> to the end of the
# first <end> after it (<tag> is the opening string, e.g. "<Vivarium").
function(slice outvar text begin_marker end_marker)
  string(FIND "${text}" "${begin_marker}" _b)
  if(_b EQUAL -1)
    message(FATAL_ERROR "'${begin_marker}' not found in the milestone")
  endif()
  string(SUBSTRING "${text}" ${_b} -1 _rest)
  string(FIND "${_rest}" "${end_marker}" _e)
  if(_e EQUAL -1)
    message(FATAL_ERROR "'${end_marker}' not found in the milestone")
  endif()
  string(LENGTH "${end_marker}" _len)
  math(EXPR _n "${_e} + ${_len}")
  string(SUBSTRING "${_rest}" 0 ${_n} _slice)
  set(${outvar} "${_slice}" PARENT_SCOPE)
endfunction()

# The states of the randomizers: <Randomizer seed="s">state</Randomizer> elements.
function(randomizer_states outvar text)
  string(REGEX MATCHALL "<Randomizer seed=\"[^\"]*\">[^<]*" _states "${text}")
  if(NOT _states)
    message(FATAL_ERROR "No <Randomizer> in the milestone")
  endif()
  set(${outvar} "${_states}" PARENT_SCOPE)
endfunction()

if(MODE STREQUAL "repeat")
  foreach(_run a b)
    run_program("${PREFIX}_${_run}" ${_args})
    read_milestone(_obm_${_run} "${PREFIX}_${_run}")
    file(READ "${PREFIX}_${_run}.log" _log_${_run})
    foreach(_var _obm_${_run} _log_${_run})
      string(REPLACE "${PREFIX}_${_run}" "@PREFIX@" ${_var} "${${_var}}")
      string(REGEX REPLACE "Current date and time:[^<]*" "Current date and time:" ${_var} "${${_var}}")
    endforeach()
  endforeach()
  if(NOT "${_obm_a}" STREQUAL "${_obm_b}")
    message(FATAL_ERROR "${PREFIX}_a.obm.gz and ${PREFIX}_b.obm.gz differ: two runs with the same seed and thread count must be identical.")
  endif()
  if(NOT "${_log_a}" STREQUAL "${_log_b}")
    message(FATAL_ERROR "${PREFIX}_a.log and ${PREFIX}_b.log differ: two runs with the same seed and thread count must be identical.")
  endif()
  message(STATUS "OK: two runs wrote the same milestone and log")

elseif(MODE STREQUAL "restart")
  run_program("${PREFIX}_full" ${_args} -OBec.term.maxgen=6)
  run_program("${PREFIX}_half" ${_args} -OBec.term.maxgen=3)
  # The restart options come first: the milestone also restores the register
  # (seed, prefix, log file, maximum generation), which the later arguments override.
  run_program("${PREFIX}_rest" "-OBrestart=${PREFIX}_half.obm.gz" -OBec.term.maxgen=6)
  foreach(_run full rest)
    read_milestone(_obm "${PREFIX}_${_run}")
    slice(_hof_${_run} "${_obm}" "<HallOfFame" "</HallOfFame>")
    # The population of the deme: from the second <Population to the end of the vivarium.
    string(FIND "${_obm}" "<Population" _p1)
    math(EXPR _after "${_p1} + 1")
    string(SUBSTRING "${_obm}" ${_after} -1 _tail)
    slice(_pop_${_run} "${_tail}" "<Population" "</Vivarium>")
    randomizer_states(_rand_${_run} "${_obm}")
    if("${_hof_${_run}}" STREQUAL "" OR "${_pop_${_run}}" STREQUAL "")
      message(FATAL_ERROR "The milestone ${PREFIX}_${_run}.obm.gz has no hall of fame or population")
    endif()
  endforeach()
  if(NOT "${_rand_full}" STREQUAL "${_rand_rest}")
    message(FATAL_ERROR "The randomizer states of the restarted run differ from those of the uninterrupted run.")
  endif()
  if(NOT "${_pop_full}" STREQUAL "${_pop_rest}")
    message(FATAL_ERROR "The population of the restarted run differs from that of the uninterrupted run.")
  endif()
  if(NOT "${_hof_full}" STREQUAL "${_hof_rest}")
    message(FATAL_ERROR "The hall of fame of the restarted run differs from that of the uninterrupted run.")
  endif()
  message(STATUS "OK: generation 3 restarted to 6 equals the uninterrupted run to 6 (population, hall of fame, randomizers)")

elseif(MODE STREQUAL "reference")
  if(NOT DEFINED REFERENCE OR NOT EXISTS "${REFERENCE}")
    message(FATAL_ERROR "REFERENCE '${REFERENCE}' not found")
  endif()
  run_program("${PREFIX}" ${_args})
  read_milestone(_obm "${PREFIX}")
  slice(_viv "${_obm}" "<Vivarium" "</Vivarium>")
  randomizer_states(_rand "${_obm}")
  list(JOIN _rand "\n" _rand_text)
  set(_digest "${_viv}\n${_rand_text}\n")
  file(READ "${REFERENCE}" _expected)
  if(NOT "${_digest}" STREQUAL "${_expected}")
    file(WRITE "${PREFIX}.digest" "${_digest}")
    message(FATAL_ERROR "The one-thread run differs from ${REFERENCE} (written by an OMP NONE build); this run's digest is in ${PREFIX}.digest.")
  endif()
  message(STATUS "OK: the one-thread run equals the OMP NONE reference")

else()
  message(FATAL_ERROR "MODE must be repeat, restart or reference")
endif()
