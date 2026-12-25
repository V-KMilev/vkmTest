#pragma once

// How to write a test:
//
//     TEST("a line logged parses back as written") {
//         ...
//         CHECK(line->message == "hello");
//         CHECK_NEAR(gain, 0.5f, 0.01f);
//     }
//
// The name says what works. A test goes on after a failed CHECK, and stops at a failed REQUIRE.

#include <cstddef>
#include <cstdio>
#include <cstdint>
#include <functional>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace Vkm::Test {

/**
 * @brief Thrown to end a test as failed, and caught by the runner.
 *
 * A suite may throw it too. The test fails even when no check failed before.
 */
struct Stop {};

/**
 * @brief Count a failed check, and print where it is and what failed.
 *
 * In a child of inChild, it ends the child at once.
 *
 * @param file The check's file; empty when the test as a whole failed.
 * @param line The check's line; not used when @p file is empty.
 * @param what What failed, printed as it is given.
 */
void fail(const char* file, int line, const std::string& what);

namespace Detail {

using Body = void (*)();

/// Adds a test to the binary's tests, at static initialization.
struct Registration {
    /**
     * @brief Register @p body as the test @p name.
     *
     * @param suite VKM_TEST_SUITE, or null when the suite defines none. The area then comes from @p file (docs/how-it-works.md, "A test's name").
     * @param file  The test's file, as __FILE__ gives it.
     * @param name  What works, which is the test's name after its area and ": ".
     * @param body  The test's body.
     */
    Registration(const char* suite, const char* file, const char* name, Body body);
};

/**
 * @brief Whether @p name can stand in the list of tests that discovery reads.
 *
 * CMake splits that list at a line's end and at a ';', but not after a '\' or between '[' and ']'.
 */
constexpr bool listable(std::string_view name) {
    return name.find_first_of(";[]\\\r\n") == std::string_view::npos;
}

/// Whether T is a floating-point type that a Real can be.
template<typename T>
inline constexpr bool REAL = std::is_same_v<std::remove_cv_t<T>, float> || std::is_same_v<std::remove_cv_t<T>, double>
    || std::is_same_v<std::remove_cv_t<T>, long double>;

/**
 * @brief Whether a check compares an L and an R as Reals.
 *
 * Any other floating-point type, such as C++23's std::float64_t, is compared by its own operators.
 */
template<typename L, typename R, bool = std::is_arithmetic_v<L> && std::is_arithmetic_v<R>>
inline constexpr bool REALS = false;
template<typename L, typename R>
inline constexpr bool REALS<L, R, true> = REAL<std::common_type_t<L, R>>;

/**
 * @brief A floating-point value of a check, known by where it is.
 *
 * A suite built with -ffast-math takes every value for a number, so this header never looks at one. The library reads it, and is built to see a NaN.
 */
struct Real {
    enum class Type : uint8_t {
        Float,
        Double,
        LongDouble,
    };

    template<typename T, typename = std::enable_if_t<REAL<T>>>
    Real(const T& value)
        : at(&value)
        , type(
            std::is_same_v<std::remove_cv_t<T>, float>        ? Type::Float
                : std::is_same_v<std::remove_cv_t<T>, double> ? Type::Double
                                                              : Type::LongDouble
        ) {}

