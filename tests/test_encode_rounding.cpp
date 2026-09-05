/**
 * @file test_encode_rounding.cpp
 * @brief Unit tests for all six rounding modes in encode operations
 *
 * Tests verify that each rounding mode (rne, rtz, rtp, rtn, rmm, rto)
 * correctly implements its specified semantics when encoding floating-point
 * values to sub-byte formats. All expected values are derived by hand from
 * the rounding rules and format specifications in design.md §2.1.
 *
 * Test coverage:
 * - All six rounding modes from design.md §2.1
 * - For each mode: ties, non-tie inexact values (below/above midpoint), negatives
 * - Three formats with different mantissa widths: fp8_e4m3 (M=3), fp8_e5m2 (M=2), mx_e2m3 (M=3, E=2)
 */

#include "subyte_test.hpp"
#include "subyte/subyte.hpp"

#include <stdfloat>

// ============================================================================
// §1. RNE (Round to Nearest, Ties to Even) - design.md §2.1
// ============================================================================

SUBYTE_TEST(rne_fp8_e4m3_tie) {
    // fp8_e4m3: S=1, E=4, M=3, bias=7, no inf
    // Neighbors: 1.0 (exp=7, mant=000, scaled_sig=8 EVEN) and 1.125 (mant=001, scaled_sig=9 odd)
    // Tie: 1.0625 is exactly halfway between 1.0 and 1.125
    // RNE: ties to even → 1.0 (scaled significand 8 is even)
    using fp8_rne = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rne}>;

    fp8_rne result{std::float16_t(1.0625)};
    float decoded = static_cast<std::float16_t>(result);
    SUBYTE_CHECK_EQ(decoded, 1.0f);
}

SUBYTE_TEST(rne_fp8_e4m3_below_midpoint) {
    // 1.03125 is 1/4 of the way from 1.0 to 1.125 (closer to 1.0, not a tie)
    // RNE: round to nearest → 1.0
    using fp8_rne = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rne}>;

    fp8_rne result{std::float16_t(1.03125)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.0f);
}

SUBYTE_TEST(rne_fp8_e4m3_above_midpoint) {
    // 1.09375 is 3/4 of the way from 1.0 to 1.125 (closer to 1.125, not a tie)
    // RNE: round to nearest → 1.125
    using fp8_rne = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rne}>;

    fp8_rne result{std::float16_t(1.09375)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.125f);
}

SUBYTE_TEST(rne_fp8_e4m3_negative_tie) {
    // -1.0625 is the negative tie
    // Neighbors: -1.125 (odd) and -1.0 (even)
    // RNE: ties to even → -1.0
    using fp8_rne = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rne}>;

    fp8_rne result{std::float16_t(-1.0625)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), -1.0f);
}

SUBYTE_TEST(rne_fp8_e5m2_tie) {
    // fp8_e5m2: S=1, E=5, M=2, bias=15
    // With M=2, step size is 2^(-2) = 0.25
    // Neighbors: 1.0 (mant=00, scaled_sig=4 EVEN) and 1.25 (mant=01, scaled_sig=5 odd)
    // Tie: 1.125 is exactly halfway
    // RNE: ties to even → 1.0
    using fp8_rne = subyte::subyte_t<1, 5, 2, {.round = subyte::round_mode::rne}>;

    fp8_rne result{std::float16_t(1.125)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.0f);
}

// ============================================================================
// §2. RTZ (Round Toward Zero) - design.md §2.1
// ============================================================================

SUBYTE_TEST(rtz_fp8_e4m3_tie) {
    // Tie: 1.0625 between 1.0 and 1.125
    // RTZ: truncate toward zero → 1.0 (smaller magnitude)
    using fp8_rtz = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rtz}>;

    fp8_rtz result{std::float16_t(1.0625)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.0f);
}

SUBYTE_TEST(rtz_fp8_e4m3_above_midpoint) {
    // 1.09375 is closer to 1.125 but RTZ always truncates
    // RTZ: toward zero → 1.0
    using fp8_rtz = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rtz}>;

    fp8_rtz result{std::float16_t(1.09375)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.0f);
}

SUBYTE_TEST(rtz_fp8_e4m3_negative_tie) {
    // -1.0625 is between -1.125 and -1.0
    // RTZ: toward zero → -1.0 (smaller magnitude)
    using fp8_rtz = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rtz}>;

    fp8_rtz result{std::float16_t(-1.0625)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), -1.0f);
}

SUBYTE_TEST(rtz_mx_e2m3_positive) {
    // mx_e2m3: S=1, E=2, M=3, bias=1
    // Same mantissa width as fp8_e4m3, so same spacing: 0.125
    // 1.0625 between 1.0 and 1.125
    // RTZ: toward zero → 1.0
    using mx_rtz = subyte::subyte_t<1, 2, 3, {.bias = 1, .has_inf = false, .round = subyte::round_mode::rtz}>;

    mx_rtz result{std::float16_t(1.0625)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.0f);
}

