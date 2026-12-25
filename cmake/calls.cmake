# Defines vkm_test_calls (docs/how-it-works.md, "vkm_test_calls"). The CTest that its function adds runs this file again with cmake -P, which then reads the library's objects through nm.

if(NOT CMAKE_SCRIPT_MODE_FILE)
    function(vkm_test_calls name library symbol)
        cmake_parse_arguments(PARSE_ARGV 3 _arg "" "CALLED" "")
        if(_arg_UNPARSED_ARGUMENTS OR NOT DEFINED _arg_CALLED)
            message(FATAL_ERROR "vkm_test_calls(\"${name}\" ${library} \"${symbol}\") takes CALLED <bool>")
        endif()
        # The objects and not the library: a linked library's own calls are no longer undefined, and a Windows DLL lists no undefined symbol at all.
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

cmake_minimum_required(VERSION 3.28)

# OBJECTS is joined by '|'. An object calls the symbol when one of its undefined symbols matches the regular expression SYMBOL.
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
    # Each line is a symbol's type, U or w, and then its name. Only the name is matched, so the expression may anchor it.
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
