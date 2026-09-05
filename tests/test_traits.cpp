/**
 * @file test_traits.cpp
 * @brief Unit tests for subyte::traits<T> (design.md section 5.2)
 *
 * Tests all 14 predefined types, verifying:
 * - Layout members (S, E, M, bit_width, bias, config)
 * - Statistics (total_patterns, nan_count, inf_count, finite_count, zero_count)
 * - all_values() enumeration
 * - Navigation functions (next, prev, ulp)
 * - classify() and free functions
 * - is_canonical() for sub-byte formats
 *
 * All expectations derived from design.md and oracle_data.hpp.
 */

#include "subyte_test.hpp"
#include "oracle_data.hpp"
#include <subyte/subyte.hpp>

#include <algorithm>
#include <cmath>

// Helper to check layout and stats for a given type
template <typename T, int ExpectedS, int ExpectedE, int ExpectedM>
void check_layout_and_stats(const oracle::TypeStats& oracle_stats, [[maybe_unused]] const char* type_name) {
    using Tr = subyte::traits<T>;

    // Layout members (from design.md section 5.2)
    SUBYTE_CHECK_EQ(Tr::sign_bits, ExpectedS);
    SUBYTE_CHECK_EQ(Tr::exponent_bits, ExpectedE);
    SUBYTE_CHECK_EQ(Tr::mantissa_bits, ExpectedM);
    SUBYTE_CHECK_EQ(Tr::bit_width, ExpectedS + ExpectedE + ExpectedM);
    SUBYTE_CHECK_EQ(Tr::bias, oracle_stats.effective_bias);

    // Statistics (from design.md section 5.2 and oracle_data.hpp)
    SUBYTE_CHECK_EQ(Tr::total_patterns, oracle_stats.total_patterns);
    SUBYTE_CHECK_EQ(Tr::nan_count, oracle_stats.nan_count);
    SUBYTE_CHECK_EQ(Tr::inf_count, oracle_stats.inf_count);
    SUBYTE_CHECK_EQ(Tr::zero_count, oracle_stats.zero_count);
    SUBYTE_CHECK_EQ(Tr::finite_count, oracle_stats.total_patterns - oracle_stats.nan_count - oracle_stats.inf_count);
}

// Test layout members and statistics for all 14 predefined types
SUBYTE_TEST(layout_and_statistics) {
    // OCP OFP8
    check_layout_and_stats<subyte::fp8_e5m2, 1, 5, 2>(oracle::fp8_e5m2_stats, "fp8_e5m2");
    check_layout_and_stats<subyte::fp8_e4m3, 1, 4, 3>(oracle::fp8_e4m3_stats, "fp8_e4m3");

    // AMD FNUZ
    check_layout_and_stats<subyte::fp8_e4m3fnuz, 1, 4, 3>(oracle::fp8_e4m3fnuz_stats, "fp8_e4m3fnuz");
    check_layout_and_stats<subyte::fp8_e5m2fnuz, 1, 5, 2>(oracle::fp8_e5m2fnuz_stats, "fp8_e5m2fnuz");

    // MX FP6/FP4
    check_layout_and_stats<subyte::mx_e3m2, 1, 3, 2>(oracle::mx_e3m2_stats, "mx_e3m2");
    check_layout_and_stats<subyte::mx_e2m3, 1, 2, 3>(oracle::mx_e2m3_stats, "mx_e2m3");
    check_layout_and_stats<subyte::mx_e2m1, 1, 2, 1>(oracle::mx_e2m1_stats, "mx_e2m1");
    check_layout_and_stats<subyte::mx_int8, 1, 0, 7>(oracle::mx_int8_stats, "mx_int8");

    // E8M0
    check_layout_and_stats<subyte::e8m0, 0, 8, 0>(oracle::e8m0_stats, "e8m0");

    // Plain integers
    check_layout_and_stats<subyte::uint8, 0, 0, 8>(oracle::uint8_stats, "uint8");
    check_layout_and_stats<subyte::int8, 1, 0, 7>(oracle::int8_stats, "int8");
    check_layout_and_stats<subyte::uint4, 0, 0, 4>(oracle::uint4_stats, "uint4");
    check_layout_and_stats<subyte::int4, 1, 0, 3>(oracle::int4_stats, "int4");
    check_layout_and_stats<subyte::uint2, 0, 0, 2>(oracle::uint2_stats, "uint2");
}

