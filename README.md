# vkmTest

vkmTest is a test harness for C++, built on CTest. A test is a name that says what works, and a body of checks. Each test runs in a process of its own and is a CTest of its own, so a crash, a hang or a leftover global concerns that test alone.

It has five parts. Four are headers under `vkm_test/`, and one is a set of CMake functions:

| Part                                  | What it gives a suite                                                              |
|---------------------------------------|------------------------------------------------------------------------------------|
| [`check.h`](#checks)                  | `TEST`, and for its body `CHECK`, `REQUIRE`, `CHECK_NEAR` and `WAIT_FOR`           |
| [`scratch.h`](#what-every-test-has)   | A folder for each test, a way to skip, a child process, and a count of allocations |
| [`sanitizer.h`](#what-every-test-has) | Whether a sanitizer is on, for a test that cannot run under one                    |
| [`hooks.h`](#hooks)                   | What a suite does before and after each of its tests, such as opening a log        |
| [`cmake/`](#the-cmake-functions)      | `vkm_discover_tests`, and three checks of how a library is built                   |

A suite is a program. The library brings its `main`, which runs the one test that is named on the command line:

```
ctest --> the suite's binary, once for each test --> setUp --> the test's body --> tearDown --> passed, failed or skipped
```

## A first suite

A test is written like this, in a file such as `tests/numbers.cpp`:

```cpp
#include <string>

#include "vkm_test/check.h"

TEST("a number written as text reads back as the same number") {
    const std::string text = std::to_string(42);
    REQUIRE(!text.empty());         // stops the test when it fails
    CHECK(std::stoi(text) == 42);   // goes on when it fails, and prints both sides
}
```

The suite is built and handed to CTest like this:

```cmake
enable_testing()
add_executable(my_game_tests tests/numbers.cpp)
target_link_libraries(my_game_tests PRIVATE vkm_test)
target_compile_definitions(my_game_tests PRIVATE VKM_TEST_SUITE="my_game")
vkm_discover_tests(my_game_tests my_game)
```

`ctest -L my_game` then runs every test of the suite. The first one is called `my_game: a number written as text reads back as the same number`. The binary also runs by hand: `--list` prints its tests, and a test's full name runs that test.

## The parts

The headers document every call, and [how it works](docs/how-it-works.md) explains what happens behind them.

### Checks

`TEST("what works") { ... }` is a test. Its name is a promise, and its body checks that the promise holds.

- **`CHECK` goes on after a failure, and `REQUIRE` stops the test.** So one run shows every check that failed. `REQUIRE` is for a check that the rest of the test cannot run without.
- **A failed check prints its expression and, for a comparison, both sides.** Of two containers with an index, such as vectors, it also prints where they first differ. A check that holds prints nothing, and allocates nothing itself.
- **A check takes one comparison.** Put `a && b` in parentheses of its own: `CHECK((a && b))`.
- **Integers compare by value,** whatever their signs, so a size can be compared with a plain number.
- **`CHECK_NEAR(a, b, tolerance)`** is for floating-point values. It compares vectors and matrices part by part, and nothing is near a NaN.
- **`WAIT_FOR(condition)` waits until something has happened,** such as an answer from another thread. It has no limit: [the suite's `TIMEOUT` or `ctest --timeout` stops a test that hangs](docs/how-it-works.md#vkm_discover_tests), and the test's output says what it waited for.
- **Checks belong to the test's own thread.**

A quaternion and its negation are the same rotation. To compare two, give one the sign of the other with `nearerSign` (`check.h`).

### What every test has

- **A folder of its own, `scratch()`.** It is empty when the test starts, but for a folder `home`. It is removed when the test passes, and kept otherwise, with the files that the test wrote. While a test runs, `XDG_CONFIG_HOME`, `XDG_STATE_HOME`, `APPDATA` and `LOCALAPPDATA` point at that `home`, so code that finds the user's folders through them does not write into the real ones.
- **A way to skip.** `skip(reason)` ends a test that cannot run on this machine. `missingDevice(variable, reason)` does so when a device is missing, but fails the test where the environment variable is `1`, as on a machine that is meant to have the device. A test that cannot run under a sanitizer asks `VKM_TEST_SANITIZED()`, or `VKM_TEST_THREAD_SANITIZED()` for ThreadSanitizer alone. Both are in `sanitizer.h` and also work in an `#if`, for code that must not even be built then.
- **A child process.** `inChild(body)` runs the body in a child and says how it ended, so a test can see that an assert stops the program. The child never outlives its test. It needs fork, so it skips the test on Windows.
- **A count of allocations.** `allocations()` counts every `operator new`, so a test can see that a hot path allocates nothing. It skips the test under a sanitizer that brings an `operator new` of its own, such as AddressSanitizer.

### Hooks

A suite that has something to do around each of its tests declares one `Hooks` object. It names three functions, with null for none: `setUp` runs before a test's body, and `tearDown` after it, also when either of them stopped, skipped or threw.

The middle one is `flushLog`. The harness opens no log itself, but a suite may open one for each test at `logPath()`. A test then reads it with `logText()` and `countInLog()`, which call `flushLog` first, so a log with a writer thread has written its lines. With vkmLog, the hooks are:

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

### The CMake functions

`vkm_discover_tests` makes each test of a binary a CTest, as in the first suite above. The other three each add one CTest that checks a library:

| CMake function      | What the CTest checks                                                                           |
|---------------------|-------------------------------------------------------------------------------------------------|
| `vkm_test_includes` | The library includes only its own headers, the standard library's, and those that a rule allows |
| `vkm_test_consumer` | The library configures in a project that adds it, and says which target is missing when one is  |
| `vkm_test_calls`    | The library calls a given symbol, or does not                                                   |

[How it works](docs/how-it-works.md#the-cmake-functions) has the arguments of each.

## Rules that hold everywhere

- **A test's full name is `<area>: <what works>`.** The area is the suite's `VKM_TEST_SUITE`, or else [a folder in the path of the test's file](docs/how-it-works.md#a-tests-name).
- **A name that CTest could not list does not compile,** such as one that holds a `;`. [How it works](docs/how-it-works.md#a-tests-name) has the characters.
- **A suite that is not sound does not run.** Two tests of one name, for example, stop the binary before any test runs, and it says which they are.
- **A test that ends the process with `exit()` fails,** whatever the exit code is.

## Adding it to a project

Add the repository as a submodule:

```
git submodule add https://github.com/V-KMilev/vkmTest.git modules/vkmTest
```

Then `add_subdirectory` it, which also defines the four CMake functions, and link `vkm_test` to a suite's binary. It needs no other target. Include headers by the library's folder, and find everything but the macros in `Vkm::Test`:

```cpp
#include "vkm_test/check.h"
```

The library is static. It brings the binary's `main` and replaces its `operator new` and `operator delete`, which is how it counts allocations. The suite of a shared library puts its binary beside that library (`RUNTIME_OUTPUT_DIRECTORY`), because Windows looks for a program's DLLs in its own folder.

**Requirements:** C++17 and CMake 3.28, with GCC 15.2 or Clang 21.1.8, the versions that CI builds with (`ci/toolchain.json`), on Linux or Windows. The compiler must run as `g++` or `clang++`; clang-cl is refused, and so is GCC before 12. On Windows, [paths have a limit](docs/how-it-works.md#on-windows).

| Option                 | Default                                 | What                                                                      |
|------------------------|-----------------------------------------|---------------------------------------------------------------------------|
| `VKM_TEST_BUILD_TESTS` | `ON` built alone, `OFF` as a subproject | Builds `vkm_test_tests`: each test a CTest of its own, labeled `vkm_test` |

## Headers

Each header is under `vkm_test/`.

| Header        | What                                                                                                                                                           |
|---------------|----------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `check.h`     | `TEST`, `CHECK`, `REQUIRE`, `CHECK_NEAR`, `WAIT_FOR`, `nearerSign`, `show`, `fail`, `Stop`, and `VKM_TEST_JOIN` for a suite's own macro that wraps `TEST`      |
| `scratch.h`   | `scratch`, `writeText`, `readText`, `utf8Path`, `utf8Text`, `logPath`, `logText`, `countInLog`, `skip`, `missingDevice`, `inChild` with `Ended`, `allocations` |
| `sanitizer.h` | `VKM_TEST_SANITIZED` and `VKM_TEST_THREAD_SANITIZED`, which say whether a file is built with a sanitizer                                                       |
| `hooks.h`     | `Hooks`, with the types of its functions, `Hook` and `Flush`, and `Case`, the test that `setUp` and `tearDown` are given                                       |

## Tests

`VKM_TEST_BUILD_TESTS` builds the harness's own suite, in `tests/`. Each test is a CTest named `vkm_test: <what works>`. In a project that calls `enable_testing()`, run them with `ctest -L vkm_test`, and add `-C <config>` under a multi-config generator.

`tests/fixture/` has a suite whose tests fail, skip or throw on purpose. `tests/run.cmake` runs its tests one at a time, and `tests/discovery.cmake` reads them back through CTest. The folder also has three small libraries for the three library checks, one in the shape of a vkm library and two that are not.

## License

vkmTest is source-available under the [vkmEngine License](LICENSE), the engine's own, which holds for each vkm library used alone. [CONTRIBUTING.md](CONTRIBUTING.md) says how a change is shared.
