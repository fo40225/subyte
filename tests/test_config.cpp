/**
 * @file test_config.cpp
 * @brief Unit tests for config enums and fp_config (design.md §2.1, §2.2)
 *
 * Coverage:
 * - All enums exist with correct enumerators and underlying type std::uint8_t
 * - fp_config has all 12 members with exact defaults from design.md §2.2
 * - fp_config::auto_bias == -1
 * - fp_config is usable as a C++20 structural NTTP (different configs = different types)
 * - Designated initializers work
 * - Predefined aliases in §6 have correct configs
 */

#include "subyte/subyte.hpp"
#include "subyte_test.hpp"
#include <type_traits>
#include <concepts>

using namespace subyte;

// ============================================================================
// §2.1 Enum existence and underlying type tests
// ============================================================================

SUBYTE_TEST(enum_nan_enc_underlying_type) {
    // design.md §2.1: enum class nan_enc : std::uint8_t
    SUBYTE_CHECK((std::is_same_v<std::underlying_type_t<nan_enc>, std::uint8_t>));
}

SUBYTE_TEST(enum_nan_enc_enumerators) {
    // design.md §2.1: none, ieee, ocp, fnuz
    constexpr nan_enc a = nan_enc::none;
    constexpr nan_enc b = nan_enc::ieee;
    constexpr nan_enc c = nan_enc::ocp;
    constexpr nan_enc d = nan_enc::fnuz;
    SUBYTE_CHECK(a == nan_enc::none);
    SUBYTE_CHECK(b == nan_enc::ieee);
    SUBYTE_CHECK(c == nan_enc::ocp);
    SUBYTE_CHECK(d == nan_enc::fnuz);
}

SUBYTE_TEST(enum_round_mode_underlying_type) {
    // design.md §2.1: enum class round_mode : std::uint8_t
    SUBYTE_CHECK((std::is_same_v<std::underlying_type_t<round_mode>, std::uint8_t>));
}

SUBYTE_TEST(enum_round_mode_enumerators) {
    // design.md §2.1: rne, rtz, rtp, rtn, rmm, rto
    constexpr round_mode a = round_mode::rne;
    constexpr round_mode b = round_mode::rtz;
    constexpr round_mode c = round_mode::rtp;
    constexpr round_mode d = round_mode::rtn;
    constexpr round_mode e = round_mode::rmm;
    constexpr round_mode f = round_mode::rto;
    SUBYTE_CHECK(a == round_mode::rne);
    SUBYTE_CHECK(b == round_mode::rtz);
    SUBYTE_CHECK(c == round_mode::rtp);
    SUBYTE_CHECK(d == round_mode::rtn);
    SUBYTE_CHECK(e == round_mode::rmm);
    SUBYTE_CHECK(f == round_mode::rto);
}

SUBYTE_TEST(enum_overflow_mode_underlying_type) {
    // design.md §2.1: enum class overflow_mode : std::uint8_t
    SUBYTE_CHECK((std::is_same_v<std::underlying_type_t<overflow_mode>, std::uint8_t>));
}

SUBYTE_TEST(enum_overflow_mode_enumerators) {
    // design.md §2.1: error, saturate, saturate_nan, wrap, inf
    constexpr overflow_mode a = overflow_mode::error;
    constexpr overflow_mode b = overflow_mode::saturate;
    constexpr overflow_mode c = overflow_mode::saturate_nan;
    constexpr overflow_mode d = overflow_mode::wrap;
    constexpr overflow_mode e = overflow_mode::inf;
    SUBYTE_CHECK(a == overflow_mode::error);
    SUBYTE_CHECK(b == overflow_mode::saturate);
    SUBYTE_CHECK(c == overflow_mode::saturate_nan);
    SUBYTE_CHECK(d == overflow_mode::wrap);
    SUBYTE_CHECK(e == overflow_mode::inf);
}

