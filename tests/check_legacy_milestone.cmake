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
# LOAD_ONLY=ON: the continuation is only checked to run to generation 5 (the
# milestone written says generation="5"), not compared with <CASE>-gen5: used for
# maxfctfloat-cmaes, whose trajectory changed with the eigen decomposition in 4.0.
# The comparison passes --rounded to xml-tree-equal.py: 4.0 writes doubles with 17
# significant digits, so that they read back exactly, and the recordings hold 6, 12
# or 15; each number must give the recorded text when written with those digits.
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
# The console log names the milestone the configuration is read from, with a
# space before the quote.
string(FIND "${_stdout}" "configuration from milestone file '${DATA_DIR}/${CASE}-gen3.obm.gz'" _pos)
if(_pos EQUAL -1)
  message(FATAL_ERROR "No \"configuration from milestone file '${DATA_DIR}/${CASE}-gen3.obm.gz'\" in the log.\nstdout:\n${_stdout}")
endif()

if(LOAD_ONLY)
  execute_process(
    COMMAND "${PYTHON}" -c "import gzip,re,sys; t=gzip.open(sys.argv[1],'rt').read(2000); m=re.search(r'<Beagle[^>]* generation=\"([0-9]+)\"', t); sys.exit(0 if m and m.group(1)=='5' else 1)" "${_out}"
    RESULT_VARIABLE _rc)
  if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "${_out} is not a milestone of generation 5.\nstdout:\n${_stdout}")
  endif()
  message(STATUS "OK: ${CASE} restarted from generation 3 and ran to generation 5")
  return()
endif()

file(GLOB _expected "${DATA_DIR}/${CASE}-gen5.obm.gz" "${DATA_DIR}/${CASE}-gen5-*.obm.gz")
# --ignore-version: the recorded files carry the version of the build that
# recorded them (4.0.0-dev); the run's version depends on BEAGLE_VERSION_SUFFIX.
# --ignore-new-entries KEY: the register of the continued run holds the
# parameters added after the recording, with their defaults, since the gen3
# milestone did not set them; the recorded gen5 files cannot hold them. Each such
# parameter is named here (4.1.0: lg.flush.interval, and ec.omp.serial in
# OpenMP STATIC builds), so that any other new
# register entry still fails the comparison. Every entry the recording has is
# still compared.
set(_tol_args --rounded --ignore-version --ignore-new-entries lg.flush.interval --ignore-new-entries ec.omp.serial)
if(DEFINED REL_TOL AND NOT "${REL_TOL}" STREQUAL "")
  list(APPEND _tol_args --rel-tol "${REL_TOL}")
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