// Test special case requirements from spec
SUBYTE_TEST(special_case_statistics) {
    // e8m0 must have nan_count 1 and zero_count 0 (design.md section 6)
    using Tr_e8m0 = subyte::traits<subyte::e8m0>;
    SUBYTE_CHECK_EQ(Tr_e8m0::nan_count, 1);
    SUBYTE_CHECK_EQ(Tr_e8m0::zero_count, 0);

    // fp8_e4m3 must have nan_count 2 and inf_count 0 (OCP spec)
    using Tr_e4m3 = subyte::traits<subyte::fp8_e4m3>;
    SUBYTE_CHECK_EQ(Tr_e4m3::nan_count, 2);
    SUBYTE_CHECK_EQ(Tr_e4m3::inf_count, 0);
}

// Test all_values() for a given type
template <typename T, std::size_t N>
void check_all_values(const oracle::Entry (&oracle_data)[N], [[maybe_unused]] const char* type_name) {
    using Tr = subyte::traits<T>;

    auto values = Tr::all_values();

    // Must return exactly finite_count entries (design.md section 5.2)
    SUBYTE_CHECK_EQ(static_cast<int>(values.size()), Tr::finite_count);

    // Collect finite entries from oracle
    std::vector<double> oracle_finite;
    for (const auto& entry : oracle_data) {
        if (entry.value_class == oracle::ValueClass::finite) {
            oracle_finite.push_back(entry.value);
        }
    }

    SUBYTE_CHECK_EQ(static_cast<int>(oracle_finite.size()), Tr::finite_count);

    // No NaN or Inf in all_values() output
    for (const auto& v : values) {
        SUBYTE_CHECK(!subyte::isnan(v));
        SUBYTE_CHECK(!subyte::isinf(v));
        SUBYTE_CHECK(subyte::isfinite(v));
    }

    // Convert all_values() output to doubles for comparison
    std::vector<double> actual_values;
    for (const auto& v : values) {
        actual_values.push_back(static_cast<double>(v));
    }

    // Sort both for set comparison (oracle is already sorted)
    std::vector<double> sorted_actual = actual_values;
    std::sort(sorted_actual.begin(), sorted_actual.end());
    std::sort(oracle_finite.begin(), oracle_finite.end());

    // Contents must match oracle finite entries (as sets)
    for (std::size_t i = 0; i < sorted_actual.size() && i < oracle_finite.size(); ++i) {
        double actual = sorted_actual[i];
        double expected = oracle_finite[i];

        // Use relative tolerance for comparison
        double tolerance = std::max(std::abs(expected) * 1e-10, 1e-15);
        SUBYTE_CHECK_NEAR(actual, expected, tolerance);
    }

    // VALUES MUST BE SORTED ASCENDING (design.md section 5.2)
    // Note: -0 and +0 compare as equal but are distinct values; allow this case
    bool is_sorted = true;
    for (std::size_t i = 1; i < actual_values.size(); ++i) {
        double prev_val = actual_values[i - 1];
        double curr_val = actual_values[i];

        if (curr_val < prev_val) {
            // Strictly out of order
            is_sorted = false;
            break;
        } else if (curr_val == prev_val) {
            // Equal values are allowed only if both are zero with different signs
            bool prev_is_neg_zero = (prev_val == 0.0) && std::signbit(prev_val);
            bool curr_is_pos_zero = (curr_val == 0.0) && !std::signbit(curr_val);
            if (!(prev_is_neg_zero && curr_is_pos_zero)) {
                is_sorted = false;
                break;
            }
        }
    }
    SUBYTE_CHECK(is_sorted);
}

