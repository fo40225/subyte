/**
 * @file test_encode_special.cpp
 * @brief Test special encoding modes from design.md §2.1 and §4.4
 *
 * Tests all non-rounding encode switches baked into the encode table:
 * - overflow_mode: saturate, saturate_nan, wrap, inf, error
 * - underflow_mode: gradual vs ftz
 * - ftz_sign: preserve vs positive
 * - tininess_mode: before_rounding vs after_rounding
 * - denorm_input: ieee vs daz
 * - nan_sign: canonical vs preserve
 * - has_inf, has_neg_zero, has_subnorm
 * - nan_enc: ieee, ocp, fnuz, none
 *
 * Each switch is tested with BOTH settings and verified to DIFFER on chosen inputs.
 */

#include "subyte_test.hpp"
#include "subyte/subyte.hpp"
#include <cmath>
#include <limits>
#include <type_traits>
#include <bit>

using namespace subyte;

// Test overflow_mode::saturate vs saturate_nan
SUBYTE_TEST(overflow_saturate_vs_saturate_nan) {
    // E4M3 format, bias=7, max finite = 448 (sign=0, exp=14, mant=7 -> 1.75*2^7=224*2=448)
    // per oracle: fp8_e4m3 max should be 448

    using T_saturate = subyte_t<1, 4, 3, {
        .has_inf = false,
        .nan = nan_enc::ocp,
        .overflow = overflow_mode::saturate
    }>;

    using T_saturate_nan = subyte_t<1, 4, 3, {
        .has_inf = false,
        .nan = nan_enc::ocp,
        .overflow = overflow_mode::saturate_nan
    }>;

    // Input that overflows: 500.0 > 448
    std::float16_t overflow_input = std::float16_t(500.0);

    T_saturate x_sat{overflow_input};
    T_saturate_nan x_nan{overflow_input};

    // saturate should clamp to max finite value
    std::float16_t val_sat = static_cast<std::float16_t>(x_sat);
    SUBYTE_CHECK(val_sat == std::float16_t(448.0));

    // saturate_nan should produce NaN
    std::float16_t val_nan = static_cast<std::float16_t>(x_nan);
    SUBYTE_CHECK(std::isnan(static_cast<float>(val_nan)));

    // Must differ
    SUBYTE_CHECK(x_sat.raw_bits() != x_nan.raw_bits());
}

// Test overflow_mode::saturate vs wrap
SUBYTE_TEST(overflow_saturate_vs_wrap) {
    // Integer format: S=1, E=0, M=3 -> range -8 to +7
    using T_saturate = subyte_t<1, 0, 3, {
        .has_inf = false,
        .nan = nan_enc::none,
        .has_neg_zero = false,
        .has_subnorm = false,
        .overflow = overflow_mode::saturate
    }>;

    using T_wrap = subyte_t<1, 0, 3, {
        .has_inf = false,
        .nan = nan_enc::none,
        .has_neg_zero = false,
        .has_subnorm = false,
        .overflow = overflow_mode::wrap
    }>;

    // Overflow input: 10 exceeds max value of 7
    std::float16_t overflow_input = std::float16_t(10.0);

    T_saturate x_sat{overflow_input};
    T_wrap x_wrap{overflow_input};

    // saturate: clamps to +7
    SUBYTE_CHECK_EQ(static_cast<int>(static_cast<std::float16_t>(x_sat)), 7);

    // wrap: modular arithmetic, 10 mod 16 = 10, represented as -6 in two's complement 4-bit signed
    std::float16_t wrapped = static_cast<std::float16_t>(x_wrap);
    SUBYTE_CHECK_EQ(static_cast<int>(wrapped), -6);

    // Must differ
    SUBYTE_CHECK_NE(x_sat.raw_bits(), x_wrap.raw_bits());
}

