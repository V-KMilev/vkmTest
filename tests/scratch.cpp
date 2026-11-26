// Tests what every test has: its folder, its files, a child process and the count of allocations.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <limits>
#include <new>
#include <string>

#if !defined(_WIN32)
    #include <csignal>

    #include <sys/wait.h>
    #include <unistd.h>
#endif

#include "vkm_test/check.h"
#include "vkm_test/scratch.h"

TEST("a test's folder is its own, under test_scratch and its area") {
    const std::filesystem::path folder = Vkm::Test::scratch();
    CHECK(folder.filename() == "a_test_s_folder_is_its_own_under_test_scratch_and_its_area");
    CHECK(folder.parent_path().filename() == "vkm_test");
    CHECK(folder.parent_path().parent_path().filename() == "test_scratch");
    CHECK(std::filesystem::is_directory(folder / "home"));
}

TEST("the variables for the user's folders point to the test's own home") {
    const std::string home = (Vkm::Test::scratch() / "home").string();
    for (const char* folder : {"XDG_CONFIG_HOME", "XDG_STATE_HOME", "APPDATA", "LOCALAPPDATA"}) {
        const char* value = std::getenv(folder);
        REQUIRE(value != nullptr);
        CHECK(std::string(value) == home);
    }
}

TEST("writeText() makes missing folders, and readText() reads the same bytes back") {
    const std::filesystem::path path = Vkm::Test::scratch() / "a" / "b" / "c.bin";
    const std::string bytes = std::string("one\r\ntwo\0three", 14);
    Vkm::Test::writeText(path, bytes);
    CHECK(Vkm::Test::readText(path) == bytes);
    CHECK(Vkm::Test::readText(Vkm::Test::scratch() / "missing.txt").empty());
}

TEST("a file with a Cyrillic name opens with fopen() by its UTF-8 name") {
    // The Cyrillic word for "file", in UTF-8.
    const std::string name = "\xD1\x84\xD0\xB0\xD0\xB9\xD0\xBB.txt";
    Vkm::Test::writeText(Vkm::Test::scratch() / Vkm::Test::utf8Path(name), "text");
    std::FILE* file = std::fopen((Vkm::Test::utf8Text(Vkm::Test::scratch()) + "/" + name).c_str(), "rb");
    CHECK(file != nullptr);
    if (file) std::fclose(file);
}

TEST("inChild() says whether a child stopped, returned or ended in another way") {
    CHECK(Vkm::Test::inChild([] { std::abort(); }) == Vkm::Test::Ended::Stopped);
    CHECK(Vkm::Test::inChild([] {}) == Vkm::Test::Ended::Returned);
    CHECK(Vkm::Test::inChild([] { std::exit(0); }) == Vkm::Test::Ended::Returned);
    CHECK(Vkm::Test::inChild([] { throw 1; }) == Vkm::Test::Ended::Otherwise);
    CHECK(Vkm::Test::inChild([] { std::_Exit(5); }) == Vkm::Test::Ended::Otherwise);
}

TEST("a child whose check fails ends at once and counts as neither returned nor stopped") {
    CHECK(Vkm::Test::inChild([] { CHECK(1 + 1 == 3); }) == Vkm::Test::Ended::Otherwise);
    CHECK(Vkm::Test::inChild([] {
        CHECK(1 + 1 == 3);
        std::abort();
    }) == Vkm::Test::Ended::Otherwise);
}

#if !defined(_WIN32)
TEST("a child process, and one that it starts itself, end when their test is killed") {
    int ends[2];
    REQUIRE(pipe(ends) == 0);
    const pid_t test = fork();
    REQUIRE(test >= 0);
    if (test == 0) {
        Vkm::Test::inChild([&] {
            Vkm::Test::inChild([&] {
                CHECK(write(ends[1], "c", 1) == 1);
                for (;;) pause();
            });
        });
        std::_Exit(1);
    }
    close(ends[1]);
    char byte = 0;
    CHECK(read(ends[0], &byte, 1) == 1);
    kill(test, SIGKILL);
    CHECK(waitpid(test, nullptr, 0) == test);
    // A pipe ends when no process can write to it any more.
    CHECK(read(ends[0], &byte, 1) == 0);
    close(ends[0]);
}
#endif

TEST("allocations() goes up by one for each form of new") {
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

TEST("an aligned new of a size too large to round up is refused") {
    // This skips the test under a sanitizer, whose own new stops the program at a size this large.
    (void)Vkm::Test::allocations();
    // Volatile, because GCC warns about a constant this large.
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
