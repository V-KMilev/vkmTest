# vkm_test's own suite (README.md, "Tests"): the checks, the hooks and what every test has, as a test sees them (vkm_test_tests); what the harness makes of a test that fails, skips or throws, seen from outside by running the fixture suites one test at a time (run.cmake) and through ctest (discovery.cmake); and the consumer, calls and includes checks on the fixture libraries.

file(GLOB _vkm_test_test_sources CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
add_executable(vkm_test_tests ${_vkm_test_test_sources})
target_link_libraries(vkm_test_tests PRIVATE ${PROJECT_NAME})
target_compile_definitions(vkm_test_tests PRIVATE VKM_TEST_SUITE="vkm_test")
vkm_discover_tests(vkm_test_tests vkm_test)

# The fixture suites, which no ctest runs as they are: one whose tests end each way, in several areas, one the runner refuses, and two whose suite's name a folder must change or cannot hold.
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
set(_vkm_test_fixture_suites vkm_test_fixture vkm_test_fixture_broken vkm_test_fixture_odd vkm_test_fixture_dots)

# The fixture libraries: vkm_fixture requires vkm_fixture::needed, namespaced as glm::glm is, and keeps its private headers private; vkm_careless does neither, and calls Tracy; vkm_vague stops without it, naming nothing.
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

# "vkm_test: <promise>", a run of a fixture binary that run.cmake checks: each keyword of the call is its -D<keyword>, a list joined by '|', and the binary's CROSSCOMPILING_EMULATOR runs it where the build crosses.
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

_vkm_test_run("a failed CHECK fails the test, prints its expression as written and what it saw, a comparison's both sides, and the checks after it still run"
    BINARY vkm_test_fixture TEST "fixture: a CHECK that fails, then others" STATUS 1
    SAYS "CHECK(one == two) with 1 == 2" "CHECK(DOUBLED(two) < one) with 4 < 1" "CHECK(ready) with false" "FAILED"
)
_vkm_test_run("CHECK_NEAR fails a gap past its tolerance, on a scalar and on any part of an indexed value"
    BINARY vkm_test_fixture TEST "fixture: a CHECK_NEAR beyond its tolerance" STATUS 1
    SAYS "CHECK_NEAR(1.0f, 1.5f, 0.1f) with 1 and 1.5, 0.5 apart, more than 0.100000001"
        "CHECK_NEAR(here, there, 0.1f) with (0, 0) and (0, 2), 2 apart"
        "FAILED"
)
_vkm_test_run("a failed check shows a control byte of what it saw in hexadecimal, on its one line"
    BINARY vkm_test_fixture TEST "fixture: a CHECK on text that holds control bytes" STATUS 1
    SAYS "CHECK(one == two) with \"ab\\x00cd\" == \"ab\\x00ce\"" "FAILED"
)
_vkm_test_run("a NaN part fails CHECK_NEAR"
    BINARY vkm_test_fixture TEST "fixture: a CHECK_NEAR on a value with a NaN part" STATUS 1
    SAYS "CHECK_NEAR(withNaN, zero, 1.0f) with (0, " "apart, more than 1" "CHECK_NEAR(nan, 0.0f, 1.0f) with " "FAILED"
)
_vkm_test_run("a failed REQUIRE stops the test, and tearDown still runs"
    BINARY vkm_test_fixture TEST "fixture: a REQUIRE that fails" STATUS 1
    SAYS "REQUIRE(one == two) with 1 == 2" "torn down fixture: a REQUIRE that fails" "FAILED"
    NOT_SAYS "after the REQUIRE" "stopped, with nothing failed"
)
_vkm_test_run("a skip exits 77 and says why, and tearDown still runs"
    BINARY vkm_test_fixture TEST "fixture: a test that skips" STATUS 77
    SAYS "SKIPPED: no device here" "torn down fixture: a test that skips" NOT_SAYS "FAILED"
)
_vkm_test_run("a skip in setUp ends the test before its body, as one in the body does"
    BINARY vkm_test_fixture TEST "fixture: a test whose setUp skips" STATUS 77
    SAYS "SKIPPED: skipped in setUp" "torn down fixture: a test whose setUp skips"
    NOT_SAYS "in the body" "FAILED"
)
_vkm_test_run("a missing device skips the test, saying why, where its variable is unset"
    BINARY vkm_test_fixture TEST "fixture: a test whose device is missing" STATUS 77
    SAYS "SKIPPED: no fixture device here" NOT_SAYS "FAILED"
)
_vkm_test_run("a missing device skips the test, saying why, where its variable is anything but 1"
    BINARY vkm_test_fixture TEST "fixture: a test whose device is missing" STATUS 77
    ENVIRONMENT VKM_FIXTURE_DEVICE_REQUIRED=0
    SAYS "SKIPPED: no fixture device here" NOT_SAYS "FAILED"
)
_vkm_test_run("a missing device fails the test where its variable is 1, saying so"
    BINARY vkm_test_fixture TEST "fixture: a test whose device is missing" STATUS 1
    ENVIRONMENT VKM_FIXTURE_DEVICE_REQUIRED=1
    SAYS "test: VKM_FIXTURE_DEVICE_REQUIRED=1, and no fixture device here" "FAILED"
)
# The three run one fixture test, which empties its folder as it starts: they take turns.
set_tests_properties(
    "vkm_test: a missing device skips the test, saying why, where its variable is unset"
    "vkm_test: a missing device skips the test, saying why, where its variable is anything but 1"
    "vkm_test: a missing device fails the test where its variable is 1, saying so"
    PROPERTIES RESOURCE_LOCK fixture_missing_device
)
_vkm_test_run("a check that failed before a skip still fails the test"
    BINARY vkm_test_fixture TEST "fixture: a test that fails a check, then skips" STATUS 1
    SAYS "CHECK(1 + 1 == 3) with 2 == 3" "SKIPPED: no device here" "FAILED"
)
_vkm_test_run("a throw fails the test, saying what it threw, and tearDown still runs"
    BINARY vkm_test_fixture TEST "fixture: a test that throws" STATUS 1
    SAYS "test: threw past the end" "torn down fixture: a test that throws" "FAILED"
)
_vkm_test_run("a throw of what is no exception fails the test, and tearDown still runs"
    BINARY vkm_test_fixture TEST "fixture: a test that throws what is no exception" STATUS 1
    SAYS "test: threw what is no std::exception" "torn down fixture: a test that throws what is no exception" "FAILED"
)
_vkm_test_run("a Stop with nothing failed fails the test, saying so"
    BINARY vkm_test_fixture TEST "fixture: a test that stops with nothing failed" STATUS 1
    SAYS "test: stopped, with nothing failed to say why" "FAILED"
)
_vkm_test_run("a test that ends the process itself fails, whatever it exits with"
    BINARY vkm_test_fixture TEST "fixture: a test that ends the process itself" STATUS 1
    SAYS "The test ended the process before it finished." "FAILED"
)
_vkm_test_run("countInLog given no text fails the test, saying so, and the test goes on"
    BINARY vkm_test_fixture TEST "fixture: a test that counts no text in its log" STATUS 1
    SAYS "test: countInLog was given no text to count" "after the count" "FAILED"
)
_vkm_test_run("a tearDown that ends the process fails the test, as the test's own end would"
    BINARY vkm_test_fixture TEST "fixture: a test whose tearDown ends the process" STATUS 1
    SAYS "torn down fixture: a test whose tearDown ends the process"
        "The test ended the process before it finished." "FAILED"
)
_vkm_test_run("a file writeText cannot write fails the test, saying which"
    BINARY vkm_test_fixture TEST "fixture: a test whose file cannot be written" STATUS 1
    SAYS "writeText cannot write " "under.txt" "after the write" "FAILED"
)
_vkm_test_run("setUp runs before the body, given the test, and tearDown after it"
    BINARY vkm_test_fixture TEST "fixture: a test that passes" STATUS 0
    SAYS "set up fixture: a test that passes" "in the body" "torn down fixture: a test that passes" "ok"
)
_vkm_test_run("a test reads its log where the suite's hooks flush none, its check that holds saying nothing"
    BINARY vkm_test_fixture TEST "fixture: a test that reads its log, which no hook flushes" STATUS 0
    SAYS "ok" NOT_SAYS "logText"
)
_vkm_test_run("a pass exits 0 and leaves no folder behind"
    BINARY vkm_test_fixture TEST "fixture: a test that passes, writing in its folder" STATUS 0
    REMOVED ${_vkm_test_folders}/a_test_that_passes_writing_in_its_folder
)
_vkm_test_run("a test's folder is emptied before it runs, of what an earlier run left"
    BINARY vkm_test_fixture TEST "fixture: a test whose folder an earlier run left a file in" STATUS 0
    PLANTED ${_vkm_test_folders}/a_test_whose_folder_an_earlier_run_left_a_file_in/earlier.txt
)
_vkm_test_run("a test's folder is beside its binary, whatever folder it runs from"
    BINARY vkm_test_fixture TEST "fixture: a test run from another folder, writing in its own" STATUS 1
    FROM ${CMAKE_CURRENT_BINARY_DIR}/elsewhere
    KEPT ${_vkm_test_folders}/a_test_run_from_another_folder_writing_in_its_own/kept.txt
)
_vkm_test_run("a failure keeps the test's folder, with what it wrote"
    BINARY vkm_test_fixture TEST "fixture: a test that fails, writing in its folder" STATUS 1
    KEPT ${_vkm_test_folders}/a_test_that_fails_writing_in_its_folder/kept.txt
)
_vkm_test_run("a test's area is made a folder name, as its name is"
    BINARY vkm_test_fixture_odd TEST "Odd Suite: a test that fails, writing in its folder" STATUS 1
    KEPT $<TARGET_FILE_DIR:vkm_test_fixture_odd>/test_scratch/odd_suite/a_test_that_fails_writing_in_its_folder/kept.txt
)
_vkm_test_run("a test named as Windows names a device has a folder of its own, a '_' after its name"
    BINARY vkm_test_fixture TEST "fixture: Aux" STATUS 1
    KEPT ${_vkm_test_folders}/aux_/kept.txt
)
_vkm_test_run("a test named as Windows names a port has a folder of its own, a '_' after its name"
    BINARY vkm_test_fixture TEST "fixture: COM7" STATUS 1
    KEPT ${_vkm_test_folders}/com7_/kept.txt
)
_vkm_test_run("a suite whose area no folder can hold does not run, saying so"
    BINARY vkm_test_fixture_dots TEST --list STATUS 2
    SAYS "'..: a test in a folder below its area' has no ASCII letter or digit, in its area or its name, to name its folder."
)
_vkm_test_run("a run named in VKM_TEST_AGAIN has a folder of its own beside the test's, whatever the name holds"
    BINARY vkm_test_fixture TEST "fixture: a test run again, writing in its folder" STATUS 1
    ENVIRONMENT VKM_TEST_AGAIN=../../fresh
    KEPT ${_vkm_test_folders}/a_test_run_again_writing_in_its_folder-fresh/kept.txt
)
_vkm_test_run("a test's area is the folder under the last tests/ in its path, either slash a separator"
    BINARY vkm_test_fixture TEST --list STATUS 0
    SAYS "net: a test under two tests folders, in the last one's area" "physics: a test whose path takes backslashes"
        "render: a test in a folder below its area"
)
_vkm_test_run("a test no binary has is refused, saying how to list them"
    BINARY vkm_test_fixture TEST "fixture: no such test" STATUS 2
    SAYS "No test called 'fixture: no such test'; --list names them."
)
_vkm_test_run("a suite with two tests of one name, an area discovery cannot carry, tests of one folder or none, a test with no area, or its hooks set twice does not run, saying each"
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

# "vkm_test: <compiles>" and "vkm_test: <fails>", the fixture <file> compiled, never linked: as written it compiles, so with -D<define> it fails on that line alone.
function(_vkm_test_compile file define compiles fails)
    set(_compile ${CMAKE_CXX_COMPILER} -std=c++17 -fsyntax-only -I ${PROJECT_SOURCE_DIR})
    add_test(NAME "vkm_test: ${compiles}" COMMAND ${_compile} ${CMAKE_CURRENT_SOURCE_DIR}/fixture/${file})
    add_test(NAME "vkm_test: ${fails}" COMMAND ${_compile} -D${define} ${CMAKE_CURRENT_SOURCE_DIR}/fixture/${file})
    set_tests_properties("vkm_test: ${compiles}" "vkm_test: ${fails}" PROPERTIES LABELS vkm_test)
    set_tests_properties("vkm_test: ${fails}" PROPERTIES WILL_FAIL TRUE)
endfunction()

# A suite names all three hooks, null for none: one that names setUp alone, as a suite that opens a log and says nothing of what writes it out would, does not compile.
_vkm_test_compile(named_hooks.cpp VKM_TEST_SETUP_ALONE
    "a suite's Hooks that names all three hooks, compiles"
    "a suite's Hooks that names setUp alone, does not compile"
)
# A name the list discovery reads would split hides the suite's whole list from ctest, so it stops at the compiler.
_vkm_test_compile(test_names.cpp VKM_TEST_SEMICOLON
    "a test whose name discovery can list compiles"
    "a test whose name holds a semicolon does not compile"
)

# Discovery read back through ctest: what it makes of a binary's tests, and of one that cannot answer.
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

_vkm_test_discovery("discovery makes each test a binary lists a ctest of that name, labeled with its area, the suite and LABELS, run in WORKING_DIRECTORY or beside the binary" named)
_vkm_test_discovery("discovery stands one failing ctest for a binary that is not built, cannot list its tests or lists none, saying the last of what it said, its suite's name whole" failing)
_vkm_test_discovery("discovery asks a binary for its tests and runs each through the target's CROSSCOMPILING_EMULATOR" emulated)
# Ninja Multi-Config, which needs the build tool a Ninja build already has.
if(CMAKE_GENERATOR MATCHES "^Ninja")
    _vkm_test_discovery("under a multi-config generator, discovery reads the build type ctest -C names, and fails one ctest when it names none" multi_config)
endif()

# The checks of a library as a consumer builds it, on the fixture libraries: what passes a library in the shape, and what each fails one that is not.
vkm_test_consumer("vkm_test: the consumer check passes a library that stops without a target it requires, naming it, a namespaced one" vkm_fixture
    REQUIRES vkm_fixture::needed
)
vkm_test_consumer("vkm_test: the consumer check fails a library that configures without a target it requires" vkm_careless
    REQUIRES vkm_fixture::needed
)
vkm_test_consumer("vkm_test: the consumer check fails a library that stops without a target it requires, without naming it" vkm_vague
    REQUIRES vkm_fixture::needed
)
vkm_test_consumer("vkm_test: the consumer check configures with the build's compiler, for its system, whatever CXX names" vkm_fixture
    REQUIRES vkm_fixture::needed
)
# VKM_FIXTURE_SYSTEM has vkm_fixture stop where it configures for another system than the build's.
set_tests_properties("vkm_test: the consumer check configures with the build's compiler, for its system, whatever CXX names"
    PROPERTIES ENVIRONMENT
        "CXX=${CMAKE_CURRENT_BINARY_DIR}/no_compiler;VKM_FIXTURE_SYSTEM=${CMAKE_SYSTEM_NAME}"
)
vkm_test_calls("vkm_test: the calls check passes a library one of whose objects calls a symbol it must, its whole name as nm prints it" vkm_fixture
    "^Vkm::Log::assertFail[(][)]$" CALLED ON
)
vkm_test_calls("vkm_test: the calls check passes a library none of whose objects calls a symbol it must not" vkm_fixture "Tracy"
    CALLED OFF
)
vkm_test_calls("vkm_test: the calls check takes a symbol an object defines for no call of it" vkm_fixture "vkmFixtureHalf"
    CALLED OFF
)
vkm_test_calls("vkm_test: the calls check fails a library one of whose objects calls a symbol it must not, naming the object" vkm_careless
    "^Tracy" CALLED OFF
)
vkm_test_calls("vkm_test: the calls check fails a library none of whose objects calls a symbol it must" vkm_fixture "Tracy"
    CALLED ON
)
vkm_test_includes("vkm_test: the includes check passes a library whose every include is its own, the standard library's or one a rule allows" vkm_fixture
    ALLOW "needed/.*" "windows.h in system.h"
)
foreach(_promise
    "a public header that includes a private one"
    "an include no rule allows, though its comment names a standard header"
    "an include its rule allows in another file only"
    "an include a rule names only in part, or in a file it names only in part"
)
    vkm_test_includes("vkm_test: the includes check fails ${_promise}" vkm_careless ALLOW "windows.h in system.h")
endforeach()
vkm_test_includes("vkm_test: the includes check fails a library whose folder holds no <library>/" vkm_fixture_needed)
# Each check's own failure, by what it says: the check stops with it, which is the test's pass.
set_tests_properties("vkm_test: the consumer check fails a library that configures without a target it requires"
    PROPERTIES PASS_REGULAR_EXPRESSION "without vkm_fixture::needed it configures"
)
set_tests_properties("vkm_test: the consumer check fails a library that stops without a target it requires, without naming it"
    PROPERTIES PASS_REGULAR_EXPRESSION "without vkm_fixture::needed it stops without naming it"
)
set_tests_properties("vkm_test: the calls check fails a library one of whose objects calls a symbol it must not, naming the object"
    PROPERTIES PASS_REGULAR_EXPRESSION "These objects of vkm_careless call '\\^Tracy', though none should:.*half.cpp"
)
set_tests_properties("vkm_test: the calls check fails a library none of whose objects calls a symbol it must"
    PROPERTIES PASS_REGULAR_EXPRESSION "No object of vkm_fixture calls 'Tracy', though one should"
)
set_tests_properties("vkm_test: the includes check fails a public header that includes a private one"
    PROPERTIES PASS_REGULAR_EXPRESSION "half.h: #include \"vkm_careless/detail/inside.h\" \\(a public header, including a private one\\)"
)
set_tests_properties("vkm_test: the includes check fails an include no rule allows, though its comment names a standard header"
    PROPERTIES PASS_REGULAR_EXPRESSION "inside.h: #include \"elsewhere/thing.h\"  // was #include <vector>\n"
)
set_tests_properties("vkm_test: the includes check fails an include its rule allows in another file only"
    PROPERTIES PASS_REGULAR_EXPRESSION "inside.h: #include <windows.h> \\(only system.h may include it\\)"
)
set_tests_properties("vkm_test: the includes check fails an include a rule names only in part, or in a file it names only in part"
    PROPERTIES PASS_REGULAR_EXPRESSION
        "mysystem.h: #include <windows.h> \\(only system.h may include it\\)\n[^\n]*mysystem.h: #include <xwindows.h>\n"
)
set_tests_properties("vkm_test: the includes check fails a library whose folder holds no <library>/"
    PROPERTIES PASS_REGULAR_EXPRESSION "vkm_fixture_needed/ holds no .h or .cpp file"
)

vkm_test_includes("vkm_test: every include is its own or the standard library's, the system's only where a file reaches it" ${PROJECT_NAME}
    ALLOW "windows.h|sys/resource.h|sys/wait.h|unistd.h in main.cpp" "malloc.h in allocations.cpp"
)
