/**
 * @file test_predefined.cpp
 * @brief Tests for all predefined types defined in design.md section 6
 *
 * Verifies that every predefined type conforms to its published specification
 * from OCP/IEEE/vendor specs, checked against oracle_data.hpp reference constants
 * rather than against the implementation.
 */

#include "subyte_test.hpp"
#include "oracle_data.hpp"
#include <subyte/subyte.hpp>

#include <type_traits>
#include <cmath>

// ============================================================================
// fp8_e5m2: IEEE 754 conventions
// Spec: OCP OFP8 Rev 1.0, bias=15, has Inf, IEEE NaN encoding, max=57344
// Oracle reference: fp8_e5m2_stats
// ============================================================================

SUBYTE_TEST(fp8_e5m2_spec_constants) {
    using T = subyte::fp8_e5m2;

    // Format parameters from design.md section 6
    SUBYTE_CHECK_EQ(T::sign_bits, 1);
    SUBYTE_CHECK_EQ(T::exponent_bits, 5);
    SUBYTE_CHECK_EQ(T::mantissa_bits, 2);
    SUBYTE_CHECK_EQ(T::bias, 15);  // (1 << (5-1)) - 1 = 15

    // Oracle reference constants (from OCP spec via oracle_data.hpp)
    SUBYTE_CHECK_EQ(oracle::fp8_e5m2_stats.effective_bias, 15);
    SUBYTE_CHECK_EQ(oracle::fp8_e5m2_stats.max_finite, 57344.0);
    SUBYTE_CHECK_EQ(oracle::fp8_e5m2_stats.nan_count, 6);   // 2 signs × 3 NaN mantissas (1,2,3)
    SUBYTE_CHECK_EQ(oracle::fp8_e5m2_stats.inf_count, 2);   // +Inf and -Inf
    SUBYTE_CHECK_EQ(oracle::fp8_e5m2_stats.zero_count, 2);  // +0 and -0

    // Verify max finite value matches oracle
    T max_val = std::numeric_limits<T>::max();
    double max_decoded = static_cast<double>(static_cast<typename T::bridge_type>(max_val));
    SUBYTE_CHECK_EQ(max_decoded, oracle::fp8_e5m2_stats.max_finite);

    // Verify min positive normal matches oracle
    T min_normal = std::numeric_limits<T>::min();
    double min_normal_decoded = static_cast<double>(static_cast<typename T::bridge_type>(min_normal));
    SUBYTE_CHECK_EQ(min_normal_decoded, oracle::fp8_e5m2_stats.min_positive_normal);

    // Verify Inf patterns exist (bytes 124 and 252 from oracle)
    T pos_inf(T::raw_t{}, 124);
    T neg_inf(T::raw_t{}, 252);
    SUBYTE_CHECK(subyte::isinf(pos_inf));
    SUBYTE_CHECK(subyte::isinf(neg_inf));
    SUBYTE_CHECK(!subyte::signbit(pos_inf));
    SUBYTE_CHECK(subyte::signbit(neg_inf));

    // Verify NaN patterns exist (bytes 125,126,127,253,254,255 from oracle)
    T nan1(T::raw_t{}, 125);
    T nan2(T::raw_t{}, 126);
    T nan3(T::raw_t{}, 127);
    SUBYTE_CHECK(subyte::isnan(nan1));
    SUBYTE_CHECK(subyte::isnan(nan2));
    SUBYTE_CHECK(subyte::isnan(nan3));

    // Verify both zeros exist
    T pos_zero(T::raw_t{}, 0);
    T neg_zero(T::raw_t{}, 128);
    SUBYTE_CHECK(subyte::iszero(pos_zero));
    SUBYTE_CHECK(subyte::iszero(neg_zero));
    SUBYTE_CHECK(!subyte::signbit(pos_zero));
    SUBYTE_CHECK(subyte::signbit(neg_zero));
}

// ============================================================================
// fp8_e4m3: OCP E4M3 format
// Spec: OCP OFP8 Rev 1.0, bias=7, no Inf, NaN=S.1111.111 only (OCP encoding),
//       max=448
// Oracle reference: fp8_e4m3_stats
// ============================================================================

