# Run a program that must stop with an error: a nonzero exit code and a given message.
#
#   cmake -DPROGRAM=<executable> -DARGUMENT=<one argument> -DREGEX=<regular expression>
#         [-DALLOW_ABORT=ON] -P check_exit_message.cmake
#
# PASS_REGULAR_EXPRESSION alone ignores the exit code, so a program that printed the
# message and then carried on (or crashed afterwards) would pass. Here the test fails
# unless the program exits with a nonzero status (not a signal or a crash: CMake
# reports those as a text, not a number) and its output, standard output and error
# together, matches REGEX. With ALLOW_ABORT, an abort (Beagle::Exception::terminate()
# ends with abort()) is accepted as the nonzero status.

foreach(_var PROGRAM ARGUMENT REGEX)
  if(NOT DEFINED ${_var} OR "${${_var}}" STREQUAL "")
    message(FATAL_ERROR "${_var} not set")
  endif()
endforeach()

execute_process(COMMAND "${PROGRAM}" "${ARGUMENT}"
  OUTPUT_VARIABLE _output ERROR_VARIABLE _output RESULT_VARIABLE _rc
  TIMEOUT 50)
if(ALLOW_ABORT AND _rc MATCHES "abort")
  set(_rc 134)
endif()
if(NOT _rc MATCHES "^[0-9]+$")
  message(FATAL_ERROR "${PROGRAM} ${ARGUMENT} did not exit normally: '${_rc}'.\noutput:\n${_output}")
endif()
if(_rc EQUAL 0)
  message(FATAL_ERROR "${PROGRAM} ${ARGUMENT} exited with status 0, an error was expected.\noutput:\n${_output}")
endif()
if(NOT _output MATCHES "${REGEX}")
  message(FATAL_ERROR "The output of ${PROGRAM} ${ARGUMENT} (exit status ${_rc}) does not match '${REGEX}'.\noutput:\n${_output}")
endif()
