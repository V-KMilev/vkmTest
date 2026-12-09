# An emulator for tests/discovery.cmake, run with cmake -P. It says more than a command line can hold, and then it fails.
cmake_minimum_required(VERSION 3.28)

string(REPEAT "x" 200000 _much)
message(FATAL_ERROR "the first words; ${_much} \"the last words\"")
