# A library that stops without the target it requires, as vkm_test_consumer asks, but names nothing, so the check fails it.
cmake_minimum_required(VERSION 3.28)
project(vkm_vague LANGUAGES NONE)

if(NOT TARGET vkm_fixture::needed)
    message(FATAL_ERROR "Something is missing.")
endif()

add_library(vkm_vague INTERFACE)
