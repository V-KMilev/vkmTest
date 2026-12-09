cmake_minimum_required(VERSION 3.28.0)

project(vkm_test VERSION 1.0.0 LANGUAGES CXX)

# Not an MSVC-style driver either: clang-cl is Clang, but reads -Wall as every warning there is. Nor GCC before 12: GCC 11 refuses the _Pragma of a CHECK inside another check's lambda.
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

# Static, with the runner's main: a suite's binary is its tests and this.
add_library(${PROJECT_NAME} STATIC ${_vkm_test_sources})

# The repository's root, above vkm_test/, so an include names the library: "vkm_test/check.h".
target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_17)

# On Windows a suite's binary runs with UTF-8 as its code page, so a path in any script reaches a C library's narrow calls whole. Only an executable takes the manifest, so an object library that links vkm_test on the way to one gives it no second.
if(WIN32)
    target_sources(${PROJECT_NAME} INTERFACE
        $<$<STREQUAL:$<TARGET_PROPERTY:TYPE>,EXECUTABLE>:${CMAKE_CURRENT_SOURCE_DIR}/vkm_test/utf8_code_page.rc>
    )
endif()

# Its warning set. Clang reads the doc blocks: a @param naming no parameter is an error.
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
# Its own checks of NaN hold under a consumer's -ffast-math, which would take NaN for a number: a target's options come after the consumer's flags.
target_compile_options(${PROJECT_NAME} PRIVATE -fno-finite-math-only)

# What a suite's CMake calls, defined for whoever adds the library: vkm_discover_tests, vkm_test_calls, vkm_test_consumer and vkm_test_includes.
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/discover.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/calls.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/consumer.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/includes.cmake)

# The suite (tests/): built alone, the library tests itself; a consumer asks for it.
option(VKM_TEST_BUILD_TESTS "Build the vkm_test test suite" ${PROJECT_IS_TOP_LEVEL})
if(VKM_TEST_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
