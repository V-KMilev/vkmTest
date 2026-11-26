# vkm_discover_tests, read back from ctest (cmake -P): fixture/discovery/ discovers a binary's tests, configured once for each case, and what `ctest -N --show-only=json-v1` says of them is checked against what the binary lists.
#
#   -DCASE=<case>            named, failing, emulated or multi_config
#   -DDISCOVER=<file>        cmake/discover.cmake
#   -DFIXTURE=<file>         a binary whose tests are in several areas
#   -DBROKEN=<file>          a binary that cannot list its tests
#   -DOUT=<folder>           where the projects are configured
#   -DGENERATOR=<generator>  and with which generator, Ninja Multi-Config for multi_config
#   -DMAKE_PROGRAM=<file>    the generator's build tool
#   -DEMULATOR=<a|b>         what runs a fixture binary where the build crosses: its CROSSCOMPILING_EMULATOR

# Run with -P, which sets no policies.
cmake_minimum_required(VERSION 3.28)

set(_problems "")
string(REPLACE "|" ";" _emulator "${EMULATOR}")
# ctest names the emulator's program by the full path it finds it at.
if(_emulator)
    list(POP_FRONT _emulator _program)
    find_program(_program_path "${_program}" NO_CACHE REQUIRED)
    list(PREPEND _emulator "${_program_path}")
endif()

# The project configured as <case> in OUT, with the GENERATOR given or else the build's, discovering <binary> as the SUITE given or else vkm_fixture, with vkm_discover_tests' further arguments, the binary's emulator the build's or EMULATOR's, and read back as ctest -N reads it with the arguments after CTEST.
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

# What test <index> of _json holds: _name, _command, and _<PROPERTY> for each of its properties.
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

# Each test the binary lists is one ctest of the same name, running that test through what runs it, the arguments after <folder> or else the build's emulator, labeled with its area, the suite and <labels>, in <folder>, skipped on 77; and nothing else is.
macro(_expect_listed case labels folder)
    set(_runner ${ARGN})
    if(${ARGC} EQUAL 3)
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
        elseif(NOT _TIMEOUT EQUAL 300)
            string(APPEND _problems "  ${case}: '${_name}' is stopped after '${_TIMEOUT}' seconds, not 300\n")
        endif()
    endforeach()
endmacro()

# The one ctest a binary that cannot answer stands as: <name>, labeled with its suite, the name's prefix, and expected to fail.
macro(_expect_one case name)
    string(REGEX MATCH "^[^:]+" _suite "${name}")
    string(JSON _count LENGTH "${_json}" tests)
    if(NOT _count EQUAL 1)
        string(APPEND _problems "  ${case}: ${_count} ctests, not one\n")
    else()
        _test_at(0)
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

# The named and failing cases read with a build type named, which a multi-config generator needs and a single-config one ignores.
if(CASE STREQUAL "named")
    _tests_of(labeled "${FIXTURE}" "LABELS|gpu|WORKING_DIRECTORY|${OUT}/elsewhere" CTEST -C Debug)
    _expect_listed(labeled gpu "${OUT}/elsewhere")
    _tests_of(beside "${FIXTURE}" "" CTEST -C Debug)
    _expect_listed(beside "" "${_beside}")
elseif(CASE STREQUAL "failing")
    _tests_of(unbuilt "${OUT}/nothing" "" CTEST -C Debug)
    _expect_one(unbuilt "vkm_fixture: suite is built")
    _tests_of(spaced "${OUT}/nothing" "" SUITE "Odd Suite" CTEST -C Debug)
    _expect_one(spaced "Odd Suite: suite is built")
    _tests_of(unlisted "${BROKEN}" "" CTEST -C Debug)
    _expect_one(unlisted "vkm_fixture: suite lists its tests")
    if(NOT _command MATCHES "--list ended 2: .*Two tests are called")
        string(APPEND _problems "  unlisted: its one ctest does not say what --list said: ${_command}\n")
    endif()
    # Through an emulator that runs nothing, the binary lists no test.
    _tests_of(empty "${FIXTURE}" "" EMULATOR "${CMAKE_COMMAND}" -E true CTEST -C Debug)
    _expect_one(empty "vkm_fixture: suite lists its tests")
    if(NOT _command MATCHES "--list ended 0, naming no test")
        string(APPEND _problems "  empty: its one ctest does not say the list named no test: ${_command}\n")
    endif()
    # Through an emulator that says more than discovery keeps, its last words.
    set(_says_much "${CMAKE_CURRENT_LIST_DIR}/fixture/discovery/says_much.cmake")
    _tests_of(much "${FIXTURE}" "" EMULATOR "${CMAKE_COMMAND}" -P "${_says_much}" CTEST -C Debug)
    _expect_one(much "vkm_fixture: suite lists its tests")
    if(NOT _command MATCHES "--list ended 1: [.][.][.]x+[^x]+the last words"
            OR _command MATCHES "the first words")
        string(APPEND _problems "  much: its one ctest does not end as --list said: ${_command}\n")
    endif()
elseif(CASE STREQUAL "emulated")
    # Through an emulator that runs the binary with a variable set, each test runs through it; through one that fails, the list does not read.
    set(_setting "${CMAKE_COMMAND}" -E env VKM_TEST_EMULATED=1 ${_emulator})
    _tests_of(setting "${FIXTURE}" "" EMULATOR ${_setting} CTEST -C Debug)
    _expect_listed(setting "" "${_beside}" ${_setting})
    _tests_of(failing "${FIXTURE}" "" EMULATOR "${CMAKE_COMMAND}" -E false CTEST -C Debug)
    _expect_one(failing "vkm_fixture: suite lists its tests")
elseif(CASE STREQUAL "multi_config")
    _tests_of(debug "${FIXTURE}" "" GENERATOR "Ninja Multi-Config" CTEST -C Debug)
    _expect_listed(debug "" "${_beside}")
    _tests_of(no_type "${FIXTURE}" "" GENERATOR "Ninja Multi-Config")
    _expect_one(no_type "vkm_fixture: ctest -C names a build type suite has")
else()
    message(FATAL_ERROR "No case called '${CASE}'")
endif()

if(_problems)
    message(FATAL_ERROR "Discovery is not as documented:\n${_problems}")
endif()
file(REMOVE_RECURSE "${OUT}")
