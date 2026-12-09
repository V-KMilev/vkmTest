# An emulator that says more than discovery keeps of a failed list, then fails, for tests/discovery.cmake: discovery keeps its last words, not its first (cmake -P).
cmake_minimum_required(VERSION 3.28)

string(REPEAT "x" 5000 _much)
message(FATAL_ERROR "the first words ${_much} the last words")
