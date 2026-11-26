// Compiled, never linked, by a ctest: a test whose name discovery can list; with VKM_TEST_SEMICOLON, one whose name holds a ';', which must not compile.

#include "vkm_test/check.h"

#if defined(VKM_TEST_SEMICOLON)
TEST("a name with a ; in it") {}
#else
TEST("a name with a comma, in it") {}
#endif