// Test overflow_mode::saturate vs inf
SUBYTE_TEST(overflow_saturate_vs_inf) {
    // FP8 E5M2 format with has_inf
    // Max finite value when has_inf=true: exp=30, mant=3 (before exp=31 which is Inf)
    using T_saturate = subyte_t<1, 5, 2, {
        .has_inf = true,
        .nan = nan_enc::ieee,
        .overflow = overflow_mode::saturate
    }>;

    using T_inf = subyte_t<1, 5, 2, {
        .has_inf = true,
        .nan = nan_enc::ieee,
        .overflow = overflow_mode::inf
    }>;

    // Large finite value that overflows E5M2 range (max is 57344)
    std::float16_t overflow_input = std::float16_t(65000.0);

    T_saturate x_sat{overflow_input};
    T_inf x_inf{overflow_input};

    // saturate: clamps to max finite (57344 per oracle fp8_e5m2_data[123])
    std::float16_t val_sat = static_cast<std::float16_t>(x_sat);
    SUBYTE_CHECK(std::isfinite(static_cast<float>(val_sat)));
    SUBYTE_CHECK_NEAR(static_cast<float>(val_sat), 57344.0f, 1.0f);

    // inf mode: produces infinity
    std::float16_t val_inf = static_cast<std::float16_t>(x_inf);
    SUBYTE_CHECK(std::isinf(static_cast<float>(val_inf)));

    // Must differ
    SUBYTE_CHECK_NE(x_sat.raw_bits(), x_inf.raw_bits());
}

// Test overflow_mode::error - conversion should not exist
SUBYTE_TEST(overflow_error_no_conversion) {
    // Format with overflow_mode::error
    using T_error = subyte_t<1, 4, 3, {
        .has_inf = false,
        .nan = nan_enc::none,
        .overflow = overflow_mode::error
    }>;

    using T_normal = subyte_t<1, 4, 3, {
        .has_inf = false,
        .nan = nan_enc::none,
        .overflow = overflow_mode::saturate
    }>;

    // Error mode: encoding conversion should NOT exist
    constexpr bool error_convertible = std::is_convertible_v<std::float16_t, T_error>;
    constexpr bool error_constructible = std::is_constructible_v<T_error, std::float16_t>;
    SUBYTE_CHECK(!error_convertible);
    SUBYTE_CHECK(!error_constructible);

    // Normal mode: encoding conversion exists
    constexpr bool normal_convertible = std::is_convertible_v<std::float16_t, T_normal>;
    constexpr bool normal_constructible = std::is_constructible_v<T_normal, std::float16_t>;
    SUBYTE_CHECK(normal_convertible);
    SUBYTE_CHECK(normal_constructible);

    // Decoding should still work for error mode
    T_error x{typename T_error::raw_t{}, 0x42};  // arbitrary bit pattern
    std::float16_t decoded = static_cast<std::float16_t>(x);
    (void)decoded;  // Just verify it compiles and runs
}

// Test underflow_mode: gradual vs ftz
SUBYTE_TEST(underflow_gradual_vs_ftz) {
    // FP8 E4M3 format
    // Min normal = 2^(1-bias) = 2^(-6) with bias=7
    // Min subnormal = 2^(1-bias-M) = 2^(-9)

    using T_gradual = subyte_t<1, 4, 3, {
        .has_inf = false,
        .nan = nan_enc::ocp,
        .has_subnorm = true,
        .underflow = underflow_mode::gradual
    }>;

    using T_ftz = subyte_t<1, 4, 3, {
        .has_inf = false,
        .nan = nan_enc::ocp,
        .has_subnorm = true,
        .underflow = underflow_mode::ftz
    }>;

    // Subnormal input: 2^(-8) is subnormal in this format
    std::float16_t subnorm_input = std::float16_t(1.0f / 256.0f);  // 2^(-8)

    T_gradual x_grad{subnorm_input};
    T_ftz x_ftz{subnorm_input};

    // gradual: keeps subnormal
    std::float16_t val_grad = static_cast<std::float16_t>(x_grad);
    SUBYTE_CHECK(static_cast<float>(val_grad) != 0.0f);
    SUBYTE_CHECK_NEAR(static_cast<float>(val_grad), 1.0f / 256.0f, 1.0f / 512.0f);

    // ftz: flushes to zero
    std::float16_t val_ftz = static_cast<std::float16_t>(x_ftz);
    SUBYTE_CHECK_EQ(static_cast<float>(val_ftz), 0.0f);

    // Must differ
    SUBYTE_CHECK_NE(x_grad.raw_bits(), x_ftz.raw_bits());
}