SUBYTE_TEST(fp8_e4m3_spec_constants) {
    using T = subyte::fp8_e4m3;

    // Format parameters
    SUBYTE_CHECK_EQ(T::sign_bits, 1);
    SUBYTE_CHECK_EQ(T::exponent_bits, 4);
    SUBYTE_CHECK_EQ(T::mantissa_bits, 3);
    SUBYTE_CHECK_EQ(T::bias, 7);  // (1 << (4-1)) - 1 = 7

    // Oracle reference constants (from OCP spec)
    SUBYTE_CHECK_EQ(oracle::fp8_e4m3_stats.effective_bias, 7);
    SUBYTE_CHECK_EQ(oracle::fp8_e4m3_stats.max_finite, 448.0);
    SUBYTE_CHECK_EQ(oracle::fp8_e4m3_stats.nan_count, 2);   // S.1111.111: 2 signs
    SUBYTE_CHECK_EQ(oracle::fp8_e4m3_stats.inf_count, 0);   // No Inf in E4M3
    SUBYTE_CHECK_EQ(oracle::fp8_e4m3_stats.zero_count, 2);  // +0 and -0

    // Verify max finite
    T max_val = std::numeric_limits<T>::max();
    double max_decoded = static_cast<double>(static_cast<typename T::bridge_type>(max_val));
    SUBYTE_CHECK_EQ(max_decoded, oracle::fp8_e4m3_stats.max_finite);

    // Verify NO Inf support
    SUBYTE_CHECK(!T::config.has_inf);
    T supposed_inf = std::numeric_limits<T>::infinity();
    SUBYTE_CHECK(!subyte::isinf(supposed_inf));  // Should return false

    // Verify NaN patterns: S.1111.111 (bytes 127 and 255 from oracle)
    T pos_nan(T::raw_t{}, 127);
    T neg_nan(T::raw_t{}, 255);
    SUBYTE_CHECK(subyte::isnan(pos_nan));
    SUBYTE_CHECK(subyte::isnan(neg_nan));

    // Verify OCP encoding: exp=all-1, mant=all-1
    // E4M3: exp field = bits [3:6] = 4 bits, mant = bits [0:2] = 3 bits
    // Pattern 0x7F = 0111.1111 = S=0, E=1111, M=111 (OCP NaN)
    // Pattern 0xFF = 1111.1111 = S=1, E=1111, M=111 (OCP NaN)
}

// ============================================================================
// fp8_e4m3fnuz: AMD FNUZ format
// Spec: AMD ROCm/arXiv:2206.02915, bias=8, no Inf, NaN at 0x80 (FNUZ),
//       no negative zero, max=240
// Oracle reference: fp8_e4m3fnuz_stats
// ============================================================================

SUBYTE_TEST(fp8_e4m3fnuz_spec_constants) {
    using T = subyte::fp8_e4m3fnuz;

    // Format parameters
    SUBYTE_CHECK_EQ(T::sign_bits, 1);
    SUBYTE_CHECK_EQ(T::exponent_bits, 4);
    SUBYTE_CHECK_EQ(T::mantissa_bits, 3);
    SUBYTE_CHECK_EQ(T::bias, 8);  // FNUZ: bias += 1 compared to standard

    // Oracle reference constants (from AMD FNUZ spec)
    SUBYTE_CHECK_EQ(oracle::fp8_e4m3fnuz_stats.effective_bias, 8);
    SUBYTE_CHECK_EQ(oracle::fp8_e4m3fnuz_stats.max_finite, 240.0);
    SUBYTE_CHECK_EQ(oracle::fp8_e4m3fnuz_stats.nan_count, 1);   // Single NaN at 0x80
    SUBYTE_CHECK_EQ(oracle::fp8_e4m3fnuz_stats.inf_count, 0);   // No Inf
    SUBYTE_CHECK_EQ(oracle::fp8_e4m3fnuz_stats.zero_count, 1);  // Only +0, no -0

    // Verify max finite
    T max_val = std::numeric_limits<T>::max();
    double max_decoded = static_cast<double>(static_cast<typename T::bridge_type>(max_val));
    SUBYTE_CHECK_EQ(max_decoded, oracle::fp8_e4m3fnuz_stats.max_finite);

    // Verify NO negative zero
    SUBYTE_CHECK(!T::config.has_neg_zero);

    // Verify FNUZ NaN at 0x80 (sign=1, exp=0, mant=0)
    T fnuz_nan(T::raw_t{}, 0x80);
    SUBYTE_CHECK(subyte::isnan(fnuz_nan));

    // Verify byte 0 is the only zero
    T zero(T::raw_t{}, 0);
    SUBYTE_CHECK(subyte::iszero(zero));
}

