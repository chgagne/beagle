# Fail if a shipped example file still uses a pre-2015 factory name or
# register parameter key.
#
#   cmake -DSOURCE_DIR=<source tree> -P check_shipped_names.cmake
#
# Names come from tests/data/legacy-names.txt. In *.conf files a name is
# searched as a token; in example sources (*.cpp, *.hpp) as a quoted string,
# since C++ identifiers such as GP::PackageBase are not factory names.
# Removed names (HPC-*, ...) are not searched in the *-hpc examples: they need
# the HPC module, which is not built, and their names have no replacement.
#
# Keys come from tests/data/legacy-keys.txt, aliased and removed alike. In
# *.conf files a key is searched as key="<key>"; in example sources as a
# quoted string. No file is exempt.

if(NOT SOURCE_DIR)
  message(FATAL_ERROR "SOURCE_DIR not set")
endif()

file(STRINGS "${SOURCE_DIR}/tests/data/legacy-names.txt" _lines)
set(_aliased)
set(_removed)
foreach(_line IN LISTS _lines)
  if(_line MATCHES "^#" OR _line STREQUAL "")
    continue()
  endif()
  string(REGEX MATCH "^([^\t]+)\t(.+)$" _match "${_line}")
  if(NOT _match)
    message(FATAL_ERROR "Malformed line in legacy-names.txt: '${_line}'")
  endif()
  if(CMAKE_MATCH_2 STREQUAL "-")
    list(APPEND _removed "${CMAKE_MATCH_1}")
  else()
    list(APPEND _aliased "${CMAKE_MATCH_1}")
  endif()
endforeach()

file(STRINGS "${SOURCE_DIR}/tests/data/legacy-keys.txt" _lines)
set(_keys)
foreach(_line IN LISTS _lines)
  if(_line MATCHES "^#" OR _line STREQUAL "")
    continue()
  endif()
  string(REGEX MATCH "^([^\t]+)\t(.+)$" _match "${_line}")
  if(NOT _match)
    message(FATAL_ERROR "Malformed line in legacy-keys.txt: '${_line}'")
  endif()
  list(APPEND _keys "${CMAKE_MATCH_1}")
endforeach()
list(REMOVE_DUPLICATES _keys)

set(_examples "${SOURCE_DIR}/src/Beagle-Examples")
file(GLOB_RECURSE _confs "${_examples}/*.conf")
file(GLOB_RECURSE _sources "${_examples}/*.cpp" "${_examples}/*.hpp")

set(_hits 0)
foreach(_file IN LISTS _confs _sources)
  file(READ "${_file}" _text)
  set(_names ${_aliased})
  if(NOT _file MATCHES "-hpc/")
    list(APPEND _names ${_removed})
  endif()
  foreach(_name IN LISTS _names)
    string(FIND "${_text}" "${_name}" _pos)
    if(_pos EQUAL -1)
      continue()
    endif()
    if(_file MATCHES "\\.conf$")
      set(_regex "(^|[^A-Za-z0-9_-])${_name}([^A-Za-z0-9_-]|$)")
    else()
      set(_regex "\"${_name}\"")
    endif()
    if(_text MATCHES "${_regex}")
      file(RELATIVE_PATH _rel "${SOURCE_DIR}" "${_file}")
      message(SEND_ERROR "${_rel}: legacy name '${_name}'")
      math(EXPR _hits "${_hits} + 1")
    endif()
  endforeach()
  foreach(_key IN LISTS _keys)
    if(_file MATCHES "\\.conf$")
      set(_quoted "key=\"${_key}\"")
    else()
      set(_quoted "\"${_key}\"")
    endif()
    string(FIND "${_text}" "${_quoted}" _pos)
    if(NOT _pos EQUAL -1)
      file(RELATIVE_PATH _rel "${SOURCE_DIR}" "${_file}")
      message(SEND_ERROR "${_rel}: legacy key '${_key}'")
      math(EXPR _hits "${_hits} + 1")
    endif()
  endforeach()
endforeach()

if(_hits GREATER 0)
  message(FATAL_ERROR "${_hits} legacy factory name(s) or key(s) in shipped files; see 3-ChangeLog.txt for the 4.0 names and keys.")
endif()
list(LENGTH _confs _nconfs)
list(LENGTH _sources _nsources)
message(STATUS "No legacy factory name or key in ${_nconfs} configuration files and ${_nsources} example sources.")
