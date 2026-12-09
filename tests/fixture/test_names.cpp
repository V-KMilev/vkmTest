// Compiled, never linked. With VKM_TEST_SEMICOLON the name holds a ';', which must not compile.

#include "vkm_test/check.h"

#if defined(VKM_TEST_SEMICOLON)
TEST("a name with a ; in it") {}
#else
TEST("a name with a comma, in it") {}
#endif
