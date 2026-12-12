# Run an example and check the best fitness it reports.
#
#   cmake -DPROGRAM=<executable> -DPROGRAM_ARGS=<arg>|<arg>|... -DMEASURE=Max|Min
#         -DLOWER=<number> -DUPPER=<number> -DOPTIMUM=<number>
#         -P check_best_fitness.cmake
#
# Runs PROGRAM in the current directory with PROGRAM_ARGS ('|'-separated, since
# a ';' would split the test command), then reads the console log: in the last
# <Stats id="vivarium"> block, the MEASURE value of <Measure id="fitness">
# (Max for a maximization, Min for a minimization). The test passes when
# LOWER <= value <= UPPER. OPTIMUM appears only in the messages. The console
# log carries no timing, so the value depends only on the seed and the build.

foreach(_var PROGRAM MEASURE LOWER UPPER OPTIMUM)
  if(NOT DEFINED ${_var} OR "${${_var}}" STREQUAL "")
    message(FATAL_ERROR "${_var} not set")
  endif()
endforeach()
if(NOT MEASURE MATCHES "^(Max|Min)$")
  message(FATAL_ERROR "MEASURE must be Max or Min, not '${MEASURE}'")
endif()
string(REPLACE "|" ";" _args "${PROGRAM_ARGS}")

execute_process(COMMAND "${PROGRAM}" ${_args}
  OUTPUT_VARIABLE _out
  ERROR_VARIABLE _err
  RESULT_VARIABLE _rc)

# Last lines of the output, for the failure messages.
string(LENGTH "${_out}" _len)
if(_len GREATER 3000)
  math(EXPR _start "${_len} - 3000")
  string(SUBSTRING "${_out}" ${_start} -1 _tail)
else()
  set(_tail "${_out}")
endif()

if(NOT _rc EQUAL 0)
  message(FATAL_ERROR "${PROGRAM} exited with '${_rc}'.\nstderr:\n${_err}\nEnd of stdout:\n${_tail}")
endif()

string(FIND "${_out}" "id=\"vivarium\"" _pos REVERSE)
if(_pos EQUAL -1)
  message(FATAL_ERROR "No <Stats id=\"vivarium\"> block in the output of ${PROGRAM}.\nEnd of stdout:\n${_tail}")
endif()
string(SUBSTRING "${_out}" ${_pos} -1 _block)
string(FIND "${_block}" "</Stats>" _end)
if(NOT _end EQUAL -1)
  string(SUBSTRING "${_block}" 0 ${_end} _block)
endif()
string(REGEX MATCH "generation=\"([0-9]+)\"" _match "${_block}")
set(_generation "${CMAKE_MATCH_1}")
# GP statistics also hold treedepth and treesize measures: keep only the
# fitness one (CMake regular expressions have no non-greedy match).
set(_value "")
string(FIND "${_block}" "<Measure id=\"fitness\">" _mpos)
if(NOT _mpos EQUAL -1)
  string(SUBSTRING "${_block}" ${_mpos} -1 _measure)
  string(FIND "${_measure}" "</Measure>" _mend)
  if(NOT _mend EQUAL -1)
    string(SUBSTRING "${_measure}" 0 ${_mend} _measure)
  endif()
  if(_measure MATCHES "<${MEASURE}>([^<]*)</${MEASURE}>")
    set(_value "${CMAKE_MATCH_1}")
  endif()
endif()
if(NOT _value MATCHES "^[-+]?[0-9.]+([eE][-+]?[0-9]+)?$")
  message(FATAL_ERROR "No numeric <${MEASURE}> in the fitness measure of the last vivarium statistics. Found:\n${_block}")
endif()

set(_summary "best fitness (${MEASURE}) ${_value} at generation ${_generation}; accepted range [${LOWER}, ${UPPER}], optimum ${OPTIMUM}")
if(_value LESS LOWER OR _value GREATER UPPER)
  message(FATAL_ERROR "Out of range: ${_summary}")
endif()
message(STATUS "OK: ${_summary}")
