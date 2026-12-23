#pragma once
#include <iostream>
#include <vector>

struct TestCase {
    const char* name;
    void (*fn)();
};

inline int& failure_count() {
    static int count = 0;
    return count;
}

// One line on purpose (no line continuations in this project).
#define CHECK(...) do { if (!(__VA_ARGS__)) { ++failure_count(); std::cerr << __FILE__ << ":" << __LINE__ << " CHECK failed: " << #__VA_ARGS__ << std::endl; } } while (false)

inline int run_all(const std::vector<TestCase>& tests) {
    int failed_tests = 0;
    for (const TestCase& test : tests) {
        const int before = failure_count();
        test.fn();
        const bool ok = failure_count() == before;
        if (!ok) ++failed_tests;
        std::cout << (ok ? "[ PASS ] " : "[ FAIL ] ") << test.name << std::endl;
    }
    std::cout << tests.size() - failed_tests << "/" << tests.size()
              << " tests passed" << std::endl;
    return failed_tests == 0 ? 0 : 1;
}
