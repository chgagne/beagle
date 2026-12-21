# Checks of the OpenMP seeding (STATIC builds), on a single-population example.
#
#   cmake -DMODE=repeat|restart|restart_threads|serial|zero_threads|reference -DPROGRAM=<executable> -DPREFIX=<name>
#         [-DPROGRAM_ARGS=<arg>|<arg>|...] [-DREFERENCE=<file>]
#         [-DHALF_GEN=<n>] [-DFULL_GEN=<n>] [-DRUN_TIMEOUT=<seconds>] -P check_omp_seeding.cmake
# RUN_TIMEOUT bounds each program run (default 50 s); the GP restart tests raise it
# for Debug and sanitizer builds.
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
#   (-OBrestart=) to generation 6 (FULL_GEN and HALF_GEN change these counts)
#   must end with the same hall of fame, the same population and the same state
#   of every randomizer. The statistics are left out:
#   they are written with 14 digits, and the last digit of a standard deviation
#   changes when the previous generation's values are read back from the milestone.
# MODE=restart_threads: a 4-thread run to generation 3 is restarted with
#   -OBec.omp.threads=2 given after -OBrestart=. The restart must stop with the
#   message naming both counts, not replace the restored randomizers by fresh ones.
#   The caller sets OMP_NUM_THREADS=4.
# MODE=serial: a run with -OBec.omp.serial=always (the blocks of every parallel
#   loop run one after the other in the calling thread, Beagle::ParallelLoop) and
#   a run with -OBec.omp.serial=never (always in parallel), with PROGRAM_ARGS,
#   must end with the same vivarium (statistics included) and the same state of
#   every randomizer. Their registers differ by that parameter only.
# MODE=zero_threads: a run with -OBec.omp.threads=0 must stop with the message
#   that the thread count must be at least 1 (it divided by zero before).
# MODE=reference: one run (the example is run with one thread) ends with the
#   hall of fame, population, statistics and randomizer state recorded in REFERENCE
#   (tests/data/omp/onemax-seed7-gen5.digest), which an OMP NONE build wrote: a
#   one-thread OpenMP run gives the same evolution as a run without OpenMP.
#   To re-record it, run this script with an OMP NONE build of the example and an
#   empty REFERENCE file; the failure leaves the digest in <PREFIX>.digest.

# Without this, cmake -P applies the policies of CMake 2.x: under the old CMP0012,
# while(TRUE) reads TRUE as an undefined variable and strip_stats keeps the
# statistics (seen with CMake 3.28 on Linux; CMake 4 has no such default).
if(NOT DEFINED RUN_TIMEOUT OR "${RUN_TIMEOUT}" STREQUAL "")
  set(RUN_TIMEOUT 50)
endif()

cmake_minimum_required(VERSION 3.16...3.31)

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
    OUTPUT_QUIET ERROR_VARIABLE _err RESULT_VARIABLE _rc TIMEOUT ${RUN_TIMEOUT})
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

# <text> without its <Stats ...>...</Stats> elements. A loop on string(FIND): CMake
# regular expressions have no lazy match, and a pattern for "anything but
# </Stats>" is not applied to a text of this size.
function(strip_stats outvar text)
  set(_kept "")
  while(TRUE)
    string(FIND "${text}" "<Stats " _b)
    if(_b EQUAL -1)
      break()
    endif()
    string(SUBSTRING "${text}" 0 ${_b} _before)
    string(APPEND _kept "${_before}")
    string(SUBSTRING "${text}" ${_b} -1 text)
    string(FIND "${text}" "</Stats>" _e)
    if(_e EQUAL -1)
      message(FATAL_ERROR "<Stats> without </Stats> in the milestone")
    endif()
    math(EXPR _e "${_e} + 8")
    string(SUBSTRING "${text}" ${_e} -1 text)
  endwhile()
  string(APPEND _kept "${text}")
  set(${outvar} "${_kept}" PARENT_SCOPE)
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
  # check_coev_repeat.cmake does the work (one copy of the normalisation).
  execute_process(COMMAND ${CMAKE_COMMAND} "-DPROGRAM=${PROGRAM}" "-DPREFIX=${PREFIX}"
      "-DPROGRAM_ARGS=${PROGRAM_ARGS}" -DSINGLE_POPULATION=ON
      -P "${CMAKE_CURRENT_LIST_DIR}/check_coev_repeat.cmake"
    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
  if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "${_out}${_err}")
  endif()
  message(STATUS "OK: two runs wrote the same milestone and log")

