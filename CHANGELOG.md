# Changelog

Notable changes to vkmTest, newest first. Each release is tagged `vX.Y.Z`.

## 1.0.1

Nothing changes for a program that uses it. The library's own tests say each thing once, and vkmEngine does not build them any more: `CONTRIBUTING.md` says how to run them here.

## 1.0.0

The first release: the test harness of vkmEngine and its libraries. A test is a name that says what works, and a body of checks. `vkm_test` is a static library that brings the `main` of your suite, and four CMake functions come with it. It needs no other library. The [README](README.md) has a first suite, and [how it works](docs/how-it-works.md) has the rules for names and the arguments of the CMake functions.

- **Each test is a process and a CTest of its own,** named `<area>: <what works>`. A crash, a hang or a leftover global concerns that test alone. `vkm_discover_tests` finds the tests when CTest runs, so a new test needs no new configure, and a suite that cannot list its tests fails instead of being left out, with all that its `--list` said. A test that hangs is stopped after the suite's `TIMEOUT`, or else after that of `ctest --timeout`; with neither, it runs until it is stopped.
- **Checks.** `CHECK` goes on after a failure, and `REQUIRE` stops the test. A failed check prints its expression and both sides of a comparison, and for two containers with an index, such as vectors, also where they first differ. Integers compare by value, whatever their signs. `CHECK_NEAR` compares numbers, vectors and matrices within a tolerance, and nothing is near a NaN.
- **Waits without a guess.** `WAIT_FOR(condition)` waits until something has happened, such as an answer from another thread. It has no limit of its own. If it never comes, the suite's `TIMEOUT` or `ctest --timeout` stops the test as hung, and the output says what the test waited for.
- **Suites built with `-ffast-math` are checked correctly.** A NaN still fails its check there, because the library compares the numbers and not the suite's own code. `CHECK(a == b)` on two whole vectors uses their own operator, and `WAIT_FOR` its condition as the suite's code makes it.
- **A folder for each test.** `scratch()` holds only an empty folder `home` when the test starts, is removed when it passes, and is kept when it fails. `XDG_CONFIG_HOME`, `XDG_STATE_HOME`, `APPDATA` and `LOCALAPPDATA` point at that `home`, so code that finds the user's folders through them does not write into the real ones.
- **Skips.** `skip` ends a test that cannot run on this machine. `missingDevice` does so too, but fails the test on a machine that is meant to have the device.
- **Asserts and allocations.** `inChild` runs a part of a test in a child process and says how it ended, so a test can see that an assert stops the program. The child never outlives its test. `allocations` counts the calls of `operator new`, so a test can see that a hot path allocates nothing.
- **Hooks.** A `Hooks` object runs your own code before and after each test, such as opening and closing a log. `logText` and `countInLog` then read that log. A failed check in a hook is reported like one in the test.
- **Checks of a library.** `vkm_test_includes` holds a library to the headers that it may include, `vkm_test_consumer` configures it as another project would add it, and `vkm_test_calls` says whether it calls a given symbol.

What your code must do:

- **Give every test a name of its own,** without `;`, `[`, `]`, `\` or a line break. A suite with two tests of one name does not run, and says which they are.
- **Let the runner end the process.** A test that calls `exit()` fails, whatever the exit code is.
- **Put `a && b` in a check in parentheses of its own,** because a check takes one comparison.
- **Build with GCC 15.2 or Clang 21.1.8,** C++17 and CMake 3.28, on Linux or Windows. GCC before 12 is refused.
