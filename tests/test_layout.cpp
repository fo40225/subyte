/**
 * @file test_layout.cpp
 * @brief Unit tests for storage and constraints (design.md sections 2.3 and 2.4)
 *
 * Coverage:
 * - Section 2.3: Storage layout, size, alignment, trivial copyability, standard layout
 * - Section 2.4: Format constraints and static assertions
 * - Default constructor behavior (raw bits 0)
 * - Raw bits constructor round-trip
 * - Bit-width arithmetic
 * - Known spec inconsistency: e8m0 and the relaxed OCP constraint
 */

#include "subyte/subyte.hpp"
#include "subyte_test.hpp"
#include <type_traits>
#include <cstdint>
#include <cstddef>

// Test storage layout properties for a representative spread of S/E/M combinations
SUBYTE_TEST(storage_layout) {
    // Design.md 2.3: sizeof == 1, alignof == 1, is_trivially_copyable, is_standard_layout

    // FP8 formats
    SUBYTE_CHECK_EQ(sizeof(subyte::fp8_e5m2), std::size_t{1});
    SUBYTE_CHECK_EQ(alignof(subyte::fp8_e5m2), std::size_t{1});
    SUBYTE_CHECK(std::is_trivially_copyable_v<subyte::fp8_e5m2>);
    SUBYTE_CHECK(std::is_standard_layout_v<subyte::fp8_e5m2>);

    SUBYTE_CHECK_EQ(sizeof(subyte::fp8_e4m3), std::size_t{1});
    SUBYTE_CHECK_EQ(alignof(subyte::fp8_e4m3), std::size_t{1});
    SUBYTE_CHECK(std::is_trivially_copyable_v<subyte::fp8_e4m3>);
    SUBYTE_CHECK(std::is_standard_layout_v<subyte::fp8_e4m3>);

    // FP6 formats
    SUBYTE_CHECK_EQ(sizeof(subyte::mx_e3m2), std::size_t{1});
    SUBYTE_CHECK_EQ(alignof(subyte::mx_e3m2), std::size_t{1});
    SUBYTE_CHECK(std::is_trivially_copyable_v<subyte::mx_e3m2>);
    SUBYTE_CHECK(std::is_standard_layout_v<subyte::mx_e3m2>);

    SUBYTE_CHECK_EQ(sizeof(subyte::mx_e2m3), std::size_t{1});
    SUBYTE_CHECK_EQ(alignof(subyte::mx_e2m3), std::size_t{1});
    SUBYTE_CHECK(std::is_trivially_copyable_v<subyte::mx_e2m3>);
    SUBYTE_CHECK(std::is_standard_layout_v<subyte::mx_e2m3>);

    // FP4 format
    SUBYTE_CHECK_EQ(sizeof(subyte::mx_e2m1), std::size_t{1});
    SUBYTE_CHECK_EQ(alignof(subyte::mx_e2m1), std::size_t{1});
    SUBYTE_CHECK(std::is_trivially_copyable_v<subyte::mx_e2m1>);
    SUBYTE_CHECK(std::is_standard_layout_v<subyte::mx_e2m1>);

    // E8M0 (exponent-only)
    SUBYTE_CHECK_EQ(sizeof(subyte::e8m0), std::size_t{1});
    SUBYTE_CHECK_EQ(alignof(subyte::e8m0), std::size_t{1});
    SUBYTE_CHECK(std::is_trivially_copyable_v<subyte::e8m0>);
    SUBYTE_CHECK(std::is_standard_layout_v<subyte::e8m0>);

    // Integer formats
    SUBYTE_CHECK_EQ(sizeof(subyte::uint8), std::size_t{1});
    SUBYTE_CHECK_EQ(alignof(subyte::uint8), std::size_t{1});
    SUBYTE_CHECK(std::is_trivially_copyable_v<subyte::uint8>);
    SUBYTE_CHECK(std::is_standard_layout_v<subyte::uint8>);

    SUBYTE_CHECK_EQ(sizeof(subyte::int8), std::size_t{1});
    SUBYTE_CHECK_EQ(alignof(subyte::int8), std::size_t{1});
    SUBYTE_CHECK(std::is_trivially_copyable_v<subyte::int8>);
    SUBYTE_CHECK(std::is_standard_layout_v<subyte::int8>);

    SUBYTE_CHECK_EQ(sizeof(subyte::uint4), std::size_t{1});
    SUBYTE_CHECK_EQ(alignof(subyte::uint4), std::size_t{1});
    SUBYTE_CHECK(std::is_trivially_copyable_v<subyte::uint4>);
    SUBYTE_CHECK(std::is_standard_layout_v<subyte::uint4>);

    SUBYTE_CHECK_EQ(sizeof(subyte::int4), std::size_t{1});
    SUBYTE_CHECK_EQ(alignof(subyte::int4), std::size_t{1});
    SUBYTE_CHECK(std::is_trivially_copyable_v<subyte::int4>);
    SUBYTE_CHECK(std::is_standard_layout_v<subyte::int4>);

    // Smallest possible format (2 bits)
    SUBYTE_CHECK_EQ(sizeof(subyte::uint2), std::size_t{1});
    SUBYTE_CHECK_EQ(alignof(subyte::uint2), std::size_t{1});
    SUBYTE_CHECK(std::is_trivially_copyable_v<subyte::uint2>);
    SUBYTE_CHECK(std::is_standard_layout_v<subyte::uint2>);

    // FNUZ variants
    SUBYTE_CHECK_EQ(sizeof(subyte::fp8_e4m3fnuz), std::size_t{1});
    SUBYTE_CHECK_EQ(alignof(subyte::fp8_e4m3fnuz), std::size_t{1});
    SUBYTE_CHECK(std::is_trivially_copyable_v<subyte::fp8_e4m3fnuz>);
    SUBYTE_CHECK(std::is_standard_layout_v<subyte::fp8_e4m3fnuz>);

    SUBYTE_CHECK_EQ(sizeof(subyte::fp8_e5m2fnuz), std::size_t{1});
    SUBYTE_CHECK_EQ(alignof(subyte::fp8_e5m2fnuz), std::size_t{1});
    SUBYTE_CHECK(std::is_trivially_copyable_v<subyte::fp8_e5m2fnuz>);
    SUBYTE_CHECK(std::is_standard_layout_v<subyte::fp8_e5m2fnuz>);

    // MX INT8
    SUBYTE_CHECK_EQ(sizeof(subyte::mx_int8), std::size_t{1});
    SUBYTE_CHECK_EQ(alignof(subyte::mx_int8), std::size_t{1});
    SUBYTE_CHECK(std::is_trivially_copyable_v<subyte::mx_int8>);
    SUBYTE_CHECK(std::is_standard_layout_v<subyte::mx_int8>);
}

