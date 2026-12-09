# vkm_discover_tests (README.md, "A suite"), in two halves. Included, this file defines the function, which writes the list ctest reads. When ctest runs, that list includes this file again, with VKM_TEST_EXE the binary and the rest of the call beside it, to ask the binary for its tests and add each as a ctest of its own, the binary run through the target's CROSSCOMPILING_EMULATOR where it has one, as a cross build's does. A binary that cannot answer, or names no test, stands as one failing test named for the suite and the target, as one suite may have two binaries.

if(NOT DEFINED VKM_TEST_EXE)
    # A multi-config generator builds the binary once per build type, so each gets a list of its own, named in lower case as ctest -C matches a build type in any case, and the file ctest includes reads the one -C names, or fails one test when -C names none of them, so the run goes on. A single-config generator's one list is that file itself.
    function(vkm_discover_tests target suite)
        cmake_parse_arguments(PARSE_ARGV 2 _arg "" "WORKING_DIRECTORY" "LABELS")
        if(_arg_UNPARSED_ARGUMENTS)
            message(FATAL_ERROR "vkm_discover_tests(${target} ${suite}) takes LABELS and WORKING_DIRECTORY, not: ${_arg_UNPARSED_ARGUMENTS}")
        endif()
        set(_labels ${suite} ${_arg_LABELS})
        set(_include ${CMAKE_CURRENT_BINARY_DIR}/${target}.cmake)
        set(_list ${_include})
        get_property(_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
        if(_multi_config)
            set(_list ${CMAKE_CURRENT_BINARY_DIR}/${target}-$<LOWER_CASE:$<CONFIG>>.cmake)
            string(REPLACE ";" ", " _types "${CMAKE_CONFIGURATION_TYPES}")
            file(WRITE ${_include}
                "string(TOLOWER \"\${CTEST_CONFIGURATION_TYPE}\" _vkm_config)\n"
                "set(_vkm_list [==[${CMAKE_CURRENT_BINARY_DIR}/${target}-]==])\n"
                "string(APPEND _vkm_list \"\${_vkm_config}.cmake\")\n"
                "if(_vkm_config STREQUAL \"\" OR NOT EXISTS \"\${_vkm_list}\")\n"
                "    set(_vkm_named [==[${suite}: ctest -C names a build type ${target} has]==])\n"
                "    set(_vkm_why [==[run ctest -C, one of ${_types}]==])\n"
                "    add_test(\"\${_vkm_named}\" [==[${CMAKE_COMMAND}]==] -E echo \"\${_vkm_why}\")\n"
                "    set_tests_properties(\"\${_vkm_named}\" PROPERTIES\n"
                "        WILL_FAIL ON LABELS [==[${_labels}]==])\n"
                "    return()\n"
                "endif()\n"
                "include(\"\${_vkm_list}\")\n"
            )
        endif()
        string(CONCAT _content
            "set(VKM_TEST_EXE [==[$<TARGET_FILE:${target}>]==])\n"
            "set(VKM_TEST_EMULATOR [==[$<TARGET_PROPERTY:${target},CROSSCOMPILING_EMULATOR>]==])\n"
            "set(VKM_TEST_TARGET [==[${target}]==])\n"
            "set(VKM_TEST_SUITE [==[${suite}]==])\n"
            "set(VKM_TEST_LABELS [==[${_arg_LABELS}]==])\n"
            "set(VKM_TEST_DIR [==[${_arg_WORKING_DIRECTORY}]==])\n"
            "set(VKM_TEST_CMAKE [==[${CMAKE_COMMAND}]==])\n"
            "include([==[${CMAKE_CURRENT_FUNCTION_LIST_FILE}]==])\n"
        )
        file(GENERATE OUTPUT ${_list} CONTENT "${_content}")
        set_property(DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES ${_include})
    endfunction()
    return()
endif()

set(_vkm_labels ${VKM_TEST_SUITE} ${VKM_TEST_LABELS})

if(NOT EXISTS "${VKM_TEST_EXE}")
    # Listed as a failure, not dropped: a suite that did not build is not a suite that passed.
    set(_vkm_built "${VKM_TEST_SUITE}: ${VKM_TEST_TARGET} is built")
    add_test("${_vkm_built}" "${VKM_TEST_CMAKE}" -E echo "${VKM_TEST_EXE} is not built")
    set_tests_properties("${_vkm_built}" PROPERTIES WILL_FAIL ON LABELS "${_vkm_labels}")
    return()
endif()

# A listing prints names and ends: one still running after a minute, far past even an emulator's first start, is hung.
execute_process(
    COMMAND ${VKM_TEST_EMULATOR} "${VKM_TEST_EXE}" --list
    OUTPUT_VARIABLE _vkm_tests
    ERROR_VARIABLE  _vkm_errors
    RESULT_VARIABLE _vkm_status
    TIMEOUT 60
)
# A list that names no test is a suite that runs nothing, as a binary whose tests the linker left out lists none.
string(STRIP "${_vkm_tests}" _vkm_listed)
# Compared as text, as EQUAL reads "0, ..." as 0.
if(_vkm_status STREQUAL "0" AND _vkm_listed STREQUAL "")
    set(_vkm_status "0, naming no test")
endif()
if(NOT _vkm_status STREQUAL "0")
    # What --list said when discovery ran it, as a list that failed once is a suite that did not run: its last bytes, which a command line holds on Windows too, and where its errors are.
    set(_vkm_kept 4000)
    set(_vkm_said "${_vkm_tests}${_vkm_errors}")
    string(LENGTH "${_vkm_said}" _vkm_length)
    if(_vkm_length GREATER _vkm_kept)
        math(EXPR _vkm_from "${_vkm_length} - ${_vkm_kept}")
        string(SUBSTRING "${_vkm_said}" ${_vkm_from} -1 _vkm_said)
        set(_vkm_said "...${_vkm_said}")
    endif()
    set(_vkm_lists "${VKM_TEST_SUITE}: ${VKM_TEST_TARGET} lists its tests")
    add_test("${_vkm_lists}" "${VKM_TEST_CMAKE}" -E echo "--list ended ${_vkm_status}: ${_vkm_said}")
    set_tests_properties("${_vkm_lists}" PROPERTIES WILL_FAIL ON LABELS "${_vkm_labels}")
    return()
endif()

# By default each test runs in the binary's folder, above its scratch, so a relative path a test uses resolves the same whatever folder the consumer's ctest adds it from.
set(_vkm_folder "${VKM_TEST_DIR}")
if(_vkm_folder STREQUAL "")
    get_filename_component(_vkm_folder "${VKM_TEST_EXE}" DIRECTORY)
endif()
string(REPLACE "\n" ";" _vkm_tests "${_vkm_tests}")
foreach(_vkm_test IN LISTS _vkm_tests)
    if(_vkm_test STREQUAL "")
        continue()
    endif()
    string(REGEX MATCH "^[^:]+" _vkm_area "${_vkm_test}")
    set(_vkm_test_labels ${_vkm_area} ${_vkm_labels})
    list(REMOVE_DUPLICATES _vkm_test_labels)
    add_test("${_vkm_test}" ${VKM_TEST_EMULATOR} "${VKM_TEST_EXE}" "${_vkm_test}")
    set_tests_properties("${_vkm_test}" PROPERTIES
        LABELS            "${_vkm_test_labels}"
        SKIP_RETURN_CODE  77
        TIMEOUT           300
        WORKING_DIRECTORY "${_vkm_folder}"
    )
endforeach()