SUBYTE_TEST(enum_underflow_mode_underlying_type) {
    // design.md §2.1: enum class underflow_mode : std::uint8_t
    SUBYTE_CHECK((std::is_same_v<std::underlying_type_t<underflow_mode>, std::uint8_t>));
}

SUBYTE_TEST(enum_underflow_mode_enumerators) {
    // design.md §2.1: gradual, ftz
    constexpr underflow_mode a = underflow_mode::gradual;
    constexpr underflow_mode b = underflow_mode::ftz;
    SUBYTE_CHECK(a == underflow_mode::gradual);
    SUBYTE_CHECK(b == underflow_mode::ftz);
}

SUBYTE_TEST(enum_tininess_mode_underlying_type) {
    // design.md §2.1: enum class tininess_mode : std::uint8_t
    SUBYTE_CHECK((std::is_same_v<std::underlying_type_t<tininess_mode>, std::uint8_t>));
}

SUBYTE_TEST(enum_tininess_mode_enumerators) {
    // design.md §2.1: after_rounding, before_rounding
    constexpr tininess_mode a = tininess_mode::after_rounding;
    constexpr tininess_mode b = tininess_mode::before_rounding;
    SUBYTE_CHECK(a == tininess_mode::after_rounding);
    SUBYTE_CHECK(b == tininess_mode::before_rounding);
}

SUBYTE_TEST(enum_ftz_sign_underlying_type) {
    // design.md §2.1: enum class ftz_sign : std::uint8_t
    SUBYTE_CHECK((std::is_same_v<std::underlying_type_t<ftz_sign>, std::uint8_t>));
}

SUBYTE_TEST(enum_ftz_sign_enumerators) {
    // design.md §2.1: preserve, positive
    constexpr ftz_sign a = ftz_sign::preserve;
    constexpr ftz_sign b = ftz_sign::positive;
    SUBYTE_CHECK(a == ftz_sign::preserve);
    SUBYTE_CHECK(b == ftz_sign::positive);
}

SUBYTE_TEST(enum_denorm_input_underlying_type) {
    // design.md §2.1: enum class denorm_input : std::uint8_t
    SUBYTE_CHECK((std::is_same_v<std::underlying_type_t<denorm_input>, std::uint8_t>));
}

SUBYTE_TEST(enum_denorm_input_enumerators) {
    // design.md §2.1: ieee, daz
    constexpr denorm_input a = denorm_input::ieee;
    constexpr denorm_input b = denorm_input::daz;
    SUBYTE_CHECK(a == denorm_input::ieee);
    SUBYTE_CHECK(b == denorm_input::daz);
}

SUBYTE_TEST(enum_nan_sign_underlying_type) {
    // design.md §2.1: enum class nan_sign : std::uint8_t
    SUBYTE_CHECK((std::is_same_v<std::underlying_type_t<nan_sign>, std::uint8_t>));
}

SUBYTE_TEST(enum_nan_sign_enumerators) {
    // design.md §2.1: canonical, preserve
    constexpr nan_sign a = nan_sign::canonical;
    constexpr nan_sign b = nan_sign::preserve;
    SUBYTE_CHECK(a == nan_sign::canonical);
    SUBYTE_CHECK(b == nan_sign::preserve);
}

// ============================================================================
// §2.2 fp_config defaults test
// ============================================================================

SUBYTE_TEST(fp_config_auto_bias_value) {
    // design.md §2.2: static constexpr int auto_bias = -1
    static_assert(fp_config::auto_bias == -1, "fp_config::auto_bias must be -1");
    SUBYTE_CHECK_EQ(fp_config::auto_bias, -1);
}

