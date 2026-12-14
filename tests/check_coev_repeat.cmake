# Run a co-evolution example twice and compare the files it writes.
#
#   cmake -DPROGRAM=<executable> -DPREFIX=<name> -DPROGRAM_ARGS=<arg>|<arg>|...
#         -P check_coev_repeat.cmake
#
# Runs PROGRAM twice in the current directory, with -prefix=<PREFIX>_a then
# -prefix=<PREFIX>_b and PROGRAM_ARGS ('|'-separated). The program gives the
# prefix to each population (<prefix>-<population>.log and .obm.gz files). The
# test passes when both runs exit with status 0 and write the same files, with
# the same content, once the parts that may differ are normalized: the prefix
# itself and the line with the date and time. The milestones are gzip files and
# are compared decompressed, because the gzip header holds a time stamp. The
# runs are seeded (each population configuration file sets its seed), so they
# must be identical, whatever the order in which the threads reach the
# exchange (Coev::Exchange sorts the sets by ID).

foreach(_var PROGRAM PREFIX)
  if(NOT DEFINED ${_var} OR "${${_var}}" STREQUAL "")
    message(FATAL_ERROR "${_var} not set")
  endif()
endforeach()
string(REPLACE "|" ";" _args "${PROGRAM_ARGS}")
find_program(_gzip gzip REQUIRED)

foreach(_run a b)
  file(GLOB _old "${PREFIX}_${_run}-*")
  if(_old)
    file(REMOVE ${_old})
  endif()
  execute_process(COMMAND "${PROGRAM}" ${_args} "-prefix=${PREFIX}_${_run}"
    OUTPUT_QUIET ERROR_VARIABLE _err RESULT_VARIABLE _rc TIMEOUT 50)
  if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "${PROGRAM} (run ${_run}) exited with '${_rc}'.\nstderr:\n${_err}")
  endif()
endforeach()

# Names of the files written by one run, without the backups (name~) and the
# run prefix.
foreach(_run a b)
  file(GLOB _files "${CMAKE_CURRENT_BINARY_DIR}/${PREFIX}_${_run}-*")
  set(_names_${_run} "")
  foreach(_path IN LISTS _files)
    get_filename_component(_file "${_path}" NAME)
    if(NOT _file MATCHES "~$")
      string(REPLACE "${PREFIX}_${_run}-" "" _short "${_file}")
      list(APPEND _names_${_run} "${_short}")
    endif()
  endforeach()
  list(SORT _names_${_run})
endforeach()
if(NOT _names_a)
  message(FATAL_ERROR "The runs wrote no file named ${PREFIX}_a-*")
endif()
if(NOT "${_names_a}" STREQUAL "${_names_b}")
  message(FATAL_ERROR "The runs wrote different files:\n  a: ${_names_a}\n  b: ${_names_b}")
endif()

function(read_normalized outvar run name)
  set(_path "${PREFIX}_${run}-${name}")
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
  set(${outvar} "${_text}" PARENT_SCOPE)
endfunction()

foreach(_name IN LISTS _names_a)
  read_normalized(_text_a a "${_name}")
  read_normalized(_text_b b "${_name}")
  if(NOT "${_text_a}" STREQUAL "${_text_b}")
    message(FATAL_ERROR "${PREFIX}_a-${_name} and ${PREFIX}_b-${_name} differ: two seeded runs of the co-evolution must be identical.")
  endif()
endforeach()
list(LENGTH _names_a _count)
message(STATUS "OK: two runs wrote ${_count} identical files (${_names_a})")