// Test that the default constructor produces raw bits 0
SUBYTE_TEST(default_constructor_zero) {
    // Design.md 2.3: Default constructor produces raw bits 0

    // Test across all predefined types
    SUBYTE_CHECK_EQ(subyte::fp8_e5m2{}.raw_bits(), 0);
    SUBYTE_CHECK_EQ(subyte::fp8_e4m3{}.raw_bits(), 0);
    SUBYTE_CHECK_EQ(subyte::fp8_e4m3fnuz{}.raw_bits(), 0);
    SUBYTE_CHECK_EQ(subyte::fp8_e5m2fnuz{}.raw_bits(), 0);
    SUBYTE_CHECK_EQ(subyte::mx_e3m2{}.raw_bits(), 0);
    SUBYTE_CHECK_EQ(subyte::mx_e2m3{}.raw_bits(), 0);
    SUBYTE_CHECK_EQ(subyte::mx_e2m1{}.raw_bits(), 0);
    SUBYTE_CHECK_EQ(subyte::mx_int8{}.raw_bits(), 0);
    SUBYTE_CHECK_EQ(subyte::e8m0{}.raw_bits(), 0);
    SUBYTE_CHECK_EQ(subyte::uint8{}.raw_bits(), 0);
    SUBYTE_CHECK_EQ(subyte::int8{}.raw_bits(), 0);
    SUBYTE_CHECK_EQ(subyte::uint4{}.raw_bits(), 0);
    SUBYTE_CHECK_EQ(subyte::int4{}.raw_bits(), 0);
    SUBYTE_CHECK_EQ(subyte::uint2{}.raw_bits(), 0);
}

