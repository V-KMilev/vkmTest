#pragma once

// What every test has: a directory of its own, the log a suite opens there, a way to say it cannot run here, a child process to stop in, and a count of allocations.

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <string_view>

namespace Vkm::Test {

namespace Detail {

/// Thrown by skip(), caught by the runner, which ends the test there.
struct Skip {
    std::string reason;
};

} // namespace Detail

/// Stop the test as skipped, saying why: a missing device, never a failing check; one that failed before it still fails the test.
[[noreturn]] inline void skip(const std::string& reason) { throw Detail::Skip{reason}; }

/**
 * @brief Stop the test for want of a device it needs: skipped, saying why, or failed where the environment variable @p required is 1, as a machine meant to have the device sets it.
 *
 * @param required The variable that asks this machine for the device, such as VKM_GPU_REQUIRED.
 * @param reason   What is missing, said by the skip or the failure.
 */
[[noreturn]] void missingDevice(const char* required, const std::string& reason);

/**
 * @brief This test's own directory, test_scratch/<area>/<test> beside the suite's binary, empty but for its `home` folder when it starts.
 *
 * Removed after a pass, kept otherwise for what it wrote. The user's own folders, $XDG_CONFIG_HOME, $XDG_STATE_HOME, %APPDATA% and %LOCALAPPDATA%, point at its `home` while the test runs, so what finds the user's folders through them writes there.
 */
const std::filesystem::path& scratch();

/**
 * @brief Write @p text to @p path, making its folders; a write that fails fails the test, saying which.
 *
 * @param path The file, replaced if it is there.
 * @param text What it holds, byte for byte.
 */
void writeText(const std::filesystem::path& path, const std::string& text);

/// The bytes of @p path; empty when it will not open.
std::string readText(const std::filesystem::path& path);

/// The path the UTF-8 text @p utf8 names, in C++17 and C++20 alike: a narrow string alone is read in the system's code page on Windows, and std::filesystem::u8path, which reads UTF-8, is deprecated in C++20.
std::filesystem::path utf8Path(std::string_view utf8);

/// @p path as UTF-8 text, in C++17 and C++20 alike: its u8string() is a std::u8string in C++20.
std::string utf8Text(const std::filesystem::path& path);

/// Where a suite's setUp hook opens the test's log (hooks.h): test.log in scratch(), which logText() and countInLog() read.
std::filesystem::path logPath();

/// Everything the test's log holds, read once the suite's flushLog hook (hooks.h) has written out every line logged before it; empty where the suite opens none.
std::string logText();

/// How many times @p text appears in the test's log so far, no two of them overlapping; an empty @p text fails the test.
int countInLog(const std::string& text);

/// How a child process ended.
enum class Ended {
    Returned,   ///< It exited 0: its body returned, or exited 0 itself, every check in it holding.
    Stopped,    ///< It aborted, as a failed assert stops a process.
    Otherwise,  ///< Any other way: a check that failed, a throw, another signal, its time run out, another exit status.
};

/**
 * @brief Run @p body in a child process of its own and wait for it.
 *
 * The child is this process as fork makes it, the calling thread alone, and is ended after 60 seconds. A check that fails inside @p body ends it there, Otherwise; the test reads what else it left behind, such as a file it wrote. A child that cannot start fails and stops the test; where there is no fork, it skips the test.
 *
 * @param body What the child runs, as a test body runs: it may check, throw or abort.
 * @return How the child ended.
 */
Ended inChild(const std::function<void()>& body);

/**
 * @brief How many times the process has called operator new so far, in any form, on any thread: a hot path that allocates nothing leaves it where it was.
 *
 * On Windows a DLL's own calls are not counted, so the count cannot see code in a DLL; under a sanitizer, which brings its own operator new, it skips the test.
 */
uint64_t allocations();

} // namespace Vkm::Test
