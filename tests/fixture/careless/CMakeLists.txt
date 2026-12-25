# A library that fails vkm_test_consumer, vkm_test_calls and vkm_test_includes.
cmake_minimum_required(VERSION 3.28)
project(vkm_careless LANGUAGES CXX)

add_library(vkm_careless STATIC ${CMAKE_CURRENT_SOURCE_DIR}/vkm_careless/half.cpp)