// Test raw_t tagged constructor round-trips through raw_bits() for all bit widths
SUBYTE_TEST(raw_constructor_roundtrip) {
    // Design.md 2.3: raw_t tagged constructor round-trips through raw_bits()
    // for every value of every bit width 1..8
    //
    // Expectation derived from spec: for bit-width B, subyte_t(raw_t{}, v).raw_bits()
    // should equal (v & mask) where mask = (1 << B) - 1 for B < 8, or 0xFF for B == 8.

    // Bit width 8
    for (int i = 0; i < 256; ++i) {
        auto val = static_cast<std::uint8_t>(i);
        SUBYTE_CHECK_EQ(subyte::uint8(subyte::uint8::raw_t{}, val).raw_bits(), val);
        SUBYTE_CHECK_EQ(subyte::int8(subyte::int8::raw_t{}, val).raw_bits(), val);
        SUBYTE_CHECK_EQ(subyte::fp8_e5m2(subyte::fp8_e5m2::raw_t{}, val).raw_bits(), val);
        SUBYTE_CHECK_EQ(subyte::fp8_e4m3(subyte::fp8_e4m3::raw_t{}, val).raw_bits(), val);
        SUBYTE_CHECK_EQ(subyte::e8m0(subyte::e8m0::raw_t{}, val).raw_bits(), val);
    }

    // Bit width 6
    for (int i = 0; i < 256; ++i) {
        auto val = static_cast<std::uint8_t>(i);
        std::uint8_t masked = val & 0x3F;  // 6 bits
        SUBYTE_CHECK_EQ(subyte::mx_e3m2(subyte::mx_e3m2::raw_t{}, val).raw_bits(), masked);
        SUBYTE_CHECK_EQ(subyte::mx_e2m3(subyte::mx_e2m3::raw_t{}, val).raw_bits(), masked);
    }

    // Bit width 4
    for (int i = 0; i < 256; ++i) {
        auto val = static_cast<std::uint8_t>(i);
        std::uint8_t masked = val & 0x0F;  // 4 bits
        SUBYTE_CHECK_EQ(subyte::mx_e2m1(subyte::mx_e2m1::raw_t{}, val).raw_bits(), masked);
        SUBYTE_CHECK_EQ(subyte::uint4(subyte::uint4::raw_t{}, val).raw_bits(), masked);
        SUBYTE_CHECK_EQ(subyte::int4(subyte::int4::raw_t{}, val).raw_bits(), masked);
    }

    // Bit width 2
    for (int i = 0; i < 256; ++i) {
        auto val = static_cast<std::uint8_t>(i);
        std::uint8_t masked = val & 0x03;  // 2 bits
        SUBYTE_CHECK_EQ(subyte::uint2(subyte::uint2::raw_t{}, val).raw_bits(), masked);
    }

    // Test bit width 7 (int8), 5, 3, 1 with custom types
    using uint7 = subyte::subyte_t<0, 0, 7, {
        .has_inf = false, .nan = subyte::nan_enc::none,
        .has_neg_zero = false, .has_subnorm = false
    }>;
    for (int i = 0; i < 256; ++i) {
        auto val = static_cast<std::uint8_t>(i);
        std::uint8_t masked = val & 0x7F;  // 7 bits
        SUBYTE_CHECK_EQ(uint7(uint7::raw_t{}, val).raw_bits(), masked);
    }

    using uint5 = subyte::subyte_t<0, 0, 5, {
        .has_inf = false, .nan = subyte::nan_enc::none,
        .has_neg_zero = false, .has_subnorm = false
    }>;
    for (int i = 0; i < 256; ++i) {
        auto val = static_cast<std::uint8_t>(i);
        std::uint8_t masked = val & 0x1F;  // 5 bits
        SUBYTE_CHECK_EQ(uint5(uint5::raw_t{}, val).raw_bits(), masked);
    }

    using uint3 = subyte::subyte_t<0, 0, 3, {
        .has_inf = false, .nan = subyte::nan_enc::none,
        .has_neg_zero = false, .has_subnorm = false
    }>;
    for (int i = 0; i < 256; ++i) {
        auto val = static_cast<std::uint8_t>(i);
        std::uint8_t masked = val & 0x07;  // 3 bits
        SUBYTE_CHECK_EQ(uint3(uint3::raw_t{}, val).raw_bits(), masked);
    }

    using uint1 = subyte::subyte_t<0, 0, 1, {
        .has_inf = false, .nan = subyte::nan_enc::none,
        .has_neg_zero = false, .has_subnorm = false
    }>;
    for (int i = 0; i < 256; ++i) {
        auto val = static_cast<std::uint8_t>(i);
        std::uint8_t masked = val & 0x01;  // 1 bit
        SUBYTE_CHECK_EQ(uint1(uint1::raw_t{}, val).raw_bits(), masked);
    }
}

