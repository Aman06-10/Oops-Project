#ifndef RELIEFOPS_TESTS_TESTFRAMEWORK_HPP
#define RELIEFOPS_TESTS_TESTFRAMEWORK_HPP

#include <exception>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace ReliefOps {
namespace Test {

struct TestCase {
    std::string name;
    void (*fn)();
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> cases;
    return cases;
}

inline int& failureCount() {
    static int failures = 0;
    return failures;
}

inline int& checkCount() {
    static int checks = 0;
    return checks;
}

struct Registrar {
    Registrar(const char* name, void (*fn)()) {
        TestCase tc;
        tc.name = name;
        tc.fn = fn;
        registry().push_back(tc);
    }
};

inline void recordFailure(const char* file, int line, const std::string& msg) {
    ++failureCount();
    std::cerr << "  [FAIL] " << file << ":" << line << " - " << msg << "\n";
}

inline int runAll() {
    int passedTests = 0;
    int failedTests = 0;
    const std::vector<TestCase>& cases = registry();

    for (std::size_t i = 0; i < cases.size(); ++i) {
        const int beforeFailures = failureCount();
        try {
            cases[i].fn();
        } catch (const std::exception& ex) {
            recordFailure(__FILE__, __LINE__,
                          std::string("Unhandled std::exception in test '") + cases[i].name +
                              "': " + ex.what());
        } catch (...) {
            recordFailure(__FILE__, __LINE__,
                          std::string("Unhandled unknown exception in test '") + cases[i].name + "'");
        }

        if (failureCount() == beforeFailures) {
            ++passedTests;
            std::cout << "[PASS] " << cases[i].name << "\n";
        } else {
            ++failedTests;
            std::cout << "[FAIL] " << cases[i].name << "\n";
        }
    }

    std::cout << "Summary: " << passedTests << "/" << cases.size() << " tests passed, "
              << checkCount() << " checks, " << failureCount() << " failures.\n";
    return failedTests == 0 ? 0 : 1;
}

}  // namespace Test
}  // namespace ReliefOps

#define TEST(name)                                                                                \
    static void erl_test_##name();                                                                \
    static ::ReliefOps::Test::Registrar erl_reg_##name(#name, &erl_test_##name);                  \
    static void erl_test_##name()

#define CHECK(expr)                                                                               \
    do {                                                                                          \
        ++::ReliefOps::Test::checkCount();                                                        \
        if (!(expr)) {                                                                            \
            ::ReliefOps::Test::recordFailure(__FILE__, __LINE__,                                  \
                                             std::string("CHECK failed: ") + #expr);              \
        }                                                                                         \
    } while (false)

#define CHECK_THROWS(expr, ExType)                                                                \
    do {                                                                                          \
        ++::ReliefOps::Test::checkCount();                                                        \
        bool erl_caught_expected = false;                                                         \
        try {                                                                                     \
            expr;                                                                                 \
        } catch (const ExType&) {                                                                 \
            erl_caught_expected = true;                                                           \
        } catch (const std::exception& erl_ex) {                                                  \
            ::ReliefOps::Test::recordFailure(                                                     \
                __FILE__, __LINE__,                                                               \
                std::string("CHECK_THROWS(" #expr ", " #ExType ") caught unexpected: ") +         \
                    erl_ex.what());                                                               \
            erl_caught_expected = true;                                                           \
            ++::ReliefOps::Test::failureCount();                                                  \
        } catch (...) {                                                                           \
            ::ReliefOps::Test::recordFailure(                                                     \
                __FILE__, __LINE__,                                                               \
                "CHECK_THROWS(" #expr ", " #ExType ") caught non-std exception");                 \
            erl_caught_expected = true;                                                           \
            ++::ReliefOps::Test::failureCount();                                                  \
        }                                                                                         \
        if (!erl_caught_expected) {                                                               \
            ::ReliefOps::Test::recordFailure(                                                     \
                __FILE__, __LINE__,                                                               \
                "CHECK_THROWS(" #expr ", " #ExType ") did not throw");                            \
        }                                                                                         \
    } while (false)

#endif  // RELIEFOPS_TESTS_TESTFRAMEWORK_HPP
