/**
 * @file example.cpp
 * @brief Focused demonstration of the subyte v2 API
 *
 * A readable walkthrough of sub-byte floating-point encoding/decoding:
 * predefined formats, metadata introspection, round-trip verification,
 * configurable floating-point behavior, and implicit conversions.
 */

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <limits>

#include "subyte/subyte.hpp"

// Print table headers with aligned columns
void print_header(const char* title) {
    std::printf("\n=== %s ===\n", title);
}

void print_separator() {
    std::printf("---\n");
}

// Section 1: Enumerate complete value sets for small formats
// The beauty of sub-byte: you can show the ENTIRE number system
void demo_predefined_formats() {
    print_header("1. Predefined Formats - Complete Value Sets");

    // mx_e2m1 (MX FP4): 16 values total
    {
        std::printf("\nmx_e2m1 (S=1, E=2, M=1, bias=1, no Inf, no NaN):\n");
        std::printf("  Raw  |  Value\n");
        print_separator();

        for (unsigned i = 0; i < 16; ++i) {
            subyte::mx_e2m1 val(subyte::mx_e2m1::raw_t{}, static_cast<std::uint8_t>(i));
            std::float16_t decoded = static_cast<std::float16_t>(val);
            std::printf("  0x%01X  | %7.4f\n", i, static_cast<double>(decoded));
        }
    }

    // uint4: 16 values
    {
        std::printf("\nuint4 (S=0, E=0, M=4, unsigned integer):\n");
        std::printf("  Raw  |  Value\n");
        print_separator();

        for (unsigned i = 0; i < 16; ++i) {
            subyte::uint4 val(subyte::uint4::raw_t{}, static_cast<std::uint8_t>(i));
            std::float16_t decoded = static_cast<std::float16_t>(val);
            std::printf("  0x%01X  | %7.1f\n", i, static_cast<double>(decoded));
        }
    }

    // int4: 16 values
    {
        std::printf("\nint4 (S=1, E=0, M=3, signed two's complement):\n");
        std::printf("  Raw  |  Value\n");
        print_separator();

        for (unsigned i = 0; i < 16; ++i) {
            subyte::int4 val(subyte::int4::raw_t{}, static_cast<std::uint8_t>(i));
            std::float16_t decoded = static_cast<std::float16_t>(val);
            std::printf("  0x%01X  | %7.1f\n", i, static_cast<double>(decoded));
        }
    }

    // uint2: 4 values
    {
        std::printf("\nuint2 (S=0, E=0, M=2, 2-bit unsigned):\n");
        std::printf("  Raw  |  Value\n");
        print_separator();

        for (unsigned i = 0; i < 4; ++i) {
            subyte::uint2 val(subyte::uint2::raw_t{}, static_cast<std::uint8_t>(i));
            std::float16_t decoded = static_cast<std::float16_t>(val);
            std::printf("  0x%01X  | %7.1f\n", i, static_cast<double>(decoded));
        }
    }
}

// Section 2: Format metadata from traits and numeric_limits
void demo_format_metadata() {
    print_header("2. Format Metadata - 8-bit Formats");

    std::printf("\n%-15s | S E M | Bias | Max Finite | Min Normal | Min Subnorm | NaN | Inf | Zeros\n",
                "Format");
    std::printf("----------------|-------|------|------------|------------|-------------|-----|-----|------\n");

    // Lambda to print one row
    auto print_row = [](const char* name, auto example_val) {
        using T = decltype(example_val);
        using traits = subyte::traits<T>;
        using limits = std::numeric_limits<T>;
        using bridge_t = typename T::bridge_type;

        std::printf("%-15s | %d %d %d | %4d | %10.3e | %10.3e | %10.3e | %3d | %3d | %5d\n",
                    name,
                    traits::sign_bits, traits::exponent_bits, traits::mantissa_bits,
                    traits::bias,
                    static_cast<double>(static_cast<bridge_t>(limits::max())),
                    static_cast<double>(static_cast<bridge_t>(limits::min())),
                    static_cast<double>(static_cast<bridge_t>(limits::denorm_min())),
                    traits::nan_count,
                    traits::inf_count,
                    traits::zero_count);
    };

    print_row("fp8_e5m2",      subyte::fp8_e5m2{});
    print_row("fp8_e4m3",      subyte::fp8_e4m3{});
    print_row("fp8_e4m3fnuz",  subyte::fp8_e4m3fnuz{});
    print_row("fp8_e5m2fnuz",  subyte::fp8_e5m2fnuz{});
    print_row("e8m0",          subyte::e8m0{});
}

