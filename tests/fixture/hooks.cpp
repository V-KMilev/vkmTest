// The hooks of the fixture suite. They print when they run, for tests/run.cmake to find, and pick the tests that they end by name.

#include <cstdio>
#include <cstdlib>
#include <stdexcept>

#include "vkm_test/check.h"
#include "vkm_test/hooks.h"
#include "vkm_test/scratch.h"

namespace {

constexpr const char* SKIPPED_IN_SETUP = "a test whose setUp skips";
constexpr const char* ENDED_IN_TEARDOWN = "a test whose tearDown ends the process";
constexpr const char* FAILED_IN_TEARDOWN = "a test whose tearDown fails a REQUIRE";
constexpr const char* THROWN_IN_TEARDOWN = "a test that fails a check, and whose tearDown throws";
constexpr const char* SKIPPED_IN_TEARDOWN = "a test whose tearDown skips";
constexpr const char* THROWN_THEN_SKIPPED = "a test that throws, and whose tearDown skips";

void setUp(const Vkm::Test::Case& test) {
    std::printf("set up %s: %s\n", test.area.c_str(), test.name.c_str());
    if (test.name == SKIPPED_IN_SETUP) Vkm::Test::skip("skipped in setUp");
}

void tearDown(const Vkm::Test::Case& test) {
    std::printf("torn down %s: %s\n", test.area.c_str(), test.name.c_str());
    if (test.name == ENDED_IN_TEARDOWN) std::exit(0);
    if (test.name == FAILED_IN_TEARDOWN) REQUIRE(1 + 1 == 3);
    if (test.name == THROWN_IN_TEARDOWN) throw std::out_of_range("past the end of tearDown");
    if (test.name == SKIPPED_IN_TEARDOWN || test.name == THROWN_THEN_SKIPPED) Vkm::Test::skip("skipped in tearDown");
}

const Vkm::Test::Hooks g_hooks(setUp, nullptr, tearDown);

} // namespace

TEST(SKIPPED_IN_SETUP) { std::printf("in the body\n"); }

TEST(ENDED_IN_TEARDOWN) {}

TEST(FAILED_IN_TEARDOWN) { std::printf("in the body\n"); }

TEST(THROWN_IN_TEARDOWN) { CHECK(1 + 1 == 3); }

TEST(SKIPPED_IN_TEARDOWN) { std::printf("in the body\n"); }

TEST(THROWN_THEN_SKIPPED) { throw std::out_of_range("past the end"); }