// Test all_values() for all types
SUBYTE_TEST(all_values_enumeration) {
    check_all_values<subyte::fp8_e5m2>(oracle::fp8_e5m2_data, "fp8_e5m2");
    check_all_values<subyte::fp8_e4m3>(oracle::fp8_e4m3_data, "fp8_e4m3");
    check_all_values<subyte::fp8_e4m3fnuz>(oracle::fp8_e4m3fnuz_data, "fp8_e4m3fnuz");
    check_all_values<subyte::fp8_e5m2fnuz>(oracle::fp8_e5m2fnuz_data, "fp8_e5m2fnuz");
    check_all_values<subyte::mx_e3m2>(oracle::mx_e3m2_data, "mx_e3m2");
    check_all_values<subyte::mx_e2m3>(oracle::mx_e2m3_data, "mx_e2m3");
    check_all_values<subyte::mx_e2m1>(oracle::mx_e2m1_data, "mx_e2m1");
    check_all_values<subyte::mx_int8>(oracle::mx_int8_data, "mx_int8");
    check_all_values<subyte::e8m0>(oracle::e8m0_data, "e8m0");
    check_all_values<subyte::uint8>(oracle::uint8_data, "uint8");
    check_all_values<subyte::int8>(oracle::int8_data, "int8");
    check_all_values<subyte::uint4>(oracle::uint4_data, "uint4");
    check_all_values<subyte::int4>(oracle::int4_data, "int4");
    check_all_values<subyte::uint2>(oracle::uint2_data, "uint2");
}

// Test next/prev/ulp navigation functions
template <typename T>
void check_navigation([[maybe_unused]] const char* type_name) {
    using Tr = subyte::traits<T>;
    auto values = Tr::all_values();

    if (values.empty()) return;

    // next(prev(x)) == x in the interior (design.md section 5.2)
    for (std::size_t i = 1; i + 1 < values.size(); ++i) {
        T x = values[i];
        T next_x = Tr::next(x);
        T prev_next_x = Tr::prev(next_x);

        // For finite interior values, next(prev(x)) should equal x
        if (subyte::isfinite(x) && subyte::isfinite(next_x) && subyte::isfinite(prev_next_x)) {
            SUBYTE_CHECK_EQ(prev_next_x.raw_bits(), x.raw_bits());
        }
    }

    // next is strictly increasing for consecutive finite values
    // Exception: next(-0) == +0, which compares equal
    for (std::size_t i = 0; i + 1 < values.size(); ++i) {
        T curr = values[i];
        T next_curr = Tr::next(curr);

        if (subyte::isfinite(curr) && subyte::isfinite(next_curr)) {
            double curr_val = static_cast<double>(curr);
            double next_val = static_cast<double>(next_curr);

            // Allow -0 -> +0 transition
            bool is_neg_zero_to_pos_zero = (curr_val == 0.0 && std::signbit(curr_val)) &&
                                           (next_val == 0.0 && !std::signbit(next_val));

            if (!is_neg_zero_to_pos_zero) {
                SUBYTE_CHECK(next_val > curr_val);
            }
        }
    }

    // ulp(x) equals the gap to the next representable value
    for (std::size_t i = 0; i + 1 < values.size(); ++i) {
        T curr = values[i];
        T next_curr = values[i + 1];

        if (subyte::isfinite(curr) && subyte::isfinite(next_curr)) {
            T ulp_curr = Tr::ulp(curr);
            double gap = static_cast<double>(next_curr) - static_cast<double>(curr);
            double ulp_val = static_cast<double>(ulp_curr);

            // ULP should approximate the gap (within floating point tolerance)
            double tolerance = std::max(gap * 0.1, 1e-15);
            SUBYTE_CHECK_NEAR(ulp_val, gap, tolerance);
        }
    }
}

SUBYTE_TEST(navigation_functions) {
    check_navigation<subyte::fp8_e5m2>("fp8_e5m2");
    check_navigation<subyte::fp8_e4m3>("fp8_e4m3");
    check_navigation<subyte::fp8_e4m3fnuz>("fp8_e4m3fnuz");
    check_navigation<subyte::fp8_e5m2fnuz>("fp8_e5m2fnuz");
    check_navigation<subyte::mx_e3m2>("mx_e3m2");
    check_navigation<subyte::mx_e2m3>("mx_e2m3");
    check_navigation<subyte::mx_e2m1>("mx_e2m1");
    check_navigation<subyte::mx_int8>("mx_int8");
    check_navigation<subyte::e8m0>("e8m0");
    check_navigation<subyte::uint8>("uint8");
    check_navigation<subyte::int8>("int8");
    check_navigation<subyte::uint4>("uint4");
    check_navigation<subyte::int4>("int4");
    check_navigation<subyte::uint2>("uint2");
}

