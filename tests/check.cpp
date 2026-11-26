// Tests the checks where they hold, and how a failed check prints a value. run.cmake tests what a failed check does to its test.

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

/// All that the harness asks of a vector, as glm's has it.
struct Pair {
    float parts[2] = {0.0f, 0.0f};

    static constexpr int length() { return 2; }
    float operator[](int i) const { return parts[i]; }
};

/// All that nearerSign and CHECK_NEAR ask of a quaternion, as glm's has it.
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

/// What a JSON library makes of a plain number: it prints itself, and its one item is the number again.
struct Scalar {
    int value = 0;

    const Scalar* begin() const { return this; }
    const Scalar* end() const { return this + 1; }
    const Scalar& operator[](size_t) const { return *this; }
    bool operator==(const Scalar& other) const { return value == other.value; }
};

std::ostream& operator<<(std::ostream& out, const Scalar& scalar) { return out << scalar.value; }

/// Values under keys, whose entries have no operator==.
struct Store {
    struct Entry {
        int key   = 0;
        int value = 0;
    };
    std::vector<Entry> entries;

    auto begin() const { return entries.begin(); }
    auto end() const { return entries.end(); }
    int operator[](int key) const { return entries.at(static_cast<size_t>(key)).value; }
    bool operator==(const Store& other) const { return entries.size() == other.entries.size(); }
};

/// A container whose end is a sentinel of another type, as a range for allows.
struct Bounded {
    struct End {};
    struct Walk {
        const int* at   = nullptr;
        const int* last = nullptr;

        int operator*() const { return *at; }
        Walk& operator++() {
            ++at;
            return *this;
        }
        bool operator!=(End) const { return at != last; }
    };
    std::vector<int> items;

    Walk begin() const { return {items.data(), items.data() + items.size()}; }
    End end() const { return {}; }
    int operator[](size_t at) const { return items[at]; }
    bool operator==(const Bounded& other) const { return items == other.items; }
};

/// A value whose operator== gives a mask, as a SIMD type's does, and not a bool.
struct Lane {
    struct Mask {};
    int value = 0;

    Mask operator==(const Lane&) const { return {}; }
};

std::ostream& operator<<(std::ostream& out, const Lane& lane) { return out << lane.value; }

struct Lanes {
    std::vector<Lane> lanes;

    auto begin() const { return lanes.begin(); }
    auto end() const { return lanes.end(); }
    const Lane& operator[](size_t at) const { return lanes[at]; }
    bool operator==(const Lanes& other) const { return lanes.size() == other.lanes.size(); }
};

// This namespace declares functions with the names of the harness's own: distance, as glm does, show and holds. The checks must still call their own.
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

/// A tolerance that has a type of its own, as a unit's would.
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

