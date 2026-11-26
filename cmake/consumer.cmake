# vkm_test_consumer (README.md, "A suite"). Included, this file defines the function, which adds the check as the ctest it names; ctest runs this file again with -P, which adds the library to a project of its own (consumer/), once with every target it requires added first and once without each of them.

if(NOT CMAKE_SCRIPT_MODE_FILE)
    function(vkm_test_consumer name library)
        cmake_parse_arguments(PARSE_ARGV 2 _arg "" "" "REQUIRES")
        if(_arg_UNPARSED_ARGUMENTS)
            message(FATAL_ERROR "vkm_test_consumer(\"${name}\" ${library}) takes REQUIRES, not: ${_arg_UNPARSED_ARGUMENTS}")
        endif()
        get_target_property(_library_dir ${library} SOURCE_DIR)
        string(REPLACE ";" "|" _requires "${_arg_REQUIRES}")
        string(SHA1 _folder "${name}")
        string(SUBSTRING ${_folder} 0 8 _folder)
        # The build's own compilers and build tool, as a configure that names none takes what the environment and PATH give; its toolchain only where it crosses, as there the toolchain alone names the target: a native build's, read again, would look for the compilers with what only that build knows.
        set(_toolchain "")
        if(CMAKE_CROSSCOMPILING)
            set(_toolchain ${CMAKE_TOOLCHAIN_FILE})
        endif()
        add_test(NAME ${name}
            COMMAND ${CMAKE_COMMAND} -DLIBRARY_DIR=${_library_dir} -DREQUIRES=${_requires}
                -DOUT=${CMAKE_CURRENT_BINARY_DIR}/consumer/${_folder} -DGENERATOR=${CMAKE_GENERATOR}
                -DMAKE_PROGRAM=${CMAKE_MAKE_PROGRAM} -DCXX_COMPILER=${CMAKE_CXX_COMPILER}
                -DC_COMPILER=${CMAKE_C_COMPILER} -DTOOLCHAIN=${_toolchain}
                -P ${CMAKE_CURRENT_FUNCTION_LIST_FILE}
        )
        string(REGEX MATCH "^[^:]+" _label "${name}")
        set_tests_properties(${name} PROPERTIES LABELS ${_label})
    endfunction()
    return()
endif()

# Run with -P, which sets no policies.
cmake_minimum_required(VERSION 3.28)

string(REPLACE "|" ";" _requires "${REQUIRES}")
file(REMOVE_RECURSE "${OUT}")

set(_tools "-DCMAKE_MAKE_PROGRAM=${MAKE_PROGRAM}" "-DCMAKE_CXX_COMPILER=${CXX_COMPILER}")
if(C_COMPILER)
    list(APPEND _tools "-DCMAKE_C_COMPILER=${C_COMPILER}")
endif()
if(TOOLCHAIN)
    list(APPEND _tools "-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN}")
endif()

set(_problems "")
# Each case configures in a folder of its number, as a target's name may hold a ':', which no Windows folder can.
set(_case 0)
foreach(_missing "" ${_requires})
    set(_adds ${_requires})
    if(_missing)
        list(REMOVE_ITEM _adds ${_missing})
    endif()
    string(REPLACE ";" "|" _adds "${_adds}")

    execute_process(
        COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_CURRENT_LIST_DIR}/consumer" -B "${OUT}/${_case}" -G "${GENERATOR}" ${_tools}
                "-DVKM_LIBRARY_DIR=${LIBRARY_DIR}" "-DVKM_CONSUMER_ADDS=${_adds}"
        RESULT_VARIABLE _status
        OUTPUT_VARIABLE _output
        ERROR_VARIABLE  _output
    )
    math(EXPR _case "${_case} + 1")
    if(NOT _missing AND NOT _status EQUAL 0)
        string(REPLACE ";" ", " _all "${_requires}")
        string(APPEND _problems "  with ${_all} added first it does not configure:\n${_output}\n")
    elseif(_missing AND _status EQUAL 0)
        string(APPEND _problems "  without ${_missing} it configures\n")
    elseif(_missing AND NOT _output MATCHES "requires the target '${_missing}'")
        string(APPEND _problems "  without ${_missing} it stops without naming it:\n${_output}\n")
    endif()
endforeach()

if(_problems)
    message(FATAL_ERROR "As a consumer's subdirectory:\n${_problems}")
endif()
file(REMOVE_RECURSE "${OUT}")
