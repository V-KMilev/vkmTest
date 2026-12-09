// check.h's checks where they hold, and how a failed one prints a value; what a failed check does to its test is run.cmake's to see (tests/CMakeLists.txt).

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include "vkm_test/check.h"
#include "vkm_test/scratch.h"

namespace {

// A vector as glm's is to the harness: two parts and an index.
struct Pair {
    float parts[2] = {0.0f, 0.0f};

    static constexpr int length() { return 2; }
    float operator[](int i) const { return parts[i]; }
};

// A quaternion as glm's is to the harness: four parts, indexed, and a negation.
struct Quat {
    float parts[4] = {1.0f, 0.0f, 0.0f, 0.0f};

    static constexpr int length() { return 4; }
    float operator[](int i) const { return parts[i]; }
    Quat operator-() const { return {{-parts[0], -parts[1], -parts[2], -parts[3]}}; }
};

enum class Kind {
    Plain = 3,
};

struct Opaque {};

// glm's vectors and matrices as the harness meets them, in a namespace that also declares what the harness calls, distance as glm does, show and holds: the checks call their own.
namespace Lookalike {

struct Vec {
    float parts[2] = {0.0f, 0.0f};

    static constexpr int length() { return 2; }
    float operator[](int i) const { return parts[i]; }
    bool operator==(const Vec& other) const {
        return parts[0] == other.parts[0] && parts[1] == other.parts[1];
    }
    explicit operator bool() const { return parts[0] != 0.0f || parts[1] != 0.0f; }
};

struct Mat {
    Vec columns[2];

    static constexpr int length() { return 2; }
    const Vec& operator[](int i) const { return columns[i]; }
};

// A tolerance of a type of its own, as a unit's would be.
struct Tolerance {
    float value = 0.0f;

    explicit operator double() const { return value; }
};

template<typename T>
double distance(const T&, const T&) {
    return -1.0;
}

template<typename T>
std::string show(const T&) {
    return "lookalike";
}

template<typename L, typename R, typename Compare>
bool holds(const L&, const R&, Compare) {
    return false;
}

} // namespace Lookalike

} // namespace

TEST("show prints a bool as a word, enums and bytes as numbers, strings quoted, pointers as addresses or null, floats whole, arrays item by item") {
    const char* none = nullptr;
    const uint8_t bytes[] = {65, 66, 0};
    const uint8_t raw[]   = {65, 66, 67};
    std::ostringstream address;
    address << static_cast<const void*>(bytes);
    CHECK(Vkm::Test::show(true) == "true");
    CHECK(Vkm::Test::show(Kind::Plain) == "3");
    CHECK(Vkm::Test::show(uint8_t{65}) == "65");
    CHECK(Vkm::Test::show(int8_t{-3}) == "-3");
    CHECK(Vkm::Test::show(std::string("text")) == "\"text\"");
    CHECK(Vkm::Test::show(std::string_view("text")) == "\"text\"");
    CHECK(Vkm::Test::show("text") == "\"text\"");
    CHECK(Vkm::Test::show(none) == "null");
    CHECK(Vkm::Test::show(1.5f) == "1.5");
    CHECK(Vkm::Test::show(0.1 + 0.2) != Vkm::Test::show(0.3));
    CHECK(Vkm::Test::show(static_cast<const uint8_t*>(bytes)) == address.str());
    CHECK(Vkm::Test::show(raw) == "{65, 66, 67}");
    CHECK(Vkm::Test::show(static_cast<const int*>(nullptr)) == "null");
}

TEST("a failed check's line shows a control byte or DEL by its hex code") {
    CHECK(Vkm::Test::Detail::oneLine("a\tb\x7f" "c") == "a\\x09b\\x7fc");
}