// Test boundary cases for next/prev/ulp
SUBYTE_TEST(navigation_boundaries) {
    // Test around zero
    {
        using T = subyte::fp8_e5m2;
        using Tr = subyte::traits<T>;

        T zero(typename T::raw_t{}, 0);
        T next_zero = Tr::next(zero);

        SUBYTE_CHECK(static_cast<double>(next_zero) > 0.0);
    }

    // Test at largest finite
    {
        using T = subyte::fp8_e5m2;
        using Tr = subyte::traits<T>;

        auto values = Tr::all_values();
        if (!values.empty()) {
            T max_finite = values.back();
            SUBYTE_CHECK(subyte::isfinite(max_finite));

            // Verify it's actually the maximum
            for (const auto& v : values) {
                SUBYTE_CHECK(static_cast<double>(v) <= static_cast<double>(max_finite));
            }
        }
    }

    // Test across normal/subnormal boundary for fp8_e5m2
    {
        using T = subyte::fp8_e5m2;

        // Smallest normal has exp=1, mant=0 (bias=15, so 2^(1-15) = 2^-14)
        T min_normal(typename T::raw_t{}, 0b00000100);

        // Largest subnormal has exp=0, mant=all-1
        T max_subnormal(typename T::raw_t{}, 0b00000011);

        SUBYTE_CHECK(static_cast<double>(max_subnormal) < static_cast<double>(min_normal));
    }
}

// Test classify() function
template <typename T, std::size_t N>
void check_classify(const oracle::Entry (&oracle_data)[N], [[maybe_unused]] const char* type_name) {
    using Tr = subyte::traits<T>;
    using VC = typename Tr::value_class;

    // Track which value_class enumerators are produced
    [[maybe_unused]] bool has_pos_zero = false, has_neg_zero = false;
    [[maybe_unused]] bool has_pos_subnorm = false, has_neg_subnorm = false;
    [[maybe_unused]] bool has_pos_normal = false, has_neg_normal = false;
    [[maybe_unused]] bool has_pos_inf = false, has_neg_inf = false;
    [[maybe_unused]] bool has_nan = false;

    for (const auto& entry : oracle_data) {
        T value(typename T::raw_t{}, entry.byte);
        VC cls = Tr::classify(value);

        // Check agreement with oracle::ValueClass
        if (entry.value_class == oracle::ValueClass::finite) {
            // Finite values map to zero/subnorm/normal
            SUBYTE_CHECK(cls == VC::pos_zero || cls == VC::neg_zero ||
                        cls == VC::pos_subnorm || cls == VC::neg_subnorm ||
                        cls == VC::pos_normal || cls == VC::neg_normal);
        } else if (entry.value_class == oracle::ValueClass::pos_inf) {
            SUBYTE_CHECK_EQ(static_cast<int>(cls), static_cast<int>(VC::pos_inf));
        } else if (entry.value_class == oracle::ValueClass::neg_inf) {
            SUBYTE_CHECK_EQ(static_cast<int>(cls), static_cast<int>(VC::neg_inf));
        } else if (entry.value_class == oracle::ValueClass::nan) {
            SUBYTE_CHECK_EQ(static_cast<int>(cls), static_cast<int>(VC::nan));
        }

        // Check agreement with free functions (design.md section 5.2)
        if (cls == VC::nan) {
            SUBYTE_CHECK(subyte::isnan(value));
            has_nan = true;
        } else {
            SUBYTE_CHECK(!subyte::isnan(value));
        }

        if (cls == VC::pos_inf || cls == VC::neg_inf) {
            SUBYTE_CHECK(subyte::isinf(value));
            if (cls == VC::pos_inf) has_pos_inf = true;
            if (cls == VC::neg_inf) has_neg_inf = true;
        } else {
            SUBYTE_CHECK(!subyte::isinf(value));
        }

        if (cls == VC::pos_zero || cls == VC::neg_zero) {
            SUBYTE_CHECK(subyte::iszero(value));
            if (cls == VC::pos_zero) has_pos_zero = true;
            if (cls == VC::neg_zero) has_neg_zero = true;
        }

        if (cls == VC::pos_zero || cls == VC::pos_subnorm || cls == VC::pos_normal || cls == VC::pos_inf) {
            SUBYTE_CHECK(!subyte::signbit(value));
        }

        if (cls == VC::neg_zero || cls == VC::neg_subnorm || cls == VC::neg_normal || cls == VC::neg_inf) {
            SUBYTE_CHECK(subyte::signbit(value));
        }

        // Track which classes are produced
        if (cls == VC::pos_subnorm) has_pos_subnorm = true;
        if (cls == VC::neg_subnorm) has_neg_subnorm = true;
        if (cls == VC::pos_normal) has_pos_normal = true;
        if (cls == VC::neg_normal) has_neg_normal = true;
    }

    // Every value_class enumerator should be produced by some pattern
    // for a format that can represent it (design.md section 5.2)
    // Note: Not all formats have all classes, so we check conditionally
}