    const volatile void* at;
    Type                 type;
};

/// How one value lies to another; None when one of them is NaN.
enum class Order : int {
    Less    = -1,
    Equal   = 0,
    Greater = 1,
    None    = 2,
};

Order order(Real left, Real right);

/**
 * @brief Widen @p most to how far apart @p left and @p right are, if that is more.
 *
 * It becomes NaN when one of them is NaN, and then stays NaN.
 */
void widen(double& most, Real left, Real right);

/// Give @p value as text with as many digits as its type needs to tell any two values apart.
std::string text(Real value);

/// Give @p value itself when it can be a Real, and anything else as a @p Common.
template<typename Common, typename T>
decltype(auto) asReal(const T& value) {
    if constexpr (REAL<T>) return (value);
    else return static_cast<Common>(value);
}

template<typename T>
using Streamed = decltype(std::declval<std::ostream&>() << std::declval<const T&>());
template<typename T, typename = void>
inline constexpr bool STREAMS = false;
template<typename T>
inline constexpr bool STREAMS<T, std::void_t<Streamed<T>>> = true;

/// A vector, quaternion or matrix, as glm's are: it has a static length and an index.
template<typename T>
using Indexed = decltype(std::declval<const T&>()[0]);
template<typename T, typename = void>
inline constexpr bool INDEXED = false;
template<typename T>
inline constexpr bool INDEXED<T, std::void_t<decltype(T::length()), Indexed<T>>> = true;

/**
 * @brief A container.
 *
 * show() tries streaming first, because a path is both, and its parts are paths again.
 */
template<typename T, typename = void>
inline constexpr bool LISTED = false;
template<typename T>
inline constexpr bool LISTED<T, std::void_t<decltype(std::begin(std::declval<const T&>())),
                                            decltype(std::end(std::declval<const T&>()))>> = true;

} // namespace Detail

/**
 * @brief Give the text that a failed check prints for a value.
 *
 * The first rule that fits decides:
 *   - a float, double or long double: as many digits as tell it from any other value of its type
 *   - a bool: true or false
 *   - an enum, a uint8_t or an int8_t: its number
 *   - a string or a C string: in quotes, and null for a null C string
 *   - a pointer to an object: its address, or null
 *   - an indexed value, such as glm's vectors, quaternions and matrices: part by part
 *   - anything else with an operator<<, but not an array: through it
 *   - a container: its first 64 items, and "..." when it has more
 *   - any other value: "?"
 *
 * @param value Any value.
 * @return Its text.
 */
template<typename T>
std::string show(const T& value) {
    std::ostringstream out;
    if constexpr (Detail::REAL<T>) {
        out << Detail::text(value);
    } else if constexpr (std::is_same_v<T, bool>) {
        out << (value ? "true" : "false");
    } else if constexpr (std::is_enum_v<T>) {
        out << static_cast<long long>(value);
    } else if constexpr (std::is_same_v<T, std::string> || std::is_same_v<T, std::string_view>) {
        out << '"' << value << '"';
    } else if constexpr (std::is_convertible_v<T, const char*>) {
        const char* text = value;
        if (text) out << '"' << text << '"';
        else out << "null";
    } else if constexpr (std::is_pointer_v<T> && std::is_object_v<std::remove_pointer_t<T>>) {
        // A stream would read a byte pointer as text, past the bytes it points at.
        if (value) out << static_cast<const void*>(value);
        else out << "null";
    } else if constexpr (std::is_same_v<T, uint8_t> || std::is_same_v<T, int8_t>) {
        out << static_cast<int>(value);
    } else if constexpr (Detail::INDEXED<T>) {
        out << "(";
        for (int i = 0; i < static_cast<int>(T::length()); ++i) {
            out << (i ? ", " : "") << Test::show(value[i]);
        }
        out << ")";
    } else if constexpr (Detail::STREAMS<T> && !std::is_array_v<T>) {
        // Not an array, because a stream would read a byte array as text, past its end.
        out << value;
    } else if constexpr (Detail::LISTED<T>) {
        int count = 0;
        out << "{";
        for (const auto& item : value) {
            if (count == 64) {
                out << ", ...";
                break;
            }
            out << (count++ ? ", " : "") << Test::show(item);
        }
        out << "}";
    } else {
        out << "?";
    }
    return out.str();
}