SUBYTE_TEST(fp_config_defaults) {
    // design.md §2.2: verify all 12 defaults individually
    constexpr fp_config cfg{};

    // Format definition (5)
    static_assert(cfg.bias == fp_config::auto_bias, "default bias must be auto_bias");
    static_assert(cfg.has_inf == true, "default has_inf must be true");
    static_assert(cfg.nan == nan_enc::ieee, "default nan must be ieee");
    static_assert(cfg.has_neg_zero == true, "default has_neg_zero must be true");
    static_assert(cfg.has_subnorm == true, "default has_subnorm must be true");

    // Rounding (1)
    static_assert(cfg.round == round_mode::rne, "default round must be rne");

    // Overflow (1)
    static_assert(cfg.overflow == overflow_mode::saturate, "default overflow must be saturate");

    // Underflow & subnormal handling (4)
    static_assert(cfg.underflow == underflow_mode::gradual, "default underflow must be gradual");
    static_assert(cfg.tininess == tininess_mode::after_rounding, "default tininess must be after_rounding");
    static_assert(cfg.ftz_sign_ == ftz_sign::preserve, "default ftz_sign_ must be preserve");
    static_assert(cfg.denorm_in == denorm_input::ieee, "default denorm_in must be ieee");

    // NaN behavior (1)
    static_assert(cfg.nan_sign_ == nan_sign::canonical, "default nan_sign_ must be canonical");

    // Runtime checks to ensure the assertions are not optimized away
    SUBYTE_CHECK_EQ(cfg.bias, fp_config::auto_bias);
    SUBYTE_CHECK_EQ(cfg.has_inf, true);
    SUBYTE_CHECK(cfg.nan == nan_enc::ieee);
    SUBYTE_CHECK_EQ(cfg.has_neg_zero, true);
    SUBYTE_CHECK_EQ(cfg.has_subnorm, true);
    SUBYTE_CHECK(cfg.round == round_mode::rne);
    SUBYTE_CHECK(cfg.overflow == overflow_mode::saturate);
    SUBYTE_CHECK(cfg.underflow == underflow_mode::gradual);
    SUBYTE_CHECK(cfg.tininess == tininess_mode::after_rounding);
    SUBYTE_CHECK(cfg.ftz_sign_ == ftz_sign::preserve);
    SUBYTE_CHECK(cfg.denorm_in == denorm_input::ieee);
    SUBYTE_CHECK(cfg.nan_sign_ == nan_sign::canonical);
}

// ============================================================================
// §2.2 fp_config as structural NTTP test
// ============================================================================

SUBYTE_TEST(fp_config_structural_nttp_bool_field) {
    // Changing has_inf should produce a different type
    using T1 = subyte_t<1, 4, 3, {.has_inf = true}>;
    using T2 = subyte_t<1, 4, 3, {.has_inf = false}>;
    static_assert(!std::is_same_v<T1, T2>, "Different has_inf values must produce different types");
    SUBYTE_CHECK((!std::is_same_v<T1, T2>));
}

SUBYTE_TEST(fp_config_structural_nttp_enum_field) {
    // Changing nan encoding should produce a different type
    using T1 = subyte_t<1, 4, 3, {.nan = nan_enc::ieee}>;
    using T2 = subyte_t<1, 4, 3, {.nan = nan_enc::ocp}>;
    static_assert(!std::is_same_v<T1, T2>, "Different nan values must produce different types");
    SUBYTE_CHECK((!std::is_same_v<T1, T2>));
}

SUBYTE_TEST(fp_config_structural_nttp_int_bias) {
    // Changing bias should produce a different type
    using T1 = subyte_t<1, 4, 3, {.bias = 7}>;
    using T2 = subyte_t<1, 4, 3, {.bias = 8}>;
    static_assert(!std::is_same_v<T1, T2>, "Different bias values must produce different types");
    SUBYTE_CHECK((!std::is_same_v<T1, T2>));
}

SUBYTE_TEST(fp_config_structural_nttp_round_mode) {
    // Changing round mode should produce a different type
    using T1 = subyte_t<1, 5, 2, {.round = round_mode::rne}>;
    using T2 = subyte_t<1, 5, 2, {.round = round_mode::rtz}>;
    static_assert(!std::is_same_v<T1, T2>, "Different round values must produce different types");
    SUBYTE_CHECK((!std::is_same_v<T1, T2>));
}