// Test bit-width arithmetic
SUBYTE_TEST(bit_width_arithmetic) {
    // Design.md: traits<T>::bit_width == S+E+M, and total_patterns == 1 << bit_width
    // Expectation derived from spec definition in 5.2.

    // FP8 formats (S=1, E=5, M=2 or S=1, E=4, M=3)
    SUBYTE_CHECK_EQ(subyte::traits<subyte::fp8_e5m2>::bit_width, 1 + 5 + 2);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::fp8_e5m2>::total_patterns, 1 << 8);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::fp8_e4m3>::bit_width, 1 + 4 + 3);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::fp8_e4m3>::total_patterns, 1 << 8);

    // FP6 formats
    SUBYTE_CHECK_EQ(subyte::traits<subyte::mx_e3m2>::bit_width, 1 + 3 + 2);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::mx_e3m2>::total_patterns, 1 << 6);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::mx_e2m3>::bit_width, 1 + 2 + 3);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::mx_e2m3>::total_patterns, 1 << 6);

    // FP4 format
    SUBYTE_CHECK_EQ(subyte::traits<subyte::mx_e2m1>::bit_width, 1 + 2 + 1);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::mx_e2m1>::total_patterns, 1 << 4);

    // E8M0
    SUBYTE_CHECK_EQ(subyte::traits<subyte::e8m0>::bit_width, 0 + 8 + 0);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::e8m0>::total_patterns, 1 << 8);

    // Integer formats
    SUBYTE_CHECK_EQ(subyte::traits<subyte::uint8>::bit_width, 0 + 0 + 8);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::uint8>::total_patterns, 1 << 8);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::int8>::bit_width, 1 + 0 + 7);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::int8>::total_patterns, 1 << 8);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::uint4>::bit_width, 0 + 0 + 4);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::uint4>::total_patterns, 1 << 4);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::int4>::bit_width, 1 + 0 + 3);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::int4>::total_patterns, 1 << 4);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::uint2>::bit_width, 0 + 0 + 2);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::uint2>::total_patterns, 1 << 2);

    // FNUZ variants
    SUBYTE_CHECK_EQ(subyte::traits<subyte::fp8_e4m3fnuz>::bit_width, 1 + 4 + 3);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::fp8_e4m3fnuz>::total_patterns, 1 << 8);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::fp8_e5m2fnuz>::bit_width, 1 + 5 + 2);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::fp8_e5m2fnuz>::total_patterns, 1 << 8);

    // MX INT8
    SUBYTE_CHECK_EQ(subyte::traits<subyte::mx_int8>::bit_width, 1 + 0 + 7);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::mx_int8>::total_patterns, 1 << 8);

    // Also verify that the struct members match the traits
    SUBYTE_CHECK_EQ(subyte::fp8_e5m2::sign_bits, 1);
    SUBYTE_CHECK_EQ(subyte::fp8_e5m2::exponent_bits, 5);
    SUBYTE_CHECK_EQ(subyte::fp8_e5m2::mantissa_bits, 2);
    SUBYTE_CHECK_EQ(subyte::fp8_e5m2::bit_width, 8);

    SUBYTE_CHECK_EQ(subyte::e8m0::sign_bits, 0);
    SUBYTE_CHECK_EQ(subyte::e8m0::exponent_bits, 8);
    SUBYTE_CHECK_EQ(subyte::e8m0::mantissa_bits, 0);
    SUBYTE_CHECK_EQ(subyte::e8m0::bit_width, 8);
}

