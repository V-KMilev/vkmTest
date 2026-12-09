#include "vkm_fixture/half.h"

#include "vkm_fixture/detail/even.h"

namespace Vkm::Log {

// A stand-in for vkmLog's assertFail, which VKM_ASSERT calls when its condition fails; never defined, as nothing links the library.
void assertFail();

} // namespace Vkm::Log

int vkmFixtureHalf(int even) {
    if (!vkmFixtureEven(even)) Vkm::Log::assertFail();
    return even / 2;
}