SUBYTE_TEST(fp_config_structural_nttp_overflow_mode) {
    // Changing overflow mode should produce a different type
    using T1 = subyte_t<1, 4, 3, {.overflow = overflow_mode::saturate}>;
    using T2 = subyte_t<1, 4, 3, {.overflow = overflow_mode::inf}>;
    static_assert(!std::is_same_v<T1, T2>, "Different overflow values must produce different types");
    SUBYTE_CHECK((!std::is_same_v<T1, T2>));
}

SUBYTE_TEST(fp_config_structural_nttp_has_neg_zero) {
    // Changing has_neg_zero should produce a different type
    using T1 = subyte_t<1, 4, 3, {.has_neg_zero = true}>;
    using T2 = subyte_t<1, 4, 3, {.has_neg_zero = false}>;
    static_assert(!std::is_same_v<T1, T2>, "Different has_neg_zero values must produce different types");
    SUBYTE_CHECK((!std::is_same_v<T1, T2>));
}

// ============================================================================
// Designated initializer syntax test
// ============================================================================

SUBYTE_TEST(designated_initializer_syntax) {
    // design.md §2.5: designated initializers work as template arguments
    using T1 = subyte_t<1, 4, 3, {.has_inf = false}>;
    using T2 = subyte_t<1, 4, 3, {
        .bias = 8,
        .has_inf = false,
        .nan = nan_enc::fnuz,
        .has_neg_zero = false
    }>;

    // Verify the configs are correctly captured
    static_assert(T1::config.has_inf == false, "Designated init .has_inf must work");
    static_assert(T2::config.bias == 8, "Designated init .bias must work");
    static_assert(T2::config.has_inf == false, "Designated init .has_inf must work");
    static_assert(T2::config.nan == nan_enc::fnuz, "Designated init .nan must work");
    static_assert(T2::config.has_neg_zero == false, "Designated init .has_neg_zero must work");

    SUBYTE_CHECK_EQ(T1::config.has_inf, false);
    SUBYTE_CHECK_EQ(T2::config.bias, 8);
    SUBYTE_CHECK_EQ(T2::config.has_inf, false);
    SUBYTE_CHECK(T2::config.nan == nan_enc::fnuz);
    SUBYTE_CHECK_EQ(T2::config.has_neg_zero, false);
}

// ============================================================================
// §6 Predefined type configs test
// ============================================================================

SUBYTE_TEST(predefined_fp8_e5m2) {
    // design.md §6: E5M2: IEEE 754 conventions (Inf + NaN), bias=15
    // using fp8_e5m2 = subyte_t<1, 5, 2>;
    using T = fp8_e5m2;
    constexpr auto cfg = traits<T>::config;

    // All defaults from §2.2 (no overrides in the alias)
    static_assert(cfg.bias == fp_config::auto_bias, "fp8_e5m2 bias must be auto_bias");
    static_assert(cfg.has_inf == true, "fp8_e5m2 has_inf must be true");
    static_assert(cfg.nan == nan_enc::ieee, "fp8_e5m2 nan must be ieee");
    static_assert(cfg.has_neg_zero == true, "fp8_e5m2 has_neg_zero must be true");
    static_assert(cfg.has_subnorm == true, "fp8_e5m2 has_subnorm must be true");
    static_assert(cfg.round == round_mode::rne, "fp8_e5m2 round must be rne");
    static_assert(cfg.overflow == overflow_mode::saturate, "fp8_e5m2 overflow must be saturate");
    static_assert(cfg.underflow == underflow_mode::gradual, "fp8_e5m2 underflow must be gradual");
    static_assert(cfg.tininess == tininess_mode::after_rounding, "fp8_e5m2 tininess must be after_rounding");
    static_assert(cfg.ftz_sign_ == ftz_sign::preserve, "fp8_e5m2 ftz_sign_ must be preserve");
    static_assert(cfg.denorm_in == denorm_input::ieee, "fp8_e5m2 denorm_in must be ieee");
    static_assert(cfg.nan_sign_ == nan_sign::canonical, "fp8_e5m2 nan_sign_ must be canonical");

    // Verify computed bias is 15 (from E=5: (1 << 4) - 1 = 15)
    static_assert(traits<T>::bias == 15, "fp8_e5m2 effective bias must be 15");

    SUBYTE_CHECK_EQ(traits<T>::bias, 15);
}

