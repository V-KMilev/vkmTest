# The suite of vkm_test itself:
#   - vkm_test_tests checks what a test can see from inside.
#   - The fixture suites show what the harness does with a test that fails, skips or throws.
#   - The fixture libraries show what the consumer, calls and includes checks say.

file(GLOB _vkm_test_test_sources CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
add_executable(vkm_test_tests ${_vkm_test_test_sources})
target_link_libraries(vkm_test_tests PRIVATE ${PROJECT_NAME})
target_compile_definitions(vkm_test_tests PRIVATE VKM_TEST_SUITE="vkm_test")
vkm_discover_tests(vkm_test_tests vkm_test)

# No CTest runs these as they are. The runner refuses vkm_test_fixture_broken. Two have a suite's name that a folder must change (Odd Suite) or cannot hold (..).
add_executable(vkm_test_fixture
    ${CMAKE_CURRENT_SOURCE_DIR}/fixture/areas.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/fixture/ends.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/fixture/hooks.cpp
)
add_executable(vkm_test_fixture_broken ${CMAKE_CURRENT_SOURCE_DIR}/fixture/broken.cpp)
add_executable(vkm_test_fixture_odd ${CMAKE_CURRENT_SOURCE_DIR}/fixture/ends.cpp)
target_compile_definitions(vkm_test_fixture_odd PRIVATE "VKM_TEST_SUITE=\"Odd Suite\"")
add_executable(vkm_test_fixture_dots ${CMAKE_CURRENT_SOURCE_DIR}/fixture/areas.cpp)
target_compile_definitions(vkm_test_fixture_dots PRIVATE VKM_TEST_SUITE="..")
add_executable(vkm_test_fixture_fast ${CMAKE_CURRENT_SOURCE_DIR}/fixture/fast_math.cpp)
target_compile_options(vkm_test_fixture_fast PRIVATE -ffast-math)
# Linked with it too: GCC and Clang then also have the processor take a subnormal number for 0.
target_link_options(vkm_test_fixture_fast PRIVATE -ffast-math)
set(_vkm_test_fixture_suites
    vkm_test_fixture
    vkm_test_fixture_broken
    vkm_test_fixture_odd
    vkm_test_fixture_dots
    vkm_test_fixture_fast
)

# vkm_fixture has the shape that the checks ask for. vkm_careless fails each check, and vkm_vague does not say which target is missing.
add_library(vkm_fixture_needed INTERFACE)
add_library(vkm_fixture::needed ALIAS vkm_fixture_needed)
add_subdirectory(fixture/library)
add_subdirectory(fixture/careless)
add_subdirectory(fixture/vague)

foreach(_target vkm_test_tests ${_vkm_test_fixture_suites} vkm_fixture vkm_careless)
    target_compile_options(${_target} PRIVATE ${_vkm_test_warnings})
endforeach()
foreach(_target ${_vkm_test_fixture_suites})
    target_link_libraries(${_target} PRIVATE ${PROJECT_NAME})
endforeach()

# Adds the CTest "vkm_test: <promise>", in which run.cmake runs a fixture binary. Each keyword of the call becomes a -D<keyword> of run.cmake, with a list joined by '|'.
function(_vkm_test_run promise)
    cmake_parse_arguments(PARSE_ARGV 1 _arg
        ""
        "BINARY;TEST;STATUS;KEPT;PLANTED;REMOVED;FROM"
        "SAYS;NOT_SAYS;ENVIRONMENT"
    )
    string(REPLACE ";" "|" _says "${_arg_SAYS}")
    string(REPLACE ";" "|" _not_says "${_arg_NOT_SAYS}")
    string(REPLACE ";" "|" _environment "${_arg_ENVIRONMENT}")
    add_test(NAME "vkm_test: ${promise}"
        COMMAND ${CMAKE_COMMAND} "-DBINARY=$<TARGET_FILE:${_arg_BINARY}>" "-DTEST=${_arg_TEST}"
            -DSTATUS=${_arg_STATUS} "-DSAYS=${_says}" "-DNOT_SAYS=${_not_says}" "-DKEPT=${_arg_KEPT}"
            "-DPLANTED=${_arg_PLANTED}" "-DREMOVED=${_arg_REMOVED}" "-DENVIRONMENT=${_environment}" "-DFROM=${_arg_FROM}"
            "-DEMULATOR=$<JOIN:$<TARGET_PROPERTY:${_arg_BINARY},CROSSCOMPILING_EMULATOR>,|>" -P ${CMAKE_CURRENT_SOURCE_DIR}/run.cmake
    )
    set_tests_properties("vkm_test: ${promise}" PROPERTIES LABELS vkm_test)
endfunction()

set(_vkm_test_folders $<TARGET_FILE_DIR:vkm_test_fixture>/test_scratch/fixture)

_vkm_test_run("a CHECK that fails prints what it saw, and the checks after it still run"
    BINARY vkm_test_fixture TEST "fixture: a CHECK that fails, then others" STATUS 1
    SAYS "CHECK(one == two) with 1 == 2" "CHECK(DOUBLED(two) < one) with 4 < 1" "CHECK(ready) with false" "FAILED"
)
_vkm_test_run("CHECK_NEAR fails when two numbers or one part of two vectors are too far apart"
    BINARY vkm_test_fixture TEST "fixture: a CHECK_NEAR beyond its tolerance" STATUS 1
    SAYS "CHECK_NEAR(1.0f, 1.5f, 0.1f) with 1 and 1.5, 0.5 apart, more than 0.100000001"
        "CHECK_NEAR(here, there, 0.1f) with (0, 0) and (0, 2), 2 apart"
        "FAILED"
)
_vkm_test_run("a failed check shows a control byte or DEL by its hex code and stays on one line"
    BINARY vkm_test_fixture TEST "fixture: a CHECK on text that holds control bytes" STATUS 1
    SAYS "CHECK(one == two) with \"ab\\x00cd\\x09\\x7f\" == \"ab\\x00ce\\x09\\x7f\"" "FAILED"
)
_vkm_test_run("CHECK_NEAR fails on a NaN, also in one part of a vector"
    BINARY vkm_test_fixture TEST "fixture: a CHECK_NEAR on a value with a NaN part" STATUS 1
    SAYS "CHECK_NEAR(withNaN, zero, 1.0f) with (0, " "apart, more than 1" "CHECK_NEAR(nan, 0.0f, 1.0f) with " "FAILED"
)
_vkm_test_run("CHECK_NEAR fails on a NaN in a suite built with -ffast-math too"
    BINARY vkm_test_fixture_fast TEST "fixture: a CHECK_NEAR with a NaN in it, under -ffast-math" STATUS 1
    SAYS "CHECK_NEAR(nan, one, 1.0f) with " "CHECK_NEAR(one, wide, 1.0f) with " "CHECK_NEAR(nan, nan, 1.0f) with "
        "CHECK_NEAR(1, nan, 1.0f) with " "CHECK_NEAR(withNaN, zero, 1.0f) with " "CHECK_NEAR(one, one, nan) with " "FAILED"
)
_vkm_test_run("with -ffast-math, every comparison with a NaN but != still fails"
    BINARY vkm_test_fixture_fast TEST "fixture: a CHECK with a NaN in it, under -ffast-math" STATUS 1
    SAYS "CHECK(nan == nan) with " "CHECK(nan == one) with " "CHECK(nan < one) with " "CHECK(nan <= one) with "
        "CHECK(nan > one) with " "CHECK(nan >= one) with " "CHECK(one == wide) with " "CHECK(nan == 1) with "
        "REQUIRE(nan == nan) with " "FAILED"
    NOT_SAYS "!="
)
_vkm_test_run("with -ffast-math, an infinity is still near only itself and above a number"
    BINARY vkm_test_fixture_fast TEST "fixture: a CHECK_NEAR on an infinity, under -ffast-math" STATUS 1
    SAYS "CHECK_NEAR(infinity, 1.0f, 1.0f) with inf and 1, inf apart, more than 1" "FAILED"
    NOT_SAYS "CHECK_NEAR(infinity, infinity" "CHECK(infinity"
)
_vkm_test_run("with -ffast-math, a subnormal number is still above zero and printed as it is"
    BINARY vkm_test_fixture_fast TEST "fixture: a CHECK on a subnormal number, under -ffast-math" STATUS 1
    SAYS "CHECK(subnormal == zero) with 1.40129846e-45 == 0" "FAILED"
    NOT_SAYS "CHECK(subnormal > zero)"
)
_vkm_test_run("a failed REQUIRE stops the test, and tearDown still runs"
    BINARY vkm_test_fixture TEST "fixture: a REQUIRE that fails" STATUS 1
    SAYS "REQUIRE(one == two) with 1 == 2" "torn down fixture: a REQUIRE that fails" "FAILED"
    NOT_SAYS "after the REQUIRE" "stopped, with nothing failed"
)
_vkm_test_run("WAIT_FOR says what it waits for, looks again until it holds and goes on"
    BINARY vkm_test_fixture TEST "fixture: a test that waits for what comes at the third look" STATUS 0
    SAYS "look 1" "ends.cpp:" ": waits for thirdLook()" "look 2" "look 3" "after the wait" "ok"
    NOT_SAYS "look 4" "waits for 1 + 1"
)
_vkm_test_run("a test that skips exits with 77, says why and still runs tearDown"
    BINARY vkm_test_fixture TEST "fixture: a test that skips" STATUS 77
    SAYS "SKIPPED: no device here" "torn down fixture: a test that skips" NOT_SAYS "FAILED"
)
_vkm_test_run("a skip in setUp ends the test before its body"
    BINARY vkm_test_fixture TEST "fixture: a test whose setUp skips" STATUS 77
    SAYS "SKIPPED: skipped in setUp" "torn down fixture: a test whose setUp skips"
    NOT_SAYS "in the body" "FAILED"
)
_vkm_test_run("missingDevice() skips the test when its variable is not set"
    BINARY vkm_test_fixture TEST "fixture: a test whose device is missing" STATUS 77
    SAYS "SKIPPED: no fixture device here" NOT_SAYS "FAILED"
)
_vkm_test_run("missingDevice() skips the test when its variable is not 1"
    BINARY vkm_test_fixture TEST "fixture: a test whose device is missing" STATUS 77
    ENVIRONMENT VKM_FIXTURE_DEVICE_REQUIRED=0
    SAYS "SKIPPED: no fixture device here" NOT_SAYS "FAILED"
)
_vkm_test_run("missingDevice() fails the test when its variable is 1"
    BINARY vkm_test_fixture TEST "fixture: a test whose device is missing" STATUS 1
    ENVIRONMENT VKM_FIXTURE_DEVICE_REQUIRED=1
    SAYS "test: VKM_FIXTURE_DEVICE_REQUIRED=1, and no fixture device here" "FAILED"
)
# These three run the same fixture test, which empties its folder as it starts, so they take turns.
set_tests_properties(
    "vkm_test: missingDevice() skips the test when its variable is not set"
    "vkm_test: missingDevice() skips the test when its variable is not 1"
    "vkm_test: missingDevice() fails the test when its variable is 1"
    PROPERTIES RESOURCE_LOCK fixture_missing_device
)
_vkm_test_run("a check that failed before a skip still fails the test"
    BINARY vkm_test_fixture TEST "fixture: a test that fails a check, then skips" STATUS 1
    SAYS "CHECK(1 + 1 == 3) with 2 == 3" "SKIPPED: no device here" "FAILED"
)
_vkm_test_run("a test that throws an exception fails with its text, and tearDown still runs"
    BINARY vkm_test_fixture TEST "fixture: a test that throws" STATUS 1
    SAYS "test: threw past the end" "torn down fixture: a test that throws" "FAILED"
)
_vkm_test_run("a test that throws something that is no exception fails, and tearDown still runs"
    BINARY vkm_test_fixture TEST "fixture: a test that throws what is no exception" STATUS 1
    SAYS "test: threw what is no std::exception" "torn down fixture: a test that throws what is no exception" "FAILED"
)
_vkm_test_run("a Stop without a failed check before it fails the test and says so"
    BINARY vkm_test_fixture TEST "fixture: a test that stops with nothing failed" STATUS 1
    SAYS "test: stopped, with nothing failed to say why" "FAILED"
)
_vkm_test_run("a test that ends the process itself fails, even when it exits with 0"
    BINARY vkm_test_fixture TEST "fixture: a test that ends the process itself" STATUS 1
    SAYS "The test ended the process before it finished." "FAILED"
)
_vkm_test_run("a test that ends the process with a skip's exit code fails and is not skipped"
    BINARY vkm_test_fixture TEST "fixture: a test that ends the process with a skip's exit code" STATUS 1
    SAYS "The test ended the process before it finished." "FAILED"
)
_vkm_test_run("countInLog() without a text to count fails the test and says so"
    BINARY vkm_test_fixture TEST "fixture: a test that counts no text in its log" STATUS 1
    SAYS "test: countInLog was given no text to count" "after the count" "FAILED"
)
_vkm_test_run("a tearDown that ends the process fails the test"
    BINARY vkm_test_fixture TEST "fixture: a test whose tearDown ends the process" STATUS 1
    SAYS "torn down fixture: a test whose tearDown ends the process"
        "The test ended the process before it finished." "FAILED"
)
_vkm_test_run("a REQUIRE that fails in tearDown fails the test"
    BINARY vkm_test_fixture TEST "fixture: a test whose tearDown fails a REQUIRE" STATUS 1
    SAYS "in the body" "REQUIRE(1 + 1 == 3) with 2 == 3" "FAILED" NOT_SAYS "stopped, with nothing failed"
)
_vkm_test_run("an exception in tearDown is printed beside the checks that failed in the body"
    BINARY vkm_test_fixture TEST "fixture: a test that fails a check, and whose tearDown throws" STATUS 1
    SAYS "CHECK(1 + 1 == 3) with 2 == 3" "test: threw past the end of tearDown" "FAILED"
)
_vkm_test_run("a skip in tearDown skips a test that passed"
    BINARY vkm_test_fixture TEST "fixture: a test whose tearDown skips" STATUS 77
    SAYS "in the body" "SKIPPED: skipped in tearDown" NOT_SAYS "FAILED"
)
_vkm_test_run("a skip in tearDown does not hide a failure of the body"
    BINARY vkm_test_fixture TEST "fixture: a test that throws, and whose tearDown skips" STATUS 1
    SAYS "test: threw past the end" "SKIPPED: skipped in tearDown" "FAILED"
)
_vkm_test_run("writeText() fails the test and names the file when it cannot write it"
    BINARY vkm_test_fixture TEST "fixture: a test whose file cannot be written" STATUS 1
    SAYS "writeText cannot write " "under.txt" "after the write" "FAILED"
)
_vkm_test_run("setUp runs before a test's body and tearDown after it, and both are given the test"
    BINARY vkm_test_fixture TEST "fixture: a test that passes" STATUS 0
    SAYS "set up fixture: a test that passes" "in the body" "torn down fixture: a test that passes" "ok"
)
_vkm_test_run("a test can read its log when the suite has no flushLog hook"
    BINARY vkm_test_fixture TEST "fixture: a test that reads its log, which no hook flushes" STATUS 0
    SAYS "ok" NOT_SAYS "logText"
)
_vkm_test_run("a test that passes exits with 0 and leaves no folder behind"
    BINARY vkm_test_fixture TEST "fixture: a test that passes, writing in its folder" STATUS 0
    REMOVED ${_vkm_test_folders}/a_test_that_passes_writing_in_its_folder
)
_vkm_test_run("a test starts with an empty folder, whatever an earlier run left there"
    BINARY vkm_test_fixture TEST "fixture: a test whose folder an earlier run left a file in" STATUS 0
    PLANTED ${_vkm_test_folders}/a_test_whose_folder_an_earlier_run_left_a_file_in/earlier.txt
)
_vkm_test_run("a test's folder is beside its binary, whatever folder it runs from"
    BINARY vkm_test_fixture TEST "fixture: a test run from another folder, writing in its own" STATUS 1
    FROM ${CMAKE_CURRENT_BINARY_DIR}/elsewhere
    KEPT ${_vkm_test_folders}/a_test_run_from_another_folder_writing_in_its_own/kept.txt
)
_vkm_test_run("a test that fails keeps its folder and the files in it"
    BINARY vkm_test_fixture TEST "fixture: a test that fails, writing in its folder" STATUS 1
    KEPT ${_vkm_test_folders}/a_test_that_fails_writing_in_its_folder/kept.txt
)
_vkm_test_run("a test's area becomes a folder name in the same way as the test's own name"
    BINARY vkm_test_fixture_odd TEST "Odd Suite: a test that fails, writing in its folder" STATUS 1
    KEPT $<TARGET_FILE_DIR:vkm_test_fixture_odd>/test_scratch/odd_suite/a_test_that_fails_writing_in_its_folder/kept.txt
)
_vkm_test_run("a test named like a Windows device gets a folder with a '_' after the name"
    BINARY vkm_test_fixture TEST "fixture: Aux" STATUS 1
    KEPT ${_vkm_test_folders}/aux_/kept.txt
)
_vkm_test_run("a test named like a Windows port gets a folder with a '_' after the name"
    BINARY vkm_test_fixture TEST "fixture: COM7" STATUS 1
    KEPT ${_vkm_test_folders}/com7_/kept.txt
)
_vkm_test_run("a suite whose area cannot name a folder does not run and says why"
    BINARY vkm_test_fixture_dots TEST --list STATUS 2
    SAYS "'..: a test in a folder below its area' has no ASCII letter or digit, in its area or its name, to name its folder."
)
_vkm_test_run("a run named in VKM_TEST_AGAIN gets a folder of its own beside the test's"
    BINARY vkm_test_fixture TEST "fixture: a test run again, writing in its folder" STATUS 1
    ENVIRONMENT VKM_TEST_AGAIN=../../fresh
    KEPT ${_vkm_test_folders}/a_test_run_again_writing_in_its_folder-fresh/kept.txt
)
_vkm_test_run("a test's area is the folder under the last tests/ in its file's path"
    BINARY vkm_test_fixture TEST --list STATUS 0
    SAYS "net: a test under two tests folders, in the last one's area" "physics: a test whose path takes backslashes"
        "render: a test in a folder below its area"
)
_vkm_test_run("an unknown test name is refused, and the message says how to list the names"
    BINARY vkm_test_fixture TEST "fixture: no such test" STATUS 2
    SAYS "No test called 'fixture: no such test'; --list names them."
)
_vkm_test_run("a suite that is not sound does not run, and it names each fault"
    BINARY vkm_test_fixture_broken TEST --list STATUS 2
    SAYS "Two tests are called 'fixture: a name two tests have'."
        "'fixture: a name like another as far as a folder's name keeps it, which is eighty characters: one' and 'fixture: a name like another as far as a folder's name keeps it, which is eighty characters: two' would share a folder, fixture/a_name_like_another_as_far_as_a_folder_s_name_keeps_it_which_is_eighty_character,"
        "'fixture: a name in one case' and 'fixture: A name in one case' would share a folder, fixture/a_name_in_one_case,"
        "'fixture: - -' has no ASCII letter or digit, in its area or its name, to name its folder."
        "'a test in no folder under tests/' in /nowhere/broken.cpp has no area"
        "'a test right in tests/, under another tests/' in /home/tests/game/tests/misplaced.cpp has no area"
        "in the list discovery reads: 'semi"
        "in the list discovery reads: 'square"
        "The suite sets its hooks 2 times"
)

# Adds the CTests "vkm_test: <compiles>" and "vkm_test: <fails>", which compile the fixture <file> as it is written, and with -D<define>.
function(_vkm_test_compile file define compiles fails)
    set(_compile ${CMAKE_CXX_COMPILER} -std=c++17 -fsyntax-only -I ${PROJECT_SOURCE_DIR})
    add_test(NAME "vkm_test: ${compiles}" COMMAND ${_compile} ${CMAKE_CURRENT_SOURCE_DIR}/fixture/${file})
    add_test(NAME "vkm_test: ${fails}" COMMAND ${_compile} -D${define} ${CMAKE_CURRENT_SOURCE_DIR}/fixture/${file})
    set_tests_properties("vkm_test: ${compiles}" "vkm_test: ${fails}" PROPERTIES LABELS vkm_test)
    set_tests_properties("vkm_test: ${fails}" PROPERTIES WILL_FAIL TRUE)
endfunction()

# A suite that opens a log and names only setUp would not say what writes the log out.
_vkm_test_compile(named_hooks.cpp VKM_TEST_SETUP_ALONE
    "a suite's Hooks with all three functions compiles"
    "a suite's Hooks with setUp alone does not compile"
)
# A name that splits the list that discovery reads would hide the suite's whole list from ctest.
_vkm_test_compile(test_names.cpp VKM_TEST_SEMICOLON
    "a test whose name CTest can list compiles"
    "a test whose name holds a semicolon does not compile"
)

function(_vkm_test_discovery promise case)
    add_test(NAME "vkm_test: ${promise}"
        COMMAND ${CMAKE_COMMAND} -DCASE=${case} -DDISCOVER=${PROJECT_SOURCE_DIR}/cmake/discover.cmake
            -DFIXTURE=$<TARGET_FILE:vkm_test_fixture> -DBROKEN=$<TARGET_FILE:vkm_test_fixture_broken>
            -DOUT=${CMAKE_CURRENT_BINARY_DIR}/discovery/${case} "-DGENERATOR=${CMAKE_GENERATOR}"
            -DMAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}
            "-DEMULATOR=$<JOIN:$<TARGET_PROPERTY:vkm_test_fixture,CROSSCOMPILING_EMULATOR>,|>"
            -P ${CMAKE_CURRENT_SOURCE_DIR}/discovery.cmake
    )
    set_tests_properties("vkm_test: ${promise}" PROPERTIES LABELS vkm_test)
