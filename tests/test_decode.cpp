/**
 * @file test_decode.cpp
 * @brief Exhaustive decode verification against independent oracle data
 *
 * Tests all 14 predefined types by walking every bit pattern, constructing
 * via raw_t tagged constructor, converting to bridge type then double,
 * and comparing against oracle data with exact equality for finite values.
 *
 * Value classification is verified via isnan/isinf/isfinite/iszero/signbit
 * and traits<T>::classify against oracle::ValueClass.
 *
 * Oracle data derived independently from OCP/IEEE specs; failures indicate
 * library defects, not oracle errors.
 */

#include "subyte_test.hpp"
#include "oracle_data.hpp"
#include <subyte/subyte.hpp>

#include <cmath>
#include <cstdint>
#include <limits>

// Helper to compare NaN-aware: NaNs compare as NaN, others by exact value
bool values_match(double actual, double expected, oracle::ValueClass expected_class) {
    if (expected_class == oracle::ValueClass::nan) {
        return std::isnan(actual);
    } else if (expected_class == oracle::ValueClass::pos_inf) {
        return std::isinf(actual) && actual > 0.0;
    } else if (expected_class == oracle::ValueClass::neg_inf) {
        return std::isinf(actual) && actual < 0.0;
    } else {
        // Finite: exact comparison (all oracle values are exactly representable)
        return actual == expected;
    }
}

// Helper to verify value classification functions
template<typename T>
void verify_classification(T val, oracle::ValueClass expected_class) {
    using subyte::isnan;
    using subyte::isinf;
    using subyte::isfinite;
    using subyte::iszero;
    using subyte::signbit;
    using subyte::traits;

    bool is_nan = isnan(val);
    bool is_inf = isinf(val);
    bool is_finite = isfinite(val);
    bool is_zero = iszero(val);
    bool sign = signbit(val);

    auto cls = traits<T>::classify(val);

    // Verify classification consistency
    switch (expected_class) {
        case oracle::ValueClass::nan:
            if (!is_nan) {
                SUBYTE_FAIL("Expected NaN but isnan() returned false");
            }
            if (is_finite) {
                SUBYTE_FAIL("NaN should not be finite");
            }
            if (cls != subyte::traits<T>::value_class::nan) {
                SUBYTE_FAIL("classify() should return nan for NaN value");
            }
            break;

        case oracle::ValueClass::pos_inf:
            if (!is_inf) {
                SUBYTE_FAIL("Expected +Inf but isinf() returned false");
            }
            if (sign) {
                SUBYTE_FAIL("Expected +Inf but signbit() returned true");
            }
            if (is_finite) {
                SUBYTE_FAIL("+Inf should not be finite");
            }
            if (cls != subyte::traits<T>::value_class::pos_inf) {
                SUBYTE_FAIL("classify() should return pos_inf for +Inf");
            }
            break;

        case oracle::ValueClass::neg_inf:
            if (!is_inf) {
                SUBYTE_FAIL("Expected -Inf but isinf() returned false");
            }
            if (!sign) {
                SUBYTE_FAIL("Expected -Inf but signbit() returned false");
            }
            if (is_finite) {
                SUBYTE_FAIL("-Inf should not be finite");
            }
            if (cls != subyte::traits<T>::value_class::neg_inf) {
                SUBYTE_FAIL("classify() should return neg_inf for -Inf");
            }
            break;

        case oracle::ValueClass::finite:
            if (!is_finite) {
                SUBYTE_FAIL("Expected finite value but isfinite() returned false");
            }
            if (is_nan) {
                SUBYTE_FAIL("Finite value should not be NaN");
            }
            if (is_inf) {
                SUBYTE_FAIL("Finite value should not be Inf");
            }
            // Check zero classification
            if (is_zero) {
                if (sign) {
                    if (cls != subyte::traits<T>::value_class::neg_zero) {
                        SUBYTE_FAIL("classify() should return neg_zero for -0.0");
                    }
                } else {
                    if (cls != subyte::traits<T>::value_class::pos_zero) {
                        SUBYTE_FAIL("classify() should return pos_zero for +0.0");
                    }
                }
            } else {
                // Non-zero finite: should be normal or subnormal
                if (cls != subyte::traits<T>::value_class::pos_normal &&
                    cls != subyte::traits<T>::value_class::neg_normal &&
                    cls != subyte::traits<T>::value_class::pos_subnorm &&
                    cls != subyte::traits<T>::value_class::neg_subnorm) {
                    SUBYTE_FAIL("Non-zero finite value should be normal or subnormal");
                }
            }
            break;
    }
}

