/**
 * @file test_roundtrip.cpp
 * @brief Exhaustive round-trip verification for all predefined types (compile-time + runtime)
 *
 * Design.md section 5.3: For every bit pattern, decode to bridge float and re-encode;
 * for every non-NaN pattern the raw bits must be identical. This is done at COMPILE TIME
 * using static_assert, providing a compile-time guarantee of codec correctness.
 *
 * Also tests cross-type conversions including pairs with different bridge types.
 */

#include "subyte_test.hpp"
#include "oracle_data.hpp"
#include <subyte/subyte.hpp>
#include <cstdint>

// ============================================================================
// Compile-time round-trip verification template
// ============================================================================

template <typename T>
constexpr bool verify_roundtrip_bridge() noexcept {
    // For each bit pattern: decode to bridge type, re-encode, check bits match (unless NaN)
    constexpr int B = T::bit_width;
    constexpr int total = (1 << B);

    for (int i = 0; i < total; ++i) {
        T x(typename T::raw_t{}, static_cast<std::uint8_t>(i));

        // Skip NaN patterns - NaN -> bridge -> NaN may normalize to canonical NaN
        if (subyte::isnan(x)) {
            continue;
        }

        // Round-trip: subyte -> bridge -> subyte
        typename T::bridge_type bridge = x;  // decode (implicit conversion)
        T y = bridge;                        // encode (implicit conversion)

        if (x.raw_bits() != y.raw_bits()) {
            return false;  // Round-trip failed
        }
    }

    return true;
}

// ============================================================================
// Test case: fp8_e5m2 round-trip
// ============================================================================

SUBYTE_TEST(fp8_e5m2_roundtrip) {
    using T = subyte::fp8_e5m2;

    // Compile-time verification (design.md 5.3 requirement)
    static_assert(verify_roundtrip_bridge<T>(),
                  "fp8_e5m2 bridge round-trip must succeed at compile time");

    // Runtime verification with count reporting
    int nan_count = 0;
    int roundtrip_count = 0;

    for (int i = 0; i < 256; ++i) {
        T x(T::raw_t{}, static_cast<std::uint8_t>(i));

        if (subyte::isnan(x)) {
            nan_count++;
            continue;
        }

        std::float16_t bridge = x;
        T y = bridge;

        SUBYTE_CHECK_EQ(y.raw_bits(), x.raw_bits());
        roundtrip_count++;
    }

    // Verify counts against oracle (design.md: oracle is independent source of truth)
    SUBYTE_CHECK_EQ(nan_count, oracle::fp8_e5m2_stats.nan_count);
    SUBYTE_CHECK_EQ(roundtrip_count, 256 - oracle::fp8_e5m2_stats.nan_count);
    SUBYTE_CHECK_EQ(oracle::fp8_e5m2_stats.total_patterns, 256);
}

// ============================================================================
// Test case: fp8_e4m3 round-trip
// ============================================================================

SUBYTE_TEST(fp8_e4m3_roundtrip) {
    using T = subyte::fp8_e4m3;

    // Compile-time verification
    static_assert(verify_roundtrip_bridge<T>(),
                  "fp8_e4m3 bridge round-trip must succeed at compile time");

    // Runtime verification
    int nan_count = 0;
    int roundtrip_count = 0;

    for (int i = 0; i < 256; ++i) {
        T x(T::raw_t{}, static_cast<std::uint8_t>(i));

        if (subyte::isnan(x)) {
            nan_count++;
            continue;
        }

        std::float16_t bridge = x;
        T y = bridge;

        SUBYTE_CHECK_EQ(y.raw_bits(), x.raw_bits());
        roundtrip_count++;
    }

    SUBYTE_CHECK_EQ(nan_count, oracle::fp8_e4m3_stats.nan_count);
    SUBYTE_CHECK_EQ(roundtrip_count, 256 - oracle::fp8_e4m3_stats.nan_count);
}

// ============================================================================
// Test case: fp8_e4m3fnuz round-trip
// ============================================================================

