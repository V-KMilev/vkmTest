// What every test has, as a test sees it: its folder, the user's folders moved into it, its files, a child process and the allocation count.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <limits>
#include <new>
#include <string>

#include "vkm_test/check.h"
#include "vkm_test/scratch.h"

TEST("a test's folder is its own, under test_scratch and its area") {
    const std::filesystem::path folder = Vkm::Test::scratch();
    CHECK(folder.filename() == "a_test_s_folder_is_its_own_under_test_scratch_and_its_area");
    CHECK(folder.parent_path().filename() == "vkm_test");
    CHECK(folder.parent_path().parent_path().filename() == "test_scratch");
    CHECK(std::filesystem::is_directory(folder / "home"));
}

TEST("the user's folders point at the test's own home") {
    const std::string home = (Vkm::Test::scratch() / "home").string();
    for (const char* folder : {"XDG_CONFIG_HOME", "XDG_STATE_HOME", "APPDATA", "LOCALAPPDATA"}) {
        const char* value = std::getenv(folder);
        REQUIRE(value != nullptr);
        CHECK(std::string(value) == home);
    }
}

TEST("writeText makes the folders a path needs, and readText reads its bytes back") {
    const std::filesystem::path path = Vkm::Test::scratch() / "a" / "b" / "c.bin";
    const std::string bytes = std::string("one\r\ntwo\0three", 14);
    Vkm::Test::writeText(path, bytes);
    CHECK(Vkm::Test::readText(path) == bytes);
    CHECK(Vkm::Test::readText(Vkm::Test::scratch() / "missing.txt").empty());
}

TEST("a file named in another script opens by its UTF-8 name, as a C library's narrow fopen opens one") {
    // Cyrillic, "file", in UTF-8.
    const std::string name = "\xD1\x84\xD0\xB0\xD0\xB9\xD0\xBB.txt";
    Vkm::Test::writeText(Vkm::Test::scratch() / Vkm::Test::utf8Path(name), "text");
    std::FILE* file = std::fopen((Vkm::Test::utf8Text(Vkm::Test::scratch()) + "/" + name).c_str(), "rb");
    CHECK(file != nullptr);
    if (file) std::fclose(file);
}

TEST("a child that aborts is seen as stopped, one that returns or exits 0 as returned, any other as otherwise") {
    CHECK(Vkm::Test::inChild([] { std::abort(); }) == Vkm::Test::Ended::Stopped);
    CHECK(Vkm::Test::inChild([] {}) == Vkm::Test::Ended::Returned);
    CHECK(Vkm::Test::inChild([] { std::exit(0); }) == Vkm::Test::Ended::Returned);
    CHECK(Vkm::Test::inChild([] { throw 1; }) == Vkm::Test::Ended::Otherwise);
    CHECK(Vkm::Test::inChild([] { std::_Exit(5); }) == Vkm::Test::Ended::Otherwise);
}

TEST("a child whose check fails ends otherwise there and then, before it can return or abort") {
    CHECK(Vkm::Test::inChild([] { CHECK(1 + 1 == 3); }) == Vkm::Test::Ended::Otherwise);
    CHECK(Vkm::Test::inChild([] {
        CHECK(1 + 1 == 3);
        std::abort();
    }) == Vkm::Test::Ended::Otherwise);
}

TEST("the allocation count moves on a new in each form, and stays where nothing allocates") {
    const uint64_t before = Vkm::Test::allocations();
    const std::align_val_t align{64};
    void* plain              = ::operator new(16);
    void* array              = ::operator new[](16);
    void* aligned            = ::operator new(16, align);
    void* alignedArray       = ::operator new[](16, align);
    void* spared             = ::operator new(16, std::nothrow);
    void* sparedArray        = ::operator new[](16, std::nothrow);
    void* alignedSpared      = ::operator new(16, align, std::nothrow);
    void* alignedSparedArray = ::operator new[](16, align, std::nothrow);
    const uint64_t after = Vkm::Test::allocations();
    ::operator delete[](alignedSparedArray, align);
    ::operator delete(alignedSpared, align);
    ::operator delete[](sparedArray);
    ::operator delete(spared);
    ::operator delete[](alignedArray, align);
    ::operator delete(aligned, align);
    ::operator delete[](array);
    ::operator delete(plain);
    CHECK(after == before + 8);

    int sum = 0;
    for (int i = 0; i < 100; ++i) sum += i;
    const uint64_t still = Vkm::Test::allocations();
    CHECK(still == after);
    CHECK(sum == 4950);
}

TEST("an aligned new too large to round up is refused, not given a smaller block") {
    // Skips under a sanitizer, whose own new stops the program at a size this large.
    (void)Vkm::Test::allocations();
    // Volatile, as GCC warns of a constant this large at compile time.
    volatile std::size_t huge = std::numeric_limits<std::size_t>::max() - 5;
    bool refused = false;
    try {
        ::operator delete(::operator new(huge, std::align_val_t(64)), std::align_val_t(64));
    } catch (const std::bad_alloc&) {
        refused = true;
    }
    CHECK(refused);
    CHECK(::operator new(huge, std::align_val_t(64), std::nothrow) == nullptr);
}
