# A project that discovers a binary's tests as a suite's CMakeLists.txt does, for tests/discovery.cmake to read back from ctest. The binary is imported, so nothing is built:
#
#   -DVKM_DISCOVER=<file>    cmake/discover.cmake
#   -DVKM_BINARY=<file>      the binary
#   -DVKM_SUITE=<name>       the suite's name
#   -DVKM_ARGUMENTS=<a|b>    vkm_discover_tests' arguments after the suite's name
#   -DVKM_EMULATOR=<a|b>     what runs the binary, as a cross build's CROSSCOMPILING_EMULATOR does; empty for nothing
cmake_minimum_required(VERSION 3.28)
project(vkm_discovery LANGUAGES NONE)

include(${VKM_DISCOVER})
enable_testing()

add_executable(suite IMPORTED)
string(REPLACE "|" ";" _emulator "${VKM_EMULATOR}")
set_target_properties(suite PROPERTIES
    IMPORTED_LOCATION       ${VKM_BINARY}
    CROSSCOMPILING_EMULATOR "${_emulator}"
)

string(REPLACE "|" ";" _arguments "${VKM_ARGUMENTS}")
vkm_discover_tests(suite "${VKM_SUITE}" ${_arguments})
