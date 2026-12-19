# Shared cores among concurrent Systems (4.1.0, decision V6), OpenMP STATIC builds.
#
#   cmake -DREFERENCE=<onemax> -DPROGRAM=<executable> -DPREFIX=<name>
#         -DPOPULATIONS=<pop>|<pop>|... -DSYSTEMS=<k> -P check_omp_share.cmake
#
# Runs with OMP_NUM_THREADS unset (the script removes it from the environment
# of the programs it starts, whatever CTest was given). REFERENCE, a program
# with one System, gives the default thread count N (omp_get_max_threads(),
# read from the <OpenMP threads="N"/> element of its milestone). PROGRAM runs
# its k = SYSTEMS Systems at once (islands or co-evolving populations); the
# milestone of each population must record max(1, N / k) threads. Then a run
# with -OBec.omp.threads=E, E = max(1, N / k) + 1, must record E, and a restart
# from its milestones, with no thread count given, must keep E.
# Milestones are written uncompressed (-OBms.write.compress=0), so that the
# script can read them.

foreach(_var REFERENCE PROGRAM PREFIX POPULATIONS SYSTEMS)
  if(NOT DEFINED ${_var} OR "${${_var}}" STREQUAL "")
    message(FATAL_ERROR "${_var} not set")
  endif()
endforeach()
string(REPLACE "|" ";" _populations "${POPULATIONS}")
unset(ENV{OMP_NUM_THREADS})

file(GLOB _old "${PREFIX}_*")
if(_old)
  file(REMOVE ${_old})
endif()

# Reads the thread count recorded in a milestone into the variable named _out.
function(read_threads _milestone _out)
  if(NOT EXISTS "${_milestone}")
    message(FATAL_ERROR "No milestone ${_milestone}")
  endif()
  file(READ "${_milestone}" _text)
  if(NOT _text MATCHES "<OpenMP threads=\"([0-9]+)\"")
    message(FATAL_ERROR "${_milestone} has no <OpenMP threads=\"...\"> element")
  endif()
  set(${_out} "${CMAKE_MATCH_1}" PARENT_SCOPE)
endfunction()

function(run_program)
  execute_process(COMMAND ${ARGN} OUTPUT_QUIET ERROR_VARIABLE _err RESULT_VARIABLE _rc TIMEOUT 100)
  if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "${ARGN} exited with '${_rc}'.\nstderr:\n${_err}")
  endif()
endfunction()

run_program("${REFERENCE}" -OBec.term.maxgen=1 -OBec.rand.seed=1 -OBms.write.compress=0
  "-OBms.write.prefix=${PREFIX}_ref" "-OBlg.file.name=" -OBlg.console.level=0)
read_threads("${PREFIX}_ref.obm" _max)
math(EXPR _share "${_max} / ${SYSTEMS}")
if(_share LESS 1)
  set(_share 1)
endif()
message(STATUS "omp_get_max_threads() = ${_max}, ${SYSTEMS} Systems: expected ${_share} threads each")

# The default: each System gets its share.
run_program("${PROGRAM}" -OBec.term.maxgen=2 -OBms.write.compress=0 "-prefix=${PREFIX}_share")
foreach(_pop IN LISTS _populations)
  read_threads("${PREFIX}_share-${_pop}.obm" _threads)
  if(NOT _threads EQUAL _share)
    message(FATAL_ERROR "${_pop}: ${_threads} threads recorded, ${_share} expected (${_max} / ${SYSTEMS})")
  endif()
endforeach()

# An explicit count wins, and a restart keeps the recorded count.
math(EXPR _explicit "${_share} + 1")
run_program("${PROGRAM}" -OBec.term.maxgen=2 -OBms.write.compress=0 "-OBec.omp.threads=${_explicit}"
  "-prefix=${PREFIX}_explicit")
set(_restart_args "")
foreach(_pop IN LISTS _populations)
  read_threads("${PREFIX}_explicit-${_pop}.obm" _threads)
  if(NOT _threads EQUAL _explicit)
    message(FATAL_ERROR "${_pop}: ${_threads} threads recorded, ${_explicit} given with -OBec.omp.threads")
  endif()
  list(APPEND _restart_args "-restart-${_pop}=${PREFIX}_explicit-${_pop}.obm")
endforeach()
run_program("${PROGRAM}" ${_restart_args} -OBec.term.maxgen=3 -OBms.write.compress=0 "-prefix=${PREFIX}_restart")
foreach(_pop IN LISTS _populations)
  read_threads("${PREFIX}_restart-${_pop}.obm" _threads)
  if(NOT _threads EQUAL _explicit)
    message(FATAL_ERROR "${_pop}: the restart recorded ${_threads} threads, ${_explicit} expected from its milestone")
  endif()
endforeach()
message(STATUS "OK: ${SYSTEMS} Systems share ${_max} threads (${_share} each); explicit and restarted counts kept")