// Test ftz_sign: preserve vs positive
SUBYTE_TEST(ftz_sign_preserve_vs_positive) {
    using T_preserve = subyte_t<1, 4, 3, {
        .has_inf = false,
        .nan = nan_enc::ocp,
        .has_neg_zero = true,
        .has_subnorm = true,
        .underflow = underflow_mode::ftz,
        .ftz_sign_ = ftz_sign::preserve
    }>;

    using T_positive = subyte_t<1, 4, 3, {
        .has_inf = false,
        .nan = nan_enc::ocp,
        .has_neg_zero = true,
        .has_subnorm = true,
        .underflow = underflow_mode::ftz,
        .ftz_sign_ = ftz_sign::positive
    }>;

    // Negative subnormal input
    std::float16_t neg_subnorm = std::float16_t(-1.0f / 256.0f);  // -2^(-8)

    T_preserve x_pres{neg_subnorm};
    T_positive x_pos{neg_subnorm};

    // preserve: flush to -0
    std::float16_t val_pres = static_cast<std::float16_t>(x_pres);
    SUBYTE_CHECK_EQ(static_cast<float>(val_pres), -0.0f);
    SUBYTE_CHECK(std::signbit(static_cast<float>(val_pres)));

    // positive: flush to +0
    std::float16_t val_pos = static_cast<std::float16_t>(x_pos);
    SUBYTE_CHECK_EQ(static_cast<float>(val_pos), 0.0f);
    SUBYTE_CHECK(!std::signbit(static_cast<float>(val_pos)));

    // Must differ
    SUBYTE_CHECK_NE(x_pres.raw_bits(), x_pos.raw_bits());
}

// Test tininess_mode: before_rounding vs after_rounding
SUBYTE_TEST(tininess_before_vs_after_rounding) {
    // IEEE 754 tininess detection differs when a value rounds up from subnormal to normal.
    // For E4M3 (bias=7, M=3):
    //   smallest normal = 1.000 * 2^(-6) = 0.015625
    //   A subnormal that rounds UP to smallest normal:
    //     largest_subnormal = 0.111 * 2^(-9) = 7/512 = 0.013671875
    //     For RNE, need exact midpoint between largest_subnormal and smallest_normal:
    //     midpoint = (7/512 + 1/64) / 2 = (7/512 + 8/512) / 2 = 15/1024 = 0.01464844
    //     A value just above the midpoint (say 0.0147) will round up to 0.015625.

    // before_rounding: 0.0147 < 2^(-6), so it's tiny before rounding -> FTZ -> 0
    // after_rounding: 0.0147 rounds to 0.015625 (normal) first, then checks -> not tiny

    using T_before = subyte_t<1, 4, 3, {
        .has_inf = false,
        .nan = nan_enc::ocp,
        .has_subnorm = true,
        .round = round_mode::rne,
        .underflow = underflow_mode::ftz,
        .tininess = tininess_mode::before_rounding
    }>;

    using T_after = subyte_t<1, 4, 3, {
        .has_inf = false,
        .nan = nan_enc::ocp,
        .has_subnorm = true,
        .round = round_mode::rne,
        .underflow = underflow_mode::ftz,
        .tininess = tininess_mode::after_rounding
    }>;

    // Value above midpoint that rounds up to smallest normal
    // midpoint = 15/1024 = 0.0146484375, use 0.0147
    std::float16_t input = std::float16_t(0.0147f);

    T_before x_before{input};
    T_after x_after{input};

    // before_rounding: magnitude < 2^(-6) before rounding -> tiny -> FTZ -> 0
    std::float16_t val_before = static_cast<std::float16_t>(x_before);
    SUBYTE_CHECK_EQ(static_cast<float>(val_before), 0.0f);

    // after_rounding: rounds to 0.015625 (normal) first, then checks tininess -> not tiny
    std::float16_t val_after = static_cast<std::float16_t>(x_after);
    SUBYTE_CHECK(static_cast<float>(val_after) != 0.0f);
    SUBYTE_CHECK_NEAR(static_cast<float>(val_after), 0.015625f, 0.001f);

    // Must differ
    SUBYTE_CHECK_NE(x_before.raw_bits(), x_after.raw_bits());
}