// Exhaustively test a type against its oracle data
template<typename T, std::size_t N>
void test_type_decode(const oracle::Entry (&oracle_data)[N], const char* type_name) {
    for (std::size_t i = 0; i < N; ++i) {
        const auto& entry = oracle_data[i];
        std::uint8_t byte = entry.byte;

        // Construct from raw bits (design.md §4.1: raw_t tagged constructor)
        T val(typename T::raw_t{}, byte);

        // Convert to bridge type, then to double (design.md §3.3)
        typename T::bridge_type bridge_val = val;
        double actual = static_cast<double>(bridge_val);

        // Verify value matches oracle expectation
        if (!values_match(actual, entry.value, entry.value_class)) {
            std::cerr << "  Byte 0x" << std::hex << static_cast<int>(byte) << std::dec
                      << ": expected ";
            if (entry.value_class == oracle::ValueClass::nan) {
                std::cerr << "NaN";
            } else if (entry.value_class == oracle::ValueClass::pos_inf) {
                std::cerr << "+Inf";
            } else if (entry.value_class == oracle::ValueClass::neg_inf) {
                std::cerr << "-Inf";
            } else {
                std::cerr << entry.value;
            }
            std::cerr << ", got " << actual << "\n";
            SUBYTE_FAIL(type_name);
        }

        // Verify classification functions
        verify_classification(val, entry.value_class);
    }
}

// ============================================================================
// Test cases for each format family
// ============================================================================

SUBYTE_TEST(fp8_e5m2_decode) {
    // OCP OFP8 E5M2: IEEE 754 conventions, bias=15, has Inf and NaN
    // Spec: OCP OFP8 Rev 1.0, IEEE-style NaN encoding
    test_type_decode<subyte::fp8_e5m2>(oracle::fp8_e5m2_data, "fp8_e5m2");
}

SUBYTE_TEST(fp8_e4m3_decode) {
    // OCP OFP8 E4M3: bias=7, no Inf, NaN=ocp (exp=all1 mant=all1)
    // Spec: OCP OFP8 Rev 1.0 - byte 0x7E = 448, byte 0x7F = NaN (single canonical)
    test_type_decode<subyte::fp8_e4m3>(oracle::fp8_e4m3_data, "fp8_e4m3");

    // Verify specific critical values per spec
    subyte::fp8_e4m3 val_7e(typename subyte::fp8_e4m3::raw_t{}, 0x7E);
    subyte::fp8_e4m3 val_7f(typename subyte::fp8_e4m3::raw_t{}, 0x7F);

    double d_7e = static_cast<double>(static_cast<std::float16_t>(val_7e));
    double d_7f = static_cast<double>(static_cast<std::float16_t>(val_7f));

    SUBYTE_CHECK_EQ(d_7e, 448.0);  // 0x7E must be exactly 448
    SUBYTE_CHECK(std::isnan(d_7f));  // 0x7F must be NaN
}