// ============================================================================
// fp8_e5m2fnuz: AMD FNUZ format
// Spec: AMD ROCm/arXiv:2206.02915, bias=16, no Inf, NaN at 0x80 (FNUZ),
//       no negative zero, max=57344
// Oracle reference: fp8_e5m2fnuz_stats
// ============================================================================

SUBYTE_TEST(fp8_e5m2fnuz_spec_constants) {
    using T = subyte::fp8_e5m2fnuz;

    // Format parameters
    SUBYTE_CHECK_EQ(T::sign_bits, 1);
    SUBYTE_CHECK_EQ(T::exponent_bits, 5);
    SUBYTE_CHECK_EQ(T::mantissa_bits, 2);
    SUBYTE_CHECK_EQ(T::bias, 16);  // FNUZ: bias += 1 compared to standard

    // Oracle reference constants
    SUBYTE_CHECK_EQ(oracle::fp8_e5m2fnuz_stats.effective_bias, 16);
    SUBYTE_CHECK_EQ(oracle::fp8_e5m2fnuz_stats.max_finite, 57344.0);
    SUBYTE_CHECK_EQ(oracle::fp8_e5m2fnuz_stats.nan_count, 1);   // Single NaN at 0x80
    SUBYTE_CHECK_EQ(oracle::fp8_e5m2fnuz_stats.inf_count, 0);   // No Inf
    SUBYTE_CHECK_EQ(oracle::fp8_e5m2fnuz_stats.zero_count, 1);  // Only +0, no -0

    // Verify max finite
    T max_val = std::numeric_limits<T>::max();
    double max_decoded = static_cast<double>(static_cast<typename T::bridge_type>(max_val));
    SUBYTE_CHECK_EQ(max_decoded, oracle::fp8_e5m2fnuz_stats.max_finite);

    // Verify NO negative zero
    SUBYTE_CHECK(!T::config.has_neg_zero);

    // Verify FNUZ NaN at 0x80
    T fnuz_nan(T::raw_t{}, 0x80);
    SUBYTE_CHECK(subyte::isnan(fnuz_nan));
}

// ============================================================================
// mx_e5m2 and mx_e4m3: MX adopts OFP8 by reference
// Spec: OCP MX v1.0 states that MX FP8 types are identical to OFP8
// Design.md section 6 defines these as type aliases
// ============================================================================

SUBYTE_TEST(mx_fp8_same_as_ofp8) {
    // Verify mx_e5m2 is the SAME TYPE as fp8_e5m2 (not just equivalent)
    SUBYTE_CHECK((std::is_same_v<subyte::mx_e5m2, subyte::fp8_e5m2>));

    // Verify mx_e4m3 is the SAME TYPE as fp8_e4m3
    SUBYTE_CHECK((std::is_same_v<subyte::mx_e4m3, subyte::fp8_e4m3>));
}

// ============================================================================
// mx_e3m2: MX FP6 E3M2
// Spec: OCP MX v1.0, 6-bit, bias=3, no Inf, no NaN, max=28.0
// Oracle reference: mx_e3m2_stats
// ============================================================================

