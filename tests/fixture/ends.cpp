// Tests that fail, skip and throw on purpose. tests/run.cmake runs each alone and checks how it ended.

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <string>

#include "vkm_test/check.h"
#include "vkm_test/scratch.h"

namespace {

/// All that the harness asks of a vector, as glm's has it.
struct Pair {
    float parts[2] = {0.0f, 0.0f};

    static constexpr int length() { return 2; }
    float operator[](int i) const { return parts[i]; }
};

/// Holds from the third time that it is asked.
bool thirdLook() {
    static int s_looks = 0;
    std::printf("look %d\n", ++s_looks);
    return s_looks >= 3;
}

} // namespace

#define DOUBLED(value) ((value) * 2)

TEST("a CHECK that fails, then others") {
    const int  one   = 1;
    const int  two   = 2;
    const bool ready = false;
    CHECK(one == two);
    CHECK(DOUBLED(two) < one);
    CHECK(ready);
}

TEST("a CHECK_NEAR beyond its tolerance") {
    const Pair here;
    const Pair there = {{0.0f, 2.0f}};
    CHECK_NEAR(1.0f, 1.5f, 0.1f);
    CHECK_NEAR(here, there, 0.1f);
}

TEST("a CHECK on text that holds control bytes") {
    const std::string one("ab\0cd\t\x7f", 7);
    const std::string two("ab\0ce\t\x7f", 7);
    CHECK(one == two);
}

TEST("a CHECK_NEAR on a value with a NaN part") {
    const float nan     = std::numeric_limits<float>::quiet_NaN();
    const Pair  withNaN = {{0.0f, nan}};
    const Pair  zero;
    CHECK_NEAR(withNaN, zero, 1.0f);
    CHECK_NEAR(nan, 0.0f, 1.0f);
}

TEST("a REQUIRE that fails") {
    const int one = 1;
    const int two = 2;
    REQUIRE(one == two);
    std::printf("after the REQUIRE\n");
}

TEST("a test that waits for what comes at the third look") {
    WAIT_FOR(1 + 1 == 2);
    WAIT_FOR(thirdLook());
    std::printf("after the wait\n");
}

TEST("a test that skips") { Vkm::Test::skip("no device here"); }

TEST("a test whose device is missing") {
    Vkm::Test::missingDevice("VKM_FIXTURE_DEVICE_REQUIRED", "no fixture device here");
}

TEST("a test that fails a check, then skips") {
    CHECK(1 + 1 == 3);
    Vkm::Test::skip("no device here");
}

TEST("a test that throws") { throw std::out_of_range("past the end"); }

TEST("a test that throws what is no exception") { throw 42; }

TEST("a test that stops with nothing failed") { throw Vkm::Test::Stop{}; }

TEST("a test that ends the process itself") {
    CHECK(1 + 1 == 2);
    std::exit(0);
}

TEST("a test that ends the process with a skip's exit code") { std::exit(77); }

TEST("a test that passes") { std::printf("in the body\n"); }

TEST("a test that reads its log, which no hook flushes") { CHECK(Vkm::Test::logText().empty()); }

TEST("a test that counts no text in its log") {
    CHECK(Vkm::Test::countInLog("") == 0);
    std::printf("after the count\n");
}

TEST("a test whose folder an earlier run left a file in") {
    CHECK(!std::filesystem::exists(Vkm::Test::scratch() / "earlier.txt"));
}

TEST("a test that passes, writing in its folder") {
    Vkm::Test::writeText(Vkm::Test::scratch() / "kept.txt", "written");
    CHECK(Vkm::Test::readText(Vkm::Test::scratch() / "kept.txt") == "written");
}

TEST("a test whose file cannot be written") {
    Vkm::Test::writeText(Vkm::Test::scratch() / "file", "a file, not a folder");
    Vkm::Test::writeText(Vkm::Test::scratch() / "file" / "under.txt", "written");
    std::printf("after the write\n");
}

TEST("a test that fails, writing in its folder") {
    Vkm::Test::writeText(Vkm::Test::scratch() / "kept.txt", "written");
    CHECK(false);
}

TEST("Aux") {
    Vkm::Test::writeText(Vkm::Test::scratch() / "kept.txt", "written");
    CHECK(false);
}

TEST("COM7") {
    Vkm::Test::writeText(Vkm::Test::scratch() / "kept.txt", "written");
    CHECK(false);
}

TEST("a test run from another folder, writing in its own") {
    Vkm::Test::writeText(Vkm::Test::scratch() / "kept.txt", "written");
    CHECK(false);
}

TEST("a test run again, writing in its folder") {
    Vkm::Test::writeText(Vkm::Test::scratch() / "kept.txt", "written");
    CHECK(false);
}