SUBYTE_TEST(predefined_fp8_e4m3) {
    // design.md §6: E4M3: no Inf, NaN=S.1111.111 only (ocp), bias=7
    // using fp8_e4m3 = subyte_t<1, 4, 3, {.has_inf = false, .nan = nan_enc::ocp}>;
    using T = fp8_e4m3;
    constexpr auto cfg = traits<T>::config;

    static_assert(cfg.bias == fp_config::auto_bias, "fp8_e4m3 bias must be auto_bias");
    static_assert(cfg.has_inf == false, "fp8_e4m3 has_inf must be false");
    static_assert(cfg.nan == nan_enc::ocp, "fp8_e4m3 nan must be ocp");
    static_assert(cfg.has_neg_zero == true, "fp8_e4m3 has_neg_zero must be true (default)");
    static_assert(cfg.has_subnorm == true, "fp8_e4m3 has_subnorm must be true (default)");
    static_assert(cfg.round == round_mode::rne, "fp8_e4m3 round must be rne (default)");
    static_assert(cfg.overflow == overflow_mode::saturate, "fp8_e4m3 overflow must be saturate (default)");

    // Verify computed bias is 7 (from E=4: (1 << 3) - 1 = 7)
    static_assert(traits<T>::bias == 7, "fp8_e4m3 effective bias must be 7");

    SUBYTE_CHECK_EQ(traits<T>::bias, 7);
    SUBYTE_CHECK_EQ(cfg.has_inf, false);
    SUBYTE_CHECK(cfg.nan == nan_enc::ocp);
}

SUBYTE_TEST(predefined_fp8_e4m3fnuz) {
    // design.md §6: bias=8, has_inf=false, nan=fnuz, has_neg_zero=false
    using T = fp8_e4m3fnuz;
    constexpr auto cfg = traits<T>::config;

    static_assert(cfg.bias == 8, "fp8_e4m3fnuz bias must be 8");
    static_assert(cfg.has_inf == false, "fp8_e4m3fnuz has_inf must be false");
    static_assert(cfg.nan == nan_enc::fnuz, "fp8_e4m3fnuz nan must be fnuz");
    static_assert(cfg.has_neg_zero == false, "fp8_e4m3fnuz has_neg_zero must be false");
    static_assert(cfg.has_subnorm == true, "fp8_e4m3fnuz has_subnorm must be true (default)");

    SUBYTE_CHECK_EQ(traits<T>::bias, 8);
    SUBYTE_CHECK_EQ(cfg.has_inf, false);
    SUBYTE_CHECK(cfg.nan == nan_enc::fnuz);
    SUBYTE_CHECK_EQ(cfg.has_neg_zero, false);
}

SUBYTE_TEST(predefined_fp8_e5m2fnuz) {
    // design.md §6: bias=16, has_inf=false, nan=fnuz, has_neg_zero=false
    using T = fp8_e5m2fnuz;
    constexpr auto cfg = traits<T>::config;

    static_assert(cfg.bias == 16, "fp8_e5m2fnuz bias must be 16");
    static_assert(cfg.has_inf == false, "fp8_e5m2fnuz has_inf must be false");
    static_assert(cfg.nan == nan_enc::fnuz, "fp8_e5m2fnuz nan must be fnuz");
    static_assert(cfg.has_neg_zero == false, "fp8_e5m2fnuz has_neg_zero must be false");

    SUBYTE_CHECK_EQ(traits<T>::bias, 16);
    SUBYTE_CHECK_EQ(cfg.has_inf, false);
    SUBYTE_CHECK(cfg.nan == nan_enc::fnuz);
    SUBYTE_CHECK_EQ(cfg.has_neg_zero, false);
}

