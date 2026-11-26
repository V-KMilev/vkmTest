#pragma once

// vkm_test's main runs one test, named on the command line, in this process; ctest starts one process a test (cmake/discover.cmake), so a crash, a hang or a process-wide singleton is one test's alone.
//
//     <suite binary> --list
//     <suite binary> "<area>: <what works>"
//
// A suite says what it does around each of its tests through Hooks, in its own sources.

#include <string>

namespace Vkm::Test {

/// A test, as the suite's hooks see it.
struct Case {
    std::string area;  ///< The prefix of its name: the suite's VKM_TEST_SUITE, or the folder under the last tests/ in its file's path.
    std::string name;  ///< What works, as TEST names it.
    std::string file;  ///< Its file, as __FILE__ gives it.
};

using Hook  = void (*)(const Case& test);
using Flush = void (*)();

/// Sets, at static initialization, what the suite does around each of its tests and before logText() and countInLog() read its log, in the test's own process; a binary sets them once.
struct Hooks {
    /**
     * @brief Run @p setUp before each test's body and @p tearDown after it, and @p flushLog before logText() and countInLog() read the test's log.
     *
     * Each is named, null for none, so a suite that opens a log says what writes it out before it is read.
     *
     * @param setUp    Once the test's folder is made and the user's folders moved into it, before its body: where a suite opens the test's log, at logPath(). A skip(), REQUIRE or throw in it ends the test as one in its body does.
     * @param flushLog Each time logText() or countInLog() reads the test's log, first: writes out every line logged so far, for a log that writes them later, from a thread of its own, as vkmLog's does.
     * @param tearDown After the body, whether it returned, stopped, skipped or threw, before the process's statics are destroyed: where a suite closes the test's log.
     */
    explicit Hooks(Hook setUp, Flush flushLog, Hook tearDown);
};

} // namespace Vkm::Test
