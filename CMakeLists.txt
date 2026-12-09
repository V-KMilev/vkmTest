cmake_minimum_required(VERSION 3.28.0)

project(vkm_test VERSION 1.0.0 LANGUAGES CXX)

# clang-cl is refused too: it is Clang, but it reads -Wall as every warning there is. GCC 11 does not take the _Pragma of a CHECK in a lambda inside another check.
if(NOT CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang)$" OR NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "GNU"
        OR (CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 12))
    message(FATAL_ERROR
        "vkm_test builds with GCC 12 or above, or Clang, through a GNU-style driver, not "
        "${CMAKE_CXX_COMPILER} (${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}): "
        "set CMAKE_CXX_COMPILER to a g++ of GCC 12 or above, or to clang++; see README.md."
    )
endif()

message("[VKM_TEST] Building vkm_test v${PROJECT_VERSION}")

file(GLOB_RECURSE _vkm_test_sources CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/vkm_test/*.cpp)

add_library(${PROJECT_NAME} STATIC ${_vkm_test_sources})

# An include names the library: "vkm_test/check.h".
target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_17)

# This manifest makes UTF-8 the code page of a suite's binary. Only an executable takes it, so an object library that links vkm_test does not bring its executable a second one.
if(WIN32)
    target_sources(${PROJECT_NAME} INTERFACE
        $<$<STREQUAL:$<TARGET_PROPERTY:TYPE>,EXECUTABLE>:${CMAKE_CURRENT_SOURCE_DIR}/vkm_test/utf8_code_page.rc>
    )
endif()

# Clang also checks the doc blocks, so a @param that names no parameter is an error.
set(_vkm_test_warnings
    -Wall
    -Wextra
    -Wpedantic
    -Wshadow
    -Wformat=2
    -Wnon-virtual-dtor
    -Woverloaded-virtual
)
if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    list(APPEND _vkm_test_warnings -Werror=documentation)
endif()
target_compile_options(${PROJECT_NAME} PRIVATE ${_vkm_test_warnings})
# The library must see a NaN in a check's values (vkm_test/check.cpp), also under a consumer's -ffast-math. It is private, because a suite may test its own code under those flags.
target_compile_options(${PROJECT_NAME} PRIVATE -fno-finite-math-only)

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/discover.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/calls.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/consumer.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/includes.cmake)

option(VKM_TEST_BUILD_TESTS "Build the vkm_test test suite" ${PROJECT_IS_TOP_LEVEL})
if(VKM_TEST_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
