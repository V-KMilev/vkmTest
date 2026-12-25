#pragma once

// vkm_test holds the main of a suite's binary, which lists the suite's tests, or runs one of them in this process:
//
//     <suite binary> --list
//     <suite binary> "<area>: <what works>"

#include <string>

namespace Vkm::Test {

/// A test, as the suite's hooks see it.
struct Case {
    std::string area;  ///< The first part of its full name (docs/how-it-works.md, "A test's name").
    std::string name;  ///< What works, as TEST names it.
    std::string file;  ///< Its file, as __FILE__ gives it.
};

using Hook  = void (*)(const Case& test);
using Flush = void (*)();

/**
 * @brief Sets what a suite does around each of its tests, and before the test's log is read.
 *
 * A suite declares at most one, as a static object. The hooks run in the test's own process.
 */
struct Hooks {
    /**
     * @brief Set the three hooks; each is null for none.
     *
     * @param setUp    Runs before the body, once the test's folder is made and the user's folders point into it. A skip(), a REQUIRE or a throw in it ends the test as one in the body does.
     * @param flushLog Runs each time that logText() or countInLog() is about to read the test's log. It must write out every line logged so far.
     * @param tearDown Runs after the body, also when setUp or the body stopped, skipped or threw, and before the process's statics are destroyed. A skip(), a REQUIRE or a throw in it counts as one in the body does, and what the body reported stays.
     */
    explicit Hooks(Hook setUp, Flush flushLog, Hook tearDown);
};

} // namespace Vkm::Test
