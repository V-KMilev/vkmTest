#include "vkm_test/hooks.h"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

#if !defined(_WIN32)
    #include <csignal>

    #include <sys/resource.h>
    #include <sys/wait.h>
    #include <unistd.h>
#endif

#include "vkm_test/check.h"
#include "vkm_test/scratch.h"

// Last, as its macros reach only what follows.
#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #ifndef NOGDI
        #define NOGDI
    #endif
    #include <windows.h>
#endif

namespace Vkm::Test {

namespace {

struct Entry {
    Case         test;
    Detail::Body body = nullptr;
};

struct SuiteHooks {
    Hook  setUp    = nullptr;
    Flush flushLog = nullptr;
    Hook  tearDown = nullptr;
};

std::vector<Entry>& entries() {
    static std::vector<Entry> s_entries;
    return s_entries;
}

std::vector<SuiteHooks>& hookSets() {
    static std::vector<SuiteHooks> s_hookSets;
    return s_hookSets;
}

SuiteHooks suiteHooks() { return hookSets().empty() ? SuiteHooks{} : hookSets().front(); }

int g_failures = 0;

std::filesystem::path g_scratch;

bool g_running = false;  ///< From the test's setUp to the end of its tearDown, in which the process may not end.
bool g_inChild = false;  ///< In a child of inChild, which a failed check ends at once.

std::string areaOf(const std::string& file) {
    std::vector<std::string> folders;
    std::string part;
    for (const char c : file) {
        if (c != '/' && c != '\\') {
            part += c;
            continue;
        }
        if (!part.empty()) folders.push_back(part);
        part.clear();
    }
    for (size_t at = folders.size(); at > 0; --at) {
        if (folders[at - 1] == "tests") return at < folders.size() ? folders[at] : std::string();
    }
    return {};
}

bool isDeviceName(const std::string& folder) {
    // Lower case alone, as folderFor has made the name.
    if (folder == "con" || folder == "prn" || folder == "aux" || folder == "nul") return true;
    const bool port = folder.rfind("com", 0) == 0 || folder.rfind("lpt", 0) == 0;
    return port && folder.size() == 4 && folder[3] >= '0' && folder[3] <= '9';
}

std::string folderFor(const std::string& name) {
    // test_scratch and two of these, an area's and a test's, take 175 of Windows' MAX_PATH, 260 characters, and leave the build tree's path and what a test writes the rest; names alike to the cut are refused.
    constexpr size_t MOST_CHARACTERS = 80;

    // Lower case, as Windows compares a folder's name in any case.
    std::string out;
    for (const char c : name) {
        if (c >= 'A' && c <= 'Z') out += static_cast<char>(c - 'A' + 'a');
        else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) out += c;
        else if (!out.empty() && out.back() != '_') out += '_';
    }
    out = out.substr(0, MOST_CHARACTERS);
    // On every system, so a suite's folders are the same on each.
    if (isDeviceName(out)) out += '_';
    return out;
}

std::filesystem::path folderOf(const Case& test) {
    const std::string area = folderFor(test.area);
    const std::string name = folderFor(test.name);
    if (area.empty() || name.empty()) return {};
    return std::filesystem::path(area) / name;
}

void endedEarly() {
    if (!g_running || g_inChild) return;
    // A test that ended the process itself before it finished fails, whatever its exit said.
    std::printf("The test ended the process before it finished.\nFAILED\n");
    std::_Exit(1);
}

std::filesystem::path executableDir() {
    // Asked of the system as it runs: a path built in would name the building machine's, which a binary built for another system runs without. On Windows within MAX_PATH, as the folders of its tests under it must be.
#if defined(_WIN32)
    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return {};  // failed or cut short
    return std::filesystem::path(path, path + length).parent_path();
#else
    std::error_code ec;
    return std::filesystem::read_symlink("/proc/self/exe", ec).parent_path();
#endif
}

void setEnvironment(const char* key, const std::filesystem::path& value) {
#if defined(_WIN32)
    _putenv_s(key, value.string().c_str());
#else
    setenv(key, value.c_str(), 1);
#endif
}

void moveUserFolders(const std::filesystem::path& home) {
    for (const char* folder : {"XDG_CONFIG_HOME", "XDG_STATE_HOME", "APPDATA", "LOCALAPPDATA"}) {
        setEnvironment(folder, home);
    }
}

int run(const std::string& full, const Entry& entry, const SuiteHooks& hooks) {
    const std::filesystem::path binaryDir = executableDir();
    if (binaryDir.empty()) {
        std::printf("The suite's own folder cannot be found: '%s' has nowhere to run.\n", full.c_str());
        return 2;
    }
    g_scratch = binaryDir / "test_scratch" / folderOf(entry.test);
    // A test that starts its own binary again for itself names that run in VKM_TEST_AGAIN, whose folder sits beside its own.
    if (const char* again = std::getenv("VKM_TEST_AGAIN")) g_scratch += "-" + folderFor(again);
    std::error_code ec;
    std::filesystem::remove_all(g_scratch, ec);
    if (!ec) std::filesystem::create_directories(g_scratch / "home", ec);
    if (ec) {
        std::printf(
            "'%s' has no empty folder at %s: %s.\n",
            full.c_str(),
            g_scratch.string().c_str(),
            ec.message().c_str()
        );
        return 2;
    }
    moveUserFolders(g_scratch / "home");

    std::printf("%s\n", full.c_str());
    std::atexit(endedEarly);
    g_running = true;
    bool skipped = false;
    try {
        if (hooks.setUp) hooks.setUp(entry.test);
        entry.body();
    } catch (const Stop&) {
        if (g_failures == 0) fail("", 0, "stopped, with nothing failed to say why");
    } catch (const Detail::Skip& why) {
        std::printf("SKIPPED: %s\n", why.reason.c_str());
        skipped = true;
    } catch (const std::exception& e) {
        fail("", 0, std::string("threw ") + e.what());
    } catch (...) {
        fail("", 0, "threw what is no std::exception");
    }
    if (hooks.tearDown) hooks.tearDown(entry.test);
    g_running = false;

    // A check that failed before the skip still fails the test.
    if (skipped && g_failures == 0) return 77;
    std::printf(g_failures == 0 ? "ok\n" : "FAILED\n");
    return g_failures == 0 ? 0 : 1;
}

std::optional<std::map<std::string, const Entry*>> testsByName() {
    bool sound = true;
    std::map<std::string, const Entry*> byName;
    std::map<std::string, std::string>  byFolder;
    for (const Entry& entry : entries()) {
        const Case& test = entry.test;
        if (test.area.empty()) {
            std::printf(
                "'%s' in %s has no area: its suite defines no VKM_TEST_SUITE, and its file is in no folder "
                "under the last tests/ in its path.\n",
                test.name.c_str(),
                test.file.c_str()
            );
            sound = false;
            continue;
        }
        const std::string full = test.area + ": " + test.name;
        // TEST held the name to it as it compiled; the area, a folder's or the suite's, is held here.
        if (!Detail::listable(full)) {
            std::printf(
                "A test's name holds a ';', '[', ']', '\\' or a line break, which mean something in the list "
                "discovery reads: '%s'.\n",
                full.c_str()
            );
            sound = false;
            continue;
        }
        if (!byName.emplace(full, &entry).second) {
            std::printf("Two tests are called '%s'.\n", full.c_str());
            sound = false;
            continue;
        }
        const std::string folder = folderOf(test).generic_string();
        if (folder.empty()) {
            std::printf(
                "'%s' has no ASCII letter or digit, in its area or its name, to name its folder.\n",
                full.c_str()
            );
            sound = false;
            continue;
        }
        const auto [other, added] = byFolder.emplace(folder, full);
        if (!added) {
            std::printf(
                "'%s' and '%s' would share a folder, %s, as far as a folder's name keeps them.\n",
                other->second.c_str(),
                full.c_str(),
                other->first.c_str()
            );
            sound = false;
        }
    }
    if (hookSets().size() > 1) {
        std::printf("The suite sets its hooks %zu times; a binary sets them once.\n", hookSets().size());
        sound = false;
    }
    if (!sound) return std::nullopt;
    return byName;
}

} // namespace

