#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <string_view>

namespace Vkm::Test {

namespace Detail {

/// Thrown by skip() and caught by the runner.
struct Skip {
    std::string reason;
};

} // namespace Detail

/**
 * @brief End the test as skipped and say why.
 *
 * A check that failed before it still fails the test.
 */
[[noreturn]] inline void skip(const std::string& reason) { throw Detail::Skip{reason}; }

/**
 * @brief End the test because a device it needs is missing: as skipped, or as failed where this machine must have the device.
 *
 * @param required The name of an environment variable, such as VKM_GPU_REQUIRED, which is 1 where the machine must have the device.
 * @param reason   What is missing.
 */
[[noreturn]] void missingDevice(const char* required, const std::string& reason);

/**
 * @brief The test's own folder, test_scratch/<area>/<test> beside the suite's binary.
 *
 * It holds only an empty `home` folder when the test starts. While the test runs, $XDG_CONFIG_HOME, $XDG_STATE_HOME, %APPDATA% and %LOCALAPPDATA% point at that `home`. The folder is removed after a pass, and kept otherwise.
 */
const std::filesystem::path& scratch();

/**
 * @brief Write @p text to the file @p path, and make the folders that it needs.
 *
 * If the file cannot be written, the test fails and goes on.
 *
 * @param path The file, which is replaced if it exists.
 * @param text What the file will hold, byte for byte.
 */
void writeText(const std::filesystem::path& path, const std::string& text);

/// The bytes of the file @p path, or an empty string when it will not open.
std::string readText(const std::filesystem::path& path);

/**
 * @brief Make a path from UTF-8 text, in C++17 and C++20 alike.
 *
 * Windows reads a narrow string in the system's code page, and C++20 deprecates std::filesystem::u8path.
 */
std::filesystem::path utf8Path(std::string_view utf8);

/// Give @p path as UTF-8 text, in C++17 and C++20 alike.
std::string utf8Text(const std::filesystem::path& path);

/// Where a suite opens the test's log, in its setUp hook (hooks.h): test.log in scratch().
std::filesystem::path logPath();

/**
 * @brief Everything that the test's log holds; empty when the suite opens none.
 *
 * The suite's flushLog hook (hooks.h) runs first.
 */
std::string logText();

/// How many times @p text is in the test's log so far, where no two may overlap; an empty @p text fails the test.
int countInLog(const std::string& text);

/// How a child process ended.
enum class Ended {
    Returned,   ///< It exited with 0, and every check in it held.
    Stopped,    ///< It aborted, as a failed assert does.
    Otherwise,  ///< It ended in any other way, as when a check failed or it threw.
};

/**
 * @brief Run @p body in a child process, and wait for the child to end.
 *
 * The child is a fork, so it has only the calling thread. It ends when the test ends, also when CTest stops the test. A check that fails in @p body ends it at once. If it cannot start, the test fails and stops. On Windows, which has no fork, the test is skipped.
 *
 * @param body What the child runs. Like a test's body, it may check, throw or abort.
 * @return How the child ended.
 */
Ended inChild(const std::function<void()>& body);

/**
 * @brief How many times the process has called operator new so far, in any form and on any thread.
 *
 * On Windows, the calls of a DLL are not counted. Under a sanitizer that brings an operator new of its own, such as AddressSanitizer, the test is skipped.
 */
uint64_t allocations();

} // namespace Vkm::Test
