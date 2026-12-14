# Run a co-evolution example (or, with SINGLE_POPULATION, any example) twice
# and compare the files it writes.
#
#   cmake -DPROGRAM=<executable> -DPREFIX=<name> -DPROGRAM_ARGS=<arg>|<arg>|...
#         [-DLAUNCHER=<command>|<arg>|...] [-DLAUNCHER_A=...] [-DLAUNCHER_B=...]
#         [-DARGS_A=<arg>|...] [-DARGS_B=<arg>|...] [-DIGNORE_REGEX=<regex>]
#         [-DSINGLE_POPULATION=ON]
#         -P check_coev_repeat.cmake
#
# Runs PROGRAM twice in the current directory, with -prefix=<PREFIX>_a then
# -prefix=<PREFIX>_b and PROGRAM_ARGS ('|'-separated). Each run goes through
# LAUNCHER_A (LAUNCHER_B) if set, else LAUNCHER if set (e.g. mpiexec|-n|3),
# and gets ARGS_A (ARGS_B) after PROGRAM_ARGS: two different ways of running
# the same seeded evolution can be compared; the parts of the files that
# match IGNORE_REGEX (e.g. a component that differs between them by design)
# are then removed before the comparison. The program gives the
# prefix to each population (<prefix>-<population>.log and .obm.gz files). The
# test passes when both runs exit with status 0 and write the same files, with
# the same content, once the parts that may differ are normalized: the prefix
# itself and the line with the date and time. The milestones are gzip files and
# are compared decompressed, because the gzip header holds a time stamp. The
# runs are seeded (each population configuration file sets its seed), so they
# must be identical, whatever the order in which the threads reach the
# exchange (Coev::Exchange sorts the sets by ID).
#
# SINGLE_POPULATION=ON: PROGRAM is an ordinary example, not a Coev program: it
# gets -OBms.write.prefix=<PREFIX>_<run>, -OBlg.file.name=<PREFIX>_<run>.log and
# -OBlg.console.level=0 instead of -prefix=, and writes <PREFIX>_<run>.obm.gz and
# <PREFIX>_<run>.log (tests omp_repeat_*). The comparison is the same.

if(SINGLE_POPULATION)
  set(_sep ".")
else()
  set(_sep "-")
endif()
foreach(_var PROGRAM PREFIX)
  if(NOT DEFINED ${_var} OR "${${_var}}" STREQUAL "")
    message(FATAL_ERROR "${_var} not set")
  endif()
endforeach()
string(REPLACE "|" ";" _args "${PROGRAM_ARGS}")
foreach(_run a b)
  string(TOUPPER "${_run}" _RUN)
  if(DEFINED LAUNCHER_${_RUN})
    string(REPLACE "|" ";" _launcher_${_run} "${LAUNCHER_${_RUN}}")
  else()
    string(REPLACE "|" ";" _launcher_${_run} "${LAUNCHER}")
  endif()
  string(REPLACE "|" ";" _extra_${_run} "${ARGS_${_RUN}}")
endforeach()
find_program(_gzip gzip REQUIRED)

foreach(_run a b)
  file(GLOB _old "${PREFIX}_${_run}${_sep}*")
  if(_old)
    file(REMOVE ${_old})
  endif()
  if(SINGLE_POPULATION)
    set(_prefix_args "-OBms.write.prefix=${PREFIX}_${_run}" "-OBlg.file.name=${PREFIX}_${_run}.log" -OBlg.console.level=0)
  else()
    set(_prefix_args "-prefix=${PREFIX}_${_run}")
  endif()
  execute_process(COMMAND ${_launcher_${_run}} "${PROGRAM}" ${_args} ${_extra_${_run}} ${_prefix_args}
    OUTPUT_QUIET ERROR_VARIABLE _err RESULT_VARIABLE _rc TIMEOUT 50)
  if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "${PROGRAM} (run ${_run}) exited with '${_rc}'.\nstderr:\n${_err}")
  endif()
endforeach()

# Names of the files written by one run, without the backups (name~) and the
# run prefix.
foreach(_run a b)
  file(GLOB _files "${CMAKE_CURRENT_BINARY_DIR}/${PREFIX}_${_run}${_sep}*")
  set(_names_${_run} "")
  foreach(_path IN LISTS _files)
    get_filename_component(_file "${_path}" NAME)
    if(NOT _file MATCHES "~$")
      string(REPLACE "${PREFIX}_${_run}${_sep}" "" _short "${_file}")
      list(APPEND _names_${_run} "${_short}")
    endif()
  endforeach()
  list(SORT _names_${_run})
endforeach()
if(NOT _names_a)
  message(FATAL_ERROR "The runs wrote no file named ${PREFIX}_a${_sep}*")
endif()
if(NOT "${_names_a}" STREQUAL "${_names_b}")
  message(FATAL_ERROR "The runs wrote different files:\n  a: ${_names_a}\n  b: ${_names_b}")
endif()

function(read_normalized outvar run name)
  set(_path "${PREFIX}_${run}${_sep}${name}")
  if(name MATCHES "\\.gz$")
    execute_process(COMMAND "${_gzip}" -dc "${_path}"
      OUTPUT_VARIABLE _text RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 0)
      message(FATAL_ERROR "gzip could not decompress ${_path}")
    endif()
  else()
    file(READ "${_path}" _text)
  endif()
  string(REPLACE "${PREFIX}_${run}" "@PREFIX@" _text "${_text}")
  string(REGEX REPLACE "Current date and time:[^<]*" "Current date and time:" _text "${_text}")
  if(DEFINED IGNORE_REGEX AND NOT "${IGNORE_REGEX}" STREQUAL "")
    string(REGEX REPLACE "${IGNORE_REGEX}" "" _text "${_text}")
  endif()
  set(${outvar} "${_text}" PARENT_SCOPE)
endfunction()

foreach(_name IN LISTS _names_a)
  read_normalized(_text_a a "${_name}")
  read_normalized(_text_b b "${_name}")
  if(NOT "${_text_a}" STREQUAL "${_text_b}")
    message(FATAL_ERROR "${PREFIX}_a${_sep}${_name} and ${PREFIX}_b${_sep}${_name} differ: two seeded runs must be identical.")
  endif()
endforeach()
list(LENGTH _names_a _count)
message(STATUS "OK: two runs wrote ${_count} identical files (${_names_a})")
