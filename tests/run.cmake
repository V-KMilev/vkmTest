# Runs a fixture binary once and checks how it ended; run it with cmake -P:
#
#   -DBINARY=<file>          the fixture
#   -DTEST=<name>            what it is given: a test's full name, or --list
#   -DSTATUS=<code>          what it must exit with
#   -DSAYS=<a|b>             what its output must hold, in this order
#   -DNOT_SAYS=<a|b>         what its output must not hold
#   -DKEPT=<file>            a file it must leave behind
#   -DPLANTED=<file>         a file written before the run
#   -DFROM=<folder>          the folder it runs from, which is made first
#   -DREMOVED=<folder>       a folder it must not leave behind
#   -DENVIRONMENT=<k=v|...>  what the run's environment sets
#   -DEMULATOR=<a|b>         what runs the binary in a cross build

cmake_minimum_required(VERSION 3.28)

string(REPLACE "|" ";" _environment "${ENVIRONMENT}")
foreach(_setting IN LISTS _environment)
    string(FIND "${_setting}" "=" _at)
    string(SUBSTRING "${_setting}" 0 ${_at} _key)
    math(EXPR _at "${_at} + 1")
    string(SUBSTRING "${_setting}" ${_at} -1 _value)
    set(ENV{${_key}} "${_value}")
endforeach()

string(REPLACE "|" ";" _emulator "${EMULATOR}")

# A file that an earlier run left must not count as this run's.
if(KEPT)
    file(REMOVE "${KEPT}")
endif()

if(PLANTED)
    file(WRITE "${PLANTED}" "an earlier run's")
endif()

set(_from "")
if(FROM)
    file(MAKE_DIRECTORY "${FROM}")
    set(_from WORKING_DIRECTORY "${FROM}")
endif()

execute_process(
    COMMAND ${_emulator} "${BINARY}" "${TEST}"
    ${_from}
    RESULT_VARIABLE _status
    OUTPUT_VARIABLE _output
    ERROR_VARIABLE  _output
)
message("${BINARY} \"${TEST}\" exited ${_status}, saying:\n${_output}")

set(_problems "")
if(NOT _status STREQUAL STATUS)
    string(APPEND _problems "  it exited ${_status}, not ${STATUS}\n")
endif()

string(REPLACE "|" ";" _says "${SAYS}")
set(_rest "${_output}")
foreach(_text IN LISTS _says)
    string(FIND "${_rest}" "${_text}" _at)
    if(_at EQUAL -1)
        string(APPEND _problems "  it did not say '${_text}' where it should\n")
        continue()
    endif()
    string(LENGTH "${_text}" _length)
    math(EXPR _at "${_at} + ${_length}")
    string(SUBSTRING "${_rest}" ${_at} -1 _rest)
endforeach()

string(REPLACE "|" ";" _not_says "${NOT_SAYS}")
foreach(_text IN LISTS _not_says)
    string(FIND "${_output}" "${_text}" _at)
    if(NOT _at EQUAL -1)
        string(APPEND _problems "  it said '${_text}'\n")
    endif()
endforeach()

if(KEPT AND NOT EXISTS "${KEPT}")
    string(APPEND _problems "  it left no ${KEPT}\n")
endif()
if(REMOVED AND EXISTS "${REMOVED}")
    string(APPEND _problems "  it left ${REMOVED}\n")
endif()

if(_problems)
    message(FATAL_ERROR "Not as it should end:\n${_problems}")
endif()