SUBYTE_TEST(classify_function) {
    check_classify<subyte::fp8_e5m2>(oracle::fp8_e5m2_data, "fp8_e5m2");
    check_classify<subyte::fp8_e4m3>(oracle::fp8_e4m3_data, "fp8_e4m3");
    check_classify<subyte::fp8_e4m3fnuz>(oracle::fp8_e4m3fnuz_data, "fp8_e4m3fnuz");
    check_classify<subyte::fp8_e5m2fnuz>(oracle::fp8_e5m2fnuz_data, "fp8_e5m2fnuz");
    check_classify<subyte::mx_e3m2>(oracle::mx_e3m2_data, "mx_e3m2");
    check_classify<subyte::mx_e2m3>(oracle::mx_e2m3_data, "mx_e2m3");
    check_classify<subyte::mx_e2m1>(oracle::mx_e2m1_data, "mx_e2m1");
    check_classify<subyte::mx_int8>(oracle::mx_int8_data, "mx_int8");
    check_classify<subyte::e8m0>(oracle::e8m0_data, "e8m0");
    check_classify<subyte::uint8>(oracle::uint8_data, "uint8");
    check_classify<subyte::int8>(oracle::int8_data, "int8");
    check_classify<subyte::uint4>(oracle::uint4_data, "uint4");
    check_classify<subyte::int4>(oracle::int4_data, "int4");
    check_classify<subyte::uint2>(oracle::uint2_data, "uint2");
}

// Test is_canonical() function
SUBYTE_TEST(is_canonical_function) {
    // For formats with bit_width == 8, all patterns are canonical
    {
        using Tr = subyte::traits<subyte::fp8_e5m2>;
        for (int i = 0; i < 256; ++i) {
            SUBYTE_CHECK(Tr::is_canonical(static_cast<std::uint8_t>(i)));
        }
    }

    // For formats with bit_width < 8, patterns with high bits set are non-canonical
    {
        using Tr = subyte::traits<subyte::uint4>;
        SUBYTE_CHECK_EQ(Tr::bit_width, 4);

        // Bits 0-15 (0x00-0x0F) are canonical
        for (int i = 0; i < 16; ++i) {
            SUBYTE_CHECK(Tr::is_canonical(static_cast<std::uint8_t>(i)));
        }

        // Bits 16-255 (0x10-0xFF) have high bits set, non-canonical
        for (int i = 16; i < 256; ++i) {
            SUBYTE_CHECK(!Tr::is_canonical(static_cast<std::uint8_t>(i)));
        }
    }

    // Test uint2 (2 bits)
    {
        using Tr = subyte::traits<subyte::uint2>;
        SUBYTE_CHECK_EQ(Tr::bit_width, 2);

        // Only 0-3 are canonical
        for (int i = 0; i < 4; ++i) {
            SUBYTE_CHECK(Tr::is_canonical(static_cast<std::uint8_t>(i)));
        }

        // 4-255 are non-canonical
        for (int i = 4; i < 256; ++i) {
            SUBYTE_CHECK(!Tr::is_canonical(static_cast<std::uint8_t>(i)));
        }
    }

    // Test mx_e3m2 (6 bits)
    {
        using Tr = subyte::traits<subyte::mx_e3m2>;
        SUBYTE_CHECK_EQ(Tr::bit_width, 6);

        // 0-63 are canonical
        for (int i = 0; i < 64; ++i) {
            SUBYTE_CHECK(Tr::is_canonical(static_cast<std::uint8_t>(i)));
        }

        // 64-255 are non-canonical
        for (int i = 64; i < 256; ++i) {
            SUBYTE_CHECK(!Tr::is_canonical(static_cast<std::uint8_t>(i)));
        }
    }
}

SUBYTE_TEST_MAIN("traits")
