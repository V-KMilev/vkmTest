// Built with -ffast-math, under which the compiler takes every value in this file for a number. Each check with a NaN in it must still fail, except nan != nan.

#include <cstdint>
#include <cstring>

#include "vkm_test/check.h"

namespace {

/// All that the harness asks of a vector, as glm's has it.
struct Pair {
    float parts[2] = {0.0f, 0.0f};

    static constexpr int length() { return 2; }
    float operator[](int i) const { return parts[i]; }
};

/// The value whose bits are @p bits. They are read at run time, so the compiler cannot know the value.
float fromBits(uint32_t bits) {
    volatile uint32_t source = bits;
    const uint32_t read = source;
    float value = 0.0f;
    std::memcpy(&value, &read, sizeof(value));
    return value;
}

} // namespace

TEST("a CHECK_NEAR with a NaN in it, under -ffast-math") {
    const float  nan     = fromBits(0x7fc00000u);
    const double wide    = nan;
    const float  one     = 1.0f;
    const Pair   withNaN = {{nan, 0.0f}};
    const Pair   zero;
    CHECK_NEAR(nan, one, 1.0f);
    CHECK_NEAR(one, wide, 1.0f);
    CHECK_NEAR(nan, nan, 1.0f);
    CHECK_NEAR(1, nan, 1.0f);
    CHECK_NEAR(withNaN, zero, 1.0f);
    CHECK_NEAR(one, one, nan);
}

TEST("a CHECK with a NaN in it, under -ffast-math") {
    const float  nan  = fromBits(0x7fc00000u);
    const double wide = nan;
    const float  one  = 1.0f;
    CHECK(nan == nan);
    CHECK(nan == one);
    CHECK(nan < one);
    CHECK(nan <= one);
    CHECK(nan > one);
    CHECK(nan >= one);
    CHECK(one == wide);
    CHECK(nan == 1);
    CHECK(nan != nan);
    REQUIRE(nan == nan);
}

TEST("a CHECK on a subnormal number, under -ffast-math") {
    const float subnormal = fromBits(1u);
    const float zero      = fromBits(0u);
    CHECK(subnormal > zero);
    CHECK(subnormal == zero);
}

TEST("a CHECK_NEAR on an infinity, under -ffast-math") {
    const float infinity = fromBits(0x7f800000u);
    CHECK_NEAR(infinity, infinity, 0.0f);
    CHECK(infinity > 1.0f);
    CHECK_NEAR(infinity, 1.0f, 1.0f);
}
