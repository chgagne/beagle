# Restart a co-evolution example from the milestones of all its populations.
#
#   cmake -DPROGRAM=<executable> -DPREFIX=<name> -DPOPULATIONS=<pop>|<pop>|...
#         -P check_coev_restart.cmake
#
# Runs PROGRAM in the current directory for 2 generations, writing milestones
# under <PREFIX>_first (-prefix=<PREFIX>_first), then runs it again, restarting
# each population from its own milestone (-restart-<population>=)
# up to generation 3, writing under <PREFIX>. The test passes when both runs
# exit with status 0 and the console log of each population of the second run
# shows that it read its milestone, evolved generation 3 only, and stopped at
# the maximum number of generations. The milestone holds the Coev::Exchange
# component (it writes nothing), so the read must work with an Exchange added
# to the System. The state of the evaluation operators (best individual of the
# previous generation) is not in the milestone, so the continuation is not
# compared with an uninterrupted run.

foreach(_var PROGRAM PREFIX POPULATIONS)
  if(NOT DEFINED ${_var} OR "${${_var}}" STREQUAL "")
    message(FATAL_ERROR "${_var} not set")
  endif()
endforeach()
string(REPLACE "|" ";" _populations "${POPULATIONS}")

file(GLOB _old "${PREFIX}-*" "${PREFIX}_first-*")
if(_old)
  file(REMOVE ${_old})
endif()

execute_process(COMMAND "${PROGRAM}" -OBec.term.maxgen=2 "-prefix=${PREFIX}_first"
  OUTPUT_QUIET ERROR_VARIABLE _err RESULT_VARIABLE _rc TIMEOUT 50)
if(NOT _rc EQUAL 0)
  message(FATAL_ERROR "${PROGRAM} (first run) exited with '${_rc}'.\nstderr:\n${_err}")
endif()
foreach(_pop IN LISTS _populations)
  if(NOT EXISTS "${PREFIX}_first-${_pop}.obm.gz")
    message(FATAL_ERROR "The first run wrote no milestone ${PREFIX}_first-${_pop}.obm.gz")
  endif()
endforeach()

# The restart options come first: the milestone also restores the register
# (prefix, log file, maximum generation), which the later arguments override.
set(_restart_args "")
foreach(_pop IN LISTS _populations)
  list(APPEND _restart_args "-restart-${_pop}=${PREFIX}_first-${_pop}.obm.gz")
endforeach()
execute_process(COMMAND "${PROGRAM}" ${_restart_args}
    -OBec.term.maxgen=3 "-prefix=${PREFIX}"
  OUTPUT_QUIET ERROR_VARIABLE _err RESULT_VARIABLE _rc TIMEOUT 50)
if(NOT _rc EQUAL 0)
  message(FATAL_ERROR "${PROGRAM} (restart) exited with '${_rc}'.\nstderr:\n${_err}")
endif()

foreach(_pop IN LISTS _populations)
  set(_log "${PREFIX}-${_pop}.log")
  if(NOT EXISTS "${_log}" OR NOT EXISTS "${PREFIX}-${_pop}.obm.gz")
    message(FATAL_ERROR "The restart wrote no ${_log} or ${PREFIX}-${_pop}.obm.gz")
  endif()
  file(READ "${_log}" _text)
  if(NOT _text MATCHES "Reading vivarium from milestone file '${PREFIX}_first-${_pop}.obm.gz'")
    message(FATAL_ERROR "${_log} does not show a restart from ${PREFIX}_first-${_pop}.obm.gz")
  endif()
  if(NOT _text MATCHES "Evolving generation 3")
    message(FATAL_ERROR "${_log}: the restarted population did not evolve generation 3")
  endif()
  if(_text MATCHES "Evolving generation [012][^0-9]")
    message(FATAL_ERROR "${_log}: the restarted population evolved a generation before 3")
  endif()
  if(NOT _text MATCHES "Maximum number of generations \\(3\\) termination criterion reached")
    message(FATAL_ERROR "${_log}: the restarted population did not stop at generation 3")
  endif()
endforeach()
message(STATUS "OK: both populations restarted from their generation-2 milestone and reached generation 3")
