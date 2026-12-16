# Run a GP example and check that no tree exceeds the maximum depth.
#
#   cmake -DPROGRAM=<executable> -DPROGRAM_ARGS=<arg>|<arg>|... -DLIMIT=<depth>
#         -P check_max_tree_depth.cmake
#
# Runs PROGRAM in the current directory with PROGRAM_ARGS ('|'-separated),
# then reads every <Measure id="treedepth"> of the console log (deme and
# vivarium statistics of each generation) and fails if a <Max> exceeds LIMIT
# (gp.tree.maxdepth). Depths count the nodes on the longest path from the
# root, as GP::Tree::getTreeDepth does.

foreach(_var PROGRAM LIMIT)
  if(NOT DEFINED ${_var} OR "${${_var}}" STREQUAL "")
    message(FATAL_ERROR "${_var} not set")
  endif()
endforeach()
string(REPLACE "|" ";" _args "${PROGRAM_ARGS}")

execute_process(COMMAND "${PROGRAM}" ${_args}
  OUTPUT_VARIABLE _out
  ERROR_VARIABLE _err
  RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
  message(FATAL_ERROR "${PROGRAM} exited with '${_rc}'.\nstderr:\n${_err}")
endif()

# Each measure is <Avg>, <Std>, <Max>, <Min> in this order.
string(REGEX MATCHALL
  "<Measure id=\"treedepth\">[ \t\r\n]*<Avg>[^<]*</Avg>[ \t\r\n]*<Std>[^<]*</Std>[ \t\r\n]*<Max>[^<]*</Max>"
  _measures "${_out}")
list(LENGTH _measures _count)
set(_highest 0)
foreach(_measure IN LISTS _measures)
  if(NOT _measure MATCHES "<Max>([0-9]+)</Max>$")
    message(FATAL_ERROR "No integer <Max> in a treedepth measure:\n${_measure}")
  endif()
  if(CMAKE_MATCH_1 GREATER _highest)
    set(_highest ${CMAKE_MATCH_1})
  endif()
endforeach()

if(_count EQUAL 0)
  message(FATAL_ERROR "No <Measure id=\"treedepth\"> in the output of ${PROGRAM}.")
endif()
if(_highest GREATER LIMIT)
  message(FATAL_ERROR "Maximum tree depth ${_highest} exceeds the limit ${LIMIT} (${_count} treedepth measures).")
endif()
message(STATUS "OK: maximum tree depth ${_highest} <= ${LIMIT} in ${_count} treedepth measures")
