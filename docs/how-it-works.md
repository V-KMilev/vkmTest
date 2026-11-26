# How vkmTest works

What a suite's binary does with a test, how CTest finds the tests, and what the library checks check. The [README](../README.md) says what the harness is, and the headers document every call; this page explains what happens behind them and why.

## A test's name

A full name is `<area>: <what works>`. The area is the suite's name when its target defines `VKM_TEST_SUITE`, as the suite of each vkm library does (`VKM_TEST_SUITE="vkm_log"`). Without it, the area is the folder under the last `tests/` in the path of the test's file. So a test in `tests/physics/contacts.cpp` is in `physics`.

A name is a constant that the compiler reads: a string literal or a `constexpr` value. One that holds a `;`, `[`, `]`, `\` or a line break does not compile, because each means something in the list that discovery reads.

**The binary checks the rest before it runs anything.** It stops, and says each thing it found:

- a test with no area;
- an area that holds one of those characters;
- two tests of one name;
- two names that would give one folder;
- an area or a name with no ASCII letter or digit, so its folder would have no name;
- a second `Hooks`.

These are checked within one binary. Two binaries with the same area in one folder could each have a test of the same name, and the two tests would share a folder.

## A test's folder

`scratch()` is `test_scratch/<area>/<test>` beside the suite's binary. Each of the two parts is made from a name in the same way:

- ASCII letters, in lower case, and digits are kept;
- each run of anything else becomes one `_`, except at the start, where it is dropped;
- the result is cut at 80 characters;
- a name that Windows keeps for a device, such as `aux`, gets a `_` at its end.

`scratch()` in `vkm_test/scratch.h` says what the folder holds when the test starts, and when it is removed.

**A test may start its own binary again for itself.** It sets `VKM_TEST_AGAIN=<name>` for that run. The run's folder is then `<test>-<name>`, beside the test's own, with the name made a folder name in the same way.

## How a test runs

The binary runs one test: `<binary> "<area>: <what works>"`. `<binary> --list` prints the full names. Its exit code says how the test ended:

| Exit code | Meaning                                       |
|-----------|-----------------------------------------------|
| 0         | The test passed                               |
| 1         | The test failed                               |
| 77        | The test was skipped, and no check had failed |
| 2         | The test could not be run                     |

**Only the runner may end the process.** When a test or one of its hooks calls `exit()`, the test fails, whatever the exit code is. `_Exit()` is not noticed: its exit code is then what CTest reads.

**What a failed check prints is on one line.** It is the expression as written, and for a comparison both sides, as `show()` gives a value (`vkm_test/check.h`). Two containers with an index, such as vectors, also give their sizes and the first place where they differ, because `show()` stops after 64 items. A control byte in it becomes `\xNN`. `CHECK_NEAR` subtracts numbers as doubles, and holds when no part is further apart than the tolerance.

**A check sees a NaN whatever flags the suite is built with.** Under `-ffast-math` the compiler takes every value in the suite's own code for a number, and a NaN would then pass as equal to anything. So a check hands the library its numbers by their address, and the library, which is built without that assumption, compares them.

The suite's own code keeps its flags, which sets three limits. `CHECK(a == b)` on two whole vectors calls their type's own operator, which may take a NaN as equal; `CHECK_NEAR` compares their parts, and does not. `WAIT_FOR` looks at its condition in the suite's own code, where a NaN may equal anything and a subnormal number compare as 0, so such a wait may end at once or never. And Clang may put any number in place of a `quiet_NaN()` that the suite writes, before a check gets it. A NaN that a computation gives does arrive.

## The CMake functions

`vkm_test_calls`, `vkm_test_consumer` and `vkm_test_includes` each add one CTest. Its label is the part of its name before the colon.

### vkm_discover_tests

```cmake
vkm_discover_tests(<target> <suite> [LABELS <label>...] [TIMEOUT <seconds>] [WORKING_DIRECTORY <dir>])
```

Each test that the binary lists is a CTest of its own. The list is read when CTest runs, so a new test needs no new configure. Each CTest:

- is named as the binary lists it;
- is labeled with its area, `<suite>` and the `LABELS`;
- runs in `WORKING_DIRECTORY`, or else in the binary's folder;
- is skipped on exit code 77;
- is stopped as hung after `TIMEOUT` seconds, and then `ctest --timeout` has no say. Without `TIMEOUT` the library sets no limit: `ctest --timeout` decides, and without it a hung test runs until it is stopped, its `WAIT_FOR` line saying what it waits for.

In a cross build, the target's `CROSSCOMPILING_EMULATOR` lists and runs the tests. Under a multi-config generator, the build type that `ctest -C` names is read.

**A suite that cannot list its tests fails, and is not left out.** One failing test stands for it, named for `<suite>` and `<target>`, and says what went wrong. That is so for a binary that is not built, that does not list its tests within `TIMEOUT`, or that lists none. Without `TIMEOUT` the listing has no limit, because `ctest --timeout` does not reach it. For a listing that failed, the test says how `--list` ended and all that it printed. Under a multi-config generator, it is also so when `-C` names none of the build types. CMake 3.29.0 to 3.31.9, 4.0.0 to 4.0.4 and 4.1.0 to 4.1.2 go on without a listing that takes too long, but leave it running.

### vkm_test_calls

```cmake
vkm_test_calls(<name> <library> <symbol> CALLED <bool>)
```

With `CALLED` on, at least one object of the library must call `<symbol>` without defining it. With `CALLED` off, none may. `CALLED` may be a generator expression, such as `$<CONFIG:Debug>`.

`<symbol>` is a regular expression. It is matched against each undefined symbol of an object, as the toolchain's `nm -C -u` names it. nm names a C++ function by its qualified name with its parameters after it. So `"Vkm::OpenGL::checkGLError"` matches a call of that function, and `"^Vkm::Log::assertFail[(][)]$"` matches one name as a whole. On Windows, a call through `__declspec(dllimport)` keeps its mangled `__imp_` name.

### vkm_test_consumer

```cmake
vkm_test_consumer(<name> <library> [REQUIRES <target>...])
```

The folder of the target `<library>` is added to a project of its own, as a consumer adds it. The project uses the build's compilers and build tool, and in a cross build its toolchain file.

- With every target in `REQUIRES` added first, the project must configure.
- Without any one of them, it must stop with an error that says `requires the target '<target>'`.

The required targets are empty imported stand-ins, so a namespaced name such as `glm::glm` works too.

### vkm_test_includes

```cmake
vkm_test_includes(<name> <library> [ALLOW <rule>...])
```

It reads every `#include` in the `.h` and `.cpp` files in `<library>/`, under the folder of the target. Each must be the library's own, the standard library's, written `<name>`, or one that a rule allows. No public header may include a private one, which is a header in `<library>/detail/`. A library whose folder holds no `.h` or `.cpp` file fails.

A rule is `"<headers>"`, for an include that any file may have, or `"<headers> in <files>"`, for one that only those files may have. Both are regular expressions, matched against the whole path in the include and the whole name of the file:

```cmake
ALLOW "glm/.*" "miniaudio.h in device.cpp|decode.cpp"
```

## On Windows

**A suite's binary must lie within `MAX_PATH`,** 260 characters, and so must the folders of its tests under it.

**A suite's binary uses UTF-8 as its code page.** The library gives it a manifest for that, so a path in any script reaches a C library's narrow calls whole. A binary that gets another manifest too does not link.
