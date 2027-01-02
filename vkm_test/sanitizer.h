#pragma once

// Says whether a file is built with a sanitizer, for a test that cannot run under one. Each macro gives 1 or 0, in an #if and in code alike.
//
// Write the parentheses. With them, a file that does not include this header fails to compile. A plain name that nobody defined would count as 0 in an #if.

// GCC 12 tells of a sanitizer by a macro alone, and Clang tells of each by a feature.
#if defined(__has_feature)
    #define VKM_TEST_HAS_FEATURE(name) __has_feature(name)
#else
    #define VKM_TEST_HAS_FEATURE(name) 0
#endif

/// 1 under ThreadSanitizer, which follows no thread that a forked child starts.
#if defined(__SANITIZE_THREAD__) || VKM_TEST_HAS_FEATURE(thread_sanitizer)
    #define VKM_TEST_THREAD_SANITIZED() 1
#else
    #define VKM_TEST_THREAD_SANITIZED() 0
#endif

/**
 * @brief 1 under AddressSanitizer, ThreadSanitizer or MemorySanitizer.
 *
 * Each of them brings an operator new of its own, and makes code far slower. UndefinedBehaviorSanitizer alone does neither, so it gives 0.
 */
#if VKM_TEST_THREAD_SANITIZED() || defined(__SANITIZE_ADDRESS__) || VKM_TEST_HAS_FEATURE(address_sanitizer) \
    || VKM_TEST_HAS_FEATURE(memory_sanitizer)
    #define VKM_TEST_SANITIZED() 1
#else
    #define VKM_TEST_SANITIZED() 0
#endif