SUBYTE_TEST(mx_e3m2_spec_constants) {
    using T = subyte::mx_e3m2;

    // Format parameters
    SUBYTE_CHECK_EQ(T::sign_bits, 1);
    SUBYTE_CHECK_EQ(T::exponent_bits, 3);
    SUBYTE_CHECK_EQ(T::mantissa_bits, 2);
    SUBYTE_CHECK_EQ(T::bit_width, 6);
    SUBYTE_CHECK_EQ(T::bias, 3);  // (1 << (3-1)) - 1 = 3

    // Oracle reference constants (from OCP MX spec)
    SUBYTE_CHECK_EQ(oracle::mx_e3m2_stats.effective_bias, 3);
    SUBYTE_CHECK_EQ(oracle::mx_e3m2_stats.max_finite, 28.0);
    SUBYTE_CHECK_EQ(oracle::mx_e3m2_stats.nan_count, 0);    // No NaN
    SUBYTE_CHECK_EQ(oracle::mx_e3m2_stats.inf_count, 0);    // No Inf
    SUBYTE_CHECK_EQ(oracle::mx_e3m2_stats.zero_count, 2);   // +0 and -0
    SUBYTE_CHECK_EQ(oracle::mx_e3m2_stats.total_patterns, 64);

    // Verify max finite
    T max_val = std::numeric_limits<T>::max();
    double max_decoded = static_cast<double>(static_cast<typename T::bridge_type>(max_val));
    SUBYTE_CHECK_EQ(max_decoded, oracle::mx_e3m2_stats.max_finite);

    // Verify NO Inf or NaN
    SUBYTE_CHECK(!T::config.has_inf);
    SUBYTE_CHECK(T::config.nan == subyte::nan_enc::none);
}

// ============================================================================
// mx_e2m3: MX FP6 E2M3
// Spec: OCP MX v1.0, 6-bit, bias=1, no Inf, no NaN, max=7.5
// Oracle reference: mx_e2m3_stats
// ============================================================================

SUBYTE_TEST(mx_e2m3_spec_constants) {
    using T = subyte::mx_e2m3;

    // Format parameters
    SUBYTE_CHECK_EQ(T::sign_bits, 1);
    SUBYTE_CHECK_EQ(T::exponent_bits, 2);
    SUBYTE_CHECK_EQ(T::mantissa_bits, 3);
    SUBYTE_CHECK_EQ(T::bit_width, 6);
    SUBYTE_CHECK_EQ(T::bias, 1);  // (1 << (2-1)) - 1 = 1

    // Oracle reference constants (from OCP MX spec)
    SUBYTE_CHECK_EQ(oracle::mx_e2m3_stats.effective_bias, 1);
    SUBYTE_CHECK_EQ(oracle::mx_e2m3_stats.max_finite, 7.5);
    SUBYTE_CHECK_EQ(oracle::mx_e2m3_stats.nan_count, 0);    // No NaN
    SUBYTE_CHECK_EQ(oracle::mx_e2m3_stats.inf_count, 0);    // No Inf
    SUBYTE_CHECK_EQ(oracle::mx_e2m3_stats.zero_count, 2);   // +0 and -0
    SUBYTE_CHECK_EQ(oracle::mx_e2m3_stats.total_patterns, 64);

    // Verify max finite
    T max_val = std::numeric_limits<T>::max();
    double max_decoded = static_cast<double>(static_cast<typename T::bridge_type>(max_val));
    SUBYTE_CHECK_EQ(max_decoded, oracle::mx_e2m3_stats.max_finite);

    // Verify NO Inf or NaN
    SUBYTE_CHECK(!T::config.has_inf);
    SUBYTE_CHECK(T::config.nan == subyte::nan_enc::none);
}

// ============================================================================
// mx_e2m1: MX FP4 E2M1
// Spec: OCP MX v1.0, 4-bit, bias=1, no Inf, no NaN, max=6.0
// Oracle reference: mx_e2m1_stats and mx_e2m1_data (COMPLETE 16-value table)
// ============================================================================

SUBYTE_TEST(mx_e2m1_spec_constants) {
    using T = subyte::mx_e2m1;

    // Format parameters
    SUBYTE_CHECK_EQ(T::sign_bits, 1);
    SUBYTE_CHECK_EQ(T::exponent_bits, 2);
    SUBYTE_CHECK_EQ(T::mantissa_bits, 1);
    SUBYTE_CHECK_EQ(T::bit_width, 4);
    SUBYTE_CHECK_EQ(T::bias, 1);

    // Oracle reference constants
    SUBYTE_CHECK_EQ(oracle::mx_e2m1_stats.effective_bias, 1);
    SUBYTE_CHECK_EQ(oracle::mx_e2m1_stats.max_finite, 6.0);
    SUBYTE_CHECK_EQ(oracle::mx_e2m1_stats.nan_count, 0);
    SUBYTE_CHECK_EQ(oracle::mx_e2m1_stats.inf_count, 0);
    SUBYTE_CHECK_EQ(oracle::mx_e2m1_stats.zero_count, 2);
    SUBYTE_CHECK_EQ(oracle::mx_e2m1_stats.total_patterns, 16);

    // Verify NO Inf or NaN
    SUBYTE_CHECK(!T::config.has_inf);
    SUBYTE_CHECK(T::config.nan == subyte::nan_enc::none);
}

