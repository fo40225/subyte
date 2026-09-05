/**
 * @file test_limits.cpp
 * @brief Unit tests for std::numeric_limits specialization (design.md §5.1)
 *
 * Tests all 14 predefined types for correctness of numeric_limits members.
 * Expectations derived from oracle_data.hpp and hand calculation from format specs.
 */

#include "subyte_test.hpp"
#include "oracle_data.hpp"
#include <subyte/subyte.hpp>

#include <limits>
#include <cmath>
#include <cstdint>

// Suppress deprecation warnings for has_denorm (deprecated in C++23)
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif

// Helper to check if two floating-point values are approximately equal
template<typename T>
bool approx_equal(T a, T b, T tolerance = T(1e-9)) {
    if (std::isnan(static_cast<double>(a)) && std::isnan(static_cast<double>(b))) {
        return true;
    }
    T diff = (a > b) ? (a - b) : (b - a);
    return diff <= tolerance;
}

// Helper to convert subyte to double for comparison
template<int S, int E, int M, subyte::fp_config C>
double to_double(subyte::subyte_t<S, E, M, C> x) {
    using bridge_t = subyte::detail::bridge_t<S, E, M, C>;
    return static_cast<double>(static_cast<bridge_t>(x));
}

// ============================================================================
// Test 1: Boolean properties (is_specialized, is_signed, is_integer, etc.)
// ============================================================================

SUBYTE_TEST(boolean_properties) {
    using namespace subyte;
    using lim = std::numeric_limits<fp8_e5m2>;

    // All subyte types should be specialized
    SUBYTE_CHECK(lim::is_specialized);

    // Signed types: all with S=1
    SUBYTE_CHECK(std::numeric_limits<fp8_e5m2>::is_signed);      // S=1
    SUBYTE_CHECK(std::numeric_limits<fp8_e4m3>::is_signed);      // S=1
    SUBYTE_CHECK(std::numeric_limits<fp8_e4m3fnuz>::is_signed);  // S=1
    SUBYTE_CHECK(std::numeric_limits<fp8_e5m2fnuz>::is_signed);  // S=1
    SUBYTE_CHECK(std::numeric_limits<mx_e3m2>::is_signed);       // S=1
    SUBYTE_CHECK(std::numeric_limits<mx_e2m3>::is_signed);       // S=1
    SUBYTE_CHECK(std::numeric_limits<mx_e2m1>::is_signed);       // S=1
    SUBYTE_CHECK(std::numeric_limits<mx_int8>::is_signed);       // S=1
    SUBYTE_CHECK(std::numeric_limits<int8>::is_signed);          // S=1
    SUBYTE_CHECK(std::numeric_limits<int4>::is_signed);          // S=1

    // Unsigned types: all with S=0
    SUBYTE_CHECK(!std::numeric_limits<e8m0>::is_signed);         // S=0
    SUBYTE_CHECK(!std::numeric_limits<uint8>::is_signed);        // S=0
    SUBYTE_CHECK(!std::numeric_limits<uint4>::is_signed);        // S=0
    SUBYTE_CHECK(!std::numeric_limits<uint2>::is_signed);        // S=0

    // All subyte types are NOT integer (they're floating-point or fixed-point)
    SUBYTE_CHECK(!lim::is_integer);

    // All subyte types are NOT exact (floating-point has rounding)
    SUBYTE_CHECK(!lim::is_exact);

    // All subyte types are bounded (finite range)
    SUBYTE_CHECK(lim::is_bounded);

    // All subyte types are NOT modular (no wrap-around by default)
    SUBYTE_CHECK(!lim::is_modular);
}

// ============================================================================
// Test 2: Infinity and NaN support
// ============================================================================

