/**
 * @file subyte_test.hpp
 * @brief Minimal header-only unit testing harness for the subyte library
 *
 * This header provides a lightweight testing framework that works correctly
 * in both Debug and Release builds (including with NDEBUG defined).
 * All checks continue execution after failure and report results to stdout/stderr.
 */

#ifndef SUBYTE_TEST_HPP
#define SUBYTE_TEST_HPP

#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <functional>
#include <cmath>
#include <type_traits>
#include <concepts>

namespace subyte_test_internal {

// Type trait to detect if a type is streamable to std::ostream
template<typename T>
concept Streamable = requires(std::ostream& os, const T& t) {
    { os << t } -> std::convertible_to<std::ostream&>;
};

// Global test state
struct TestState {
    std::vector<std::function<void()>> tests;
    std::vector<std::string> test_names;
    int total_checks = 0;
    int total_failures = 0;
    int current_test_failures = 0;
    std::string current_test_name;
};

inline TestState& get_state() {
    static TestState state;
    return state;
}

// Test registration helper
struct TestRegistrar {
    TestRegistrar(const char* name, std::function<void()> func) {
        auto& state = get_state();
        state.tests.push_back(func);
        state.test_names.push_back(name);
    }
};

// Record a check failure
inline void record_failure(const char* file, int line, const std::string& message) {
    auto& state = get_state();
    state.total_failures++;
    state.current_test_failures++;
    std::cerr << file << ":" << line << ": FAIL: " << message << "\n";
}

// SUBYTE_CHECK implementation
inline void check_impl(bool condition, const char* expr, const char* file, int line) {
    auto& state = get_state();
    state.total_checks++;
    if (!condition) {
        record_failure(file, line, std::string("check failed: ") + expr);
    }
}

// SUBYTE_CHECK_EQ implementation with streamable detection
template<typename T, typename U>
inline void check_eq_impl(const T& actual, const U& expected,
                          const char* actual_expr, const char* expected_expr,
                          const char* file, int line) {
    auto& state = get_state();
    state.total_checks++;

    if (!(actual == expected)) {
        std::ostringstream msg;
        msg << actual_expr << " == " << expected_expr << " failed";

        // Only print values if both types are streamable
        if constexpr (Streamable<T> && Streamable<U>) {
            msg << "\n  actual:   " << actual
                << "\n  expected: " << expected;
        }

        record_failure(file, line, msg.str());
    }
}

// SUBYTE_CHECK_NE implementation with streamable detection
template<typename T, typename U>
inline void check_ne_impl(const T& a, const U& b,
                          const char* a_expr, const char* b_expr,
                          const char* file, int line) {
    auto& state = get_state();
    state.total_checks++;

    if (!(a != b)) {
        std::ostringstream msg;
        msg << a_expr << " != " << b_expr << " failed (both equal";

        if constexpr (Streamable<T>) {
            msg << " to " << a;
        }
        msg << ")";

        record_failure(file, line, msg.str());
    }
}

// SUBYTE_CHECK_NEAR implementation for floating point
template<typename T, typename U, typename Tol>
inline void check_near_impl(const T& actual, const U& expected, const Tol& tolerance,
                            const char* actual_expr, const char* expected_expr,
                            const char* file, int line) {
    auto& state = get_state();
    state.total_checks++;

    // Compute the absolute difference, handling potential type conversions
    auto diff = (actual > expected) ? (actual - expected) : (expected - actual);

    if (!(diff <= tolerance)) {
        std::ostringstream msg;
        msg << actual_expr << " ~= " << expected_expr << " (tolerance " << tolerance << ") failed";

        if constexpr (Streamable<T> && Streamable<U>) {
            msg << "\n  actual:   " << actual
                << "\n  expected: " << expected
                << "\n  diff:     " << diff;
        }

        record_failure(file, line, msg.str());
    }
}

// SUBYTE_FAIL implementation
inline void fail_impl(const char* message, const char* file, int line) {
    auto& state = get_state();
    state.total_checks++;
    record_failure(file, line, std::string("explicit failure: ") + message);
}

// Run all registered tests
inline int run_tests(const char* suite_name) {
    auto& state = get_state();

    int passed = 0;
    int failed = 0;

    for (size_t i = 0; i < state.tests.size(); ++i) {
        state.current_test_name = state.test_names[i];
        state.current_test_failures = 0;

        state.tests[i]();

        if (state.current_test_failures == 0) {
            std::cout << "PASS: " << state.current_test_name << "\n";
            passed++;
        } else {
            std::cerr << "FAIL: " << state.current_test_name << "\n";
            failed++;
        }
    }

    // Print summary
    int total_tests = passed + failed;
    std::ostream& out = (failed == 0) ? std::cout : std::cerr;
    out << suite_name << ": " << passed << "/" << total_tests << " cases passed, "
        << state.total_checks << " checks, " << state.total_failures << " failures\n";

    return (state.total_failures == 0) ? 0 : 1;
}

} // namespace subyte_test_internal

// Public API macros

#define SUBYTE_TEST(name) \
    static void subyte_test_##name(); \
    static ::subyte_test_internal::TestRegistrar subyte_test_registrar_##name(#name, subyte_test_##name); \
    static void subyte_test_##name()

#define SUBYTE_CHECK(cond) \
    ::subyte_test_internal::check_impl((cond), #cond, __FILE__, __LINE__)

#define SUBYTE_CHECK_EQ(actual, expected) \
    ::subyte_test_internal::check_eq_impl((actual), (expected), #actual, #expected, __FILE__, __LINE__)

#define SUBYTE_CHECK_NE(a, b) \
    ::subyte_test_internal::check_ne_impl((a), (b), #a, #b, __FILE__, __LINE__)

#define SUBYTE_CHECK_NEAR(actual, expected, tolerance) \
    ::subyte_test_internal::check_near_impl((actual), (expected), (tolerance), #actual, #expected, __FILE__, __LINE__)

#define SUBYTE_FAIL(message) \
    ::subyte_test_internal::fail_impl((message), __FILE__, __LINE__)

#define SUBYTE_TEST_MAIN(suite_name) \
    int main() { \
        return ::subyte_test_internal::run_tests(suite_name); \
    }

#endif // SUBYTE_TEST_HPP
