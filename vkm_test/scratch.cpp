#include "vkm_test/scratch.h"

#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <system_error>

#include "vkm_test/check.h"

namespace Vkm::Test {

void missingDevice(const char* required, const std::string& reason) {
    const char* value = std::getenv(required);
    if (!value || std::strcmp(value, "1") != 0) skip(reason);
    fail("", 0, std::string(required) + "=1, and " + reason);
    throw Stop{};
}

void writeText(const std::filesystem::path& path, const std::string& text) {
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
    std::ofstream file(path, std::ios::binary);
    file << text;
    file.close();
    if (file) return;
    const std::string why = ec ? ": " + ec.message() : "";
    fail("", 0, "writeText cannot write " + path.string() + why);
}

std::string readText(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

std::filesystem::path utf8Path(std::string_view utf8) {
#if defined(__cpp_lib_char8_t)
    return std::filesystem::path(std::u8string(utf8.begin(), utf8.end()));
#else
    return std::filesystem::u8path(utf8.begin(), utf8.end());
#endif
}

std::string utf8Text(const std::filesystem::path& path) {
    const auto text = path.u8string();
    return std::string(text.begin(), text.end());
}

std::filesystem::path logPath() { return scratch() / "test.log"; }

int countInLog(const std::string& text) {
    if (text.empty()) {
        fail("", 0, "countInLog was given no text to count");
        return 0;
    }
    const std::string log = logText();
    int count = 0;
    for (size_t at = log.find(text); at != std::string::npos; at = log.find(text, at + text.size())) ++count;
    return count;
}

} // namespace Vkm::Test