// Section 3: Round-trip verification
void demo_round_trip() {
    print_header("3. Round-Trip Verification");

    // Lambda to verify round-trip for all patterns
    auto verify_round_trip = [](const char* name, auto example_val) -> bool {
        using T = decltype(example_val);
        using traits = subyte::traits<T>;

        int mismatches = 0;
        int total = 0;

        for (unsigned i = 0; i < static_cast<unsigned>(traits::total_patterns); ++i) {
            T original(typename T::raw_t{}, static_cast<std::uint8_t>(i));

            // Skip NaN values - they may not round-trip exactly
            if (subyte::isnan(original)) {
                continue;
            }

            // Decode to fp16/bf16, then encode back
            typename T::bridge_type decoded = static_cast<typename T::bridge_type>(original);
            T round_tripped(decoded);

            ++total;
            if (original.raw_bits() != round_tripped.raw_bits()) {
                ++mismatches;
            }
        }

        std::printf("%-15s: %3d/%3d patterns verified", name, total - mismatches, total);
        if (mismatches > 0) {
            std::printf(" (%d mismatches)", mismatches);
        }
        std::printf("\n");

        return mismatches == 0;
    };

    std::printf("\nDecode->Encode identity test (excluding NaN patterns):\n");
    print_separator();

    verify_round_trip("fp8_e5m2",     subyte::fp8_e5m2{});
    verify_round_trip("fp8_e4m3",     subyte::fp8_e4m3{});
    verify_round_trip("fp8_e4m3fnuz", subyte::fp8_e4m3fnuz{});
    verify_round_trip("mx_e2m1",      subyte::mx_e2m1{});
    verify_round_trip("uint4",        subyte::uint4{});
}

// Section 4: fp_config in action - the v2 differentiator
void demo_fp_config() {
    print_header("4. fp_config in Action - Compile-Time Behavior Control");

    // 4a. Rounding modes on a tie case
    {
        std::printf("\n4a. Rounding modes on tie case (1.5):\n");
        std::printf("  Mode       | Result\n");
        print_separator();

        // Input value that creates a tie
        const std::float16_t input = static_cast<std::float16_t>(1.5);

        using fp4_rne = subyte::subyte_t<1, 2, 1, {.has_inf = false, .nan = subyte::nan_enc::none,
                                                     .round = subyte::round_mode::rne}>;
        using fp4_rtz = subyte::subyte_t<1, 2, 1, {.has_inf = false, .nan = subyte::nan_enc::none,
                                                     .round = subyte::round_mode::rtz}>;
        using fp4_rtp = subyte::subyte_t<1, 2, 1, {.has_inf = false, .nan = subyte::nan_enc::none,
                                                     .round = subyte::round_mode::rtp}>;
        using fp4_rtn = subyte::subyte_t<1, 2, 1, {.has_inf = false, .nan = subyte::nan_enc::none,
                                                     .round = subyte::round_mode::rtn}>;
        using fp4_rmm = subyte::subyte_t<1, 2, 1, {.has_inf = false, .nan = subyte::nan_enc::none,
                                                     .round = subyte::round_mode::rmm}>;
        using fp4_rto = subyte::subyte_t<1, 2, 1, {.has_inf = false, .nan = subyte::nan_enc::none,
                                                     .round = subyte::round_mode::rto}>;

        fp4_rne val_rne(input);
        fp4_rtz val_rtz(input);
        fp4_rtp val_rtp(input);
        fp4_rtn val_rtn(input);
        fp4_rmm val_rmm(input);
        fp4_rto val_rto(input);

        std::printf("  rne (even) | %.4f (raw=0x%02X)\n",
                    static_cast<double>(static_cast<std::float16_t>(val_rne)), val_rne.raw_bits());
        std::printf("  rtz (trunc)| %.4f (raw=0x%02X)\n",
                    static_cast<double>(static_cast<std::float16_t>(val_rtz)), val_rtz.raw_bits());
        std::printf("  rtp (ceil) | %.4f (raw=0x%02X)\n",
                    static_cast<double>(static_cast<std::float16_t>(val_rtp)), val_rtp.raw_bits());
        std::printf("  rtn (floor)| %.4f (raw=0x%02X)\n",
                    static_cast<double>(static_cast<std::float16_t>(val_rtn)), val_rtn.raw_bits());
        std::printf("  rmm (away) | %.4f (raw=0x%02X)\n",
                    static_cast<double>(static_cast<std::float16_t>(val_rmm)), val_rmm.raw_bits());
        std::printf("  rto (odd)  | %.4f (raw=0x%02X)\n",
                    static_cast<double>(static_cast<std::float16_t>(val_rto)), val_rto.raw_bits());
    }

    // 4b. Overflow modes
    {
        std::printf("\n4b. Overflow behavior (input = 1000.0):\n");
        std::printf("  Mode          | Result\n");
        print_separator();

        const std::float16_t huge_input = static_cast<std::float16_t>(1000.0);

        using fp4_sat = subyte::subyte_t<1, 2, 1, {.has_inf = false, .nan = subyte::nan_enc::none,
                                                     .overflow = subyte::overflow_mode::saturate}>;
        using fp4_inf = subyte::subyte_t<1, 2, 1, {.has_inf = true, .nan = subyte::nan_enc::ieee,
                                                     .overflow = subyte::overflow_mode::inf}>;

        fp4_sat val_sat(huge_input);
        fp4_inf val_inf(huge_input);

        std::float16_t decoded_sat = static_cast<std::float16_t>(val_sat);
        std::float16_t decoded_inf = static_cast<std::float16_t>(val_inf);

        std::printf("  saturate      | ");
        if (std::isinf(decoded_sat)) {
            std::printf("inf");
        } else {
            std::printf("%.4f", static_cast<double>(decoded_sat));
        }
        std::printf(" (raw=0x%02X)\n", val_sat.raw_bits());

        std::printf("  inf           | ");
        if (std::isinf(decoded_inf)) {
            std::printf("inf");
        } else {
            std::printf("%.4f", static_cast<double>(decoded_inf));
        }
        std::printf(" (raw=0x%02X)\n", val_inf.raw_bits());
    }
}