// Test satisfiable constraints from design.md 2.4
SUBYTE_TEST(constraints_basic) {
    // Design.md 2.4: Constraints table
    // These are all LEGAL types that should compile and pass static_assert.
    // Expectations derived from spec section 2.4.

    // Constraint: S ∈ {0, 1} - tested by successful compilation of types with S=0 and S=1
    SUBYTE_CHECK_EQ(subyte::fp8_e5m2::sign_bits, 1);
    SUBYTE_CHECK_EQ(subyte::e8m0::sign_bits, 0);

    // Constraint: E ≥ 0 ∧ M ≥ 0 - all predefined types have non-negative E and M
    SUBYTE_CHECK(subyte::fp8_e5m2::exponent_bits >= 0);
    SUBYTE_CHECK(subyte::fp8_e5m2::mantissa_bits >= 0);
    SUBYTE_CHECK(subyte::e8m0::exponent_bits >= 0);
    SUBYTE_CHECK(subyte::e8m0::mantissa_bits >= 0);

    // Constraint: 1 ≤ S + E + M ≤ 8
    SUBYTE_CHECK(subyte::uint2::bit_width >= 1);
    SUBYTE_CHECK(subyte::uint2::bit_width <= 8);
    SUBYTE_CHECK(subyte::fp8_e5m2::bit_width >= 1);
    SUBYTE_CHECK(subyte::fp8_e5m2::bit_width <= 8);
    SUBYTE_CHECK(subyte::e8m0::bit_width >= 1);
    SUBYTE_CHECK(subyte::e8m0::bit_width <= 8);

    // Illegal: bit_width < 1 or > 8 would fail static_assert
    // Cannot test compile failure directly; documented here:
    // - subyte_t<0, 0, 0> would fail: bit_width = 0 < 1
    // - subyte_t<1, 4, 4> would fail: bit_width = 9 > 8
}

// Test has_inf constraint
SUBYTE_TEST(constraints_has_inf) {
    // Design.md 2.4 row 4: has_inf → E > 0
    // Expectation: All types with has_inf=true must have E > 0.

    // fp8_e5m2 has Inf and E=5
    SUBYTE_CHECK(subyte::fp8_e5m2::config.has_inf);
    SUBYTE_CHECK(subyte::fp8_e5m2::exponent_bits > 0);

    // fp8_e4m3 has no Inf (constraint satisfied vacuously)
    SUBYTE_CHECK(!subyte::fp8_e4m3::config.has_inf);

    // e8m0 has no Inf (constraint satisfied vacuously)
    SUBYTE_CHECK(!subyte::e8m0::config.has_inf);

    // Integer types have no Inf and E=0 (constraint satisfied vacuously)
    SUBYTE_CHECK(!subyte::uint8::config.has_inf);
    SUBYTE_CHECK_EQ(subyte::uint8::exponent_bits, 0);

    // Illegal: subyte_t<0, 0, 8, {.has_inf = true}> would fail static_assert
    // because has_inf=true requires E > 0, but E=0 here.
    // Cannot test compile failure directly; documented here.
}