// Test denorm_input: ieee vs daz
SUBYTE_TEST(denorm_input_ieee_vs_daz) {
    // Create a format that decodes a subnormal bit pattern
    using T_ieee = subyte_t<1, 4, 3, {
        .has_inf = false,
        .nan = nan_enc::ocp,
        .has_subnorm = true,
        .denorm_in = denorm_input::ieee
    }>;

    using T_daz = subyte_t<1, 4, 3, {
        .has_inf = false,
        .nan = nan_enc::ocp,
        .has_subnorm = true,
        .denorm_in = denorm_input::daz
    }>;

    // Raw bit pattern for a subnormal: exp=0, mant≠0
    // E.g., 0b0_0000_001 = 0x01
    std::uint8_t subnorm_bits = 0x01;

    T_ieee x_ieee{typename T_ieee::raw_t{}, subnorm_bits};
    T_daz x_daz{typename T_daz::raw_t{}, subnorm_bits};

    // Decode the values
    std::float16_t val_ieee = static_cast<std::float16_t>(x_ieee);
    std::float16_t val_daz = static_cast<std::float16_t>(x_daz);

    // ieee: treats subnormal normally (non-zero)
    SUBYTE_CHECK(static_cast<float>(val_ieee) != 0.0f);

    // daz: subnormal input becomes ±0
    SUBYTE_CHECK_EQ(static_cast<float>(val_daz), 0.0f);

    // Re-encode them back
    T_ieee y_ieee{val_ieee};
    T_daz y_daz{val_daz};

    // ieee: round-trips to same pattern
    SUBYTE_CHECK_EQ(y_ieee.raw_bits(), subnorm_bits);

    // daz: encodes as zero
    SUBYTE_CHECK_EQ(y_daz.raw_bits(), 0x00);

    // Must differ
    SUBYTE_CHECK_NE(y_ieee.raw_bits(), y_daz.raw_bits());
}

// Test nan_sign: canonical vs preserve
SUBYTE_TEST(nan_sign_canonical_vs_preserve) {
    using T_canonical = subyte_t<1, 5, 2, {
        .has_inf = true,
        .nan = nan_enc::ieee,
        .nan_sign_ = nan_sign::canonical
    }>;

    using T_preserve = subyte_t<1, 5, 2, {
        .has_inf = true,
        .nan = nan_enc::ieee,
        .nan_sign_ = nan_sign::preserve
    }>;

    // Positive NaN
    std::uint16_t pos_nan_bits = 0x7E01;  // sign=0, exp=all-1, mant≠0
    std::float16_t pos_nan = std::bit_cast<std::float16_t>(pos_nan_bits);

    // Negative NaN
    std::uint16_t neg_nan_bits = 0xFE01;  // sign=1, exp=all-1, mant≠0
    std::float16_t neg_nan = std::bit_cast<std::float16_t>(neg_nan_bits);

    T_canonical c_pos{pos_nan};
    T_canonical c_neg{neg_nan};

    T_preserve p_pos{pos_nan};
    T_preserve p_neg{neg_nan};

    // canonical: both NaNs map to same canonical pattern (sign ignored)
    SUBYTE_CHECK_EQ(c_pos.raw_bits() & 0x7F, c_neg.raw_bits() & 0x7F);

    // preserve: NaN signs are preserved
    bool pos_sign_bit = (p_pos.raw_bits() & 0x80) != 0;
    bool neg_sign_bit = (p_neg.raw_bits() & 0x80) != 0;

    SUBYTE_CHECK(!pos_sign_bit);  // positive NaN -> sign=0
    SUBYTE_CHECK(neg_sign_bit);   // negative NaN -> sign=1

    // preserve mode must differ for +NaN vs -NaN
    SUBYTE_CHECK_NE(p_pos.raw_bits(), p_neg.raw_bits());

    // canonical mode may or may not differ (depends on implementation choice)
    // but the magnitude part must be identical
}

