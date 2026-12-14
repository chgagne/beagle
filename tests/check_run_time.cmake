# Check that a program ends normally and promptly.
#
#   cmake -DPROGRAM=<executable> -DPROGRAM_ARGS=<arg>|<arg>|... -DMAX_SECONDS=<n>
#         [-DLAUNCHER=<command>|<arg>|...] [-DFORBID=<regex>] -P check_run_time.cmake
#
# Runs PROGRAM in the current directory with PROGRAM_ARGS ('|'-separated),
# through LAUNCHER if given (e.g. mpiexec|-n|3). The test passes when the
# program exits with status 0 within MAX_SECONDS and, if FORBID is set, its
# output (standard output and error) has no match of FORBID.

foreach(_var PROGRAM PROGRAM_ARGS MAX_SECONDS)
  if(NOT DEFINED ${_var} OR "${${_var}}" STREQUAL "")
    message(FATAL_ERROR "${_var} not set")
  endif()
endforeach()
string(REPLACE "|" ";" _args "${PROGRAM_ARGS}")
string(REPLACE "|" ";" _launcher "${LAUNCHER}")

string(TIMESTAMP _start "%s")
execute_process(COMMAND ${_launcher} "${PROGRAM}" ${_args}
  OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc TIMEOUT 110)
string(TIMESTAMP _end "%s")
math(EXPR _elapsed "${_end} - ${_start}")

if(NOT _rc EQUAL 0)
  message(FATAL_ERROR "${PROGRAM} ended with '${_rc}', status 0 expected.\nstderr:\n${_err}")
endif()
if(_elapsed GREATER MAX_SECONDS)
  message(FATAL_ERROR "The run took ${_elapsed} s (limit ${MAX_SECONDS} s).\nstderr:\n${_err}")
endif()
if(DEFINED FORBID AND NOT "${FORBID}" STREQUAL "" AND "${_out}\n${_err}" MATCHES "${FORBID}")
  message(FATAL_ERROR "The output matches '${FORBID}':\n${_err}")
endif()
message(STATUS "OK: exit 0 after ${_elapsed} s")
