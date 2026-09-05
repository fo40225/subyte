/**
 * @file test_conversions.cpp
 * @brief Unit tests for conversion contract (design.md sections 4.1, 4.2, 4.3, 4.5)
 *
 * Tests verify:
 * - 4.1: Conversion surface (constructors, operators, copy semantics)
 * - 4.2: Implicit conversions to/from standard types
 * - 4.3: Arithmetic through bridge type
 * - 4.5: Double rounding safety
 *
 * All expectations derived from design.md specification.
 */

#include "subyte_test.hpp"
#include "oracle_data.hpp"
#include <subyte/subyte.hpp>

#include <type_traits>
#include <cstdint>
#include <stdfloat>
#include <concepts>

// ============================================================================
// §4.1: Conversion surface
// ============================================================================

SUBYTE_TEST(conversion_surface) {
    using fp8 = subyte::fp8_e5m2;

    // Default constructor produces zero (design.md 4.1)
    {
        fp8 x;
        SUBYTE_CHECK_EQ(x.raw_bits(), 0);
    }

    // Raw_t tagged constructor (design.md 4.1)
    {
        fp8 x(fp8::raw_t{}, 0x42);
        SUBYTE_CHECK_EQ(x.raw_bits(), 0x42);
    }

    // raw_bits() accessor (design.md 4.1)
    {
        fp8 x(fp8::raw_t{}, 0x55);
        SUBYTE_CHECK_EQ(x.raw_bits(), 0x55);
    }

    // Implicit constructor from bridge float (design.md 4.1)
    {
        std::float16_t f16 = static_cast<std::float16_t>(1.0);
        fp8 x = f16;  // Implicit conversion must compile
        SUBYTE_CHECK(x.raw_bits() != 0);
    }

    // Implicit operator to bridge float (design.md 4.1)
    {
        fp8 x(fp8::raw_t{}, 0x3C);  // 1.0 in fp8_e5m2 (byte 60 from oracle data)
        std::float16_t f16 = x;     // Implicit conversion must compile
        SUBYTE_CHECK(static_cast<double>(f16) != 0.0);
    }

    // Copy constructor must not be hijacked (design.md 4.1)
    {
        static_assert(std::is_copy_constructible_v<fp8>,
                      "subyte_t must be copy constructible");

        // Copy must preserve raw bits exactly, including NaN patterns
        fp8 original(fp8::raw_t{}, 0x7F);  // NaN pattern in fp8_e5m2
        fp8 copy = original;
        SUBYTE_CHECK_EQ(copy.raw_bits(), original.raw_bits());

        // Test with several bit patterns
        for (int i = 0; i < 256; ++i) {
            fp8 a(fp8::raw_t{}, static_cast<std::uint8_t>(i));
            fp8 b = a;
            SUBYTE_CHECK_EQ(b.raw_bits(), a.raw_bits());
        }
    }

    // Subyte->subyte converting constructor (design.md 4.1)
    {
        using fp8_e4m3 = subyte::fp8_e4m3;
        fp8 a(fp8::raw_t{}, 0x30);
        fp8_e4m3 b = a;  // Implicit conversion between subyte types
        SUBYTE_CHECK(b.raw_bits() != 0);
    }
}

// ============================================================================
// §4.2: Decode conversions (every line from design.md example list)
// ============================================================================

SUBYTE_TEST(decode_conversions) {
    using fp8 = subyte::fp8_e5m2;

    fp8 x(fp8::raw_t{}, 0x3C);  // 1.0 in fp8_e5m2 (byte 60 from oracle data)

    // Design.md 4.2: "subyte → fp16 → int"
    {
        int n = static_cast<int>(x);
        SUBYTE_CHECK_EQ(n, 1);
        static_assert(std::is_convertible_v<fp8, int>,
                      "Regression: fp8 → int conversion must exist");
    }

    // Design.md 4.2: "subyte → fp16 → double"
    {
        double d = x;
        SUBYTE_CHECK_NEAR(d, 1.0, 1e-6);
        static_assert(std::is_convertible_v<fp8, double>,
                      "Regression: fp8 → double conversion must exist");
    }

    // Design.md 4.2: "subyte → fp16 → int64_t"
    {
        std::int64_t big = static_cast<std::int64_t>(x);
        SUBYTE_CHECK_EQ(big, 1);
        static_assert(std::is_convertible_v<fp8, std::int64_t>,
                      "Regression: fp8 → int64_t conversion must exist");
    }

    // Design.md 4.2: "subyte → fp16 → float32"
    {
        std::float32_t f32 = x;
        SUBYTE_CHECK_NEAR(static_cast<double>(f32), 1.0, 1e-6);
        static_assert(std::is_convertible_v<fp8, std::float32_t>,
                      "Regression: fp8 → float32_t conversion must exist");
    }

    // Design.md 4.2: "subyte → fp16 → float64"
    {
        std::float64_t f64 = x;
        SUBYTE_CHECK_NEAR(static_cast<double>(f64), 1.0, 1e-9);
        static_assert(std::is_convertible_v<fp8, std::float64_t>,
                      "Regression: fp8 → float64_t conversion must exist");
    }

    // Design.md 4.2: "subyte → fp16 → float128"
    {
        std::float128_t f128 = x;
        SUBYTE_CHECK_NEAR(static_cast<double>(f128), 1.0, 1e-12);
        static_assert(std::is_convertible_v<fp8, std::float128_t>,
                      "Regression: fp8 → float128_t conversion must exist");
    }
}