SUBYTE_TEST(predefined_mx_e5m2_and_mx_e4m3) {
    // design.md §6: MX FP8 identical to OFP8
    // using mx_e5m2 = fp8_e5m2;
    // using mx_e4m3 = fp8_e4m3;
    static_assert(std::is_same_v<mx_e5m2, fp8_e5m2>, "mx_e5m2 must be identical to fp8_e5m2");
    static_assert(std::is_same_v<mx_e4m3, fp8_e4m3>, "mx_e4m3 must be identical to fp8_e4m3");

    SUBYTE_CHECK((std::is_same_v<mx_e5m2, fp8_e5m2>));
    SUBYTE_CHECK((std::is_same_v<mx_e4m3, fp8_e4m3>));
}

SUBYTE_TEST(predefined_mx_e3m2) {
    // design.md §6: MX FP6 E3M2: bias=3, no Inf, no NaN
    using T = mx_e3m2;
    constexpr auto cfg = traits<T>::config;

    static_assert(cfg.has_inf == false, "mx_e3m2 has_inf must be false");
    static_assert(cfg.nan == nan_enc::none, "mx_e3m2 nan must be none");
    static_assert(cfg.has_neg_zero == true, "mx_e3m2 has_neg_zero must be true (default)");
    static_assert(cfg.has_subnorm == true, "mx_e3m2 has_subnorm must be true (default)");

    // Verify computed bias is 3 (from E=3: (1 << 2) - 1 = 3)
    static_assert(traits<T>::bias == 3, "mx_e3m2 effective bias must be 3");

    SUBYTE_CHECK_EQ(traits<T>::bias, 3);
    SUBYTE_CHECK_EQ(cfg.has_inf, false);
    SUBYTE_CHECK(cfg.nan == nan_enc::none);
}

SUBYTE_TEST(predefined_mx_e2m3) {
    // design.md §6: MX FP6 E2M3: bias=1, no Inf, no NaN
    using T = mx_e2m3;
    constexpr auto cfg = traits<T>::config;

    static_assert(cfg.has_inf == false, "mx_e2m3 has_inf must be false");
    static_assert(cfg.nan == nan_enc::none, "mx_e2m3 nan must be none");

    // Verify computed bias is 1 (from E=2: (1 << 1) - 1 = 1)
    static_assert(traits<T>::bias == 1, "mx_e2m3 effective bias must be 1");

    SUBYTE_CHECK_EQ(traits<T>::bias, 1);
    SUBYTE_CHECK_EQ(cfg.has_inf, false);
    SUBYTE_CHECK(cfg.nan == nan_enc::none);
}

SUBYTE_TEST(predefined_mx_e2m1) {
    // design.md §6: MX FP4 E2M1: bias=1, no Inf, no NaN
    using T = mx_e2m1;
    constexpr auto cfg = traits<T>::config;

    static_assert(cfg.has_inf == false, "mx_e2m1 has_inf must be false");
    static_assert(cfg.nan == nan_enc::none, "mx_e2m1 nan must be none");

    // Verify computed bias is 1 (from E=2: (1 << 1) - 1 = 1)
    static_assert(traits<T>::bias == 1, "mx_e2m1 effective bias must be 1");

    SUBYTE_CHECK_EQ(traits<T>::bias, 1);
    SUBYTE_CHECK_EQ(cfg.has_inf, false);
    SUBYTE_CHECK(cfg.nan == nan_enc::none);
}