SUBYTE_TEST(infinity_and_nan_support) {
    using namespace subyte;

    // Types with infinity: only fp8_e5m2 (IEEE conventions)
    // From design.md §6: fp8_e5m2 has has_inf=true (default)
    SUBYTE_CHECK(std::numeric_limits<fp8_e5m2>::has_infinity);
    SUBYTE_CHECK(std::numeric_limits<mx_e5m2>::has_infinity);  // alias of fp8_e5m2

    // Types without infinity: all others explicitly set has_inf=false
    SUBYTE_CHECK(!std::numeric_limits<fp8_e4m3>::has_infinity);
    SUBYTE_CHECK(!std::numeric_limits<fp8_e4m3fnuz>::has_infinity);
    SUBYTE_CHECK(!std::numeric_limits<fp8_e5m2fnuz>::has_infinity);
    SUBYTE_CHECK(!std::numeric_limits<mx_e3m2>::has_infinity);
    SUBYTE_CHECK(!std::numeric_limits<mx_e2m3>::has_infinity);
    SUBYTE_CHECK(!std::numeric_limits<mx_e2m1>::has_infinity);
    SUBYTE_CHECK(!std::numeric_limits<mx_int8>::has_infinity);
    SUBYTE_CHECK(!std::numeric_limits<e8m0>::has_infinity);
    SUBYTE_CHECK(!std::numeric_limits<uint8>::has_infinity);
    SUBYTE_CHECK(!std::numeric_limits<int8>::has_infinity);
    SUBYTE_CHECK(!std::numeric_limits<uint4>::has_infinity);
    SUBYTE_CHECK(!std::numeric_limits<int4>::has_infinity);
    SUBYTE_CHECK(!std::numeric_limits<uint2>::has_infinity);

    // Types with NaN: those with nan != nan_enc::none
    // has_quiet_NaN = (C.nan != nan_enc::none)
    SUBYTE_CHECK(std::numeric_limits<fp8_e5m2>::has_quiet_NaN);      // nan=ieee
    SUBYTE_CHECK(std::numeric_limits<fp8_e4m3>::has_quiet_NaN);      // nan=ocp
    SUBYTE_CHECK(std::numeric_limits<fp8_e4m3fnuz>::has_quiet_NaN);  // nan=fnuz
    SUBYTE_CHECK(std::numeric_limits<fp8_e5m2fnuz>::has_quiet_NaN);  // nan=fnuz
    SUBYTE_CHECK(std::numeric_limits<e8m0>::has_quiet_NaN);          // nan=ocp

    // Types without NaN: nan=none
    SUBYTE_CHECK(!std::numeric_limits<mx_e3m2>::has_quiet_NaN);
    SUBYTE_CHECK(!std::numeric_limits<mx_e2m3>::has_quiet_NaN);
    SUBYTE_CHECK(!std::numeric_limits<mx_e2m1>::has_quiet_NaN);
    SUBYTE_CHECK(!std::numeric_limits<mx_int8>::has_quiet_NaN);
    SUBYTE_CHECK(!std::numeric_limits<uint8>::has_quiet_NaN);
    SUBYTE_CHECK(!std::numeric_limits<int8>::has_quiet_NaN);
    SUBYTE_CHECK(!std::numeric_limits<uint4>::has_quiet_NaN);
    SUBYTE_CHECK(!std::numeric_limits<int4>::has_quiet_NaN);
    SUBYTE_CHECK(!std::numeric_limits<uint2>::has_quiet_NaN);

    // No subyte type has signaling NaN (insufficient bits)
    SUBYTE_CHECK(!std::numeric_limits<fp8_e5m2>::has_signaling_NaN);
    SUBYTE_CHECK(!std::numeric_limits<fp8_e4m3>::has_signaling_NaN);
}

// ============================================================================
// Test 3: Denormal support (has_denorm)
// ============================================================================

SUBYTE_TEST(denormal_support) {
    using namespace subyte;

    // Types with subnormals: has_subnorm=true (default for E>0)
    SUBYTE_CHECK(std::numeric_limits<fp8_e5m2>::has_denorm == std::denorm_present);
    SUBYTE_CHECK(std::numeric_limits<fp8_e4m3>::has_denorm == std::denorm_present);
    SUBYTE_CHECK(std::numeric_limits<fp8_e4m3fnuz>::has_denorm == std::denorm_present);
    SUBYTE_CHECK(std::numeric_limits<fp8_e5m2fnuz>::has_denorm == std::denorm_present);
    SUBYTE_CHECK(std::numeric_limits<mx_e3m2>::has_denorm == std::denorm_present);
    SUBYTE_CHECK(std::numeric_limits<mx_e2m3>::has_denorm == std::denorm_present);
    SUBYTE_CHECK(std::numeric_limits<mx_e2m1>::has_denorm == std::denorm_present);

    // Types without subnormals: has_subnorm=false
    SUBYTE_CHECK(std::numeric_limits<mx_int8>::has_denorm == std::denorm_absent);
    SUBYTE_CHECK(std::numeric_limits<e8m0>::has_denorm == std::denorm_absent);
    SUBYTE_CHECK(std::numeric_limits<uint8>::has_denorm == std::denorm_absent);
    SUBYTE_CHECK(std::numeric_limits<int8>::has_denorm == std::denorm_absent);
    SUBYTE_CHECK(std::numeric_limits<uint4>::has_denorm == std::denorm_absent);
    SUBYTE_CHECK(std::numeric_limits<int4>::has_denorm == std::denorm_absent);
    SUBYTE_CHECK(std::numeric_limits<uint2>::has_denorm == std::denorm_absent);
}

