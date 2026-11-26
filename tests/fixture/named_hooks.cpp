// Compiled, never linked. With VKM_TEST_SETUP_ALONE it names only setUp, which must not compile.

#include "vkm_test/hooks.h"

namespace {

void openLog(const Vkm::Test::Case&) {}

#if defined(VKM_TEST_SETUP_ALONE)
const Vkm::Test::Hooks g_hooks(openLog);
#else
const Vkm::Test::Hooks g_hooks(openLog, nullptr, nullptr);
#endif

} // namespace
