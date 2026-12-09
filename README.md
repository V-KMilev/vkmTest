# vkmTest

The test harness of vkmEngine and its libraries. A test is a promise in its name and checks in its body; each runs in a process of its own and is a CTest of its own, so a crash, a hang or a process-wide singleton is one test's alone.

```cpp
#include "vkm_test/check.h"

TEST("a line logged parses back as written") {
    const std::optional<Vkm::Log::Line> line = Vkm::Log::parseLine("[2026-01-02 03:04:05.006] [APP] [INFO] hello");
    REQUIRE(line);
    CHECK(line->message == "hello");
}
```

## Conventions

- **A test's full name is `<area>: <what works>`.** The area is the suite's name where its target defines `VKM_TEST_SUITE`, as each library's suite does (`VKM_TEST_SUITE="vkm_log"`); without it, the area is the folder under the last `tests/` in the test's path, so `tests/physics/contacts.cpp` is in `physics`. A name is a constant the compiler reads, a string literal or a `constexpr` one, and one holding a `;`, `[`, `]`, `\` or a line break, which mean something in the list discovery reads, does not compile. A test with no area, two tests of one name, an area holding one of them, two names whose folders would be one, an area or a name with no ASCII letter or digit to name its folder (below), or a second `Hooks`, stops the binary before anything runs, saying each. Names and folders are told apart within one binary: two binaries of one area, in one folder, could each hold a test of one name, which would share a folder.
- **`CHECK` goes on and `REQUIRE` stops the test,** so one run shows every check that failed. A failed check prints its expression as written and, for a comparison, both sides, as `show()` prints a value (`vkm_test/check.h`), on one line: a control byte as `\xNN`. A check that holds prints nothing, so the check itself allocates nothing. Integers compare by value, whatever their signs. A check takes one comparison, so `a && b` or `a || b` takes its own parentheses: `CHECK((a && b))`. Checks are for the test's own thread.
- **`CHECK_NEAR(a, b, tolerance)` holds when no part is further apart than the tolerance,** and a NaN part is near nothing. Numbers are subtracted as doubles. A unit quaternion's q and -q are one rotation, which a part by part compare calls far apart: `CHECK_NEAR(Vkm::Test::nearerSign(rotation, expected), expected, 1e-5f)`.
- **`skip(reason)` ends a test that cannot run on this machine** with exit 77, which CTest shows as skipped, unless a check failed before it. `missingDevice(required, reason)` skips a test for want of a device, but fails it where the environment variable `required` is `1`, as a machine meant to have the device sets it: `missingDevice("VKM_GPU_REQUIRED", "no EGL device")`.
- **Each test has a folder of its own,** `scratch()`: `test_scratch/<area>/<test>` beside the suite's binary, each part made a folder name: its ASCII letters, in lower case, and digits, one `_` for each run of anything else after the first of them, cut at 80 characters, and a `_` after a name Windows keeps for a device, such as `aux`. It is empty when the test starts but for its `home` folder, removed after a pass and kept otherwise. While it runs, the user's own folders (`XDG_CONFIG_HOME`, `XDG_STATE_HOME`, `APPDATA`, `LOCALAPPDATA`) point at that `home`, so what finds the user's folders through them writes there. A test that starts its own binary again for itself sets `VKM_TEST_AGAIN=<name>` for that run, whose folder is `<test>-<name>`, the name made a folder name as a test's is, beside its own.
- **The harness opens no log.** A suite that keeps one per test opens it in its `setUp` hook at `logPath()`, `test.log` in the test's folder, and a test reads it back with `logText()` and `countInLog()`, which call its `flushLog` hook first, so a log written from a thread of its own, as vkmLog's is, holds every line logged before them; its `tearDown` closes it.
- **A test that ends the process itself** before its `tearDown` is done, by `exit()`, fails, whatever its exit code.
- **A suite's hooks** run around each of its tests, in the test's process: one `Hooks` object in the suite's own sources, naming all three, null for none, its `setUp` after the test's folder is made and before its body, its `flushLog` before `logText()` and `countInLog()` read the test's log, its `tearDown` after the body, whether it returned, stopped, skipped or threw, and before the process's statics are destroyed. `setUp` and `tearDown` are given the test as a `Case`: its area, name and file.
- `inChild(body)` runs `body` in a child process and says how it ended: `Ended::Returned`, `Stopped` for an abort, or `Otherwise`, as for a check that fails in it, which ends it there. The child is the calling thread alone, as fork makes it, and is ended after 60 seconds; one that cannot start fails the test. `allocations()` counts every `operator new` in the process but a Windows DLL's own, so a test can see a hot path allocate nothing. Each skips the test where it cannot hold: `inChild` on Windows, which has no fork, and `allocations` under a sanitizer.

## A suite

```cmake
file(GLOB _vkm_log_test_sources CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
add_executable(vkm_log_tests ${_vkm_log_test_sources})
target_link_libraries(vkm_log_tests PRIVATE vkm_log vkm_test)
target_compile_definitions(vkm_log_tests PRIVATE VKM_TEST_SUITE="vkm_log")
vkm_discover_tests(vkm_log_tests vkm_log)
```

A suite that logs opens each test's log in its hooks, writes it out before a test reads it, and closes it after:

```cpp
#include "vkm_log/log_file.h"
#include "vkm_test/hooks.h"
#include "vkm_test/scratch.h"

namespace {

void openLog(const Vkm::Test::Case&) { Vkm::Log::open(Vkm::Test::logPath(), "VKM-TESTS", Vkm::Log::Level::Info); }
void closeLog(const Vkm::Test::Case&) { Vkm::Log::close(); }

const Vkm::Test::Hooks g_hooks(openLog, Vkm::Log::flush, closeLog);

} // namespace
```

The binary runs one test: `<binary> --list` names them and `<binary> "<area>: <what works>"` runs one, exiting 0 when it passed, 1 when it failed, 77 when it skipped and 2 when it could not run.

| CMake function                                                                       | What                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                               |
|--------------------------------------------------------------------------------------|------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `vkm_discover_tests(<target> <suite> [LABELS <label>...] [WORKING_DIRECTORY <dir>])` | Each test the binary lists is a CTest of its own when CTest runs: named as listed, labeled with its area, `<suite>` and `LABELS`, run in `WORKING_DIRECTORY` or else the binary's folder, skipped on 77, stopped after 300 seconds as hung. The binary is listed and run through the target's `CROSSCOMPILING_EMULATOR` where it has one, as a cross build's does. Under a multi-config generator it reads the build type `ctest -C` names. A binary that is not built, cannot list its tests or lists none, or, under a multi-config generator, a run whose `-C` names none of the build types it was built for, stands as one failing test named for `<suite>` and `<target>`, which says what went wrong, for a listing that failed how `--list` ended and the last 4000 bytes it said. |
| `vkm_test_calls(<name> <library> <symbol> CALLED <bool>)`                            | The CTest `<name>`: with `CALLED` on, some object of the library calls `<symbol>`, which it does not define itself; with it off, none does. `<symbol>` is a regular expression matched against each undefined symbol of an object, alone, as the toolchain's `nm -C -u` names it: a C++ function by its qualified name, its parameters after it, so `"Vkm::OpenGL::checkGLError"` matches a call of it, and `"^Vkm::Log::assertFail[(][)]$"` names one whole; on Windows a call through `__declspec(dllimport)` keeps its mangled `__imp_` name. `CALLED` may be a generator expression, such as `$<CONFIG:Debug>`.                                                                                                                                                                |
| `vkm_test_consumer(<name> <library> [REQUIRES <target>...])`                         | The CTest `<name>`: the target `<library>`'s folder, added to a project of its own as a consumer adds it, with the build's compilers and build tool, and its toolchain where it crosses, configures with each target it requires added first, an empty imported stand-in, so a namespaced name such as `glm::glm` is one too, and without any one of them stops with an error that says `requires the target '<target>'`.                                                                                                                                                                                                                                                                                                                                                          |
| `vkm_test_includes(<name> <library> [ALLOW <rule>...])`                              | The CTest `<name>`: every `#include` of the library's `.h` and `.cpp` files, in `<library>/` under its folder, is its own, the standard library's (`<name>`) or one a rule allows, and no public header includes a private one, in `<library>/detail/`, which is the library's alone. A rule is `"<headers>"`, which any of its files may include, or `"<headers> in <files>"`, which those alone may, each a regular expression matched whole against the include's path or the file's name: `ALLOW "glm/.*" "miniaudio.h in device.cpp\|decode.cpp"`. A library with no such file fails.                                                                                                                                                                                         |

The three checks are labeled with their name's prefix, before its colon.

## Requirements

C++17, GCC 15.2 or Clang 21.1.8, CMake 3.28: the versions CI builds with, from `ci/toolchain.json`; through `g++` or `clang++` (clang-cl is refused), on Linux or on Windows, where a suite's binary lies within MAX_PATH, 260 characters, as the folders of its tests under it must.

## Use

Add it as a submodule and `add_subdirectory` it; it requires no other target, and once it is added the four functions are defined.

```
git submodule add https://github.com/V-KMilev/vkmTest.git modules/vkmTest
```

The library is `vkm_test`, static, holding the runner's `main`: a suite's binary is its tests and this. Headers are included by the library's folder, `#include "vkm_test/check.h"`; everything is in `Vkm::Test` but the macros, `main` and the program's `operator new` and `delete`, which it replaces to count `allocations()`. On Windows it gives a suite's binary a manifest whose code page is UTF-8, so a path in any script reaches a C library's narrow calls whole; a binary given another manifest besides does not link. A suite of a shared library puts its binary beside the library, where Windows looks for the DLL, as vkmLog's does (`RUNTIME_OUTPUT_DIRECTORY`).

| Option                 | Default                                 | What                                                                      |
|------------------------|-----------------------------------------|---------------------------------------------------------------------------|
| `VKM_TEST_BUILD_TESTS` | `ON` built alone, `OFF` as a subproject | Builds `vkm_test_tests`: each test a CTest of its own, labeled `vkm_test` |

## What it holds

| File                                      | What                                                                                                                                                              |
|-------------------------------------------|-------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `vkm_test/check.h`                        | `TEST`, `CHECK`, `REQUIRE`, `CHECK_NEAR`, `nearerSign`, `show`, `fail`, `Stop`, `VKM_TEST_JOIN`                                                                   |
| `vkm_test/scratch.h`                      | `scratch`, `writeText`, `readText`, `utf8Path`, `utf8Text`, `logPath`, `logText`, `countInLog`, `skip`, `missingDevice`, `inChild` and its `Ended`, `allocations` |
| `vkm_test/hooks.h`                        | `Hooks`, `Hook`, `Flush` and `Case`: what a suite runs around each test and before `logText()` and `countInLog()` read its log                                    |
| `vkm_test/utf8_code_page.rc`              | The Windows manifest a suite's binary carries                                                                                                                     |
| `cmake/discover.cmake`                    | `vkm_discover_tests`                                                                                                                                              |
| `cmake/calls.cmake`                       | `vkm_test_calls`                                                                                                                                                  |
| `cmake/consumer.cmake`, `cmake/consumer/` | `vkm_test_consumer`                                                                                                                                               |
| `cmake/includes.cmake`                    | `vkm_test_includes`                                                                                                                                               |

## Tests

`tests/` holds the harness's own suite, built with `VKM_TEST_BUILD_TESTS`: each test is a CTest named `vkm_test: <what works>` and labeled `vkm_test`, so `ctest -L vkm_test` runs them in the tree of a consumer that calls `enable_testing()`. What the harness makes of a test that fails, skips or throws is seen from outside: `tests/fixture/` holds a suite whose tests end each way on purpose, which `tests/run.cmake` runs one at a time and `tests/discovery.cmake` reads back through CTest. It also holds three small libraries, one in a vkm library's shape and two not, for the consumer, calls and includes checks.

## License

vkmTest is source-available under the [vkmEngine License](LICENSE), the engine's own, which holds for each vkm library used alone. [CONTRIBUTING.md](CONTRIBUTING.md) says how a change is shared.