// ============================================================================
// Test 4: digits (mantissa precision)
// ============================================================================

SUBYTE_TEST(digits_precision) {
    using namespace subyte;

    // Design.md §5.1: digits = M + (E > 0 ? 1 : 0)
    // When E > 0, there's an implicit leading 1 bit for normalized values

    // fp8_e5m2: M=2, E=5 → digits = 2 + 1 = 3
    SUBYTE_CHECK_EQ(std::numeric_limits<fp8_e5m2>::digits, 3);

    // fp8_e4m3: M=3, E=4 → digits = 3 + 1 = 4
    SUBYTE_CHECK_EQ(std::numeric_limits<fp8_e4m3>::digits, 4);

    // fp8_e4m3fnuz: M=3, E=4 → digits = 3 + 1 = 4
    SUBYTE_CHECK_EQ(std::numeric_limits<fp8_e4m3fnuz>::digits, 4);

    // fp8_e5m2fnuz: M=2, E=5 → digits = 2 + 1 = 3
    SUBYTE_CHECK_EQ(std::numeric_limits<fp8_e5m2fnuz>::digits, 3);

    // mx_e3m2: M=2, E=3 → digits = 2 + 1 = 3
    SUBYTE_CHECK_EQ(std::numeric_limits<mx_e3m2>::digits, 3);

    // mx_e2m3: M=3, E=2 → digits = 3 + 1 = 4
    SUBYTE_CHECK_EQ(std::numeric_limits<mx_e2m3>::digits, 4);

    // mx_e2m1: M=1, E=2 → digits = 1 + 1 = 2
    SUBYTE_CHECK_EQ(std::numeric_limits<mx_e2m1>::digits, 2);

    // mx_int8: M=7, E=0 → digits = 7 + 0 = 7
    SUBYTE_CHECK_EQ(std::numeric_limits<mx_int8>::digits, 7);

    // e8m0: M=0, E=8 → digits = 0 + 1 = 1
    SUBYTE_CHECK_EQ(std::numeric_limits<e8m0>::digits, 1);

    // uint8: M=8, E=0 → digits = 8 + 0 = 8
    SUBYTE_CHECK_EQ(std::numeric_limits<uint8>::digits, 8);

    // int8: M=7, E=0 → digits = 7 + 0 = 7
    SUBYTE_CHECK_EQ(std::numeric_limits<int8>::digits, 7);

    // uint4: M=4, E=0 → digits = 4 + 0 = 4
    SUBYTE_CHECK_EQ(std::numeric_limits<uint4>::digits, 4);

    // int4: M=3, E=0 → digits = 3 + 0 = 3
    SUBYTE_CHECK_EQ(std::numeric_limits<int4>::digits, 3);

    // uint2: M=2, E=0 → digits = 2 + 0 = 2
    SUBYTE_CHECK_EQ(std::numeric_limits<uint2>::digits, 2);

    // All types are radix 2
    SUBYTE_CHECK_EQ(std::numeric_limits<fp8_e5m2>::radix, 2);
    SUBYTE_CHECK_EQ(std::numeric_limits<e8m0>::radix, 2);
    SUBYTE_CHECK_EQ(std::numeric_limits<uint8>::radix, 2);
}

// ============================================================================
// Test 5: Exponent ranges
// ============================================================================

