# Checks vkm_discover_tests through ctest; run it with cmake -P. It configures the project fixture/discovery/ and compares what ctest says of its tests with what the binary lists.
#
#   -DCASE=<case>            named, failing, emulated or multi_config
#   -DDISCOVER=<file>        cmake/discover.cmake
#   -DFIXTURE=<file>         a binary whose tests are in several areas
#   -DBROKEN=<file>          a binary that cannot list its tests
#   -DOUT=<folder>           where the projects are configured
#   -DGENERATOR=<generator>  the generator that configures them, except in multi_config
#   -DMAKE_PROGRAM=<file>    the generator's build tool
#   -DEMULATOR=<a|b>         what runs a fixture binary in a cross build

cmake_minimum_required(VERSION 3.28)

set(_problems "")
string(REPLACE "|" ";" _emulator "${EMULATOR}")
# ctest names the emulator's program by the full path at which it finds it.
if(_emulator)
    list(POP_FRONT _emulator _program)
    find_program(_program_path "${_program}" NO_CACHE REQUIRED)
    list(PREPEND _emulator "${_program_path}")
endif()

# Configures the project as <case> in OUT, to discover the tests of <binary> with <arguments>, and reads them with ctest -N into _json.
# GENERATOR, SUITE and EMULATOR replace the build's generator, the suite's name vkm_fixture and the build's emulator. The arguments after CTEST go to ctest.
function(_tests_of case binary arguments)
    cmake_parse_arguments(PARSE_ARGV 3 _arg "" "GENERATOR;SUITE" "CTEST;EMULATOR")
    if(NOT _arg_GENERATOR)
        set(_arg_GENERATOR "${GENERATOR}")
    endif()
    if(NOT _arg_SUITE)
        set(_arg_SUITE vkm_fixture)
    endif()
    if(NOT DEFINED _arg_EMULATOR)
        set(_arg_EMULATOR ${_emulator})
    endif()
    string(REPLACE ";" "|" _runs "${_arg_EMULATOR}")
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_CURRENT_LIST_DIR}/fixture/discovery" -B "${OUT}/${case}"
                -G "${_arg_GENERATOR}" "-DCMAKE_MAKE_PROGRAM=${MAKE_PROGRAM}" "-DVKM_DISCOVER=${DISCOVER}" "-DVKM_BINARY=${binary}"
                "-DVKM_ARGUMENTS=${arguments}" "-DVKM_EMULATOR=${_runs}" "-DVKM_SUITE=${_arg_SUITE}"
        RESULT_VARIABLE _status
        OUTPUT_VARIABLE _output
        ERROR_VARIABLE  _output
    )
    if(NOT _status EQUAL 0)
        message(FATAL_ERROR "${case} does not configure:\n${_output}")
    endif()
    execute_process(
        COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${OUT}/${case}" -N --show-only=json-v1 ${_arg_CTEST}
        RESULT_VARIABLE _status
        OUTPUT_VARIABLE _json
        ERROR_VARIABLE  _errors
    )
    if(NOT _status EQUAL 0)
        message(FATAL_ERROR "ctest cannot list ${case}:\n${_errors}")
    endif()
    set(_json "${_json}" PARENT_SCOPE)
endfunction()

# Reads test <index> of _json into _name, _command and a _<PROPERTY> for each of its properties.
macro(_test_at index)
    string(JSON _name GET "${_json}" tests ${index} name)
    string(JSON _length LENGTH "${_json}" tests ${index} command)
    set(_command "")
    math(EXPR _last "${_length} - 1")
    foreach(_part RANGE ${_last})
        string(JSON _word GET "${_json}" tests ${index} command ${_part})
        list(APPEND _command "${_word}")
    endforeach()
    foreach(_property LABELS WILL_FAIL SKIP_RETURN_CODE WORKING_DIRECTORY TIMEOUT)
        set(_${_property} "")
    endforeach()
    string(JSON _length LENGTH "${_json}" tests ${index} properties)
    math(EXPR _last "${_length} - 1")
    foreach(_at RANGE ${_last})
        string(JSON _property GET "${_json}" tests ${index} properties ${_at} name)
        string(JSON _type TYPE "${_json}" tests ${index} properties ${_at} value)
        if(_type STREQUAL "ARRAY")
            set(_${_property} "")
            string(JSON _count LENGTH "${_json}" tests ${index} properties ${_at} value)
            math(EXPR _end "${_count} - 1")
            foreach(_item RANGE ${_end})
                string(JSON _word GET "${_json}" tests ${index} properties ${_at} value ${_item})
                list(APPEND _${_property} "${_word}")
            endforeach()
        else()
            string(JSON _${_property} GET "${_json}" tests ${index} properties ${_at} value)
        endif()
    endforeach()
endmacro()

