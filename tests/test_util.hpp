#pragma once

#include <iostream>
#include <string>

// didn't want to pull in gtest for a project this size, just a couple
// macros that print pass/fail and track a count so main can return
// a nonzero exit code if anything broke
inline int g_tests_run = 0;
inline int g_tests_failed = 0;

#define CHECK(cond) do { \
    ++g_tests_run; \
    if(!(cond)) { \
        ++g_tests_failed; \
        std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " << #cond << "\n"; \
    } \
} while(0)

#define CHECK_EQ(a, b) do { \
    ++g_tests_run; \
    auto va = (a); auto vb = (b); \
    if(!(va == vb)) { \
        ++g_tests_failed; \
        std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  expected " << vb << " got " << va << "\n"; \
    } \
} while(0)

inline int report_and_exit() {
    std::cout << (g_tests_run - g_tests_failed) << "/" << g_tests_run << " checks passed\n";
    return g_tests_failed == 0 ? 0 : 1;
}