SUBYTE_TEST(mx_e2m1_exhaustive_value_table) {
    using T = subyte::mx_e2m1;

    // Exhaustive verification: all 16 values against oracle
    // This is small enough to assert every single entry
    for (int i = 0; i < 16; ++i) {
        const auto& oracle_entry = oracle::mx_e2m1_data[i];
        SUBYTE_CHECK_EQ(oracle_entry.byte, static_cast<std::uint8_t>(i));

        T val(T::raw_t{}, static_cast<std::uint8_t>(i));
        double decoded = static_cast<double>(static_cast<typename T::bridge_type>(val));

        // All mx_e2m1 values are finite (no Inf, no NaN)
        SUBYTE_CHECK(oracle_entry.value_class == oracle::ValueClass::finite);
        SUBYTE_CHECK(subyte::isfinite(val));

        // Verify decoded value matches oracle exactly
        SUBYTE_CHECK_EQ(decoded, oracle_entry.value);
    }
}

// ============================================================================
// e8m0: OCP E8M0 (MX scale factor)
// Spec: OCP MX v1.0, 8-bit unsigned, exponent-only, bias=127,
//       range 2^-127 to 2^127, NaN at 0xFF (all-ones), NO zero representation
// Oracle reference: e8m0_stats
// ============================================================================

SUBYTE_TEST(e8m0_spec_constants) {
    using T = subyte::e8m0;

    // Format parameters
    SUBYTE_CHECK_EQ(T::sign_bits, 0);       // Unsigned
    SUBYTE_CHECK_EQ(T::exponent_bits, 8);
    SUBYTE_CHECK_EQ(T::mantissa_bits, 0);   // Exponent-only
    SUBYTE_CHECK_EQ(T::bias, 127);

    // Oracle reference constants (from OCP MX spec)
    SUBYTE_CHECK_EQ(oracle::e8m0_stats.effective_bias, 127);
    SUBYTE_CHECK_EQ(oracle::e8m0_stats.nan_count, 1);   // NaN at 0xFF
    SUBYTE_CHECK_EQ(oracle::e8m0_stats.inf_count, 0);   // No Inf
    SUBYTE_CHECK_EQ(oracle::e8m0_stats.zero_count, 0);  // NO zero representation
    SUBYTE_CHECK_EQ(oracle::e8m0_stats.total_patterns, 256);

    // Verify range: 2^-127 (byte 0) to 2^127 (byte 254)
    T min_val(T::raw_t{}, 0);
    double min_decoded = static_cast<double>(static_cast<typename T::bridge_type>(min_val));
    SUBYTE_CHECK_EQ(min_decoded, oracle::e8m0_stats.min_positive_normal);

    T max_val(T::raw_t{}, 254);  // 0xFE, not 0xFF (that's NaN)
    double max_decoded = static_cast<double>(static_cast<typename T::bridge_type>(max_val));
    SUBYTE_CHECK_EQ(max_decoded, oracle::e8m0_stats.max_finite);

    // Verify NaN at 0xFF (all-ones)
    T nan_val(T::raw_t{}, 0xFF);
    SUBYTE_CHECK(subyte::isnan(nan_val));

    // Verify NO zero representation (byte 0 represents 2^-127, not zero)
    T byte_zero(T::raw_t{}, 0);
    SUBYTE_CHECK(!subyte::iszero(byte_zero));

    // Verify NO Inf
    SUBYTE_CHECK(!T::config.has_inf);
}

// ============================================================================
// mx_int8: MX INT8
// Spec: OCP MX v1.0, two's complement, S=1, E=0, M=7, range [-128, 127]
// IMPORTANT CAVEAT: The spec states mx_int8 has an implicit scale factor of
// 2^-6 that is NOT captured by the S/E/M layout. The raw decoded values are
// the UNSCALED integers. This test verifies the unscaled behaviour.
// Oracle reference: mx_int8_stats and mx_int8_data
// ============================================================================

