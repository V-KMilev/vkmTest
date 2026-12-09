#include "vkm_fixture/half.h"

#include "vkm_fixture/detail/even.h"

namespace Vkm::Log {

/// Stands in for vkmLog's assertFail. It is never defined, because nothing links the library.
void assertFail();

} // namespace Vkm::Log

int vkmFixtureHalf(int even) {
    if (!vkmFixtureEven(even)) Vkm::Log::assertFail();
    return even / 2;
}