SUBYTE_TEST(predefined_mx_int8) {
    // design.md §6: MX INT8: S=1, E=0, M=7
    // has_inf=false, nan=none, has_neg_zero=false, has_subnorm=false
    using T = mx_int8;
    constexpr auto cfg = traits<T>::config;

    static_assert(traits<T>::sign_bits == 1, "mx_int8 S must be 1");
    static_assert(traits<T>::exponent_bits == 0, "mx_int8 E must be 0");
    static_assert(traits<T>::mantissa_bits == 7, "mx_int8 M must be 7");
    static_assert(cfg.has_inf == false, "mx_int8 has_inf must be false");
    static_assert(cfg.nan == nan_enc::none, "mx_int8 nan must be none");
    static_assert(cfg.has_neg_zero == false, "mx_int8 has_neg_zero must be false");
    static_assert(cfg.has_subnorm == false, "mx_int8 has_subnorm must be false");

    SUBYTE_CHECK_EQ(cfg.has_inf, false);
    SUBYTE_CHECK(cfg.nan == nan_enc::none);
    SUBYTE_CHECK_EQ(cfg.has_neg_zero, false);
    SUBYTE_CHECK_EQ(cfg.has_subnorm, false);
}

SUBYTE_TEST(predefined_e8m0) {
    // design.md §6: OCP E8M0: S=0, E=8, M=0
    // bias=127, has_inf=false, nan=ocp, has_neg_zero=false, has_subnorm=false
    using T = e8m0;
    constexpr auto cfg = traits<T>::config;

    static_assert(traits<T>::sign_bits == 0, "e8m0 S must be 0");
    static_assert(traits<T>::exponent_bits == 8, "e8m0 E must be 8");
    static_assert(traits<T>::mantissa_bits == 0, "e8m0 M must be 0");
    static_assert(cfg.bias == 127, "e8m0 bias must be 127");
    static_assert(cfg.has_inf == false, "e8m0 has_inf must be false");
    static_assert(cfg.nan == nan_enc::ocp, "e8m0 nan must be ocp");
    static_assert(cfg.has_neg_zero == false, "e8m0 has_neg_zero must be false");
    static_assert(cfg.has_subnorm == false, "e8m0 has_subnorm must be false");

    SUBYTE_CHECK_EQ(traits<T>::bias, 127);
    SUBYTE_CHECK_EQ(cfg.has_inf, false);
    SUBYTE_CHECK(cfg.nan == nan_enc::ocp);
    SUBYTE_CHECK_EQ(cfg.has_neg_zero, false);
    SUBYTE_CHECK_EQ(cfg.has_subnorm, false);
}

SUBYTE_TEST(predefined_uint8) {
    // design.md §6: S=0, E=0, M=8
    // has_inf=false, nan=none, has_neg_zero=false, has_subnorm=false
    using T = uint8;
    constexpr auto cfg = traits<T>::config;

    static_assert(traits<T>::sign_bits == 0, "uint8 S must be 0");
    static_assert(traits<T>::exponent_bits == 0, "uint8 E must be 0");
    static_assert(traits<T>::mantissa_bits == 8, "uint8 M must be 8");
    static_assert(cfg.has_inf == false, "uint8 has_inf must be false");
    static_assert(cfg.nan == nan_enc::none, "uint8 nan must be none");
    static_assert(cfg.has_neg_zero == false, "uint8 has_neg_zero must be false");
    static_assert(cfg.has_subnorm == false, "uint8 has_subnorm must be false");

    SUBYTE_CHECK_EQ(cfg.has_inf, false);
    SUBYTE_CHECK(cfg.nan == nan_enc::none);
    SUBYTE_CHECK_EQ(cfg.has_neg_zero, false);
    SUBYTE_CHECK_EQ(cfg.has_subnorm, false);
}