SUBYTE_TEST(exponent_ranges) {
    using namespace subyte;

    // Design.md §5.1: min_exponent = 2 - bias (for E > 0)
    // max_exponent depends on whether format has Inf

    // fp8_e5m2: bias=15, has_inf=true
    // min_exponent = 2 - 15 = -13
    // max_exponent = (2^5-1-1) - 15 + 1 = 30 - 15 + 1 = 16
    SUBYTE_CHECK_EQ(std::numeric_limits<fp8_e5m2>::min_exponent, -13);
    SUBYTE_CHECK_EQ(std::numeric_limits<fp8_e5m2>::max_exponent, 16);

    // fp8_e4m3: bias=7, has_inf=false
    // min_exponent = 2 - 7 = -5
    // max_exponent = (2^4-1) - 7 + 1 = 15 - 7 + 1 = 9
    SUBYTE_CHECK_EQ(std::numeric_limits<fp8_e4m3>::min_exponent, -5);
    SUBYTE_CHECK_EQ(std::numeric_limits<fp8_e4m3>::max_exponent, 9);

    // fp8_e4m3fnuz: bias=8, has_inf=false
    // min_exponent = 2 - 8 = -6
    // max_exponent = 15 - 8 + 1 = 8
    SUBYTE_CHECK_EQ(std::numeric_limits<fp8_e4m3fnuz>::min_exponent, -6);
    SUBYTE_CHECK_EQ(std::numeric_limits<fp8_e4m3fnuz>::max_exponent, 8);

    // fp8_e5m2fnuz: bias=16, has_inf=false
    // min_exponent = 2 - 16 = -14
    // max_exponent = 31 - 16 + 1 = 16
    SUBYTE_CHECK_EQ(std::numeric_limits<fp8_e5m2fnuz>::min_exponent, -14);
    SUBYTE_CHECK_EQ(std::numeric_limits<fp8_e5m2fnuz>::max_exponent, 16);

    // mx_e3m2: bias=3, has_inf=false
    // min_exponent = 2 - 3 = -1
    // max_exponent = 7 - 3 + 1 = 5
    SUBYTE_CHECK_EQ(std::numeric_limits<mx_e3m2>::min_exponent, -1);
    SUBYTE_CHECK_EQ(std::numeric_limits<mx_e3m2>::max_exponent, 5);

    // mx_e2m3: bias=1, has_inf=false
    // min_exponent = 2 - 1 = 1
    // max_exponent = 3 - 1 + 1 = 3
    SUBYTE_CHECK_EQ(std::numeric_limits<mx_e2m3>::min_exponent, 1);
    SUBYTE_CHECK_EQ(std::numeric_limits<mx_e2m3>::max_exponent, 3);

    // mx_e2m1: bias=1, has_inf=false
    // min_exponent = 2 - 1 = 1
    // max_exponent = 3 - 1 + 1 = 3
    SUBYTE_CHECK_EQ(std::numeric_limits<mx_e2m1>::min_exponent, 1);
    SUBYTE_CHECK_EQ(std::numeric_limits<mx_e2m1>::max_exponent, 3);

    // e8m0: bias=127, has_inf=false, no subnormals
    // min_exponent = 2 - 127 = -125
    // max_exponent = 255 - 127 + 1 = 129
    SUBYTE_CHECK_EQ(std::numeric_limits<e8m0>::min_exponent, -125);
    SUBYTE_CHECK_EQ(std::numeric_limits<e8m0>::max_exponent, 129);

    // Integer types (E=0) have min_exponent = max_exponent = 0
    SUBYTE_CHECK_EQ(std::numeric_limits<mx_int8>::min_exponent, 0);
    SUBYTE_CHECK_EQ(std::numeric_limits<mx_int8>::max_exponent, 0);
    SUBYTE_CHECK_EQ(std::numeric_limits<uint8>::min_exponent, 0);
    SUBYTE_CHECK_EQ(std::numeric_limits<uint8>::max_exponent, 0);
    SUBYTE_CHECK_EQ(std::numeric_limits<int8>::min_exponent, 0);
    SUBYTE_CHECK_EQ(std::numeric_limits<int8>::max_exponent, 0);
}

// ============================================================================
// Test 6: min() - smallest positive normal value
// ============================================================================

