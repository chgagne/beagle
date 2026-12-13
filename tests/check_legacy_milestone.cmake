# Load a legacy milestone, continue it, and compare the result with the recorded one.
#
#   cmake -DPROGRAM=<executable> -DCASE=<name> -DDATA_DIR=<tests/data/legacy>
#         -DCOMPARE=<xml-tree-equal.py> -DPYTHON=<python3> [-DREL_TOL=<r>]
#         -P check_legacy_milestone.cmake
#
# Runs PROGRAM in the current directory with -OBrestart=<DATA_DIR>/<CASE>-gen3.obm.gz,
# which restores the population, the register and the random generator state of the
# milestone written after generation 3 by the 3.x/4.0-alpha (PACC XML) code, and
# continues to generation 5. The milestone it writes must have the same XML tree as
# <CASE>-gen5.obm.gz, recorded the same way (tests/tools/record-legacy.sh), or
# one of the variants <CASE>-gen5-<suffix>.obm.gz: NSGA-II breaks ties with std::sort,
# whose order differs between libc++ and libstdc++, so knapsack-nsga2 has one
# continuation per standard library. The milestone and log file names are part of
# the register, so they must match the recording: legacy_<CASE>.
# REL_TOL, when set, is passed to the comparison as --rel-tol: the CMA-ES matrices
# are computed with sqrt/hypot and products whose last digits differ between
# platforms (macOS arm64 and Linux x86-64 differ at about 1e-13 relative).

foreach(_var PROGRAM CASE DATA_DIR COMPARE PYTHON)
  if(NOT DEFINED ${_var} OR "${${_var}}" STREQUAL "")
    message(FATAL_ERROR "${_var} not set")
  endif()
endforeach()

set(_out "legacy_${CASE}.obm.gz")
file(REMOVE "${_out}")
execute_process(
  COMMAND "${PROGRAM}" "-OBrestart=${DATA_DIR}/${CASE}-gen3.obm.gz" -OBec.term.maxgen=5
          "-OBms.write.prefix=legacy_${CASE}" "-OBlg.file.name=legacy_${CASE}.log"
  OUTPUT_VARIABLE _stdout ERROR_VARIABLE _stderr RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
  message(FATAL_ERROR "${PROGRAM} exited with '${_rc}' when restarting from ${CASE}-gen3.obm.gz.\nstderr:\n${_stderr}")
endif()
if(NOT EXISTS "${_out}")
  message(FATAL_ERROR "${PROGRAM} wrote no ${_out}.\nstdout:\n${_stdout}")
endif()

file(GLOB _expected "${DATA_DIR}/${CASE}-gen5.obm.gz" "${DATA_DIR}/${CASE}-gen5-*.obm.gz")
set(_tol_args "")
if(DEFINED REL_TOL AND NOT "${REL_TOL}" STREQUAL "")
  set(_tol_args --rel-tol "${REL_TOL}")
endif()
set(_diffs "")
foreach(_file IN LISTS _expected)
  execute_process(
    COMMAND "${PYTHON}" "${COMPARE}" ${_tol_args} "${_out}" "${_file}"
    OUTPUT_VARIABLE _cmp RESULT_VARIABLE _rc)
  if(_rc EQUAL 0)
    get_filename_component(_name "${_file}" NAME)
    message(STATUS "OK: ${CASE} continued from generation 3 to 5 matches ${_name}")
    return()
  endif()
  string(APPEND _diffs "${_cmp}")
endforeach()
message(FATAL_ERROR "The continued milestone matches none of the recorded ${CASE}-gen5*.obm.gz:\n${_diffs}")