SUBYTE_TEST(fp8_e4m3fnuz_roundtrip) {
    using T = subyte::fp8_e4m3fnuz;

    static_assert(verify_roundtrip_bridge<T>(),
                  "fp8_e4m3fnuz bridge round-trip must succeed at compile time");

    int nan_count = 0;
    int roundtrip_count = 0;

    for (int i = 0; i < 256; ++i) {
        T x(T::raw_t{}, static_cast<std::uint8_t>(i));

        if (subyte::isnan(x)) {
            nan_count++;
            continue;
        }

        std::float16_t bridge = x;
        T y = bridge;

        SUBYTE_CHECK_EQ(y.raw_bits(), x.raw_bits());
        roundtrip_count++;
    }

    SUBYTE_CHECK_EQ(nan_count, oracle::fp8_e4m3fnuz_stats.nan_count);
    SUBYTE_CHECK_EQ(roundtrip_count, 256 - oracle::fp8_e4m3fnuz_stats.nan_count);
}

// ============================================================================
// Test case: fp8_e5m2fnuz round-trip
// ============================================================================

SUBYTE_TEST(fp8_e5m2fnuz_roundtrip) {
    using T = subyte::fp8_e5m2fnuz;

    static_assert(verify_roundtrip_bridge<T>(),
                  "fp8_e5m2fnuz bridge round-trip must succeed at compile time");

    int nan_count = 0;
    int roundtrip_count = 0;

    for (int i = 0; i < 256; ++i) {
        T x(T::raw_t{}, static_cast<std::uint8_t>(i));

        if (subyte::isnan(x)) {
            nan_count++;
            continue;
        }

        std::float16_t bridge = x;
        T y = bridge;

        SUBYTE_CHECK_EQ(y.raw_bits(), x.raw_bits());
        roundtrip_count++;
    }

    SUBYTE_CHECK_EQ(nan_count, oracle::fp8_e5m2fnuz_stats.nan_count);
    SUBYTE_CHECK_EQ(roundtrip_count, 256 - oracle::fp8_e5m2fnuz_stats.nan_count);
}

// ============================================================================
// Test case: mx_e3m2 round-trip
// ============================================================================

SUBYTE_TEST(mx_e3m2_roundtrip) {
    using T = subyte::mx_e3m2;

    static_assert(verify_roundtrip_bridge<T>(),
                  "mx_e3m2 bridge round-trip must succeed at compile time");

    int nan_count = 0;
    int roundtrip_count = 0;
    constexpr int total = (1 << T::bit_width);  // 64 patterns

    for (int i = 0; i < total; ++i) {
        T x(T::raw_t{}, static_cast<std::uint8_t>(i));

        if (subyte::isnan(x)) {
            nan_count++;
            continue;
        }

        std::float16_t bridge = x;
        T y = bridge;

        SUBYTE_CHECK_EQ(y.raw_bits(), x.raw_bits());
        roundtrip_count++;
    }

    SUBYTE_CHECK_EQ(nan_count, oracle::mx_e3m2_stats.nan_count);
    SUBYTE_CHECK_EQ(roundtrip_count, total - oracle::mx_e3m2_stats.nan_count);
}

// ============================================================================
// Test case: mx_e2m3 round-trip
// ============================================================================

SUBYTE_TEST(mx_e2m3_roundtrip) {
    using T = subyte::mx_e2m3;

    static_assert(verify_roundtrip_bridge<T>(),
                  "mx_e2m3 bridge round-trip must succeed at compile time");

    int nan_count = 0;
    int roundtrip_count = 0;
    constexpr int total = (1 << T::bit_width);  // 64 patterns

    for (int i = 0; i < total; ++i) {
        T x(T::raw_t{}, static_cast<std::uint8_t>(i));

        if (subyte::isnan(x)) {
            nan_count++;
            continue;
        }

        std::float16_t bridge = x;
        T y = bridge;

        SUBYTE_CHECK_EQ(y.raw_bits(), x.raw_bits());
        roundtrip_count++;
    }

    SUBYTE_CHECK_EQ(nan_count, oracle::mx_e2m3_stats.nan_count);
    SUBYTE_CHECK_EQ(roundtrip_count, total - oracle::mx_e2m3_stats.nan_count);
}

// ============================================================================
// Test case: mx_e2m1 round-trip
// ============================================================================