endfunction()

_vkm_test_discovery("each test of a binary becomes a CTest of the same name, with its labels and folder" named)
_vkm_test_discovery("a binary that is not built or lists no tests becomes one CTest that fails" failing)
_vkm_test_discovery("the tests are listed and run through the target's CROSSCOMPILING_EMULATOR" emulated)
# Ninja Multi-Config needs the build tool that a Ninja build already has.
if(CMAKE_GENERATOR MATCHES "^Ninja")
    _vkm_test_discovery("with a multi-config generator, ctest needs -C to find the tests and fails one CTest without it" multi_config)
endif()

# Each check must pass the library in the right shape, and fail the others.
vkm_test_consumer("vkm_test: the consumer check fails a library that configures without a target it requires" vkm_careless
    REQUIRES vkm_fixture::needed
)
vkm_test_consumer("vkm_test: the consumer check fails a library that does not name the target it is missing" vkm_vague
    REQUIRES vkm_fixture::needed
)
vkm_test_consumer("vkm_test: the consumer check passes a library that names the target it is missing, with the build's compiler and system whatever CXX says" vkm_fixture
    REQUIRES vkm_fixture::needed
)
# With VKM_FIXTURE_SYSTEM set, vkm_fixture stops when it is configured for another system than the build's.
set_tests_properties("vkm_test: the consumer check passes a library that names the target it is missing, with the build's compiler and system whatever CXX says"
    PROPERTIES ENVIRONMENT
        "CXX=${CMAKE_CURRENT_BINARY_DIR}/no_compiler;VKM_FIXTURE_SYSTEM=${CMAKE_SYSTEM_NAME}"
)
vkm_test_calls("vkm_test: the calls check passes a library that calls a symbol it must call" vkm_fixture
    "^Vkm::Log::assertFail[(][)]$" CALLED ON
)
vkm_test_calls("vkm_test: the calls check passes a library that does not call a symbol it must not call" vkm_fixture "Tracy"
    CALLED OFF
)
vkm_test_calls("vkm_test: the calls check does not take the definition of a symbol for a call" vkm_fixture "vkmFixtureHalf"
    CALLED OFF
)
vkm_test_calls("vkm_test: the calls check names the object that calls a symbol it must not call" vkm_careless
    "^Tracy" CALLED OFF
)
vkm_test_calls("vkm_test: the calls check fails a library that does not call a symbol it must call" vkm_fixture "Tracy"
    CALLED ON
)
vkm_test_includes("vkm_test: the includes check passes a library that includes only what it is allowed to" vkm_fixture
    ALLOW "needed/.*" "windows.h in system.h"
)
foreach(_promise
    "a public header that includes a private one"
    "an include that no rule allows, whatever its comment says"
    "an include that its rule allows only in another file"
    "an include or a file that a rule names only in part"
)
    vkm_test_includes("vkm_test: the includes check fails ${_promise}" vkm_careless ALLOW "windows.h in system.h")
