# vkm_test_calls (README.md, "A suite"). Included, this file defines the function, which adds the check as the ctest it names; ctest runs this file again with -P, which reads the library's objects through nm.

if(NOT CMAKE_SCRIPT_MODE_FILE)
    function(vkm_test_calls name library symbol)
        cmake_parse_arguments(PARSE_ARGV 3 _arg "" "CALLED" "")
        if(_arg_UNPARSED_ARGUMENTS OR NOT DEFINED _arg_CALLED)
            message(FATAL_ERROR "vkm_test_calls(\"${name}\" ${library} \"${symbol}\") takes CALLED <bool>")
        endif()
        # Its objects, not the library they make: a linked library lists none of its own calls, and a Windows DLL none at all, as undefined.
        add_test(NAME ${name}
            COMMAND ${CMAKE_COMMAND} -DLIBRARY=${library} "-DOBJECTS=$<JOIN:$<TARGET_OBJECTS:${library}>,|>"
                -DNM=${CMAKE_NM} "-DSYMBOL=${symbol}" -DCALLED=${_arg_CALLED}
                -P ${CMAKE_CURRENT_FUNCTION_LIST_FILE}
        )
        string(REGEX MATCH "^[^:]+" _label "${name}")
        set_tests_properties(${name} PROPERTIES LABELS ${_label})
    endfunction()
    return()
endif()

# Run with -P, which sets no policies.
cmake_minimum_required(VERSION 3.28)

# The objects, of the |-joined OBJECTS, one of whose undefined symbols, as `<nm> -C -u` names it, matches the regular expression SYMBOL.
string(REPLACE "|" ";" _objects "${OBJECTS}")
set(_calling "")
foreach(_object IN LISTS _objects)
    execute_process(
        COMMAND "${NM}" -C -u "${_object}"
        OUTPUT_VARIABLE _undefined
        ERROR_VARIABLE  _errors
        RESULT_VARIABLE _status
    )
    if(NOT _status EQUAL 0)
        message(FATAL_ERROR
            "The toolchain's nm, '${NM}', cannot read ${_object}: it ended ${_status}, saying: ${_errors}"
        )
    endif()
    # A line a symbol: its type, U or w, then its name, which alone is matched, so the expression may anchor it.
    string(REPLACE "\n" ";" _names "${_undefined}")
    foreach(_name IN LISTS _names)
        if(_name MATCHES "^ *[A-Za-z] (.*)")
            set(_name "${CMAKE_MATCH_1}")
        endif()
        if(_name MATCHES "${SYMBOL}")
            list(APPEND _calling "${_object}")
            break()
        endif()
    endforeach()
endforeach()

if(CALLED AND NOT _calling)
    message(FATAL_ERROR "No object of ${LIBRARY} calls '${SYMBOL}', though one should")
elseif(NOT CALLED AND _calling)
    list(JOIN _calling "\n  " _calling)
    message(FATAL_ERROR "These objects of ${LIBRARY} call '${SYMBOL}', though none should:\n  ${_calling}")
endif()