SUBYTE_TEST(mx_e2m1_roundtrip) {
    using T = subyte::mx_e2m1;

    static_assert(verify_roundtrip_bridge<T>(),
                  "mx_e2m1 bridge round-trip must succeed at compile time");

    int nan_count = 0;
    int roundtrip_count = 0;
    constexpr int total = (1 << T::bit_width);  // 16 patterns

    for (int i = 0; i < total; ++i) {
        T x(T::raw_t{}, static_cast<std::uint8_t>(i));

        if (subyte::isnan(x)) {
            nan_count++;
            continue;
        }

        std::float16_t bridge = x;
        T y = bridge;

        SUBYTE_CHECK_EQ(y.raw_bits(), x.raw_bits());
        roundtrip_count++;
    }

    SUBYTE_CHECK_EQ(nan_count, oracle::mx_e2m1_stats.nan_count);
    SUBYTE_CHECK_EQ(roundtrip_count, total - oracle::mx_e2m1_stats.nan_count);
}

// ============================================================================
// Test case: mx_int8 round-trip
// ============================================================================

SUBYTE_TEST(mx_int8_roundtrip) {
    using T = subyte::mx_int8;

    static_assert(verify_roundtrip_bridge<T>(),
                  "mx_int8 bridge round-trip must succeed at compile time");

    int nan_count = 0;
    int roundtrip_count = 0;

    for (int i = 0; i < 256; ++i) {
        T x(T::raw_t{}, static_cast<std::uint8_t>(i));

        if (subyte::isnan(x)) {
            nan_count++;
            continue;
        }

        std::float16_t bridge = x;
        T y = bridge;

        SUBYTE_CHECK_EQ(y.raw_bits(), x.raw_bits());
        roundtrip_count++;
    }

    SUBYTE_CHECK_EQ(nan_count, oracle::mx_int8_stats.nan_count);
    SUBYTE_CHECK_EQ(roundtrip_count, 256 - oracle::mx_int8_stats.nan_count);
}

// ============================================================================
// Test case: e8m0 round-trip
// NOTE: e8m0 uses bfloat16_t bridge (range exceeds fp16)
// ============================================================================

SUBYTE_TEST(e8m0_roundtrip) {
    using T = subyte::e8m0;

    // Verify bridge type selection (design.md 3.3: e8m0 max = 2^127 exceeds fp16)
    static_assert(std::is_same_v<T::bridge_type, std::bfloat16_t>,
                  "e8m0 must use bfloat16_t bridge (range exceeds fp16)");

    static_assert(verify_roundtrip_bridge<T>(),
                  "e8m0 bridge round-trip must succeed at compile time");

    int nan_count = 0;
    int roundtrip_count = 0;

    for (int i = 0; i < 256; ++i) {
        T x(T::raw_t{}, static_cast<std::uint8_t>(i));

        if (subyte::isnan(x)) {
            nan_count++;
            continue;
        }

        std::bfloat16_t bridge = x;
        T y = bridge;

        SUBYTE_CHECK_EQ(y.raw_bits(), x.raw_bits());
        roundtrip_count++;
    }

    SUBYTE_CHECK_EQ(nan_count, oracle::e8m0_stats.nan_count);
    SUBYTE_CHECK_EQ(roundtrip_count, 256 - oracle::e8m0_stats.nan_count);
}

// ============================================================================
// Test case: uint8 round-trip
// ============================================================================

SUBYTE_TEST(uint8_roundtrip) {
    using T = subyte::uint8;

    static_assert(verify_roundtrip_bridge<T>(),
                  "uint8 bridge round-trip must succeed at compile time");

    int nan_count = 0;
    int roundtrip_count = 0;

    for (int i = 0; i < 256; ++i) {
        T x(T::raw_t{}, static_cast<std::uint8_t>(i));

        if (subyte::isnan(x)) {
            nan_count++;
            continue;
        }

        std::float16_t bridge = x;
        T y = bridge;

        SUBYTE_CHECK_EQ(y.raw_bits(), x.raw_bits());
        roundtrip_count++;
    }

    SUBYTE_CHECK_EQ(nan_count, oracle::uint8_stats.nan_count);
    SUBYTE_CHECK_EQ(roundtrip_count, 256 - oracle::uint8_stats.nan_count);
}

// ============================================================================
// Test case: int8 round-trip
// ============================================================================