endforeach()
vkm_test_includes("vkm_test: the includes check fails a library that has no folder of its name" vkm_fixture_needed)
# Each of these checks must stop with its own message, and that message is what makes its test pass.
set_tests_properties("vkm_test: the consumer check fails a library that configures without a target it requires"
    PROPERTIES PASS_REGULAR_EXPRESSION "without vkm_fixture::needed it configures"
)
set_tests_properties("vkm_test: the consumer check fails a library that does not name the target it is missing"
    PROPERTIES PASS_REGULAR_EXPRESSION "without vkm_fixture::needed it stops without naming it"
)
set_tests_properties("vkm_test: the calls check names the object that calls a symbol it must not call"
    PROPERTIES PASS_REGULAR_EXPRESSION "These objects of vkm_careless call '\\^Tracy', though none should:.*half.cpp"
)
set_tests_properties("vkm_test: the calls check fails a library that does not call a symbol it must call"
    PROPERTIES PASS_REGULAR_EXPRESSION "No object of vkm_fixture calls 'Tracy', though one should"
)
set_tests_properties("vkm_test: the includes check fails a public header that includes a private one"
    PROPERTIES PASS_REGULAR_EXPRESSION "half.h: #include \"vkm_careless/detail/inside.h\" \\(a public header, including a private one\\)"
)
set_tests_properties("vkm_test: the includes check fails an include that no rule allows, whatever its comment says"
    PROPERTIES PASS_REGULAR_EXPRESSION "inside.h: #include \"elsewhere/thing.h\"  // was #include <vector>\n"
)
set_tests_properties("vkm_test: the includes check fails an include that its rule allows only in another file"
    PROPERTIES PASS_REGULAR_EXPRESSION "inside.h: #include <windows.h> \\(only system.h may include it\\)"
)
set_tests_properties("vkm_test: the includes check fails an include or a file that a rule names only in part"
    PROPERTIES PASS_REGULAR_EXPRESSION
        "mysystem.h: #include <windows.h> \\(only system.h may include it\\)\n[^\n]*mysystem.h: #include <xwindows.h>\n"
)
set_tests_properties("vkm_test: the includes check fails a library that has no folder of its name"
    PROPERTIES PASS_REGULAR_EXPRESSION "vkm_fixture_needed/ holds no .h or .cpp file"
)

vkm_test_includes("vkm_test: every file includes only headers that it is allowed to" ${PROJECT_NAME}
    ALLOW "windows.h|sys/prctl.h|sys/resource.h|sys/wait.h|unistd.h in main.cpp" "malloc.h in allocations.cpp"
)