SUBYTE_TEST(min_positive_normal) {
    using namespace subyte;

    // min() returns the smallest positive NORMAL value
    // For formats with subnormals: 2^(1-bias)
    // For e8m0 (no zero, no subnormals): 2^(0-bias) = 2^-127

    // Check against oracle data
    auto check_min = [](auto type_val, const oracle::TypeStats& stats, const char* name) {
        using T = decltype(type_val);
        double actual = to_double(std::numeric_limits<T>::min());
        double expected = stats.min_positive_normal;
        if (!approx_equal(actual, expected, 1e-12)) {
            std::cerr << name << " min() mismatch: got " << actual
                     << ", expected " << expected << "\n";
            SUBYTE_FAIL(name);
        }
    };

    check_min(fp8_e5m2{}, oracle::fp8_e5m2_stats, "fp8_e5m2");
    check_min(fp8_e4m3{}, oracle::fp8_e4m3_stats, "fp8_e4m3");
    check_min(fp8_e4m3fnuz{}, oracle::fp8_e4m3fnuz_stats, "fp8_e4m3fnuz");
    check_min(fp8_e5m2fnuz{}, oracle::fp8_e5m2fnuz_stats, "fp8_e5m2fnuz");
    check_min(mx_e3m2{}, oracle::mx_e3m2_stats, "mx_e3m2");
    check_min(mx_e2m3{}, oracle::mx_e2m3_stats, "mx_e2m3");
    check_min(mx_e2m1{}, oracle::mx_e2m1_stats, "mx_e2m1");

    // Integer types: min() = 1
    SUBYTE_CHECK_EQ(to_double(std::numeric_limits<mx_int8>::min()), 1.0);
    SUBYTE_CHECK_EQ(to_double(std::numeric_limits<uint8>::min()), 1.0);
    SUBYTE_CHECK_EQ(to_double(std::numeric_limits<int8>::min()), 1.0);
    SUBYTE_CHECK_EQ(to_double(std::numeric_limits<uint4>::min()), 1.0);
    SUBYTE_CHECK_EQ(to_double(std::numeric_limits<int4>::min()), 1.0);
    SUBYTE_CHECK_EQ(to_double(std::numeric_limits<uint2>::min()), 1.0);

    // e8m0 special case: no zero, so min is 2^-127
    // Oracle: min_positive_normal = 5.87747175411143754e-39 = 2^-127
    check_min(e8m0{}, oracle::e8m0_stats, "e8m0");
}

// ============================================================================
// Test 7: max() - largest finite value (CRITICAL)
// ============================================================================

SUBYTE_TEST(max_finite_value) {
    using namespace subyte;

    // CRITICAL: max() must return the largest FINITE value, never NaN or Inf
    // fp8_e4m3: max is 0x7E (448), NOT 0x7F (which is NaN)
    // e8m0: max is 0xFE (2^127), NOT 0xFF (which is NaN)

    auto check_max = [](auto type_val, const oracle::TypeStats& stats, const char* name) {
        using T = decltype(type_val);
        T max_val = std::numeric_limits<T>::max();

        // max() must not be NaN
        double max_dbl = to_double(max_val);
        if (std::isnan(max_dbl)) {
            std::cerr << name << " max() is NaN!\n";
            SUBYTE_FAIL(name);
            return;
        }

        // max() must not be Inf
        if (std::isinf(max_dbl)) {
            std::cerr << name << " max() is Inf!\n";
            SUBYTE_FAIL(name);
            return;
        }

        // Check against oracle
        double expected = stats.max_finite;
        if (!approx_equal(max_dbl, expected, expected * 1e-9)) {
            std::cerr << name << " max() mismatch: got " << max_dbl
                     << ", expected " << expected << "\n";
            SUBYTE_FAIL(name);
        }
    };

    check_max(fp8_e5m2{}, oracle::fp8_e5m2_stats, "fp8_e5m2");
    check_max(fp8_e4m3{}, oracle::fp8_e4m3_stats, "fp8_e4m3");
    check_max(fp8_e4m3fnuz{}, oracle::fp8_e4m3fnuz_stats, "fp8_e4m3fnuz");
    check_max(fp8_e5m2fnuz{}, oracle::fp8_e5m2fnuz_stats, "fp8_e5m2fnuz");
    check_max(mx_e3m2{}, oracle::mx_e3m2_stats, "mx_e3m2");
    check_max(mx_e2m3{}, oracle::mx_e2m3_stats, "mx_e2m3");
    check_max(mx_e2m1{}, oracle::mx_e2m1_stats, "mx_e2m1");
    check_max(mx_int8{}, oracle::mx_int8_stats, "mx_int8");
    check_max(e8m0{}, oracle::e8m0_stats, "e8m0");
    check_max(uint8{}, oracle::uint8_stats, "uint8");
    check_max(int8{}, oracle::int8_stats, "int8");
    check_max(uint4{}, oracle::uint4_stats, "uint4");
    check_max(int4{}, oracle::int4_stats, "int4");
    check_max(uint2{}, oracle::uint2_stats, "uint2");

    // Explicit check for fp8_e4m3: max must be 448, not NaN
    // From design.md: fp8_e4m3 uses OCP encoding where 0x7F is the only NaN
    // So max finite is 0x7E = sign=0, exp=1111, mant=110 = 448
    double fp8_e4m3_max = to_double(std::numeric_limits<fp8_e4m3>::max());
    SUBYTE_CHECK(!std::isnan(fp8_e4m3_max));
    SUBYTE_CHECK(approx_equal(fp8_e4m3_max, 448.0, 0.1));

    // Explicit check for e8m0: max must be 2^127, not NaN
    // e8m0 uses OCP encoding where 0xFF is NaN, so max is 0xFE = 2^127
    double e8m0_max = to_double(std::numeric_limits<e8m0>::max());
    SUBYTE_CHECK(!std::isnan(e8m0_max));
    // 2^127 ≈ 1.7014e38
    SUBYTE_CHECK(approx_equal(e8m0_max, 1.70141183460469232e+38, 1e30));
}