namespace Detail {

// CHECK(a == b) expands to `Decompose{} <= a == b`, which C++ groups as `(Decompose{} <= a) == b`, so both sides are kept.
/// Integers compare by value whatever their signs.
template<typename T>
inline constexpr bool INTEGER = std::is_integral_v<T> && !std::is_same_v<T, bool>;
template<typename L, typename R>
inline constexpr bool MIXED_SIGNS = INTEGER<L> && INTEGER<R> && std::is_signed_v<L> != std::is_signed_v<R>;

/// Whether @p compare holds between @p left and @p right, where a negative integer is below every unsigned one.
template<typename L, typename R, typename Compare>
bool holds(const L& left, const R& right, Compare compare) {
    if constexpr (MIXED_SIGNS<L, R>) {
        if constexpr (std::is_signed_v<L>) {
            if (left < 0) return compare(-1, 0);
        } else if (right < 0) {
            return compare(0, -1);
        }
        return compare(static_cast<unsigned long long>(left), static_cast<unsigned long long>(right));
    } else if constexpr (REALS<L, R>) {
        using Common = std::common_type_t<L, R>;
        const Order found = Detail::order(Detail::asReal<Common>(left), Detail::asReal<Common>(right));
        // A NaN differs from every value, and != is the one comparison that holds both ways round.
        if (found == Order::None) return compare(0, 1) && compare(1, 0);
        return compare(static_cast<int>(found), 0);
    } else {
        return static_cast<bool>(compare(left, right));
    }
}

/// Whether a comparison held, and its two sides.
template<typename L, typename R>
struct Compared {
    bool        held = false;
    const L&    left;
    const char* op = nullptr;
    const R&    right;
};

template<typename L>
struct Left {
    const L& value;

#define VKM_TEST_COMPARE(op, Compare)                                                    \
    template<typename R>                                                                 \
    Compared<L, R> operator op(const R& right) const {                                   \
        return {Detail::holds(value, right, std::Compare<>{}), value, #op, right};       \
    }
    VKM_TEST_COMPARE(==, equal_to)
    VKM_TEST_COMPARE(!=, not_equal_to)
    VKM_TEST_COMPARE(<, less)
    VKM_TEST_COMPARE(<=, less_equal)
    VKM_TEST_COMPARE(>, greater)
    VKM_TEST_COMPARE(>=, greater_equal)
#undef VKM_TEST_COMPARE
};

struct Decompose {
    template<typename L>
    Left<L> operator<=(const L& value) const { return {value}; }
};

template<typename L>
bool held(const Left<L>& alone) {
    if constexpr (REAL<L>) return Detail::order(alone.value, 0.0) != Order::Equal;
    else return static_cast<bool>(alone.value);
}

template<typename L, typename R>
bool held(const Compared<L, R>& compared) {
    return compared.held;
}

/**
 * @brief Two containers with an index whose items are equal or not.
 *
 * A value that prints itself, such as a text, is none.
 */
template<typename L, typename R, typename = void>
inline constexpr bool ALIGNED = false;
template<typename L, typename R>
inline constexpr bool ALIGNED<L, R, std::void_t<Indexed<L>, Indexed<R>,
                                                decltype(static_cast<bool>(*std::begin(std::declval<const L&>()) == *std::begin(std::declval<const R&>())))>> =
    LISTED<L> && LISTED<R> && !STREAMS<L> && !STREAMS<R>;

/**
 * @brief Say how many items two containers have, and where they first differ.
 *
 * Empty when no item does.
 */
template<typename L, typename R>
std::string difference(const L& left, const R& right) {
    const auto leftEnd  = std::end(left);
    const auto rightEnd = std::end(right);
    auto   a  = std::begin(left);
    auto   b  = std::begin(right);
    size_t at = 0;
    // Only != and ++, because an end may be a sentinel of another type.
    for (; a != leftEnd && b != rightEnd && Detail::holds(*a, *b, std::equal_to<>{}); ++a, ++b) ++at;
    const bool leftGoesOn  = a != leftEnd;
    const bool rightGoesOn = b != rightEnd;
    if (!leftGoesOn && !rightGoesOn) return {};
    const std::string items = (leftGoesOn ? Test::show(*a) : "none") + " and " + (rightGoesOn ? Test::show(*b) : "none");
    size_t leftSize = at;
    for (; a != leftEnd; ++a) ++leftSize;
    size_t rightSize = at;
    for (; b != rightEnd; ++b) ++rightSize;
    return ", " + std::to_string(leftSize) + " and " + std::to_string(rightSize) + " items that differ at [" + std::to_string(at) + "]: " + items;
}

template<typename L>
std::string seen(const Left<L>& alone) {
    return Test::show(alone.value);
}

template<typename L, typename R>
std::string seen(const Compared<L, R>& compared) {
    const std::string sides = Test::show(compared.left) + " " + compared.op + " " + Test::show(compared.right);
    if constexpr (ALIGNED<L, R>) return sides + Detail::difference(compared.left, compared.right);
    else return sides;
}

/// Print that the test waits for @p condition, as the test spells it.
void sayWait(const char* file, int line, const char* condition);

/// Let a millisecond pass.
void pause();

/// Put @p text on one line: each control byte in it becomes \xNN.
inline std::string oneLine(const std::string& text) {
    std::string line;
    for (const char c : text) {
        const unsigned char byte = static_cast<unsigned char>(c);
        if (byte >= 0x20 && byte != 0x7f) {
            line += c;
            continue;
        }
        char escaped[5];
        std::snprintf(escaped, sizeof(escaped), "\\x%02x", byte);
        line += escaped;
    }
    return line;
}

/// Widen @p most to how far apart @p a and @p b are in the part that differs most.
template<typename A, typename B>
void spread(double& most, const A& a, const B& b) {
    if constexpr (std::is_arithmetic_v<A> && std::is_arithmetic_v<B>) {
        Detail::widen(most, Detail::asReal<double>(a), Detail::asReal<double>(b));
    } else {
        for (int i = 0; i < static_cast<int>(A::length()); ++i) Detail::spread(most, a[i], b[i]);
    }
}

/// Report a CHECK or REQUIRE whose @p verdict did not hold, and say whether it held.
template<typename Verdict>
bool record(const char* file, int line, const char* macro, const char* expression, const Verdict& verdict) {
    if (Detail::held(verdict)) return true;
    const std::string saw = Detail::oneLine(Detail::seen(verdict));
    fail(file, line, std::string(macro) + "(" + expression + ") with " + saw);
    return false;
}

/**
 * @brief Report a CHECK_NEAR whose @p left and @p right are more than @p tolerance apart in any part.
 *
 * @p a, @p b and @p within are the three as the test spells them.
 */
template<typename A, typename B, typename Tolerance>
void checkNear(
    const char* file,
    int line,
    const char* a,
    const char* b,
    const char* within,
    const A& left,
    const B& right,
    const Tolerance& tolerance
) {
    // Two numbers are subtracted as doubles, so integers of different signs subtract by their values. Anything else is compared in the type that both sides convert to.
    double apart = 0.0;
    if constexpr (std::is_arithmetic_v<A> && std::is_arithmetic_v<B>) {
        Detail::spread(apart, left, right);
    } else {
        using T = std::common_type_t<A, B>;
        Detail::spread(apart, static_cast<T>(left), static_cast<T>(right));
    }
    const Order reach = Detail::order(apart, Detail::asReal<double>(tolerance));
    if (reach == Order::Less || reach == Order::Equal) return;
    const std::string sides      = Detail::oneLine(Test::show(left) + " and " + Test::show(right));
    const std::string gap        = Test::show(apart) + " apart, more than " + Test::show(tolerance);
    const std::string expression = std::string("CHECK_NEAR(") + a + ", " + b + ", " + within + ")";
    fail(file, line, expression + " with " + sides + ", " + gap);
}

} // namespace Detail

/**
 * @brief Give @p value or its negation, whichever is nearer to @p reference.
 *
 * A unit quaternion's q and -q are the same rotation, but CHECK_NEAR compares part by part:
 *
 *     CHECK_NEAR(Vkm::Test::nearerSign(rotation, expected), expected, 1e-5f);
 */
template<typename T>
T nearerSign(const T& value, const T& reference) {
    const T negated = -value;
    double turned = 0.0;
    double kept   = 0.0;
    Detail::spread(turned, negated, reference);
    Detail::spread(kept, value, reference);
    return Detail::order(turned, kept) == Detail::Order::Less ? negated : value;
}

} // namespace Vkm::Test