SUBYTE_TEST(int8_roundtrip) {
    using T = subyte::int8;

    static_assert(verify_roundtrip_bridge<T>(),
                  "int8 bridge round-trip must succeed at compile time");

    int nan_count = 0;
    int roundtrip_count = 0;

    for (int i = 0; i < 256; ++i) {
        T x(T::raw_t{}, static_cast<std::uint8_t>(i));

        if (subyte::isnan(x)) {
            nan_count++;
            continue;
        }

        std::float16_t bridge = x;
        T y = bridge;

        SUBYTE_CHECK_EQ(y.raw_bits(), x.raw_bits());
        roundtrip_count++;
    }

    SUBYTE_CHECK_EQ(nan_count, oracle::int8_stats.nan_count);
    SUBYTE_CHECK_EQ(roundtrip_count, 256 - oracle::int8_stats.nan_count);
}

// ============================================================================
// Test case: uint4 round-trip
// ============================================================================

SUBYTE_TEST(uint4_roundtrip) {
    using T = subyte::uint4;

    static_assert(verify_roundtrip_bridge<T>(),
                  "uint4 bridge round-trip must succeed at compile time");

    int nan_count = 0;
    int roundtrip_count = 0;
    constexpr int total = (1 << T::bit_width);  // 16 patterns

    for (int i = 0; i < total; ++i) {
        T x(T::raw_t{}, static_cast<std::uint8_t>(i));

        if (subyte::isnan(x)) {
            nan_count++;
            continue;
        }

        std::float16_t bridge = x;
        T y = bridge;

        SUBYTE_CHECK_EQ(y.raw_bits(), x.raw_bits());
        roundtrip_count++;
    }

    SUBYTE_CHECK_EQ(nan_count, oracle::uint4_stats.nan_count);
    SUBYTE_CHECK_EQ(roundtrip_count, total - oracle::uint4_stats.nan_count);
}

// ============================================================================
// Test case: int4 round-trip
// ============================================================================

SUBYTE_TEST(int4_roundtrip) {
    using T = subyte::int4;

    static_assert(verify_roundtrip_bridge<T>(),
                  "int4 bridge round-trip must succeed at compile time");

    int nan_count = 0;
    int roundtrip_count = 0;
    constexpr int total = (1 << T::bit_width);  // 16 patterns

    for (int i = 0; i < total; ++i) {
        T x(T::raw_t{}, static_cast<std::uint8_t>(i));

        if (subyte::isnan(x)) {
            nan_count++;
            continue;
        }

        std::float16_t bridge = x;
        T y = bridge;

        SUBYTE_CHECK_EQ(y.raw_bits(), x.raw_bits());
        roundtrip_count++;
    }

    SUBYTE_CHECK_EQ(nan_count, oracle::int4_stats.nan_count);
    SUBYTE_CHECK_EQ(roundtrip_count, total - oracle::int4_stats.nan_count);
}

// ============================================================================
// Test case: uint2 round-trip
// ============================================================================

SUBYTE_TEST(uint2_roundtrip) {
    using T = subyte::uint2;

    static_assert(verify_roundtrip_bridge<T>(),
                  "uint2 bridge round-trip must succeed at compile time");

    int nan_count = 0;
    int roundtrip_count = 0;
    constexpr int total = (1 << T::bit_width);  // 4 patterns

    for (int i = 0; i < total; ++i) {
        T x(T::raw_t{}, static_cast<std::uint8_t>(i));

        if (subyte::isnan(x)) {
            nan_count++;
            continue;
        }

        std::float16_t bridge = x;
        T y = bridge;

        SUBYTE_CHECK_EQ(y.raw_bits(), x.raw_bits());
        roundtrip_count++;
    }

    SUBYTE_CHECK_EQ(nan_count, oracle::uint2_stats.nan_count);
    SUBYTE_CHECK_EQ(roundtrip_count, total - oracle::uint2_stats.nan_count);
}

// ============================================================================
// Test case: Cross-type conversion within same bridge type
// ============================================================================

