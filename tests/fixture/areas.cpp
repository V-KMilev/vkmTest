// Tests whose files, as #line names them, are in folders under tests/, where a suite with no VKM_TEST_SUITE takes their areas from.

#include "vkm_test/check.h"

#line 100 "/game/tests/render/opengl/gpu.cpp"
TEST("a test in a folder below its area") {}

#line 200 "C:\\game\\tests\\physics\\contacts.cpp"
TEST("a test whose path takes backslashes") {}

#line 300 "/game/tests/fixture/tests/net/lockstep.cpp"
TEST("a test under two tests folders, in the last one's area") {}