// ============================================================================
// §3. RTP (Round Toward Positive Infinity) - design.md §2.1
// ============================================================================

SUBYTE_TEST(rtp_fp8_e4m3_tie) {
    // Tie: 1.0625 between 1.0 and 1.125
    // RTP: ceiling, toward +inf → 1.125
    using fp8_rtp = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rtp}>;

    fp8_rtp result{std::float16_t(1.0625)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.125f);
}

SUBYTE_TEST(rtp_fp8_e4m3_below_midpoint) {
    // 1.03125 is closer to 1.0, but RTP always rounds up for positive inexact
    // RTP: toward +inf → 1.125
    using fp8_rtp = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rtp}>;

    fp8_rtp result{std::float16_t(1.03125)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.125f);
}

SUBYTE_TEST(rtp_fp8_e4m3_negative_tie) {
    // -1.0625 is between -1.125 and -1.0
    // RTP: toward +inf → -1.0 (toward zero for negative values)
    using fp8_rtp = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rtp}>;

    fp8_rtp result{std::float16_t(-1.0625)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), -1.0f);
}

SUBYTE_TEST(rtp_fp8_e5m2_negative_below) {
    // Neighbors: -1.25 and -1.0
    // -1.0625 is closer to -1.0 but RTP rounds toward +inf
    // RTP: toward +inf → -1.0
    using fp8_rtp = subyte::subyte_t<1, 5, 2, {.round = subyte::round_mode::rtp}>;

    fp8_rtp result{std::float16_t(-1.1875)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), -1.0f);
}

// ============================================================================
// §4. RTN (Round Toward Negative Infinity) - design.md §2.1
// ============================================================================

SUBYTE_TEST(rtn_fp8_e4m3_tie) {
    // Tie: 1.0625 between 1.0 and 1.125
    // RTN: floor, toward -inf → 1.0 (down for positive)
    using fp8_rtn = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rtn}>;

    fp8_rtn result{std::float16_t(1.0625)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.0f);
}

SUBYTE_TEST(rtn_fp8_e4m3_above_midpoint) {
    // 1.09375 is closer to 1.125, but RTN always rounds down for positive
    // RTN: toward -inf → 1.0
    using fp8_rtn = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rtn}>;

    fp8_rtn result{std::float16_t(1.09375)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.0f);
}

SUBYTE_TEST(rtn_fp8_e4m3_negative_tie) {
    // -1.0625 is between -1.125 and -1.0
    // RTN: toward -inf → -1.125 (away from zero for negative)
    using fp8_rtn = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rtn}>;

    fp8_rtn result{std::float16_t(-1.0625)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), -1.125f);
}

SUBYTE_TEST(rtn_mx_e2m3_negative_below) {
    // -1.03125 is between -1.125 and -1.0, closer to -1.0
    // RTN: toward -inf → -1.125 (always down)
    using mx_rtn = subyte::subyte_t<1, 2, 3, {.bias = 1, .has_inf = false, .round = subyte::round_mode::rtn}>;

    mx_rtn result{std::float16_t(-1.03125)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), -1.125f);
}

// ============================================================================
// §5. RMM (Round to Nearest, Ties to Max Magnitude) - design.md §2.1
// ============================================================================

SUBYTE_TEST(rmm_fp8_e4m3_tie) {
    // Tie: 1.0625 between 1.0 and 1.125
    // RMM: ties away from zero → 1.125 (larger magnitude)
    using fp8_rmm = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rmm}>;

    fp8_rmm result{std::float16_t(1.0625)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.125f);
}

SUBYTE_TEST(rmm_fp8_e4m3_below_midpoint) {
    // 1.03125 is closer to 1.0, not a tie
    // RMM: round to nearest → 1.0
    using fp8_rmm = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rmm}>;

    fp8_rmm result{std::float16_t(1.03125)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.0f);
}

SUBYTE_TEST(rmm_fp8_e4m3_above_midpoint) {
    // 1.09375 is closer to 1.125, not a tie
    // RMM: round to nearest → 1.125
    using fp8_rmm = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rmm}>;

    fp8_rmm result{std::float16_t(1.09375)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.125f);
}

SUBYTE_TEST(rmm_fp8_e4m3_negative_tie) {
    // -1.0625 is between -1.125 and -1.0
    // RMM: ties away from zero → -1.125 (larger magnitude)
    using fp8_rmm = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rmm}>;

    fp8_rmm result{std::float16_t(-1.0625)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), -1.125f);
}

SUBYTE_TEST(rmm_fp8_e5m2_tie) {
    // Tie: 1.125 between 1.0 and 1.25
    // RMM: ties away from zero → 1.25
    using fp8_rmm = subyte::subyte_t<1, 5, 2, {.round = subyte::round_mode::rmm}>;

    fp8_rmm result{std::float16_t(1.125)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.25f);
}

// ============================================================================
// §6. RTO (Round to Odd) - design.md §2.1
// ============================================================================