// ============================================================================
// Test 8: lowest() - most negative finite value
// ============================================================================

SUBYTE_TEST(lowest_value) {
    using namespace subyte;

    // Design.md §5.1: lowest() = -max() for signed, 0 for unsigned

    auto check_lowest_signed = [](auto type_val, const oracle::TypeStats& /* stats */, const char* name) {
        using T = decltype(type_val);
        double lowest_val = to_double(std::numeric_limits<T>::lowest());
        double max_val = to_double(std::numeric_limits<T>::max());
        double expected = -max_val;

        if (!approx_equal(lowest_val, expected, std::abs(expected) * 1e-9)) {
            std::cerr << name << " lowest() mismatch: got " << lowest_val
                     << ", expected " << expected << "\n";
            SUBYTE_FAIL(name);
        }
    };

    auto check_lowest_unsigned = [](auto type_val, const char* name) {
        using T = decltype(type_val);
        double lowest_val = to_double(std::numeric_limits<T>::lowest());
        if (!approx_equal(lowest_val, 0.0, 1e-12)) {
            std::cerr << name << " lowest() should be 0 for unsigned, got " << lowest_val << "\n";
            SUBYTE_FAIL(name);
        }
    };

    // Signed types: lowest = -max
    check_lowest_signed(fp8_e5m2{}, oracle::fp8_e5m2_stats, "fp8_e5m2");
    check_lowest_signed(fp8_e4m3{}, oracle::fp8_e4m3_stats, "fp8_e4m3");
    check_lowest_signed(fp8_e4m3fnuz{}, oracle::fp8_e4m3fnuz_stats, "fp8_e4m3fnuz");
    check_lowest_signed(fp8_e5m2fnuz{}, oracle::fp8_e5m2fnuz_stats, "fp8_e5m2fnuz");
    check_lowest_signed(mx_e3m2{}, oracle::mx_e3m2_stats, "mx_e3m2");
    check_lowest_signed(mx_e2m3{}, oracle::mx_e2m3_stats, "mx_e2m3");
    check_lowest_signed(mx_e2m1{}, oracle::mx_e2m1_stats, "mx_e2m1");
    check_lowest_signed(mx_int8{}, oracle::mx_int8_stats, "mx_int8");
    check_lowest_signed(int8{}, oracle::int8_stats, "int8");
    check_lowest_signed(int4{}, oracle::int4_stats, "int4");

    // Unsigned types: lowest = 0
    check_lowest_unsigned(e8m0{}, "e8m0");
    check_lowest_unsigned(uint8{}, "uint8");
    check_lowest_unsigned(uint4{}, "uint4");
    check_lowest_unsigned(uint2{}, "uint2");
}

// ============================================================================
// Test 9: infinity() - only for types with has_inf=true
// ============================================================================

