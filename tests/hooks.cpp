// The suite's hooks, as a suite that keeps a log sets them: setUp opens the test's log at logPath() by writing its first line, which the tests read back, and flushLog writes what the log held back, as a log written by a thread of its own holds lines.

#include <filesystem>
#include <fstream>
#include <string>

#include "vkm_test/check.h"
#include "vkm_test/hooks.h"
#include "vkm_test/scratch.h"

namespace {

std::string g_held;  ///< Lines logged that the log has yet to write, until flushLog.

void setUp(const Vkm::Test::Case& test) {
    const std::string file = std::filesystem::path(test.file).filename().string();
    Vkm::Test::writeText(
        Vkm::Test::logPath(),
        "set up " + test.area + ": " + test.name + " from " + file + "\n"
    );
}

void flushLog() {
    std::ofstream(Vkm::Test::logPath(), std::ios::app | std::ios::binary) << g_held;
    g_held.clear();
}

const Vkm::Test::Hooks g_hooks(setUp, flushLog, nullptr);

} // namespace

TEST("setUp runs before the body, given the test, and the log it opens is at logPath()") {
    CHECK(Vkm::Test::logPath() == Vkm::Test::scratch() / "test.log");
    const std::string opened =
        "set up vkm_test: setUp runs before the body, given the test, and the log it opens is at logPath() "
        "from hooks.cpp\n";
    CHECK(Vkm::Test::logText() == opened);
}

TEST("countInLog counts each time a text is in the test's log, no two of them overlapping") {
    std::ofstream(Vkm::Test::logPath(), std::ios::app) << "a warning\nanother warning, a warning\nzzz\n";
    CHECK(Vkm::Test::countInLog("warning") == 3);
    CHECK(Vkm::Test::countInLog("a warning") == 2);
    CHECK(Vkm::Test::countInLog("an error") == 0);
    CHECK(Vkm::Test::countInLog("zz") == 1);
}

TEST("logText and countInLog read a line the log held back, once the suite's flushLog hook writes it") {
    g_held = "a line held back\n";
    CHECK(Vkm::Test::countInLog("a line held back") == 1);
    g_held = "another line held back\n";
    const std::string log = Vkm::Test::logText();
    CHECK(log.substr(log.find('\n') + 1) == "a line held back\nanother line held back\n");
}