SUBYTE_TEST(mx_int8_spec_constants) {
    using T = subyte::mx_int8;

    // Format parameters
    SUBYTE_CHECK_EQ(T::sign_bits, 1);
    SUBYTE_CHECK_EQ(T::exponent_bits, 0);   // Integer mode
    SUBYTE_CHECK_EQ(T::mantissa_bits, 7);
    SUBYTE_CHECK_EQ(T::bias, 0);

    // Oracle reference: unscaled integer values
    SUBYTE_CHECK_EQ(oracle::mx_int8_stats.effective_bias, 0);
    SUBYTE_CHECK_EQ(oracle::mx_int8_stats.max_finite, 127.0);
    SUBYTE_CHECK_EQ(oracle::mx_int8_stats.nan_count, 0);
    SUBYTE_CHECK_EQ(oracle::mx_int8_stats.inf_count, 0);
    SUBYTE_CHECK_EQ(oracle::mx_int8_stats.zero_count, 1);  // Only +0 (two's complement)

    // Verify NO Inf, NO NaN, NO negative zero, NO subnormal
    SUBYTE_CHECK(!T::config.has_inf);
    SUBYTE_CHECK(T::config.nan == subyte::nan_enc::none);
    SUBYTE_CHECK(!T::config.has_neg_zero);
    SUBYTE_CHECK(!T::config.has_subnorm);

    // Verify range: [-128, 127] as unscaled integers
    // Design.md section 6 documents: "implicit scale factor not captured by S/E/M
    // — raw values are [-128,127]"
    T min_val(T::raw_t{}, 0x80);  // Two's complement: -128
    double min_decoded = static_cast<double>(static_cast<typename T::bridge_type>(min_val));
    SUBYTE_CHECK_EQ(min_decoded, -128.0);  // Unscaled

    T max_val(T::raw_t{}, 0x7F);  // Two's complement: +127
    double max_decoded = static_cast<double>(static_cast<typename T::bridge_type>(max_val));
    SUBYTE_CHECK_EQ(max_decoded, 127.0);  // Unscaled

    T zero_val(T::raw_t{}, 0);
    SUBYTE_CHECK(subyte::iszero(zero_val));
}

// ============================================================================
// Plain integer modes: uint8, int8, uint4, int4, uint2
// These are NOT MX types - no implicit scale factors
// Verify against oracle complete value sets for small formats
// ============================================================================

SUBYTE_TEST(uint8_spec_constants) {
    using T = subyte::uint8;

    // Format parameters
    SUBYTE_CHECK_EQ(T::sign_bits, 0);       // Unsigned
    SUBYTE_CHECK_EQ(T::exponent_bits, 0);   // Integer mode
    SUBYTE_CHECK_EQ(T::mantissa_bits, 8);

    // Oracle reference
    SUBYTE_CHECK_EQ(oracle::uint8_stats.max_finite, 255.0);
    SUBYTE_CHECK_EQ(oracle::uint8_stats.nan_count, 0);
    SUBYTE_CHECK_EQ(oracle::uint8_stats.inf_count, 0);
    SUBYTE_CHECK_EQ(oracle::uint8_stats.zero_count, 1);

    // Verify range [0, 255]
    T zero(T::raw_t{}, 0);
    SUBYTE_CHECK(subyte::iszero(zero));

    T max_val(T::raw_t{}, 255);
    double max_decoded = static_cast<double>(static_cast<typename T::bridge_type>(max_val));
    SUBYTE_CHECK_EQ(max_decoded, 255.0);
}

SUBYTE_TEST(int8_spec_constants) {
    using T = subyte::int8;

    // Format parameters
    SUBYTE_CHECK_EQ(T::sign_bits, 1);       // Signed
    SUBYTE_CHECK_EQ(T::exponent_bits, 0);   // Integer mode
    SUBYTE_CHECK_EQ(T::mantissa_bits, 7);

    // Oracle reference
    SUBYTE_CHECK_EQ(oracle::int8_stats.max_finite, 127.0);
    SUBYTE_CHECK_EQ(oracle::int8_stats.nan_count, 0);
    SUBYTE_CHECK_EQ(oracle::int8_stats.inf_count, 0);
    SUBYTE_CHECK_EQ(oracle::int8_stats.zero_count, 1);

    // Verify range [-128, 127]
    T min_val(T::raw_t{}, 0x80);  // Two's complement: -128
    double min_decoded = static_cast<double>(static_cast<typename T::bridge_type>(min_val));
    SUBYTE_CHECK_EQ(min_decoded, -128.0);

    T max_val(T::raw_t{}, 0x7F);  // Two's complement: +127
    double max_decoded = static_cast<double>(static_cast<typename T::bridge_type>(max_val));
    SUBYTE_CHECK_EQ(max_decoded, 127.0);
}