// Test has_inf
SUBYTE_TEST(has_inf_enabled_vs_disabled) {
    // Use nan=none to avoid NaN patterns taking up bit space
    using T_with_inf = subyte_t<1, 4, 2, {
        .has_inf = true,
        .nan = nan_enc::none,
        .overflow = overflow_mode::inf
    }>;

    using T_no_inf = subyte_t<1, 4, 2, {
        .has_inf = false,
        .nan = nan_enc::none,
        .overflow = overflow_mode::saturate
    }>;

    // Large value that overflows E4M2 range
    // For E4M2 with has_inf=true: max_finite = exp=14, mant=3 -> 1.75 * 2^7 = 224
    // For E4M2 with has_inf=false: max_finite = exp=15, mant=3 -> 1.75 * 2^8 = 448
    // Use 500.0 which exceeds both
    std::float16_t overflow_val = std::float16_t(500.0);

    T_with_inf x_inf{overflow_val};
    T_no_inf x_no_inf{overflow_val};

    // has_inf=true + overflow_mode::inf: produces infinity (exp=15, mant=0)
    std::float16_t val_inf = static_cast<std::float16_t>(x_inf);
    SUBYTE_CHECK(std::isinf(static_cast<float>(val_inf)));

    // has_inf=false + overflow_mode::saturate: clamps to max finite (448)
    typename T_no_inf::bridge_type no_inf_decoded = static_cast<typename T_no_inf::bridge_type>(x_no_inf);
    SUBYTE_CHECK(std::isfinite(static_cast<float>(no_inf_decoded)));
    SUBYTE_CHECK_NEAR(static_cast<float>(no_inf_decoded), 448.0f, 1.0f);

    // Must differ
    SUBYTE_CHECK_NE(x_inf.raw_bits(), x_no_inf.raw_bits());
}

// Test has_neg_zero
SUBYTE_TEST(has_neg_zero_enabled_vs_disabled) {
    using T_with_neg_zero = subyte_t<1, 4, 3, {
        .has_inf = false,
        .nan = nan_enc::ocp,
        .has_neg_zero = true
    }>;

    using T_no_neg_zero = subyte_t<1, 4, 3, {
        .has_inf = false,
        .nan = nan_enc::ocp,
        .has_neg_zero = false
    }>;

    std::float16_t neg_zero = std::float16_t(-0.0);

    T_with_neg_zero x_with{neg_zero};
    T_no_neg_zero x_without{neg_zero};

    // has_neg_zero=true: encodes as sign=1, exp=0, mant=0
    SUBYTE_CHECK_EQ(x_with.raw_bits(), 0x80);

    // has_neg_zero=false: -0 collapses to +0
    SUBYTE_CHECK_EQ(x_without.raw_bits(), 0x00);

    // Must differ
    SUBYTE_CHECK_NE(x_with.raw_bits(), x_without.raw_bits());
}

// Test has_subnorm
SUBYTE_TEST(has_subnorm_enabled_vs_disabled) {
    using T_with_subnorm = subyte_t<1, 4, 3, {
        .has_inf = false,
        .nan = nan_enc::ocp,
        .has_subnorm = true
    }>;

    using T_no_subnorm = subyte_t<1, 4, 3, {
        .has_inf = false,
        .nan = nan_enc::ocp,
        .has_subnorm = false
    }>;

    // Value between 0 and smallest normal
    // smallest normal = 2^(1-7) = 2^(-6) = 0.015625
    std::float16_t tiny = std::float16_t(0.001);  // below smallest normal

    T_with_subnorm x_with{tiny};
    T_no_subnorm x_without{tiny};

    // has_subnorm=true: can encode as subnormal
    std::float16_t val_with = static_cast<std::float16_t>(x_with);
    SUBYTE_CHECK(static_cast<float>(val_with) != 0.0f);

    // has_subnorm=false: rounds to 0 or smallest normal
    std::float16_t val_without = static_cast<std::float16_t>(x_without);
    // Should round to 0 since 0.001 < 2^(-6)/2
    SUBYTE_CHECK_EQ(static_cast<float>(val_without), 0.0f);

    // Must differ
    SUBYTE_CHECK_NE(x_with.raw_bits(), x_without.raw_bits());
}