SUBYTE_TEST(predefined_int8) {
    // design.md §6: S=1, E=0, M=7
    // has_inf=false, nan=none, has_neg_zero=false, has_subnorm=false
    using T = int8;
    constexpr auto cfg = traits<T>::config;

    static_assert(traits<T>::sign_bits == 1, "int8 S must be 1");
    static_assert(traits<T>::exponent_bits == 0, "int8 E must be 0");
    static_assert(traits<T>::mantissa_bits == 7, "int8 M must be 7");
    static_assert(cfg.has_inf == false, "int8 has_inf must be false");
    static_assert(cfg.nan == nan_enc::none, "int8 nan must be none");
    static_assert(cfg.has_neg_zero == false, "int8 has_neg_zero must be false");
    static_assert(cfg.has_subnorm == false, "int8 has_subnorm must be false");

    SUBYTE_CHECK_EQ(cfg.has_inf, false);
    SUBYTE_CHECK(cfg.nan == nan_enc::none);
    SUBYTE_CHECK_EQ(cfg.has_neg_zero, false);
    SUBYTE_CHECK_EQ(cfg.has_subnorm, false);
}

SUBYTE_TEST(predefined_uint4) {
    // design.md §6: S=0, E=0, M=4
    // has_inf=false, nan=none, has_neg_zero=false, has_subnorm=false
    using T = uint4;
    constexpr auto cfg = traits<T>::config;

    static_assert(traits<T>::sign_bits == 0, "uint4 S must be 0");
    static_assert(traits<T>::exponent_bits == 0, "uint4 E must be 0");
    static_assert(traits<T>::mantissa_bits == 4, "uint4 M must be 4");
    static_assert(cfg.has_inf == false, "uint4 has_inf must be false");
    static_assert(cfg.nan == nan_enc::none, "uint4 nan must be none");
    static_assert(cfg.has_neg_zero == false, "uint4 has_neg_zero must be false");
    static_assert(cfg.has_subnorm == false, "uint4 has_subnorm must be false");

    SUBYTE_CHECK_EQ(cfg.has_inf, false);
    SUBYTE_CHECK(cfg.nan == nan_enc::none);
}

SUBYTE_TEST(predefined_int4) {
    // design.md §6: S=1, E=0, M=3
    // has_inf=false, nan=none, has_neg_zero=false, has_subnorm=false
    using T = int4;
    constexpr auto cfg = traits<T>::config;

    static_assert(traits<T>::sign_bits == 1, "int4 S must be 1");
    static_assert(traits<T>::exponent_bits == 0, "int4 E must be 0");
    static_assert(traits<T>::mantissa_bits == 3, "int4 M must be 3");
    static_assert(cfg.has_inf == false, "int4 has_inf must be false");
    static_assert(cfg.nan == nan_enc::none, "int4 nan must be none");
    static_assert(cfg.has_neg_zero == false, "int4 has_neg_zero must be false");
    static_assert(cfg.has_subnorm == false, "int4 has_subnorm must be false");

    SUBYTE_CHECK_EQ(cfg.has_inf, false);
    SUBYTE_CHECK(cfg.nan == nan_enc::none);
}

SUBYTE_TEST(predefined_uint2) {
    // design.md §6: S=0, E=0, M=2
    // has_inf=false, nan=none, has_neg_zero=false, has_subnorm=false
    using T = uint2;
    constexpr auto cfg = traits<T>::config;

    static_assert(traits<T>::sign_bits == 0, "uint2 S must be 0");
    static_assert(traits<T>::exponent_bits == 0, "uint2 E must be 0");
    static_assert(traits<T>::mantissa_bits == 2, "uint2 M must be 2");
    static_assert(cfg.has_inf == false, "uint2 has_inf must be false");
    static_assert(cfg.nan == nan_enc::none, "uint2 nan must be none");
    static_assert(cfg.has_neg_zero == false, "uint2 has_neg_zero must be false");
    static_assert(cfg.has_subnorm == false, "uint2 has_subnorm must be false");

    SUBYTE_CHECK_EQ(cfg.has_inf, false);
    SUBYTE_CHECK(cfg.nan == nan_enc::none);
}

SUBYTE_TEST_MAIN("config")