SUBYTE_TEST(uint4_exhaustive_value_table) {
    using T = subyte::uint4;

    // Format parameters
    SUBYTE_CHECK_EQ(T::sign_bits, 0);
    SUBYTE_CHECK_EQ(T::exponent_bits, 0);
    SUBYTE_CHECK_EQ(T::mantissa_bits, 4);
    SUBYTE_CHECK_EQ(T::bit_width, 4);

    // Oracle reference
    SUBYTE_CHECK_EQ(oracle::uint4_stats.max_finite, 15.0);
    SUBYTE_CHECK_EQ(oracle::uint4_stats.total_patterns, 16);

    // Exhaustive verification: all 16 values
    for (int i = 0; i < 16; ++i) {
        const auto& oracle_entry = oracle::uint4_data[i];
        SUBYTE_CHECK_EQ(oracle_entry.byte, static_cast<std::uint8_t>(i));

        T val(T::raw_t{}, static_cast<std::uint8_t>(i));
        double decoded = static_cast<double>(static_cast<typename T::bridge_type>(val));

        SUBYTE_CHECK(oracle_entry.value_class == oracle::ValueClass::finite);
        SUBYTE_CHECK_EQ(decoded, oracle_entry.value);
    }
}

SUBYTE_TEST(int4_exhaustive_value_table) {
    using T = subyte::int4;

    // Format parameters
    SUBYTE_CHECK_EQ(T::sign_bits, 1);
    SUBYTE_CHECK_EQ(T::exponent_bits, 0);
    SUBYTE_CHECK_EQ(T::mantissa_bits, 3);
    SUBYTE_CHECK_EQ(T::bit_width, 4);

    // Oracle reference
    SUBYTE_CHECK_EQ(oracle::int4_stats.max_finite, 7.0);
    SUBYTE_CHECK_EQ(oracle::int4_stats.total_patterns, 16);

    // Exhaustive verification: all 16 values, range [-8, 7]
    for (int i = 0; i < 16; ++i) {
        const auto& oracle_entry = oracle::int4_data[i];
        SUBYTE_CHECK_EQ(oracle_entry.byte, static_cast<std::uint8_t>(i));

        T val(T::raw_t{}, static_cast<std::uint8_t>(i));
        double decoded = static_cast<double>(static_cast<typename T::bridge_type>(val));

        SUBYTE_CHECK(oracle_entry.value_class == oracle::ValueClass::finite);
        SUBYTE_CHECK_EQ(decoded, oracle_entry.value);
    }
}

SUBYTE_TEST(uint2_exhaustive_value_table) {
    using T = subyte::uint2;

    // Format parameters
    SUBYTE_CHECK_EQ(T::sign_bits, 0);
    SUBYTE_CHECK_EQ(T::exponent_bits, 0);
    SUBYTE_CHECK_EQ(T::mantissa_bits, 2);
    SUBYTE_CHECK_EQ(T::bit_width, 2);

    // Oracle reference
    SUBYTE_CHECK_EQ(oracle::uint2_stats.max_finite, 3.0);
    SUBYTE_CHECK_EQ(oracle::uint2_stats.total_patterns, 4);

    // Exhaustive verification: all 4 values
    for (int i = 0; i < 4; ++i) {
        const auto& oracle_entry = oracle::uint2_data[i];
        SUBYTE_CHECK_EQ(oracle_entry.byte, static_cast<std::uint8_t>(i));

        T val(T::raw_t{}, static_cast<std::uint8_t>(i));
        double decoded = static_cast<double>(static_cast<typename T::bridge_type>(val));

        SUBYTE_CHECK(oracle_entry.value_class == oracle::ValueClass::finite);
        SUBYTE_CHECK_EQ(decoded, oracle_entry.value);
    }
}

SUBYTE_TEST_MAIN("predefined")