// Test IEEE NaN constraint
SUBYTE_TEST(constraints_nan_ieee) {
    // Design.md 2.4 row 5: nan == ieee → E > 0 ∧ M > 0
    // Expectation: All types with nan=ieee must have E > 0 AND M > 0.

    // fp8_e5m2 has IEEE NaN and E=5, M=2
    SUBYTE_CHECK(subyte::fp8_e5m2::config.nan == subyte::nan_enc::ieee);
    SUBYTE_CHECK(subyte::fp8_e5m2::exponent_bits > 0);
    SUBYTE_CHECK(subyte::fp8_e5m2::mantissa_bits > 0);

    // Types without IEEE NaN (constraint satisfied vacuously)
    SUBYTE_CHECK(subyte::fp8_e4m3::config.nan != subyte::nan_enc::ieee);
    SUBYTE_CHECK(subyte::e8m0::config.nan != subyte::nan_enc::ieee);
    SUBYTE_CHECK(subyte::uint8::config.nan != subyte::nan_enc::ieee);

    // Illegal: subyte_t<1, 3, 0, {.nan = nan_enc::ieee}> would fail static_assert
    // because IEEE NaN requires M > 0, but M=0 here.
    // Cannot test compile failure directly; documented here.
}

// Test OCP NaN constraint and the e8m0 exception
SUBYTE_TEST(constraints_nan_ocp) {
    // Design.md 2.4 row 6: nan == ocp → E > 0 ∧ M > 0
    // BUT: design.md section 6 defines e8m0 as S=0,E=8,M=0 with nan=ocp.
    // This is a SPEC INCONSISTENCY.
    //
    // The implementation deliberately relaxes the constraint to E > 0 (see subyte.hpp:856)
    // so that e8m0 can exist. This test verifies that relaxed behavior.
    //
    // Expectation derived from implementation: Types with nan=ocp must have E > 0.
    // The M > 0 part is relaxed to allow e8m0.

    // fp8_e4m3 has OCP NaN and E=4, M=3
    SUBYTE_CHECK(subyte::fp8_e4m3::config.nan == subyte::nan_enc::ocp);
    SUBYTE_CHECK(subyte::fp8_e4m3::exponent_bits > 0);
    SUBYTE_CHECK(subyte::fp8_e4m3::mantissa_bits > 0);

    // e8m0 has OCP NaN and E=8, M=0 - this is the exception case
    // This violates the strict reading of design.md 2.4 row 6,
    // but is allowed by the implementation's relaxed constraint.
    SUBYTE_CHECK(subyte::e8m0::config.nan == subyte::nan_enc::ocp);
    SUBYTE_CHECK(subyte::e8m0::exponent_bits > 0);
    SUBYTE_CHECK_EQ(subyte::e8m0::mantissa_bits, 0);  // M=0, violates strict constraint

    // Verify e8m0 is a complete, usable type despite the contradiction
    SUBYTE_CHECK_EQ(sizeof(subyte::e8m0), std::size_t{1});
    SUBYTE_CHECK_EQ(subyte::traits<subyte::e8m0>::bit_width, 8);
    SUBYTE_CHECK_EQ(subyte::traits<subyte::e8m0>::total_patterns, 256);

    // e8m0 should have 1 NaN pattern (all-ones: 0xFF)
    // Per design.md section 6: "NaN = 11111111 (all ones)"
    SUBYTE_CHECK_EQ(subyte::traits<subyte::e8m0>::nan_count, 1);

    // Verify NaN detection works for e8m0
    SUBYTE_CHECK(subyte::isnan(subyte::e8m0(subyte::e8m0::raw_t{}, 0xFF)));
    SUBYTE_CHECK(!subyte::isnan(subyte::e8m0(subyte::e8m0::raw_t{}, 0x00)));

    // SPEC INCONSISTENCY DOCUMENTED:
    // Design.md 2.4 row 6 says "nan == ocp -> E > 0 AND M > 0"
    // Design.md section 6 defines e8m0 with S=0, E=8, M=0, nan=ocp
    // These contradict each other.
    // The implementation chooses to relax the constraint to "E > 0" only,
    // allowing e8m0 to exist as a valid, useful type (exponent-only MX scale factor).
}

