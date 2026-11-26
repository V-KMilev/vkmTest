// Compiled, never linked, by a ctest: a suite's hooks as written, all three named; with VKM_TEST_SETUP_ALONE, setUp alone, which must not compile.

#include "vkm_test/hooks.h"

namespace {

void openLog(const Vkm::Test::Case&) {}

#if defined(VKM_TEST_SETUP_ALONE)
const Vkm::Test::Hooks g_hooks(openLog);
#else
const Vkm::Test::Hooks g_hooks(openLog, nullptr, nullptr);
#endif

} // namespace
