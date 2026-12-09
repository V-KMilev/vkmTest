// Windows' own printf reads a long double as a double. This asks MinGW for its printf, which reads it whole.
#define __USE_MINGW_ANSI_STDIO 1

#include "vkm_test/check.h"

#include <cmath>
#include <cstdio>
#include <limits>
#include <string>

// This file is built to see a NaN, also when the suite is not (CMakeLists.txt).

namespace Vkm::Test::Detail {

namespace {

long double read(Real value) {
    // A volatile read, so a link-time optimizer cannot bring in here what the suite's flags let it assume of the value.
    switch (value.type) {
        case Real::Type::Float:  return *static_cast<const volatile float*>(value.at);
        case Real::Type::Double: return *static_cast<const volatile double*>(value.at);
        default:                 return *static_cast<const volatile long double*>(value.at);
    }
}

} // namespace

Order order(Real left, Real right) {
    const long double a = read(left);
    const long double b = read(right);
    if (a < b) return Order::Less;
    if (a == b) return Order::Equal;
    return a > b ? Order::Greater : Order::None;
}

void widen(double& most, Real left, Real right) {
    const long double a = read(left);
    const long double b = read(right);
    if (std::isnan(most) || a == b) return;  // an infinity minus itself is NaN
    const double apart = std::fabs(static_cast<double>(a) - static_cast<double>(b));
    if (!(apart <= most)) most = apart;  // also when apart is NaN
}

std::string text(Real value) {
    int digits = std::numeric_limits<long double>::max_digits10;
    if (value.type == Real::Type::Float) digits = std::numeric_limits<float>::max_digits10;
    if (value.type == Real::Type::Double) digits = std::numeric_limits<double>::max_digits10;
    // Printed as a long double, because a processor that -ffast-math has set up would turn a subnormal float into a double 0.
    char out[64];
    std::snprintf(out, sizeof(out), "%.*Lg", digits, read(value));
    return out;
}

} // namespace Vkm::Test::Detail
