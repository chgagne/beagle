# gzip milestones written and read through Beagle::XML (Review Focus 3 of Phase 5).
#
#   cmake -DPROGRAM=<onemax> -DCOMPARE=<xml-tree-equal.py> -DPYTHON=<python3>
#         -P check_milestone_gzip.cmake
#
# In the current directory: runs PROGRAM 3 generations (seed 1), which writes the
# gzip milestone gzip_rt.obm.gz; decompresses a copy of it with Python; restarts from
# the gzip file (in gz/) and from the plain copy (in plain/) to generation 5. Both
# continuations read the same content and write gzip milestones, so they must be
# equal as XML trees.

foreach(_var PROGRAM COMPARE PYTHON)
  if(NOT DEFINED ${_var} OR "${${_var}}" STREQUAL "")
    message(FATAL_ERROR "${_var} not set")
  endif()
endforeach()

set(_name gzip_rt)
file(REMOVE_RECURSE gz plain)
file(REMOVE "${_name}.obm.gz" "${_name}.obm")
file(MAKE_DIRECTORY gz plain)

function(run_program _dir)
  execute_process(
    COMMAND "${PROGRAM}" ${ARGN} -OBec.rand.seed=1 "-OBms.write.prefix=${_name}" "-OBlg.file.name=${_name}.log"
    WORKING_DIRECTORY "${_dir}"
    OUTPUT_VARIABLE _stdout ERROR_VARIABLE _stderr RESULT_VARIABLE _rc)
  if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "${PROGRAM} ${ARGN} exited with '${_rc}'.\nstderr:\n${_stderr}")
  endif()
endfunction()

run_program("${CMAKE_CURRENT_BINARY_DIR}" -OBec.term.maxgen=3)
if(NOT EXISTS "${_name}.obm.gz")
  message(FATAL_ERROR "no ${_name}.obm.gz written")
endif()
execute_process(
  COMMAND "${PYTHON}" -c "import gzip,shutil,sys; shutil.copyfileobj(gzip.open(sys.argv[1]), open(sys.argv[2],'wb'))"
          "${_name}.obm.gz" "${_name}.obm"
  RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
  message(FATAL_ERROR "could not decompress ${_name}.obm.gz")
endif()

run_program("${CMAKE_CURRENT_BINARY_DIR}/gz" "-OBrestart=${CMAKE_CURRENT_BINARY_DIR}/${_name}.obm.gz" -OBec.term.maxgen=5)
run_program("${CMAKE_CURRENT_BINARY_DIR}/plain" "-OBrestart=${CMAKE_CURRENT_BINARY_DIR}/${_name}.obm" -OBec.term.maxgen=5)

execute_process(
  COMMAND "${PYTHON}" "${COMPARE}" "gz/${_name}.obm.gz" "plain/${_name}.obm.gz"
  OUTPUT_VARIABLE _cmp RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
  message(FATAL_ERROR "The continuations from the gzip and the plain milestone differ:\n${_cmp}")
endif()
message(STATUS "OK: gzip milestone written, read back, and continued as the plain copy")
