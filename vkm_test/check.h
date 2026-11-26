#pragma once

// The one way to write a test (README.md, "Conventions"):
//
//     TEST("a line logged parses back as written") {
//         ...
//         CHECK(line->message == "hello");
//         CHECK_NEAR(gain, 0.5f, 0.01f);
//     }
//
// The name is the promise.
//
// A failed CHECK prints the expression and, for a comparison, both sides; it goes on, so one run shows every check that failed. REQUIRE stops the test, for a check the rest of it cannot run without.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <functional>
#include <iterator>
#include <limits>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace Vkm::Test {

/// Thrown by REQUIRE, or by whatever has failed the test and cannot go on, caught by the runner: the test ends there, failed, whether or not anything failed before.
struct Stop {};

/**
 * @brief Count a failed check and say where, what and with which values; in a child of inChild, end the child there.
 *
 * @param file The check's file; empty for the test as a whole, as a throw out of it or a call of the harness's own that failed.
 * @param line Its line; unread with an empty @p file.
 * @param what What failed, printed as given: a check's expression as written and the values it saw, on one line, or the text a suite or the harness itself gives.
 */
void fail(const char* file, int line, const std::string& what);

namespace Detail {

using Body = void (*)();

/// Adds the test that follows to the run, at static initialization.
struct Registration {
    /**
     * @brief Register @p body as the test @p name.
     *
     * @param suite The suite's name, VKM_TEST_SUITE, which prefixes every test's name in it; null where the suite defines none, and the test's area, the folder under the last tests/ in @p file's path, prefixes it instead.
     * @param file  The test's file, as __FILE__ gives it.
     * @param name  What works: the name after its area and ": ".
     * @param body  The test's body, which the runner calls in the test's own process.
     */
    Registration(const char* suite, const char* file, const char* name, Body body);
};

/// Whether @p name can stand in the list discovery reads, which splits at a line's end and on ';', but not after a '\' or inside '[' and ']': TEST holds a name to it as it compiles, the runner a full name as it starts.
constexpr bool listable(std::string_view name) {
    return name.find_first_of(";[]\\\r\n") == std::string_view::npos;
}

template<typename T>
using Streamed = decltype(std::declval<std::ostream&>() << std::declval<const T&>());
template<typename T, typename = void>
inline constexpr bool STREAMS = false;
template<typename T>
inline constexpr bool STREAMS<T, std::void_t<Streamed<T>>> = true;

// A vector, quaternion or matrix, as glm's are: a static length and an index.
template<typename T>
using Indexed = decltype(std::declval<const T&>()[0]);
template<typename T, typename = void>
inline constexpr bool INDEXED = false;
template<typename T>
inline constexpr bool INDEXED<T, std::void_t<decltype(T::length()), Indexed<T>>> = true;

// A container: what a range-for walks. After streaming, as a path is both and its parts are paths.
template<typename T, typename = void>
inline constexpr bool LISTED = false;
template<typename T>
inline constexpr bool LISTED<T, std::void_t<decltype(std::begin(std::declval<const T&>())),
                                            decltype(std::end(std::declval<const T&>()))>> = true;

} // namespace Detail

/**
 * @brief A value as a failed check prints it.
 *
 * @param value Anything; what fits no rule below shows as "?".
 * @return Its text, by the first rule that fits: a bool as true or false; an enum, uint8_t or int8_t as its number; a string or C string in quotes, a null one as null; an object pointer as its address, a null one as null; an indexed value, such as glm's vectors, quaternions and matrices, part by part; anything but an array with an operator<< through it, a floating-point number to max_digits10 digits, so two that differ never print alike; a container by its first 64 items.
 */