SUBYTE_TEST(infinity_value) {
    using namespace subyte;

    // Only fp8_e5m2 (and alias mx_e5m2) have infinity
    // infinity() should return actual Inf for those, 0 for others

    // fp8_e5m2: has_inf=true, should return Inf
    // Pattern: sign=0, exp=11111, mant=00
    auto inf_e5m2 = std::numeric_limits<fp8_e5m2>::infinity();
    double inf_e5m2_dbl = to_double(inf_e5m2);
    SUBYTE_CHECK(std::isinf(inf_e5m2_dbl));
    SUBYTE_CHECK(inf_e5m2_dbl > 0);  // Positive infinity

    // All others should return zero (no infinity support)
    // Exception: e8m0 has no zero representation, so infinity() returns T{} which is min()
    SUBYTE_CHECK_EQ(to_double(std::numeric_limits<fp8_e4m3>::infinity()), 0.0);
    SUBYTE_CHECK_EQ(to_double(std::numeric_limits<fp8_e4m3fnuz>::infinity()), 0.0);
    SUBYTE_CHECK_EQ(to_double(std::numeric_limits<fp8_e5m2fnuz>::infinity()), 0.0);
    SUBYTE_CHECK_EQ(to_double(std::numeric_limits<mx_e3m2>::infinity()), 0.0);
    SUBYTE_CHECK_EQ(to_double(std::numeric_limits<mx_e2m3>::infinity()), 0.0);
    SUBYTE_CHECK_EQ(to_double(std::numeric_limits<mx_e2m1>::infinity()), 0.0);

    // e8m0 has no zero representation (exponent-only format starting at 2^-127)
    // infinity() for e8m0 returns 0.0 (encoded to nearest representable = min())
    double e8m0_inf = to_double(std::numeric_limits<e8m0>::infinity());
    SUBYTE_CHECK(e8m0_inf == to_double(std::numeric_limits<e8m0>::min()));

    SUBYTE_CHECK_EQ(to_double(std::numeric_limits<uint8>::infinity()), 0.0);
    SUBYTE_CHECK_EQ(to_double(std::numeric_limits<int8>::infinity()), 0.0);
}

// ============================================================================
// Test 10: quiet_NaN() - including e8m0 special case
// ============================================================================

SUBYTE_TEST(quiet_nan_value) {
    using namespace subyte;

    // Types with NaN support should return NaN
    // Types without NaN support should return 0

    auto check_nan = [](auto type_val, bool should_be_nan, const char* name) {
        using T = decltype(type_val);
        T nan_val = std::numeric_limits<T>::quiet_NaN();
        double nan_dbl = to_double(nan_val);

        if (should_be_nan) {
            if (!std::isnan(nan_dbl)) {
                std::cerr << name << " quiet_NaN() should be NaN, got " << nan_dbl << "\n";
                SUBYTE_FAIL(name);
            }
        } else {
            if (nan_dbl != 0.0) {
                std::cerr << name << " quiet_NaN() should be 0 (no NaN support), got " << nan_dbl << "\n";
                SUBYTE_FAIL(name);
            }
        }
    };

    // Types with NaN
    check_nan(fp8_e5m2{}, true, "fp8_e5m2");
    check_nan(fp8_e4m3{}, true, "fp8_e4m3");
    check_nan(fp8_e4m3fnuz{}, true, "fp8_e4m3fnuz");
    check_nan(fp8_e5m2fnuz{}, true, "fp8_e5m2fnuz");
    check_nan(e8m0{}, true, "e8m0");

    // Types without NaN
    check_nan(mx_e3m2{}, false, "mx_e3m2");
    check_nan(mx_e2m3{}, false, "mx_e2m3");
    check_nan(mx_e2m1{}, false, "mx_e2m1");
    check_nan(mx_int8{}, false, "mx_int8");
    check_nan(uint8{}, false, "uint8");
    check_nan(int8{}, false, "int8");
    check_nan(uint4{}, false, "uint4");
    check_nan(int4{}, false, "int4");
    check_nan(uint2{}, false, "uint2");

    // CRITICAL: e8m0 quiet_NaN() must be 0xFF
    // From design.md: e8m0 uses OCP encoding, NaN = 0xFF (all ones)
    e8m0 e8m0_nan = std::numeric_limits<e8m0>::quiet_NaN();
    SUBYTE_CHECK_EQ(e8m0_nan.raw_bits(), 0xFF);

    // fp8_e4m3 with OCP encoding: NaN should be 0x7F (exp=1111, mant=111)
    fp8_e4m3 e4m3_nan = std::numeric_limits<fp8_e4m3>::quiet_NaN();
    SUBYTE_CHECK_EQ(e4m3_nan.raw_bits(), 0x7F);

    // fp8_e4m3fnuz with FNUZ encoding: NaN is sign=1, exp=0, mant=0 = 0x80
    fp8_e4m3fnuz e4m3fnuz_nan = std::numeric_limits<fp8_e4m3fnuz>::quiet_NaN();
    SUBYTE_CHECK_EQ(e4m3fnuz_nan.raw_bits(), 0x80);
}