SUBYTE_TEST(rto_fp8_e4m3_tie) {
    // Tie: 1.0625 between 1.0 (even sig=8) and 1.125 (odd sig=9)
    // RTO: when inexact, force LSB=1 → 1.125 (odd)
    // Implementation: first RNE→1.0, then inexact so force odd→1.125
    using fp8_rto = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rto}>;

    fp8_rto result{std::float16_t(1.0625)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.125f);
}

SUBYTE_TEST(rto_fp8_e4m3_below_midpoint) {
    // 1.03125 is closer to 1.0 (even)
    // RTO: nearest is 1.0, but inexact so force LSB=1 → 1.125
    using fp8_rto = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rto}>;

    fp8_rto result{std::float16_t(1.03125)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.125f);
}

SUBYTE_TEST(rto_fp8_e4m3_above_midpoint) {
    // 1.09375 is closer to 1.125 (already odd)
    // RTO: nearest is 1.125, already LSB=1 → 1.125
    using fp8_rto = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rto}>;

    fp8_rto result{std::float16_t(1.09375)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.125f);
}

SUBYTE_TEST(rto_fp8_e4m3_negative_tie) {
    // -1.0625 is between -1.125 (odd) and -1.0 (even)
    // RTO: when inexact, force LSB=1 → -1.125 (odd)
    using fp8_rto = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rto}>;

    fp8_rto result{std::float16_t(-1.0625)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), -1.125f);
}

SUBYTE_TEST(rto_fp8_e5m2_tie) {
    // Tie: 1.125 between 1.0 (even sig=4) and 1.25 (odd sig=5)
    // RTO: when inexact, force LSB=1 → 1.25 (odd)
    using fp8_rto = subyte::subyte_t<1, 5, 2, {.round = subyte::round_mode::rto}>;

    fp8_rto result{std::float16_t(1.125)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.25f);
}

SUBYTE_TEST(rto_fp8_e5m2_below_midpoint) {
    // 1.0625 is closer to 1.0 (even)
    // RTO: nearest is 1.0, but inexact so force LSB=1 → 1.25
    using fp8_rto = subyte::subyte_t<1, 5, 2, {.round = subyte::round_mode::rto}>;

    fp8_rto result{std::float16_t(1.0625)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.25f);
}

SUBYTE_TEST(rto_mx_e2m3_exact_value) {
    // 1.0 is exactly representable
    // RTO: exact value, no rounding needed → 1.0 (unchanged)
    using mx_rto = subyte::subyte_t<1, 2, 3, {.bias = 1, .has_inf = false, .round = subyte::round_mode::rto}>;

    mx_rto result{std::float16_t(1.0)};
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(result)), 1.0f);
}

// ============================================================================
// §7. Edge Cases and Cross-Format Validation
// ============================================================================

SUBYTE_TEST(all_modes_exact_value) {
    // When the value is exactly representable, all rounding modes agree
    // Testing 1.125 which is exactly representable in fp8_e4m3
    using fp8_rne = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rne}>;
    using fp8_rtz = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rtz}>;
    using fp8_rtp = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rtp}>;
    using fp8_rtn = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rtn}>;
    using fp8_rmm = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rmm}>;
    using fp8_rto = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rto}>;

    constexpr float exact = 1.125f;
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(fp8_rne{std::float16_t(exact)})), exact);
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(fp8_rtz{std::float16_t(exact)})), exact);
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(fp8_rtp{std::float16_t(exact)})), exact);
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(fp8_rtn{std::float16_t(exact)})), exact);
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(fp8_rmm{std::float16_t(exact)})), exact);
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(fp8_rto{std::float16_t(exact)})), exact);
}

SUBYTE_TEST(directed_modes_symmetry) {
    // RTZ should be symmetric around zero
    // RTP/RTN should be opposite for positive/negative
    using fp8_rtz = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rtz}>;
    using fp8_rtp = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rtp}>;
    using fp8_rtn = subyte::subyte_t<1, 4, 3, {.has_inf = false, .round = subyte::round_mode::rtn}>;

    constexpr float test_val = 1.0625f;

    // RTZ truncates both positive and negative toward zero
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(fp8_rtz{std::float16_t(test_val)})), 1.0f);
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(fp8_rtz{std::float16_t(-test_val)})), -1.0f);

    // RTP rounds up (positive: away from zero, negative: toward zero)
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(fp8_rtp{std::float16_t(test_val)})), 1.125f);
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(fp8_rtp{std::float16_t(-test_val)})), -1.0f);

    // RTN rounds down (positive: toward zero, negative: away from zero)
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(fp8_rtn{std::float16_t(test_val)})), 1.0f);
    SUBYTE_CHECK_EQ(static_cast<float>(static_cast<std::float16_t>(fp8_rtn{std::float16_t(-test_val)})), -1.125f);
}

SUBYTE_TEST_MAIN("encode_rounding")
