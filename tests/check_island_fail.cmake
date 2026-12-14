# Check that a failing island stops the others with an error.
#
#   cmake -DPROGRAM=<executable> -DPROGRAM_ARGS=<arg>|<arg>|... -DMESSAGE=<text>
#         -DMAX_SECONDS=<n> -P check_island_fail.cmake
#
# Runs PROGRAM in the current directory with PROGRAM_ARGS ('|'-separated). The
# test passes when the program exits with a non-zero status within MAX_SECONDS,
# its output holds MESSAGE (the failing island's own error) and the other
# islands report that the network was aborted (rather than a timeout, a clean
# stop or a crash).

foreach(_var PROGRAM PROGRAM_ARGS MESSAGE MAX_SECONDS)
  if(NOT DEFINED ${_var} OR "${${_var}}" STREQUAL "")
    message(FATAL_ERROR "${_var} not set")
  endif()
endforeach()
string(REPLACE "|" ";" _args "${PROGRAM_ARGS}")

string(TIMESTAMP _start "%s")
execute_process(COMMAND "${PROGRAM}" ${_args}
  OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc TIMEOUT 50)
string(TIMESTAMP _end "%s")
math(EXPR _elapsed "${_end} - ${_start}")

set(_all "${_out}\n${_err}")
if(_rc EQUAL 0)
  message(FATAL_ERROR "${PROGRAM} exited with status 0, an error was expected.\n${_all}")
endif()
if(NOT _rc MATCHES "^[0-9]+$" OR _rc GREATER 1)
  message(FATAL_ERROR "${PROGRAM} ended with '${_rc}' (a crash or timeout), exit status 1 expected.\n${_all}")
endif()
if(_elapsed GREATER MAX_SECONDS)
  message(FATAL_ERROR "The run took ${_elapsed} s (limit ${MAX_SECONDS} s): the islands did not stop promptly.")
endif()
if(NOT _err MATCHES "${MESSAGE}")
  message(FATAL_ERROR "No '${MESSAGE}' in the error output:\n${_err}")
endif()
foreach(_island island1 island3)
  if(NOT _err MATCHES "network was aborted: island '${_island}'")
    message(FATAL_ERROR "${_island} did not report the abort of the network:\n${_err}")
  endif()
endforeach()
message(STATUS "OK: exit ${_rc} after ${_elapsed} s, island2 failed, island1 and island3 reported the abort")