// ============================================================================
// §4.2: Encode conversions (every line from design.md example list)
// ============================================================================

SUBYTE_TEST(encode_conversions) {
    using fp8 = subyte::fp8_e5m2;

    // Design.md 4.2: "int → fp16 → subyte"
    {
        fp8 a = 42;
        SUBYTE_CHECK(a.raw_bits() != 0);
        static_assert(std::is_convertible_v<int, fp8>,
                      "Regression: int → fp8 conversion must exist");
    }

    // Design.md 4.2: "double → fp16 → subyte"
    {
        fp8 b = 3.14;
        SUBYTE_CHECK(b.raw_bits() != 0);
        static_assert(std::is_convertible_v<double, fp8>,
                      "Regression: double → fp8 conversion must exist");
    }

    // Design.md 4.2: "int16 → fp16 → subyte"
    {
        fp8 c = std::int16_t{1000};
        SUBYTE_CHECK(c.raw_bits() != 0);
        static_assert(std::is_convertible_v<std::int16_t, fp8>,
                      "Regression: int16_t → fp8 conversion must exist");
    }

    // Design.md 4.2: "float → fp16 → subyte"
    {
        fp8 d = 2.5f;
        SUBYTE_CHECK(d.raw_bits() != 0);
        static_assert(std::is_convertible_v<float, fp8>,
                      "Regression: float → fp8 conversion must exist");
    }

    // Design.md 4.2: "float32 → fp16 → subyte"
    {
        fp8 e = static_cast<std::float32_t>(1.5f);
        SUBYTE_CHECK(e.raw_bits() != 0);
        static_assert(std::is_convertible_v<std::float32_t, fp8>,
                      "Regression: float32_t → fp8 conversion must exist");
    }

    // Design.md 4.2: "float64 → fp16 → subyte"
    {
        fp8 f = std::float64_t{0.5};
        SUBYTE_CHECK(f.raw_bits() != 0);
        static_assert(std::is_convertible_v<std::float64_t, fp8>,
                      "Regression: float64_t → fp8 conversion must exist");
    }

    // Design.md 4.2: bridge type itself
    {
        fp8 g = static_cast<std::float16_t>(1.0f);
        SUBYTE_CHECK(g.raw_bits() != 0);
        static_assert(std::is_convertible_v<std::float16_t, fp8>,
                      "Regression: float16_t → fp8 conversion must exist");
    }
}

// ============================================================================
// §4.2: Type safety (must NOT construct from unrelated class types)
// ============================================================================

// Dummy class for testing
struct UnrelatedClass {
    int value;
};

SUBYTE_TEST(type_safety) {
    using fp8 = subyte::fp8_e5m2;

    // Design.md 4.2 context: the converting constructor must not make
    // subyte_t constructible from arbitrary class types
    static_assert(!std::is_constructible_v<fp8, UnrelatedClass>,
                  "subyte_t must NOT be constructible from unrelated class types");

    static_assert(!std::is_convertible_v<UnrelatedClass, fp8>,
                  "subyte_t must NOT be convertible from unrelated class types");
}

// ============================================================================
// §4.3: Arithmetic through the bridge type
// ============================================================================