SUBYTE_TEST(cross_type_same_bridge) {
    // fp8_e5m2 -> fp8_e4m3: both use fp16 bridge
    static_assert(std::is_same_v<subyte::fp8_e5m2::bridge_type, std::float16_t>);
    static_assert(std::is_same_v<subyte::fp8_e4m3::bridge_type, std::float16_t>);

    // Test conversion from E5M2 to E4M3 (wider range to narrower range)
    // Values exceeding E4M3 range should saturate to max finite value
    {
        // E5M2 max = 57344 >> E4M3 max = 448: should saturate
        // Use oracle data index 123 for maximum positive value 57344.0
        subyte::fp8_e5m2 large(subyte::fp8_e5m2::raw_t{}, 123);
        subyte::fp8_e4m3 result = large;  // Converting constructor

        // Should saturate to E4M3 max (design.md: overflow_mode::saturate by default)
        double result_val = static_cast<std::float16_t>(result);

        // E4M3 max is 448.0 per design.md section 6
        SUBYTE_CHECK_NEAR(result_val, 448.0f, 1.0f);
    }

    // Test small values that fit in both formats
    {
        subyte::fp8_e5m2 small(std::float16_t(1.0f));
        subyte::fp8_e4m3 result = small;

        // 1.0 is exactly representable in both formats
        double small_val = static_cast<std::float16_t>(small);
        double result_val = static_cast<std::float16_t>(result);

        SUBYTE_CHECK_NEAR(result_val, small_val, 1e-6);
    }
}

// ============================================================================
// Test case: Cross-bridge-type conversion (fp16 <-> bf16)
// ============================================================================

SUBYTE_TEST(cross_bridge_type) {
    // fp8_e5m2 uses fp16, e8m0 uses bf16 (per design.md 3.3)
    static_assert(std::is_same_v<subyte::fp8_e5m2::bridge_type, std::float16_t>);
    static_assert(std::is_same_v<subyte::e8m0::bridge_type, std::bfloat16_t>);

    // Convert fp8_e5m2 -> e8m0 (fp16 bridge -> bf16 bridge)
    // This conversion routes through fp_parts (design.md 3.2: subyte->subyte conversion)
    {
        // Test a normal finite value
        subyte::fp8_e5m2 src(std::float16_t(2.0f));
        subyte::e8m0 dst = src;  // Cross-bridge conversion

        // e8m0 is exponent-only (M=0), so it should map to nearest power of 2
        double dst_val = static_cast<std::bfloat16_t>(dst);

        // 2.0 is exactly representable in e8m0 (2^1)
        SUBYTE_CHECK_NEAR(dst_val, 2.0, 1e-6);
    }

    // Convert e8m0 -> fp8_e5m2 (very large value should saturate)
    {
        // e8m0 can represent up to 2^127, fp8_e5m2 max is ~57344
        // Use a moderately large e8m0 value that exceeds fp8_e5m2 range
        // e8m0 bias=127, so exponent field 16 gives 2^(16-127) = 2^-111 (too small)
        // exponent field 144 gives 2^(144-127) = 2^17 = 131072 > 57344

        // Find an e8m0 pattern representing a large value
        // Pattern 144 (0x90) -> exp=144, bias=127 -> value = 2^(144-127) = 2^17
        subyte::e8m0 large(subyte::e8m0::raw_t{}, 144);
        subyte::fp8_e5m2 result = large;

        // Should saturate to fp8_e5m2 max
        double result_val = static_cast<std::float16_t>(result);
        SUBYTE_CHECK(result_val >= 57300.0);  // Close to max
    }
}

// ============================================================================
// Test case: Saturation behavior on cross-type conversion
// ============================================================================

SUBYTE_TEST(saturation_overflow) {
    // Test that overflow_mode::saturate (default per design.md 2.2) works correctly

    // Create a value that overflows when converting to smaller format
    subyte::fp8_e5m2 large_pos(std::float16_t(60000.0f));

    // Convert to mx_e2m3 (max = 7.5 per design.md 6)
    subyte::mx_e2m3 saturated = large_pos;
    double saturated_val = static_cast<std::float16_t>(saturated);

    // Should saturate to mx_e2m3 max
    SUBYTE_CHECK(saturated_val <= 7.5);
    SUBYTE_CHECK(saturated_val >= 7.0);  // Should be at max

    // Test negative saturation
    subyte::fp8_e5m2 large_neg(std::float16_t(-60000.0f));
    subyte::mx_e2m3 saturated_neg = large_neg;
    double saturated_neg_val = static_cast<std::float16_t>(saturated_neg);

    SUBYTE_CHECK(saturated_neg_val >= -7.5);
    SUBYTE_CHECK(saturated_neg_val <= -7.0);
}

// ============================================================================
// Main entry point
// ============================================================================

SUBYTE_TEST_MAIN("roundtrip")