elseif(MODE STREQUAL "restart")
  if(NOT DEFINED FULL_GEN)
    set(FULL_GEN 6)
  endif()
  if(NOT DEFINED HALF_GEN)
    set(HALF_GEN 3)
  endif()
  run_program("${PREFIX}_full" ${_args} -OBec.term.maxgen=${FULL_GEN})
  run_program("${PREFIX}_half" ${_args} -OBec.term.maxgen=${HALF_GEN})
  # The restart options come first: the milestone also restores the register
  # (seed, prefix, log file, maximum generation), which the later arguments override.
  run_program("${PREFIX}_rest" "-OBrestart=${PREFIX}_half.obm.gz" -OBec.term.maxgen=${FULL_GEN})
  foreach(_run full rest)
    read_milestone(_obm "${PREFIX}_${_run}")
    slice(_viv "${_obm}" "<Vivarium" "</Vivarium>")
    # Statistics are left out (see above).
    strip_stats(_viv_${_run} "${_viv}")
    randomizer_states(_rand_${_run} "${_obm}")
  endforeach()
  if(NOT "${_rand_full}" STREQUAL "${_rand_rest}")
    message(FATAL_ERROR "The randomizer states of the restarted run differ from those of the uninterrupted run.")
  endif()
  if(NOT "${_viv_full}" STREQUAL "${_viv_rest}")
    message(FATAL_ERROR "The vivarium (hall of fame, population) of the restarted run differs from that of the uninterrupted run.")
  endif()
  message(STATUS "OK: generation ${HALF_GEN} restarted to ${FULL_GEN} equals the uninterrupted run to ${FULL_GEN} (vivarium without statistics, randomizers)")

elseif(MODE STREQUAL "restart_threads")
  run_program("${PREFIX}_half" ${_args} -OBec.term.maxgen=3)
  execute_process(COMMAND "${PROGRAM}" "-OBrestart=${PREFIX}_half.obm.gz" -OBec.term.maxgen=6
      -OBec.omp.threads=2 "-OBms.write.prefix=${PREFIX}_rest" "-OBlg.file.name=${PREFIX}_rest.log"
      -OBlg.console.level=0
    OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc TIMEOUT ${RUN_TIMEOUT})
  if(_rc EQUAL 0)
    message(FATAL_ERROR "The restart of a 4-thread milestone with ec.omp.threads=2 exited with 0.")
  endif()
  if(NOT "${_out}${_err}" MATCHES "The milestone has 4 randomizers, and this run has 2 threads")
    message(FATAL_ERROR "The restart failed ('${_rc}') without the thread-count message.\nstdout:\n${_out}\nstderr:\n${_err}")
  endif()
  message(STATUS "OK: a restart with another thread count stops with the message")

elseif(MODE STREQUAL "serial")
  run_program("${PREFIX}_always" ${_args} -OBec.omp.serial=always)
  run_program("${PREFIX}_never" ${_args} -OBec.omp.serial=never)
  foreach(_run always never)
    read_milestone(_obm "${PREFIX}_${_run}")
    slice(_viv_${_run} "${_obm}" "<Vivarium" "</Vivarium>")
    randomizer_states(_rand_${_run} "${_obm}")
  endforeach()
  if(NOT "${_rand_always}" STREQUAL "${_rand_never}")
    message(FATAL_ERROR "The randomizer states differ between ec.omp.serial=always and ec.omp.serial=never.")
  endif()
  if(NOT "${_viv_always}" STREQUAL "${_viv_never}")
    message(FATAL_ERROR "The vivarium differs between ec.omp.serial=always and ec.omp.serial=never.")
  endif()
  message(STATUS "OK: serial and parallel executions of the loops end with the same vivarium and randomizers")

elseif(MODE STREQUAL "zero_threads")
  execute_process(COMMAND "${PROGRAM}" ${_args} -OBec.omp.threads=0 "-OBlg.file.name=${PREFIX}.log"
      -OBlg.console.level=0
    OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc TIMEOUT ${RUN_TIMEOUT})
  if(_rc EQUAL 0)
    message(FATAL_ERROR "A run with ec.omp.threads=0 exited with 0.")
  endif()
  if(NOT "${_out}${_err}" MATCHES "ec\\.omp\\.threads must be at least 1")
    message(FATAL_ERROR "The run with ec.omp.threads=0 failed ('${_rc}') without the message.\nstdout:\n${_out}\nstderr:\n${_err}")
  endif()
  message(STATUS "OK: ec.omp.threads=0 stops with the message")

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
  message(FATAL_ERROR "MODE must be repeat, restart, restart_threads, zero_threads or reference")
endif()