/**
 * @brief Join two tokens after they expand, as for a suite's own macro that wraps TEST.
 */
#define VKM_TEST_JOIN(a, b) VKM_TEST_JOIN2(a, b)
#define VKM_TEST_JOIN2(a, b) a##b

/// The suite's name, or null when its target defines no VKM_TEST_SUITE.
#if defined(VKM_TEST_SUITE)
    #define VKM_TEST_SUITE_OR_NONE VKM_TEST_SUITE
#else
    #define VKM_TEST_SUITE_OR_NONE nullptr
#endif

#define TEST(name)                                                                              \
    static_assert(                                                                              \
        ::Vkm::Test::Detail::listable(name),                                                    \
        "a test's name holds ';', '[', ']', '\\' or a line break: discovery cannot list it"     \
    );                                                                                          \
    namespace {                                                                                 \
    struct VKM_TEST_JOIN(VkmTest, __LINE__) {                                                   \
        static void vkmTestBody();                                                              \
    };                                                                                          \
    const ::Vkm::Test::Detail::Registration VKM_TEST_JOIN(vkmTestAt, __LINE__)(                 \
        VKM_TEST_SUITE_OR_NONE,                                                                 \
        __FILE__,                                                                               \
        name,                                                                                   \
        &VKM_TEST_JOIN(VkmTest, __LINE__)::vkmTestBody                                          \
    );                                                                                          \
    }                                                                                           \
    void VKM_TEST_JOIN(VkmTest, __LINE__)::vkmTestBody()