// Test nan_enc::ieee (exp=all-1, mant≠0, multiple patterns)
SUBYTE_TEST(nan_enc_ieee) {
    using T = subyte_t<1, 5, 2, {
        .has_inf = true,
        .nan = nan_enc::ieee
    }>;

    std::float16_t nan_input = std::numeric_limits<std::float16_t>::quiet_NaN();
    T x{nan_input};

    // IEEE NaN: exp=all-1, mant≠0
    // E5M2: exp=0b11111, M=2
    // Pattern: 0_11111_XX where XX ≠ 00
    std::uint8_t bits = x.raw_bits();
    std::uint8_t exp_field = (bits >> 2) & 0x1F;
    std::uint8_t mant_field = bits & 0x03;

    SUBYTE_CHECK_EQ(exp_field, 0x1F);  // exp = all ones
    SUBYTE_CHECK_NE(mant_field, 0);    // mant ≠ 0
}

// Test nan_enc::ocp (exp=all-1, mant=all-1, single pattern)
SUBYTE_TEST(nan_enc_ocp) {
    using T = subyte_t<1, 4, 3, {
        .has_inf = false,
        .nan = nan_enc::ocp
    }>;

    std::float16_t nan_input = std::numeric_limits<std::float16_t>::quiet_NaN();
    T x{nan_input};

    // OCP NaN: exp=all-1, mant=all-1
    // E4M3: exp=0b1111, M=3
    // Pattern: 0_1111_111 = 0x7F
    SUBYTE_CHECK_EQ(x.raw_bits() & 0x7F, 0x7F);
}

// Test nan_enc::fnuz (sign=1, exp=0, mant=0)
SUBYTE_TEST(nan_enc_fnuz) {
    using T = subyte_t<1, 4, 3, {
        .bias = 8,
        .has_inf = false,
        .nan = nan_enc::fnuz,
        .has_neg_zero = false
    }>;

    std::float16_t nan_input = std::numeric_limits<std::float16_t>::quiet_NaN();
    T x{nan_input};

    // FNUZ NaN: sign=1, exp=0, mant=0
    // Pattern: 1_0000_000 = 0x80
    SUBYTE_CHECK_EQ(x.raw_bits(), 0x80);
}

// Test nan_enc::none (no NaN, NaN input maps to 0)
SUBYTE_TEST(nan_enc_none) {
    using T = subyte_t<1, 3, 2, {
        .has_inf = false,
        .nan = nan_enc::none
    }>;

    std::float16_t nan_input = std::numeric_limits<std::float16_t>::quiet_NaN();
    T x{nan_input};

    // No NaN representation: NaN input should map to 0
    SUBYTE_CHECK_EQ(x.raw_bits(), 0x00);

    std::float16_t decoded = static_cast<std::float16_t>(x);
    SUBYTE_CHECK_EQ(static_cast<float>(decoded), 0.0f);
}

// Test all nan_enc modes differ
SUBYTE_TEST(nan_enc_all_differ) {
    // Use compatible formats for each nan_enc

    using T_ieee = subyte_t<1, 4, 2, {
        .has_inf = true,
        .nan = nan_enc::ieee
    }>;

    using T_ocp = subyte_t<1, 4, 2, {
        .has_inf = false,
        .nan = nan_enc::ocp
    }>;

    using T_fnuz = subyte_t<1, 4, 2, {
        .has_inf = false,
        .nan = nan_enc::fnuz,
        .has_neg_zero = false
    }>;

    using T_none = subyte_t<1, 4, 2, {
        .has_inf = false,
        .nan = nan_enc::none
    }>;

    std::float16_t nan_input = std::numeric_limits<std::float16_t>::quiet_NaN();

    T_ieee x_ieee{nan_input};
    T_ocp x_ocp{nan_input};
    T_fnuz x_fnuz{nan_input};
    T_none x_none{nan_input};

    // All should produce different bit patterns
    SUBYTE_CHECK_NE(x_ieee.raw_bits(), x_ocp.raw_bits());
    SUBYTE_CHECK_NE(x_ieee.raw_bits(), x_fnuz.raw_bits());
    SUBYTE_CHECK_NE(x_ieee.raw_bits(), x_none.raw_bits());
    SUBYTE_CHECK_NE(x_ocp.raw_bits(), x_fnuz.raw_bits());
    SUBYTE_CHECK_NE(x_ocp.raw_bits(), x_none.raw_bits());
    SUBYTE_CHECK_NE(x_fnuz.raw_bits(), x_none.raw_bits());
}

SUBYTE_TEST_MAIN("encode_special")
