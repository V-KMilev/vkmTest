# A library in a vkm library's shape, for vkm_test_consumer, vkm_test_calls and vkm_test_includes to pass: it stops without the target it requires, calls what it must, and its public headers include no private one.
cmake_minimum_required(VERSION 3.28)
project(vkm_fixture LANGUAGES CXX)

if(NOT TARGET vkm_fixture::needed)
    message(FATAL_ERROR
        "vkm_fixture requires the target 'vkm_fixture::needed', which the consuming project must add first."
    )
endif()
if(DEFINED ENV{VKM_FIXTURE_SYSTEM} AND NOT CMAKE_SYSTEM_NAME STREQUAL "$ENV{VKM_FIXTURE_SYSTEM}")
    message(FATAL_ERROR
        "vkm_fixture configures for ${CMAKE_SYSTEM_NAME}, "
        "not for $ENV{VKM_FIXTURE_SYSTEM}, the build's system."
    )
endif()

add_library(vkm_fixture STATIC ${CMAKE_CURRENT_SOURCE_DIR}/vkm_fixture/half.cpp)
target_include_directories(vkm_fixture PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(vkm_fixture PUBLIC cxx_std_17)
target_link_libraries(vkm_fixture PUBLIC vkm_fixture::needed)