// ============================================================================
// Test 11: denorm_min() - smallest positive subnormal
// ============================================================================

SUBYTE_TEST(denorm_min_value) {
    using namespace subyte;

    // denorm_min() returns the smallest positive subnormal if supported,
    // otherwise returns min()

    auto check_denorm = [](auto type_val, const oracle::TypeStats& stats, const char* name) {
        using T = decltype(type_val);
        double denorm_val = to_double(std::numeric_limits<T>::denorm_min());

        double expected;
        if (stats.min_positive_subnormal > 0) {
            // Has subnormals
            expected = stats.min_positive_subnormal;
        } else {
            // No subnormals: denorm_min() = min()
            expected = stats.min_positive_normal;
        }

        if (!approx_equal(denorm_val, expected, 1e-12)) {
            std::cerr << name << " denorm_min() mismatch: got " << denorm_val
                     << ", expected " << expected << "\n";
            SUBYTE_FAIL(name);
        }
    };

    check_denorm(fp8_e5m2{}, oracle::fp8_e5m2_stats, "fp8_e5m2");
    check_denorm(fp8_e4m3{}, oracle::fp8_e4m3_stats, "fp8_e4m3");
    check_denorm(fp8_e4m3fnuz{}, oracle::fp8_e4m3fnuz_stats, "fp8_e4m3fnuz");
    check_denorm(fp8_e5m2fnuz{}, oracle::fp8_e5m2fnuz_stats, "fp8_e5m2fnuz");
    check_denorm(mx_e3m2{}, oracle::mx_e3m2_stats, "mx_e3m2");
    check_denorm(mx_e2m3{}, oracle::mx_e2m3_stats, "mx_e2m3");
    check_denorm(mx_e2m1{}, oracle::mx_e2m1_stats, "mx_e2m1");
    check_denorm(mx_int8{}, oracle::mx_int8_stats, "mx_int8");
    check_denorm(e8m0{}, oracle::e8m0_stats, "e8m0");
    check_denorm(uint8{}, oracle::uint8_stats, "uint8");
    check_denorm(int8{}, oracle::int8_stats, "int8");
    check_denorm(uint4{}, oracle::uint4_stats, "uint4");
    check_denorm(int4{}, oracle::int4_stats, "int4");
    check_denorm(uint2{}, oracle::uint2_stats, "uint2");
}

// ============================================================================
// Test 12: epsilon() and round_error()
// ============================================================================

SUBYTE_TEST(epsilon_and_round_error) {
    using namespace subyte;

    // epsilon() is the smallest value such that 1.0 + epsilon != 1.0
    // For binary floating-point: epsilon = 2^(-M) for normalized formats
    // This is the ULP (unit in last place) at 1.0

    // fp8_e5m2: M=2 → epsilon = 2^-2 = 0.25
    // At 1.0: sign=0, exp=bias=15, mant=00
    // Next value: mant=01 → 1.0 + 2^-2 = 1.25
    // So epsilon = 0.25
    SUBYTE_CHECK(approx_equal(to_double(std::numeric_limits<fp8_e5m2>::epsilon()), 0.25, 1e-9));

    // fp8_e4m3: M=3 → epsilon = 2^-3 = 0.125
    SUBYTE_CHECK(approx_equal(to_double(std::numeric_limits<fp8_e4m3>::epsilon()), 0.125, 1e-9));

    // e8m0: M=0 → no fractional bits, epsilon = 1.0 (next representable after any value)
    SUBYTE_CHECK(approx_equal(to_double(std::numeric_limits<e8m0>::epsilon()), 1.0, 1e-9));

    // Integer types: epsilon = 1 (smallest increment)
    SUBYTE_CHECK(approx_equal(to_double(std::numeric_limits<uint8>::epsilon()), 1.0, 1e-9));
    SUBYTE_CHECK(approx_equal(to_double(std::numeric_limits<int8>::epsilon()), 1.0, 1e-9));

    // round_error() exists but is implementation-defined
    // Just check it returns a valid value (non-NaN)
    SUBYTE_CHECK(!std::isnan(to_double(std::numeric_limits<fp8_e5m2>::round_error())));
}

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

SUBYTE_TEST_MAIN("limits")
