# An emulator for tests/discovery.cmake, run with cmake -P. It sleeps for longer than the test lets a listing take, and ends by itself, because some releases of CMake leave it running.
cmake_minimum_required(VERSION 3.28)

execute_process(COMMAND ${CMAKE_COMMAND} -E sleep 10)
