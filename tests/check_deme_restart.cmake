# Restart of a multi-deme run from a per-deme milestone written in the middle of
# a generation, when a migration buffer holds immigrants.
#
#   cmake -DPROGRAM=<executable> -DPREFIX=<name> [-DPROGRAM_ARGS=<arg>|<arg>|...]
#         [-DCOMPARE=ON] -P check_deme_restart.cmake
#
# Run in the example's directory, with no beagle.conf: the default algorithm's
# MigrationRingOp moves the emigrants of each deme into the buffer of the next,
# where they wait until that deme migrates in turn. A run to generation 3 writes
# a milestone after each deme of each generation (uncompressed); the milestone
# of generation 2 after the first deme must have immigrants in a buffer, and the
# run restarted from it (-OBrestart=) to generation 3 must succeed. With
# COMPARE=ON (not for OpenMP DYNAMIC, whose work order varies), the restarted run
# must also end with the same population (statistics left out, as in
# check_omp_seeding.cmake) and the same randomizer states as the uninterrupted one.
cmake_minimum_required(VERSION 3.16...3.31)
foreach(_var PROGRAM PREFIX)
  if(NOT DEFINED ${_var} OR "${${_var}}" STREQUAL "")
    message(FATAL_ERROR "${_var} not set")
  endif()
endforeach()
string(REPLACE "|" ";" _args "${PROGRAM_ARGS}")
set(_ms_args -OBms.write.perdeme=1 -OBms.write.over=0 -OBms.write.compress=0
  -OBms.write.interval=1 -OBlg.console.level=0)

function(run_program prefix)
  file(GLOB _old "${prefix}_d*_g*.obm" "${prefix}_d*_g*.obm~")
  if(_old)
    file(REMOVE ${_old})
  endif()
  execute_process(COMMAND "${PROGRAM}" ${ARGN} ${_ms_args} "-OBms.write.prefix=${prefix}"
      "-OBlg.file.name=${prefix}.log"
    OUTPUT_QUIET ERROR_VARIABLE _err RESULT_VARIABLE _rc TIMEOUT 50)
  if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "${PROGRAM} ${ARGN} (prefix ${prefix}) exited with '${_rc}'.\nstderr:\n${_err}")
  endif()
endfunction()

# The <Vivarium> element of a milestone without its <Stats> elements, followed by
# the randomizer states.
function(digest outvar file)
  file(READ "${file}" _text)
  string(FIND "${_text}" "<Vivarium" _b)
  string(FIND "${_text}" "</Vivarium>" _e)
  if(_b EQUAL -1 OR _e EQUAL -1)
    message(FATAL_ERROR "No <Vivarium> in ${file}")
  endif()
  math(EXPR _n "${_e} - ${_b}")
  string(SUBSTRING "${_text}" ${_b} ${_n} _viv)
  set(_kept "")
  while(TRUE)
    string(FIND "${_viv}" "<Stats " _s)
    if(_s EQUAL -1)
      break()
    endif()
    string(SUBSTRING "${_viv}" 0 ${_s} _before)
    string(APPEND _kept "${_before}")
    string(SUBSTRING "${_viv}" ${_s} -1 _viv)
    string(FIND "${_viv}" "</Stats>" _t)
    math(EXPR _t "${_t} + 8")
    string(SUBSTRING "${_viv}" ${_t} -1 _viv)
  endwhile()
  string(APPEND _kept "${_viv}")
  string(REGEX MATCHALL "<Randomizer seed=\"[^\"]*\">[^<]*" _states "${_text}")
  set(${outvar} "${_kept}${_states}" PARENT_SCOPE)
endfunction()

run_program("${PREFIX}_full" ${_args} -OBec.term.maxgen=3)
set(_restart_file "${PREFIX}_full_d1_g2.obm")
if(NOT EXISTS "${_restart_file}")
  message(FATAL_ERROR "The run wrote no ${_restart_file}")
endif()
file(READ "${_restart_file}" _ms)
string(REGEX MATCH "<Immigrants>[ \t\r\n]*<Individual" _immigrant "${_ms}")
if(NOT _immigrant)
  message(FATAL_ERROR "${_restart_file} has no immigrant in its migration buffers: the test does not cover the case")
endif()

run_program("${PREFIX}_restart" "-OBrestart=${_restart_file}" -OBec.term.maxgen=3)
if(COMPARE)
  digest(_full "${PREFIX}_full_d3_g3.obm")
  digest(_restart "${PREFIX}_restart_d3_g3.obm")
  if(NOT _full STREQUAL _restart)
    message(FATAL_ERROR "The restarted run ends with another population or randomizer state than the uninterrupted run")
  endif()
  message(STATUS "OK: the run restarted from ${_restart_file} ends as the uninterrupted run")
else()
  message(STATUS "OK: the run restarted from ${_restart_file}")
endif()