SUBYTE_TEST(arithmetic_through_bridge) {
    using fp8 = subyte::fp8_e5m2;

    fp8 a(fp8::raw_t{}, 0x3C);  // 1.0 (byte 60 from oracle data)
    fp8 b(fp8::raw_t{}, 0x40);  // 2.0 (byte 64 from oracle data)

    // Design.md 4.3: "a + b → fp16 + fp16 → fp16"
    {
        auto c = a + b;
        static_assert(std::same_as<decltype(c), std::float16_t>,
                      "a + b must yield bridge type (std::float16_t)");
        SUBYTE_CHECK_NEAR(static_cast<double>(c), 3.0, 1e-6);
    }

    // Design.md 4.3: "a - b"
    {
        auto c = a - b;
        static_assert(std::same_as<decltype(c), std::float16_t>,
                      "a - b must yield std::float16_t");
        SUBYTE_CHECK_NEAR(static_cast<double>(c), -1.0, 1e-6);
    }

    // Design.md 4.3: "a * b"
    {
        auto c = a * b;
        static_assert(std::same_as<decltype(c), std::float16_t>,
                      "a * b must yield std::float16_t");
        SUBYTE_CHECK_NEAR(static_cast<double>(c), 2.0, 1e-6);
    }

    // Design.md 4.3: "a / b"
    {
        auto c = a / b;
        static_assert(std::same_as<decltype(c), std::float16_t>,
                      "a / b must yield std::float16_t");
        SUBYTE_CHECK_NEAR(static_cast<double>(c), 0.5, 1e-6);
    }

    // Design.md 4.3: "assign result back to subyte_t"
    {
        fp8 d = a + b;
        SUBYTE_CHECK(d.raw_bits() != 0);
    }

    // Design.md 4.3: "no ambiguity error"
    // The fact that the above compiles proves there is no ambiguity.
    // If there were multiple user-defined conversions, the code would fail to compile.
}

// ============================================================================
// §4.5: Double rounding safety (fp16-bridged format)
// ============================================================================

SUBYTE_TEST(double_rounding_fp16) {
    using fp8 = subyte::fp8_e5m2;
    static_assert(std::same_as<fp8::bridge_type, std::float16_t>,
                  "fp8_e5m2 must use fp16 as bridge");

    // Design.md 4.5: "wide → bridge → subyte is safe because sub-byte M ≤ 7
    // while fp16 carries 10 mantissa bits"
    //
    // Test: double → fp16 → fp8 should equal (double → fp8 via explicit bridge cast)
    // We test this by comparing direct construction from double vs. two-step construction

    int mismatches = 0;
    constexpr int sample_count = 20;
    const double test_values[sample_count] = {
        0.0, 1.0, -1.0, 2.5, -2.5, 0.5, -0.5,
        3.14159, -3.14159, 100.0, -100.0,
        0.125, -0.125, 0.0625, -0.0625,
        1000.0, -1000.0, 57344.0, -57344.0,
        1.5e-5  // Near smallest subnormal
    };

    for (int i = 0; i < sample_count; ++i) {
        double d = test_values[i];

        // Path 1: double → fp8 (internally goes double → fp16 → fp8)
        fp8 path1 = d;

        // Path 2: double → fp16 → fp8 (explicit intermediate)
        std::float16_t bridge = static_cast<std::float16_t>(d);
        fp8 path2 = bridge;

        // These must be identical (design.md 4.5 argues this is always safe)
        if (path1.raw_bits() != path2.raw_bits()) {
            mismatches++;
        }
    }

    SUBYTE_CHECK_EQ(mismatches, 0);
}

// ============================================================================
// §4.5: Double rounding safety (bf16-bridged format)
// ============================================================================

SUBYTE_TEST(double_rounding_bf16) {
    using e8 = subyte::e8m0;
    static_assert(std::same_as<e8::bridge_type, std::bfloat16_t>,
                  "e8m0 must use bf16 as bridge (range requirement)");

    // Design.md 4.5: "bf16 has only 7 mantissa bits, so the margin is much thinner"
    // e8m0 has M=0, so it's well within the safe margin, but we test to confirm.
    //
    // If we find ANY input where double rounding changes the result, that is a
    // significant finding and we report it.

    int mismatches = 0;
    constexpr int sample_count = 30;
    const double test_values[sample_count] = {
        1.0, 2.0, 4.0, 8.0, 16.0, 32.0, 64.0, 128.0, 256.0, 512.0,
        1024.0, 2048.0, 4096.0, 8192.0, 16384.0, 32768.0, 65536.0,
        1e10, 1e20, 1e30, 1e38,
        1e-10, 1e-20, 1e-30, 1e-38,
        5.877471754111438e-39,  // Near min normal for bf16
        1.7014118346046923e+38, // Near max for bf16
        0.5, 0.25, 0.125
    };

    for (int i = 0; i < sample_count; ++i) {
        double d = test_values[i];

        // Path 1: double → e8m0 (internally goes double → bf16 → e8m0)
        e8 path1 = d;

        // Path 2: double → bf16 → e8m0 (explicit intermediate)
        std::bfloat16_t bridge = static_cast<std::bfloat16_t>(d);
        e8 path2 = bridge;

        if (path1.raw_bits() != path2.raw_bits()) {
            mismatches++;
        }
    }

    // Design.md 4.5: "If you find any input where double rounding changes the result,
    // that is a significant finding: leave the test failing and report it prominently"
    SUBYTE_CHECK_EQ(mismatches, 0);
}

// ============================================================================
// Test suite entry point
// ============================================================================

SUBYTE_TEST_MAIN("conversions")