// Section 5: Implicit conversions and arithmetic
void demo_conversions() {
    print_header("5. Conversions and Arithmetic");

    std::printf("\n5a. Implicit conversions to wider types:\n");
    print_separator();

    subyte::fp8_e5m2 a(subyte::fp8_e5m2::raw_t{}, 0x3C); // Some arbitrary value

    // Implicit decode to various types
    std::float16_t  as_f16  = a;  // Direct implicit conversion
    float           as_f32  = a;  // Via fp16 -> f32 standard conversion
    double          as_f64  = a;  // Via fp16 -> f64 standard conversion
    int             as_int  = static_cast<int>(a);  // Explicit cast needed for narrowing

    std::printf("  fp8_e5m2 raw=0x%02X:\n", a.raw_bits());
    std::printf("    -> float16_t:  %.6f\n", static_cast<double>(as_f16));
    std::printf("    -> float:      %.6f\n", static_cast<double>(as_f32));
    std::printf("    -> double:     %.6f\n", as_f64);
    std::printf("    -> int:        %d\n", as_int);

    std::printf("\n5b. Implicit encoding from integer:\n");
    print_separator();

    // Integer -> fp16 -> subyte (standard conversion + user-defined conversion)
    subyte::fp8_e5m2 from_int = 42;  // int -> fp16 -> fp8 (works)
    std::printf("  int(42) -> fp8_e5m2: raw=0x%02X, decoded=%.1f\n",
                from_int.raw_bits(), static_cast<double>(static_cast<std::float16_t>(from_int)));

    std::printf("\n5c. Encoding from floating-point (requires explicit cast to fp16):\n");
    print_separator();

    // Must use explicit cast to avoid double -> fp16 conversion issue
    subyte::fp8_e5m2 from_fp = static_cast<std::float16_t>(3.14);
    std::printf("  3.14 -> fp8_e5m2: raw=0x%02X, decoded=%.4f\n",
                from_fp.raw_bits(), static_cast<double>(static_cast<std::float16_t>(from_fp)));

    std::printf("\n5d. Arithmetic through fp16:\n");
    print_separator();

    // Arithmetic happens via implicit conversion to fp16
    subyte::fp8_e5m2 x = static_cast<std::float16_t>(2.0);
    subyte::fp8_e5m2 y = static_cast<std::float16_t>(3.0);

    // All operations convert to fp16, compute, then optionally encode back
    auto sum = x + y;           // fp16 + fp16 -> fp16
    auto product = x * y;       // fp16 * fp16 -> fp16
    subyte::fp8_e5m2 sum_encoded(sum);
    subyte::fp8_e5m2 prod_encoded(product);

    std::printf("  x=2.0, y=3.0 (both fp8_e5m2)\n");
    std::printf("    x + y = %.1f (fp16)\n", static_cast<double>(sum));
    std::printf("    x * y = %.1f (fp16)\n", static_cast<double>(product));
    std::printf("    Encoded back: sum=%.1f, product=%.1f\n",
                static_cast<double>(static_cast<std::float16_t>(sum_encoded)),
                static_cast<double>(static_cast<std::float16_t>(prod_encoded)));
}

int main() {
    std::cout << "subyte v2 API demonstration\n";
    std::cout << "============================\n";

    demo_predefined_formats();
    demo_format_metadata();
    demo_round_trip();
    demo_fp_config();
    demo_conversions();

    std::printf("\nDemo complete.\n");
    return 0;
}