template<typename T>
std::string show(const T& value) {
    std::ostringstream out;
    if constexpr (std::is_floating_point_v<T>) out.precision(std::numeric_limits<T>::max_digits10);
    if constexpr (std::is_same_v<T, bool>) {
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
        // Its address: a stream would read a byte pointer as text, past whatever it points at.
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
        // An array goes on to the container rule: a stream would read a byte array as text, past its end.
        out << value;
    } else if constexpr (Detail::LISTED<T>) {
        // The first 64, so a failure stays a line a person reads; "..." says more follow.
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

// CHECK(a == b) expands to `Decompose{} <= a == b`, which C++ groups as `(Decompose{} <= a) == b`, so both sides are kept, and printed only when the check fails. Integers compare by value whatever their signs, so a test compares a size with a count as written.
template<typename T>
inline constexpr bool INTEGER = std::is_integral_v<T> && !std::is_same_v<T, bool>;
template<typename L, typename R>
inline constexpr bool MIXED_SIGNS = INTEGER<L> && INTEGER<R> && std::is_signed_v<L> != std::is_signed_v<R>;

/// Whether @p compare holds between @p left and @p right, as their values compare: a negative integer is below every unsigned one.
template<typename L, typename R, typename Compare>
bool holds(const L& left, const R& right, Compare compare) {
    if constexpr (MIXED_SIGNS<L, R>) {
        if constexpr (std::is_signed_v<L>) {
            if (left < 0) return compare(-1, 0);
        } else if (right < 0) {
            return compare(0, -1);
        }
        return compare(static_cast<unsigned long long>(left), static_cast<unsigned long long>(right));
    } else {
        return static_cast<bool>(compare(left, right));
    }
}

/// A comparison a check made: whether it held, and its two sides, which show() prints when it did not.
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
    return static_cast<bool>(alone.value);
}

template<typename L, typename R>
bool held(const Compared<L, R>& compared) {
    return compared.held;
}

template<typename L>
std::string seen(const Left<L>& alone) {
    return Test::show(alone.value);
}

template<typename L, typename R>
std::string seen(const Compared<L, R>& compared) {
    return Test::show(compared.left) + " " + compared.op + " " + Test::show(compared.right);
}

/// @p text on one line, whatever the values in it hold: a control byte, a NUL among them, as \xNN.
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

/// How far apart two values are, by their largest part; NaN when a part is NaN, as NaN is near nothing.
template<typename T>
double distance(const T& a, const T& b) {
    if constexpr (std::is_arithmetic_v<T>) {
        if (a == b) return 0.0;  // an infinity is near itself, which their difference, NaN, would deny
        return std::fabs(static_cast<double>(a) - static_cast<double>(b));
    } else {
        using Part = std::decay_t<decltype(a[0])>;
        double most = 0.0;
        for (int i = 0; i < static_cast<int>(T::length()); ++i) {
            const double apart = Detail::distance<Part>(a[i], b[i]);
            if (std::isnan(apart)) return apart;  // std::max would drop it
            most = std::max(most, apart);
        }
        return most;
    }
}

/// CHECK's and REQUIRE's: whether @p verdict held, reporting it failed, with what it saw, when it did not.
template<typename Verdict>
bool record(const char* file, int line, const char* macro, const char* expression, const Verdict& verdict) {
    if (Detail::held(verdict)) return true;
    const std::string saw = Detail::oneLine(Detail::seen(verdict));
    fail(file, line, std::string(macro) + "(" + expression + ") with " + saw);
    return false;
}

/// CHECK_NEAR's: reports @p left and @p right failed when they are more than @p tolerance apart in any part, each named as written in @p a, @p b and @p within.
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
    // Numbers as doubles, so integers of mixed signs subtract as their values; anything else in the type both convert to.
    constexpr bool NUMBERS = std::is_arithmetic_v<A> && std::is_arithmetic_v<B>;
    using T = std::conditional_t<NUMBERS, double, std::common_type_t<A, B>>;

    const double apart = Detail::distance<T>(static_cast<T>(left), static_cast<T>(right));
    // As a double, so a tolerance written as one is not rounded to a float's.
    if (apart <= static_cast<double>(tolerance)) return;
    const std::string sides      = Detail::oneLine(Test::show(left) + " and " + Test::show(right));
    const std::string gap        = Test::show(apart) + " apart, more than " + Test::show(tolerance);
    const std::string expression = std::string("CHECK_NEAR(") + a + ", " + b + ", " + within + ")";
    fail(file, line, expression + " with " + sides + ", " + gap);
}

} // namespace Detail

/**
 * @brief @p value, or its negation where that is nearer @p reference: a unit quaternion's q and -q are one rotation, which CHECK_NEAR, comparing part by part, would call far apart.
 *
 *     CHECK_NEAR(Vkm::Test::nearerSign(rotation, expected), expected, 1e-5f);
 */
template<typename T>
T nearerSign(const T& value, const T& reference) {
    const T negated = -value;
    return Detail::distance(negated, reference) < Detail::distance(value, reference) ? negated : value;
}

} // namespace Vkm::Test

/// Joins two tokens once they expand, as TEST names what it declares by __LINE__; for a suite's own macro that wraps TEST.
#define VKM_TEST_JOIN(a, b) VKM_TEST_JOIN2(a, b)
#define VKM_TEST_JOIN2(a, b) a##b

// The suite's name where its target defines VKM_TEST_SUITE; without it, each test's area names it.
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

// The call CHECK and REQUIRE make, given the expression as written, before its macros expand.
#define VKM_TEST_RECORD(macro, expression, ...)                                                 \
    ::Vkm::Test::Detail::record(                                                                \
        __FILE__,                                                                               \
        __LINE__,                                                                               \
        macro,                                                                                  \
        expression,                                                                             \
        ::Vkm::Test::Detail::Decompose{} <= __VA_ARGS__                                         \
    )

// Statements, so the grouping the decomposition relies on - what -Wparentheses asks about - can be allowed around them; each declares nothing, so one can sit inside another's lambda.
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
