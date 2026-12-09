# Changelog

Notable changes to vkmTest, newest first. Each release is tagged `vX.Y.Z`.

## 1.0.0

The first release: the test harness of vkmEngine and its libraries. `vkm_test` is a static library holding the runner's `main`, beside four CMake functions that make a suite's tests CTests and check how a library is built.

- **A test is a process of its own**: each is a CTest of its own, named `<area>: <what works>`, so a crash, a hang or a process-wide singleton is one test's alone. A name is a constant, and one discovery could not list does not compile; a suite with two tests of one name, or two whose folders would be one, stops before it runs, saying which.
- **Checks**: `CHECK` goes on and `REQUIRE` stops the test, so a run shows every check that failed. One that holds formats and allocates nothing; one that fails prints its expression as written and both sides of a comparison, on one line. Integers compare by value whatever their signs, and `CHECK_NEAR` holds each part of a value to its tolerance.
- **A folder for each test**: `scratch()` is `test_scratch/<area>/<test>` beside the suite's binary, with the user's own folders pointed at a `home` inside it; it is removed after a pass and kept after a failure. `utf8Path` and `utf8Text` carry a file's name between UTF-8 text and a path, in C++17 and C++20 alike, as a narrow string is read in the system's code page on Windows.
- **Hooks**: `Hooks(setUp, flushLog, tearDown)` run around each of a suite's tests, in its process, where a suite opens and closes its log; `logText()` and `countInLog()` read that log back.
- **Skips**: `skip(reason)` ends a test that cannot run on this machine as skipped; `missingDevice(required, reason)` does so for want of a device, but fails the test where the machine is meant to have it.
- **`inChild` and `allocations`**: `inChild(body)` runs a body in a child process and says how it ended; `allocations()` counts every `operator new`, so a test can see a hot path allocate nothing.
- **`vkm_discover_tests`**: each test a suite's binary lists is a CTest, run through a cross build's emulator; a binary that is not built, cannot list its tests or lists none stands as one failing test saying why.
- **Checks of a library**: `vkm_test_includes` holds a library to its own includes and its private headers to itself, `vkm_test_consumer` configures it as a consumer adds it, and `vkm_test_calls` says whether its objects call a symbol.