# Checks that the CTests are the tests that the binary lists, each with its own name, command, folder, time-out and labels. An empty <timeout> is none. The arguments after it are what runs the binary, in place of the build's emulator.
macro(_expect_listed case labels folder timeout)
    set(_runner ${ARGN})
    if(${ARGC} EQUAL 4)
        set(_runner ${_emulator})
    endif()
    execute_process(COMMAND ${_emulator} "${FIXTURE}" --list OUTPUT_VARIABLE _listed RESULT_VARIABLE _status)
    string(STRIP "${_listed}" _listed)
    string(REPLACE "\n" ";" _listed "${_listed}")
    string(JSON _count LENGTH "${_json}" tests)
    list(LENGTH _listed _expected)
    if(NOT _count EQUAL _expected)
        string(APPEND _problems "  ${case}: ${_count} ctests for the ${_expected} tests the binary lists\n")
    endif()
    math(EXPR _last "${_count} - 1")
    foreach(_index RANGE ${_last})
        _test_at(${_index})
        list(FIND _listed "${_name}" _found)
        set(_runs ${_runner} "${FIXTURE}" "${_name}")
        string(REGEX MATCH "^[^:]+" _area "${_name}")
        # ctest sorts a test's labels.
        set(_labels ${_area} vkm_fixture ${labels})
        list(SORT _labels)
        if(_found EQUAL -1)
            string(APPEND _problems "  ${case}: '${_name}' is no test the binary lists\n")
        elseif(NOT _command STREQUAL "${_runs}")
            string(APPEND _problems "  ${case}: '${_name}' runs ${_command}\n")
        elseif(NOT _LABELS STREQUAL "${_labels}")
            string(APPEND _problems "  ${case}: '${_name}' is labeled ${_LABELS}, not ${_labels}\n")
        elseif(NOT _WORKING_DIRECTORY STREQUAL "${folder}")
            string(APPEND _problems "  ${case}: '${_name}' runs in ${_WORKING_DIRECTORY}, not ${folder}\n")
        elseif(NOT _SKIP_RETURN_CODE EQUAL 77)
            string(APPEND _problems "  ${case}: '${_name}' is skipped on '${_SKIP_RETURN_CODE}', not 77\n")
        elseif(NOT _TIMEOUT STREQUAL "${timeout}")
            string(APPEND _problems "  ${case}: '${_name}' is stopped after '${_TIMEOUT}' seconds, not '${timeout}'\n")
        endif()
    endforeach()
endmacro()

# Checks that the one CTest is <name>, is expected to fail, and is labeled with its suite. What its command prints is then in _said.
macro(_expect_one case name)
    string(REGEX MATCH "^[^:]+" _suite "${name}")
    string(JSON _count LENGTH "${_json}" tests)
    if(NOT _count EQUAL 1)
        string(APPEND _problems "  ${case}: ${_count} ctests, not one\n")
    else()
        _test_at(0)
        execute_process(COMMAND ${_command} OUTPUT_VARIABLE _said)
        if(NOT _name STREQUAL "${name}")
            string(APPEND _problems "  ${case}: the one ctest is '${_name}', not '${name}'\n")
        elseif(NOT _LABELS STREQUAL _suite)
            string(APPEND _problems "  ${case}: '${_name}' is labeled ${_LABELS}\n")
        elseif(NOT _WILL_FAIL)
            string(APPEND _problems "  ${case}: '${_name}' is not expected to fail\n")
        endif()
    endif()
endmacro()

file(REMOVE_RECURSE "${OUT}")
get_filename_component(_beside "${FIXTURE}" DIRECTORY)

# Every case but no_type gives ctest a build type, which a single-config generator ignores.
if(CASE STREQUAL "named")
    _tests_of(labeled "${FIXTURE}" "LABELS|gpu|TIMEOUT|7|WORKING_DIRECTORY|${OUT}/elsewhere" CTEST -C Debug)
    _expect_listed(labeled gpu "${OUT}/elsewhere" 7.0)
    _tests_of(beside "${FIXTURE}" "" CTEST -C Debug)
    _expect_listed(beside "" "${_beside}" "")
    # The listing has the suite's TIMEOUT, and none of the library's own without it. CMake's trace shows it, before it splits a list, because no limit cannot be waited out. The script stops at its first add_test, which only ctest can call.
    foreach(_given "" 7)
        execute_process(
            COMMAND "${CMAKE_COMMAND}" --trace-expand "-DVKM_TEST_EXE=${FIXTURE}" "-DVKM_TEST_EMULATOR=${CMAKE_COMMAND};-E;true"
                    "-DVKM_TEST_TIMEOUT=${_given}" "-DVKM_TEST_SAID=${OUT}/limit.txt" -P "${DISCOVER}"
            OUTPUT_QUIET
            ERROR_VARIABLE _trace
        )
        string(REGEX MATCH "execute_process\\([^\n]* --list [^\n]*" _call "${_trace}")
        if(_call STREQUAL "")
            string(APPEND _problems "  limit '${_given}': the trace shows no listing\n")
        elseif(_given STREQUAL "" AND _call MATCHES "[ ;]TIMEOUT[ ;]")
            string(APPEND _problems "  limit none: the listing has a limit: ${_call}\n")
        elseif(NOT _given STREQUAL "" AND NOT _call MATCHES "[ ;]TIMEOUT[ ;]${_given} ")
            string(APPEND _problems "  limit ${_given}: the listing does not have it: ${_call}\n")
        endif()
    endforeach()
