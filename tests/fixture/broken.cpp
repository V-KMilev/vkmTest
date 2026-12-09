// A suite the runner refuses, for tests/run.cmake and tests/discovery.cmake: two tests of one name, areas discovery cannot carry (a name it cannot does not compile: test_names.cpp), tests that would share a folder or have none, tests with no area, and its hooks set twice.

#include "vkm_test/check.h"
#include "vkm_test/hooks.h"

namespace {

const Vkm::Test::Hooks g_first(nullptr, nullptr, nullptr);
const Vkm::Test::Hooks g_second(nullptr, nullptr, nullptr);

} // namespace

TEST("a name two tests have") {}

TEST("a name two tests have") {}

TEST("a name like another as far as a folder's name keeps it, which is eighty characters: one") {}

TEST("a name like another as far as a folder's name keeps it, which is eighty characters: two") {}

TEST("a name in one case") {}

TEST("A name in one case") {}

TEST("- -") {}

#line 1000 "/nowhere/broken.cpp"
TEST("a test in no folder under tests/") {}

#line 2000 "/home/tests/game/tests/misplaced.cpp"
TEST("a test right in tests/, under another tests/") {}

#line 3000 "/home/tests/semi;colon/broken.cpp"
TEST("a test whose area discovery cannot carry") {}

#line 4000 "/home/tests/square[bracket/broken.cpp"
TEST("another test whose area discovery cannot carry") {}
