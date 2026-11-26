// The fixture suite's hooks, which say when they run, for tests/run.cmake to find in a run's output; setUp skips one test, and tearDown ends the process in another, each picked by its name.

#include <cstdio>
#include <cstdlib>

#include "vkm_test/check.h"
#include "vkm_test/hooks.h"
#include "vkm_test/scratch.h"

namespace {

constexpr const char* SKIPPED_IN_SETUP = "a test whose setUp skips";
constexpr const char* ENDED_IN_TEARDOWN = "a test whose tearDown ends the process";

void setUp(const Vkm::Test::Case& test) {
    std::printf("set up %s: %s\n", test.area.c_str(), test.name.c_str());
    if (test.name == SKIPPED_IN_SETUP) Vkm::Test::skip("skipped in setUp");
}

void tearDown(const Vkm::Test::Case& test) {
    std::printf("torn down %s: %s\n", test.area.c_str(), test.name.c_str());
    if (test.name == ENDED_IN_TEARDOWN) std::exit(0);
}

const Vkm::Test::Hooks g_hooks(setUp, nullptr, tearDown);

} // namespace

TEST(SKIPPED_IN_SETUP) { std::printf("in the body\n"); }

TEST(ENDED_IN_TEARDOWN) {}