TEST("show prints an indexed value part by part and a container's first 64 items") {
    CHECK(Vkm::Test::show(Pair{{1.0f, 2.5f}}) == "(1, 2.5)");
    CHECK(Vkm::Test::show(std::vector<int>{1, 2, 3}) == "{1, 2, 3}");

    const std::vector<int> many(70, 7);
    const std::string shown = Vkm::Test::show(many);
    CHECK(shown.substr(shown.size() - 10) == "7, 7, ...}");
    CHECK(static_cast<int>(std::count(shown.begin(), shown.end(), '7')) == 64);
}

TEST("a name discovery can list holds no character that splits its list or moves where it splits, and may hold any other") {
    for (const char* name : {"a;b", "a[b", "a]b", "a\\b", "a\rb", "a\nb"}) {
        CHECK(!Vkm::Test::Detail::listable(name));
    }
    CHECK(Vkm::Test::Detail::listable("a name, 'quoted', \"quoted\", (in parts) {braced}: #1 $2 ~ | & ?"));
}

TEST("show prints a value it cannot as a question mark") { CHECK(Vkm::Test::show(Opaque{}) == "?"); }

TEST("CHECK_NEAR holds within its tolerance as written: numbers of either sign, an infinity, each part of an indexed value") {
    const float infinity = std::numeric_limits<float>::infinity();
    CHECK_NEAR(1.0f, 1.0005f, 1e-3f);
    CHECK_NEAR(1, 1.0005, 1e-3f);
    CHECK_NEAR(-1, 1u, 2.0f);
    CHECK_NEAR(0.0, 0.7, 0.7);
    CHECK_NEAR(0, 16777217, 16777217);
    CHECK_NEAR(infinity, infinity, 0.0f);
    CHECK_NEAR((Pair{{1.0f, 2.0f}}), (Pair{{1.0005f, 1.9995f}}), 1e-3f);
}

TEST("the checks call their own functions, never ones a value's namespace declares, as glm declares distance") {
    const Lookalike::Vec one  = {{1.0f, 2.0f}};
    const Lookalike::Mat both = {{one, one}};
    CHECK(one);
    CHECK(one == one);
    CHECK_NEAR(one, one, 0.0f);
    CHECK_NEAR(both, both, 0.0f);
    CHECK_NEAR(one, one, Lookalike::Tolerance{});
    CHECK(Vkm::Test::show(both) == "((1, 2), (1, 2))");
    CHECK(Vkm::Test::show(std::vector<Lookalike::Vec>{one}) == "{(1, 2)}");
}

TEST("integers compare by their values, whatever their signs") {
    const int minusOne = -1;
    const unsigned one = 1;
    const size_t three = 3;
    CHECK(minusOne < one);
    CHECK(one > minusOne);
    CHECK(minusOne != one);
    CHECK(minusOne <= one);
    CHECK(one >= minusOne);
    CHECK(three == 3);
}

TEST("a CHECK, REQUIRE or CHECK_NEAR that holds prints nothing, so it allocates nothing") {
    const std::string text(100, 'x');
    const std::vector<int> many(100, 7);
    const uint64_t before = Vkm::Test::allocations();
    CHECK(text == text);
    CHECK(many == many);
    CHECK(text.size() == many.size());
    REQUIRE(text == text);
    CHECK_NEAR(1.0, 1.0005, 1e-3);
    const uint64_t after = Vkm::Test::allocations();
    CHECK(after == before);
}

TEST("a REQUIRE that holds goes on") {
    bool reached = false;
    REQUIRE(1 + 1 == 2);
    reached = true;
    CHECK(reached);
}

TEST("nearerSign turns a quaternion's negation back, so q and -q compare as one rotation") {
    const Quat turned = {{0.5f, 0.5f, 0.5f, 0.5f}};
    const Quat other;
    CHECK_NEAR(Vkm::Test::nearerSign(-turned, turned), turned, 0.0f);
    CHECK_NEAR(Vkm::Test::nearerSign(turned, turned), turned, 0.0f);
    CHECK(Vkm::Test::nearerSign(other, turned)[0] == 1.0f);
}
