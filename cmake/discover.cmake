# Defines vkm_discover_tests (docs/how-it-works.md, "vkm_discover_tests"). Its function writes the list that ctest reads, and that list includes this file again, with the binary in VKM_TEST_EXE. The second half then asks the binary for its tests.
# A binary that cannot answer, or names no test, becomes one failing test. It is named for the target too, because one suite may have two binaries.

if(NOT DEFINED VKM_TEST_EXE)
    # A multi-config generator has a list for each build type. Its name is in lower case, because ctest -C takes a build type in any case. When -C names no such type, the file that ctest includes adds one failing test.
    function(vkm_discover_tests target suite)
        cmake_parse_arguments(PARSE_ARGV 2 _arg "" "TIMEOUT;WORKING_DIRECTORY" "LABELS")
        if(_arg_UNPARSED_ARGUMENTS)
            message(FATAL_ERROR "vkm_discover_tests(${target} ${suite}) takes LABELS, TIMEOUT and WORKING_DIRECTORY, not: ${_arg_UNPARSED_ARGUMENTS}")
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
            "set(VKM_TEST_TIMEOUT [==[${_arg_TIMEOUT}]==])\n"
            "set(VKM_TEST_DIR [==[${_arg_WORKING_DIRECTORY}]==])\n"
            "set(VKM_TEST_SAID [==[${_list}.txt]==])\n"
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
    # A suite that did not build is not a suite that passed, so it is listed as a failure.
    set(_vkm_built "${VKM_TEST_SUITE}: ${VKM_TEST_TARGET} is built")
    add_test("${_vkm_built}" "${VKM_TEST_CMAKE}" -E echo "${VKM_TEST_EXE} is not built")
    set_tests_properties("${_vkm_built}" PROPERTIES WILL_FAIL ON LABELS "${_vkm_labels}")
    return()
endif()

# The suite's TIMEOUT limits the listing too. Without one the listing has no limit, because ctest's --timeout does not reach it.
set(_vkm_limit "")
if(VKM_TEST_TIMEOUT)
    set(_vkm_limit TIMEOUT ${VKM_TEST_TIMEOUT})
endif()
execute_process(
    COMMAND ${VKM_TEST_EMULATOR} "${VKM_TEST_EXE}" --list
    OUTPUT_VARIABLE _vkm_tests
    ERROR_VARIABLE  _vkm_errors
    RESULT_VARIABLE _vkm_status
    ${_vkm_limit}
)
# A binary gives a list with no test when the linker left its tests out.
string(STRIP "${_vkm_tests}" _vkm_listed)
# Compared as text, because EQUAL reads "0, ..." as 0.
if(_vkm_status STREQUAL "0" AND _vkm_listed STREQUAL "")
    set(_vkm_status "0, naming no test")
endif()
if(NOT _vkm_status STREQUAL "0")
    # A file, because a command line has a limit and reads some characters as its own.
    file(WRITE "${VKM_TEST_SAID}" "--list ended ${_vkm_status}:\n${_vkm_tests}${_vkm_errors}")
    set(_vkm_lists "${VKM_TEST_SUITE}: ${VKM_TEST_TARGET} lists its tests")
    add_test("${_vkm_lists}" "${VKM_TEST_CMAKE}" -E cat "${VKM_TEST_SAID}")
    set_tests_properties("${_vkm_lists}" PROPERTIES WILL_FAIL ON LABELS "${_vkm_labels}")
    return()
endif()

# In the binary's folder by default, so a relative path in a test means the same file, whatever folder adds the test.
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
        WORKING_DIRECTORY "${_vkm_folder}"
    )
    if(VKM_TEST_TIMEOUT)
        set_tests_properties("${_vkm_test}" PROPERTIES TIMEOUT ${VKM_TEST_TIMEOUT})
    endif()
endforeach()