TEST("show() prints every kind of plain value in a readable form") {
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

TEST("show() prints enough digits to tell a long double from the next one") {
    const long double one = 1.0L;
    CHECK(Vkm::Test::show(1.5L) == "1.5");
    CHECK(Vkm::Test::show(-0.25L) == "-0.25");
    CHECK(Vkm::Test::show(one + std::numeric_limits<long double>::epsilon()) != Vkm::Test::show(one));
}

TEST("show() prints an indexed value part by part, and at most 64 items of a container") {
    CHECK(Vkm::Test::show(Pair{{1.0f, 2.5f}}) == "(1, 2.5)");
    CHECK(Vkm::Test::show(std::vector<int>{1, 2, 3}) == "{1, 2, 3}");

    const std::vector<int> many(70, 7);
    const std::string shown = Vkm::Test::show(many);
    CHECK(shown.substr(shown.size() - 10) == "7, 7, ...}");
    CHECK(static_cast<int>(std::count(shown.begin(), shown.end(), '7')) == 64);
}

TEST("a failed check of two containers says where they first differ, also past what show() prints") {
    const auto saw = [](const auto& compared) {
        const std::string text = Vkm::Test::Detail::seen(compared);
        const size_t at = text.rfind("}, ");
        return at == std::string::npos ? std::string() : text.substr(at + 3);
    };
    const Vkm::Test::Detail::Decompose check;

    const std::vector<int> sevens(512, 7);
    std::vector<int> other = sevens;
    other[300] = 8;
    CHECK(saw((check <= sevens) == other) == "512 and 512 items that differ at [300]: 7 and 8");
    other.assign(400, 7);
    CHECK(saw((check <= sevens) == other) == "512 and 400 items that differ at [400]: 7 and none");
    CHECK(saw((check <= other) == sevens) == "400 and 512 items that differ at [400]: none and 7");
    CHECK(saw((check <= sevens) != sevens) == "");

    const std::vector<float> nan = {1.0f, std::numeric_limits<float>::quiet_NaN()};
    CHECK(saw((check <= nan) == nan).find("2 and 2 items that differ at [1]: ") == 0);

    const std::vector<std::vector<int>> rows      = {{1}, {2, 3}};
    const std::vector<std::vector<int>> otherRows = {{1}, {2, 4}};
    CHECK(saw((check <= rows) == otherRows) == "2 and 2 items that differ at [1]: {2, 3} and {2, 4}");

    const Bounded shorter{{1, 2}};
    const Bounded longer{{1, 3, 4}};
    CHECK(saw((check <= shorter) == longer) == "2 and 3 items that differ at [1]: 2 and 3");
}

TEST("a failed check of two values that are no plain container shows both as they are") {
    const Vkm::Test::Detail::Decompose check;
    const Scalar one{1};
    const Scalar two{2};
    const Store  empty;
    const Store  filled{{{1, 2}}};
    const Lanes  lane{{{1}}};
    const Lanes  lanes{{{1}, {2}}};
    CHECK(Vkm::Test::Detail::seen((check <= one) == two) == "1 == 2");
    CHECK(Vkm::Test::Detail::seen((check <= empty) == filled) == "{} == {?}");
    CHECK(Vkm::Test::Detail::seen((check <= lane) == lanes) == "{1} == {1, 2}");
}

TEST("a wait allocates no memory, however long it lasts") {
    int looks = 0;
    const uint64_t before = Vkm::Test::allocations();
    WAIT_FOR(++looks == 3);
    CHECK(Vkm::Test::allocations() == before);
}

TEST("listable() refuses a name with a character that would split CTest's list of tests") {
    for (const char* name : {"a;b", "a[b", "a]b", "a\\b", "a\rb", "a\nb"}) {
        CHECK(!Vkm::Test::Detail::listable(name));
    }
    CHECK(Vkm::Test::Detail::listable("a name, 'quoted', \"quoted\", (in parts) {braced}: #1 $2 ~ | & ?"));
}

TEST("show() prints a question mark for a value that it cannot print") { CHECK(Vkm::Test::show(Opaque{}) == "?"); }

TEST("CHECK_NEAR holds when two values are no further apart than the tolerance") {
    const float infinity = std::numeric_limits<float>::infinity();
    CHECK_NEAR(1.0f, 1.0005f, 1e-3f);
    CHECK_NEAR(1, 1.0005, 1e-3f);
    CHECK_NEAR(-1, 1u, 2.0f);
    CHECK_NEAR(0.0, 0.7, 0.7);
    CHECK_NEAR(0, 16777217, 16777217);
    CHECK_NEAR(infinity, infinity, 0.0f);
    CHECK_NEAR((Pair{{1.0f, 2.0f}}), (Pair{{1.0005f, 1.9995f}}), 1e-3f);
}

TEST("the checks never call a function from the namespace of the value they check") {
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

TEST("integers compare by value, whatever their signs") {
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

#if defined(__SIZEOF_FLOAT128__)
TEST("a number of a wider type than long double is compared as that type") {
    __extension__ typedef __float128 Quad;
    const Quad quarter = 0.25;
    const Quad above   = quarter + static_cast<Quad>(1e-30);
    CHECK(quarter == 0.25);
    CHECK(quarter < 1.0f);
    CHECK(above != 0.25L);
}
#endif

TEST("a check that holds allocates no memory") {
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

TEST("with nearerSign(), a quaternion and its negation compare as the same rotation") {
    const Quat turned = {{0.5f, 0.5f, 0.5f, 0.5f}};
    const Quat other;
    CHECK_NEAR(Vkm::Test::nearerSign(-turned, turned), turned, 0.0f);
    CHECK_NEAR(Vkm::Test::nearerSign(turned, turned), turned, 0.0f);
    CHECK(Vkm::Test::nearerSign(other, turned)[0] == 1.0f);
}