SUBYTE_TEST(fp8_fnuz_formats_decode) {
    // AMD CDNA3 FNUZ: "Finite, No Unknown or Zero-sign"
    // Spec: arXiv:2206.02915, NaN = sign=1 exp=0 mant=0 (byte 0x80)
    // No negative zero, bias += 1

    // E4M3FNUZ: bias=8, NaN at 0x80
    test_type_decode<subyte::fp8_e4m3fnuz>(oracle::fp8_e4m3fnuz_data, "fp8_e4m3fnuz");

    subyte::fp8_e4m3fnuz nan_fnuz(typename subyte::fp8_e4m3fnuz::raw_t{}, 0x80);
    double d_nan = static_cast<double>(static_cast<std::float16_t>(nan_fnuz));
    SUBYTE_CHECK(std::isnan(d_nan));  // 0x80 must be NaN per FNUZ spec

    // E5M2FNUZ: bias=16, NaN at 0x80
    test_type_decode<subyte::fp8_e5m2fnuz>(oracle::fp8_e5m2fnuz_data, "fp8_e5m2fnuz");

    subyte::fp8_e5m2fnuz nan_fnuz2(typename subyte::fp8_e5m2fnuz::raw_t{}, 0x80);
    double d_nan2 = static_cast<double>(static_cast<std::float16_t>(nan_fnuz2));
    SUBYTE_CHECK(std::isnan(d_nan2));  // 0x80 must be NaN per FNUZ spec
}

SUBYTE_TEST(mx_fp6_formats_decode) {
    // OCP Microscaling (MX) v1.0 FP6 element types
    // Spec: OCP MX Spec v1.0 - no Inf, no NaN

    // E3M2: bias=3
    test_type_decode<subyte::mx_e3m2>(oracle::mx_e3m2_data, "mx_e3m2");

    // E2M3: bias=1
    test_type_decode<subyte::mx_e2m3>(oracle::mx_e2m3_data, "mx_e2m3");

    // E2M1: bias=1
    test_type_decode<subyte::mx_e2m1>(oracle::mx_e2m1_data, "mx_e2m1");
}

SUBYTE_TEST(mx_int8_decode) {
    // OCP MX INT8: signed 8-bit integer element type
    // Spec: OCP MX Spec v1.0
    test_type_decode<subyte::mx_int8>(oracle::mx_int8_data, "mx_int8");
}

SUBYTE_TEST(e8m0_decode) {
    // OCP E8M0: exponent-only, unsigned, bias=127, range 2^-127 to 2^127
    // Spec: OCP MX Spec v1.0 - NO zero representation!
    // Byte 0x00 = 2^-127 = 5.87747175411143754e-39
    // Byte 0xFF = NaN (all-ones is canonical NaN per ocp encoding)

    test_type_decode<subyte::e8m0>(oracle::e8m0_data, "e8m0");

    // Critical: verify no zero representation
    subyte::e8m0 val_00(typename subyte::e8m0::raw_t{}, 0x00);
    subyte::e8m0 val_ff(typename subyte::e8m0::raw_t{}, 0xFF);

    double d_00 = static_cast<double>(static_cast<std::bfloat16_t>(val_00));
    double d_ff = static_cast<double>(static_cast<std::bfloat16_t>(val_ff));

    // 2^-127 from oracle data
    SUBYTE_CHECK_EQ(d_00, 5.87747175411143754e-39);
    SUBYTE_CHECK(std::isnan(d_ff));  // 0xFF is NaN

    // Verify no zero exists in the entire range
    for (int byte = 0; byte < 256; ++byte) {
        subyte::e8m0 v(typename subyte::e8m0::raw_t{}, static_cast<std::uint8_t>(byte));
        if (subyte::iszero(v)) {
            std::cerr << "  E8M0 byte 0x" << std::hex << byte << std::dec
                      << " incorrectly decodes to zero (format has no zero representation)\n";
            SUBYTE_FAIL("e8m0 must have no zero representation per spec");
        }
    }
}

SUBYTE_TEST(integer_formats_decode) {
    // Plain integer types: no Inf, no NaN, no negative zero, no subnormals

    // uint8: unsigned 8-bit, range 0..255
    test_type_decode<subyte::uint8>(oracle::uint8_data, "uint8");

    // int8: signed 8-bit, range -128..127
    test_type_decode<subyte::int8>(oracle::int8_data, "int8");

    // uint4: unsigned 4-bit, range 0..15
    test_type_decode<subyte::uint4>(oracle::uint4_data, "uint4");

    // int4: signed 4-bit, range -8..7
    test_type_decode<subyte::int4>(oracle::int4_data, "int4");

    // uint2: unsigned 2-bit, range 0..3
    test_type_decode<subyte::uint2>(oracle::uint2_data, "uint2");
}

SUBYTE_TEST_MAIN("decode")