// Test FNUZ NaN constraint
SUBYTE_TEST(constraints_nan_fnuz) {
    // Design.md 2.4 row 7: nan == fnuz → S == 1
    // Expectation: All types with nan=fnuz must have S=1 (signed).

    // FNUZ types have S=1
    SUBYTE_CHECK(subyte::fp8_e4m3fnuz::config.nan == subyte::nan_enc::fnuz);
    SUBYTE_CHECK_EQ(subyte::fp8_e4m3fnuz::sign_bits, 1);

    SUBYTE_CHECK(subyte::fp8_e5m2fnuz::config.nan == subyte::nan_enc::fnuz);
    SUBYTE_CHECK_EQ(subyte::fp8_e5m2fnuz::sign_bits, 1);

    // Types without FNUZ NaN (constraint satisfied vacuously)
    SUBYTE_CHECK(subyte::e8m0::config.nan != subyte::nan_enc::fnuz);
    SUBYTE_CHECK(subyte::fp8_e5m2::config.nan != subyte::nan_enc::fnuz);

    // Illegal: subyte_t<0, 4, 3, {.nan = nan_enc::fnuz}> would fail static_assert
    // because FNUZ NaN requires S=1, but S=0 here.
    // Cannot test compile failure directly; documented here.
}

// Test has_inf + NaN constraint
SUBYTE_TEST(constraints_inf_and_nan) {
    // Design.md 2.4 row 8: has_inf ∧ nan ≠ none ∧ nan ≠ fnuz → M > 0
    // Expectation: Types with both Inf and NaN (IEEE/OCP) must have M > 0 to distinguish them.
    // FNUZ is excluded because it uses the sign bit for NaN, not exponent/mantissa.

    // fp8_e5m2 has Inf and IEEE NaN, with M=2
    SUBYTE_CHECK(subyte::fp8_e5m2::config.has_inf);
    SUBYTE_CHECK(subyte::fp8_e5m2::config.nan == subyte::nan_enc::ieee);
    SUBYTE_CHECK(subyte::fp8_e5m2::mantissa_bits > 0);

    // fp8_e4m3 has no Inf (constraint satisfied vacuously)
    SUBYTE_CHECK(!subyte::fp8_e4m3::config.has_inf);

    // e8m0 has no Inf (constraint satisfied vacuously)
    SUBYTE_CHECK(!subyte::e8m0::config.has_inf);

    // FNUZ types have NaN but no Inf (constraint satisfied vacuously)
    SUBYTE_CHECK(!subyte::fp8_e4m3fnuz::config.has_inf);

    // Types with no NaN (constraint satisfied vacuously)
    SUBYTE_CHECK(subyte::mx_e3m2::config.nan == subyte::nan_enc::none);

    // Illegal: subyte_t<1, 3, 0, {.has_inf = true, .nan = nan_enc::ieee}>
    // would fail multiple static_asserts:
    // 1. IEEE NaN requires M > 0 (row 5)
    // 2. has_inf + NaN requires M > 0 to distinguish them (row 8)
    // Cannot test compile failure directly; documented here.
}

SUBYTE_TEST_MAIN("layout")