elseif(CASE STREQUAL "failing")
    _tests_of(unbuilt "${OUT}/nothing" "" CTEST -C Debug)
    _expect_one(unbuilt "vkm_fixture: suite is built")
    _tests_of(spaced "${OUT}/nothing" "" SUITE "Odd Suite" CTEST -C Debug)
    _expect_one(spaced "Odd Suite: suite is built")
    _tests_of(unlisted "${BROKEN}" "" CTEST -C Debug)
    _expect_one(unlisted "vkm_fixture: suite lists its tests")
    if(NOT _said MATCHES "--list ended 2:.*Two tests are called")
        string(APPEND _problems "  unlisted: its one ctest does not say what --list said: ${_said}\n")
    endif()
    # This emulator runs nothing, so the binary lists no test.
    _tests_of(empty "${FIXTURE}" "" EMULATOR "${CMAKE_COMMAND}" -E true CTEST -C Debug)
    _expect_one(empty "vkm_fixture: suite lists its tests")
    if(NOT _said MATCHES "--list ended 0, naming no test")
        string(APPEND _problems "  empty: its one ctest does not say the list named no test: ${_said}\n")
    endif()
    # This emulator says more than a command line can hold.
    set(_says_much "${CMAKE_CURRENT_LIST_DIR}/fixture/discovery/says_much.cmake")
    _tests_of(much "${FIXTURE}" "" EMULATOR "${CMAKE_COMMAND}" -P "${_says_much}" CTEST -C Debug)
    _expect_one(much "vkm_fixture: suite lists its tests")
    if(NOT _said MATCHES "--list ended 1:.*the first words;.*\"the last words\"")
        string(LENGTH "${_said}" _length)
        string(APPEND _problems "  much: its one ctest says ${_length} bytes, and not all that --list said\n")
    endif()
    # This emulator takes longer than the TIMEOUT, and would then end well.
    set(_sleeps "${CMAKE_CURRENT_LIST_DIR}/fixture/discovery/sleeps.cmake")
    _tests_of(hung "${FIXTURE}" "TIMEOUT|1" EMULATOR "${CMAKE_COMMAND}" -P "${_sleeps}" CTEST -C Debug)
    _expect_one(hung "vkm_fixture: suite lists its tests")
    if(NOT _said MATCHES "--list ended [^:]*timeout")
        string(APPEND _problems "  hung: its one ctest does not say that --list took too long: ${_said}\n")
    endif()
elseif(CASE STREQUAL "emulated")
    # The first emulator runs the binary with a variable set. The second one fails, so the list cannot be read.
    set(_setting "${CMAKE_COMMAND}" -E env VKM_TEST_EMULATED=1 ${_emulator})
    _tests_of(setting "${FIXTURE}" "" EMULATOR ${_setting} CTEST -C Debug)
    _expect_listed(setting "" "${_beside}" "" ${_setting})
    _tests_of(failing "${FIXTURE}" "" EMULATOR "${CMAKE_COMMAND}" -E false CTEST -C Debug)
    _expect_one(failing "vkm_fixture: suite lists its tests")
elseif(CASE STREQUAL "multi_config")
    _tests_of(debug "${FIXTURE}" "" GENERATOR "Ninja Multi-Config" CTEST -C Debug)
    _expect_listed(debug "" "${_beside}" "")
    _tests_of(unlisted "${BROKEN}" "" GENERATOR "Ninja Multi-Config" CTEST -C Debug)
    _expect_one(unlisted "vkm_fixture: suite lists its tests")
    if(NOT _said MATCHES "Two tests are called")
        string(APPEND _problems "  unlisted: its one ctest does not say what --list said: ${_said}\n")
    endif()
    _tests_of(no_type "${FIXTURE}" "" GENERATOR "Ninja Multi-Config")
    _expect_one(no_type "vkm_fixture: ctest -C names a build type suite has")
else()
    message(FATAL_ERROR "No case called '${CASE}'")
endif()

if(_problems)
    message(FATAL_ERROR "Discovery is not as documented:\n${_problems}")
endif()
file(REMOVE_RECURSE "${OUT}")