Detail::Registration::Registration(const char* suite, const char* file, const char* name, Body body) {
    entries().push_back({{suite ? suite : areaOf(file), name, file}, body});
}

Hooks::Hooks(Hook setUp, Flush flushLog, Hook tearDown) { hookSets().push_back({setUp, flushLog, tearDown}); }

void fail(const char* file, int line, const std::string& what) {
    ++g_failures;
    const std::string name  = std::filesystem::path(file).filename().string();
    const std::string where = file[0] ? name + ":" + std::to_string(line) : std::string("test");
    std::printf("  %s: %s\n", where.c_str(), what.c_str());
    if (g_inChild) std::_Exit(1);
}

const std::filesystem::path& scratch() { return g_scratch; }

std::string logText() {
    if (const Flush flushLog = suiteHooks().flushLog) flushLog();
    return readText(logPath());
}

Ended inChild(const std::function<void()>& body) {
#if defined(_WIN32)
    (void)body;
    skip("a child process here needs fork");
#else
    // So a child that hangs ends, even once ctest has ended its test.
    constexpr unsigned CHILD_SECONDS = 60;

    std::fflush(nullptr);
    const pid_t child = fork();
    if (child == 0) {
        g_inChild = true;
        // An abort is the expected end: no core file for it.
        const rlimit none{0, 0};
        setrlimit(RLIMIT_CORE, &none);
        alarm(CHILD_SECONDS);
        try {
            body();
        } catch (...) {
            _exit(3);
        }
        std::fflush(nullptr);
        _exit(0);
    }
    int status = 0;
    if (child < 0 || waitpid(child, &status, 0) != child) {
        fail("", 0, std::string("inChild has no child to run in: ") + std::strerror(errno));
        throw Stop{};
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) return Ended::Returned;
    if (WIFSIGNALED(status) && WTERMSIG(status) == SIGABRT) return Ended::Stopped;
    if (WIFSIGNALED(status) && WTERMSIG(status) == SIGALRM) {
        std::printf("  inChild's child ran past %u seconds and was ended.\n", CHILD_SECONDS);
    }
    return Ended::Otherwise;
#endif
}

} // namespace Vkm::Test

int main(int argc, char** argv) {
    using namespace Vkm::Test;

    // Unbuffered, as ctest reads it through a pipe: a crash keeps what was printed before it.
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    const std::optional<std::map<std::string, const Entry*>> byName = testsByName();
    if (!byName) return 2;

    if (argc == 2 && std::strcmp(argv[1], "--list") == 0) {
        for (const auto& [full, entry] : *byName) std::printf("%s\n", full.c_str());
        return 0;
    }
    if (argc != 2) {
        std::printf("Usage: %s --list | \"<area>: <what works>\"\n", argv[0]);
        return 2;
    }
    const auto found = byName->find(argv[1]);
    if (found == byName->end()) {
        std::printf("No test called '%s'; --list names them.\n", argv[1]);
        return 2;
    }

    const int status = run(found->first, *found->second, suiteHooks());
    std::error_code ec;
    if (status == 0) std::filesystem::remove_all(g_scratch, ec);
    if (ec) std::printf("Its folder %s stays: %s.\n", g_scratch.string().c_str(), ec.message().c_str());
    return status;
}