/**
 * @brief The call that CHECK and REQUIRE make.
 *
 * It gets the expression as the test spells it, before the macros in it expand.
 */
#define VKM_TEST_RECORD(macro, expression, ...)                                                 \
    ::Vkm::Test::Detail::record(                                                                \
        __FILE__,                                                                               \
        __LINE__,                                                                               \
        macro,                                                                                  \
        expression,                                                                             \
        ::Vkm::Test::Detail::Decompose{} <= __VA_ARGS__                                         \
    )

// Statements, so each can turn off -Wparentheses for itself, which asks about the grouping that Decompose relies on. They declare nothing, so one can stand in a lambda inside another.
#define CHECK(...)                                                                              \
    do {                                                                                        \
        _Pragma("GCC diagnostic push")                                                          \
        _Pragma("GCC diagnostic ignored \"-Wparentheses\"")                                     \
        (void)VKM_TEST_RECORD("CHECK", #__VA_ARGS__, __VA_ARGS__);                              \
        _Pragma("GCC diagnostic pop")                                                           \
    } while (false)

#define REQUIRE(...)                                                                            \
    do {                                                                                        \
        _Pragma("GCC diagnostic push")                                                          \
        _Pragma("GCC diagnostic ignored \"-Wparentheses\"")                                     \
        if (!VKM_TEST_RECORD("REQUIRE", #__VA_ARGS__, __VA_ARGS__)) throw ::Vkm::Test::Stop{};  \
        _Pragma("GCC diagnostic pop")                                                           \
    } while (false)

#define CHECK_NEAR(a, b, tolerance)                                                             \
    ::Vkm::Test::Detail::checkNear(__FILE__, __LINE__, #a, #b, #tolerance, (a), (b), (tolerance))

/**
 * @brief Wait until a condition holds, looking again every millisecond.
 *
 * It has no limit: the suite's TIMEOUT or ctest --timeout stops a test that waits for what never comes (docs/how-it-works.md, "vkm_discover_tests"). A wait that does not end at the first look prints the condition, so the output of a stopped test says what it waited for.
 */
#define WAIT_FOR(...)                                                                           \
    do {                                                                                        \
        if (__VA_ARGS__) break;                                                                 \
        ::Vkm::Test::Detail::sayWait(__FILE__, __LINE__, #__VA_ARGS__);                         \
        do {                                                                                    \
            ::Vkm::Test::Detail::pause();                                                       \
        } while (!(__VA_ARGS__));                                                               \
    } while (false)
