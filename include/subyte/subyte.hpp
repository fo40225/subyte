/**
 * @file subyte.hpp
 * @brief subyte - A modern C++ header-only library
 *
 * subyte is a collection of utility classes and functions for C++ development.
 * This library provides common functionality without requiring compilation.
 *
 * @author subyte
 * @version 0.0.1
 */

// C++26 header-only sub-byte formats with FP16 round-trip via 2 LUTs:
//
// - subyte -> fp16: small LUT (size 1 << bits, <= 256)
// - fp16  -> subyte: big LUT (size 65536)
//
// Minimal public API by design:
// - default ctor (0)
// - raw bits ctor / get raw_bits
// - fp16 ctor (LUT-based, saturating as defined by kind)
// - explicit conversion to fp16 (LUT-based)
//
// No arithmetic or comparison operators are provided.
//
// Supported kinds:
// - ieee      : IEEE 754-like (Inf/NaN supported when E > 0 and M > 0).
// - ocp_fp    : OCP microscaling float. Inf not supported; NaN is a reserved pattern:
//               exp = all-ones, mant = all-ones.
// - ocp_mx: OCP-like, but *no* Inf/NaN. All bit-patterns are numeric and decode to
//               finite values. FP input NaN maps to 0; FP input Inf saturates to max finite.
//               In addition, for integer mode (M == 0), the pattern all one is NaN and value is exponents
// - fnuz      : "Float, No Unknown or Zero-sign" (as in the original file).
//               In addition, for signed integer mode (M == 0, S == 1), the pattern
//               "MSB = 1" is treated as NaN.
//
// Global min/max rules (finite bounds):
// - max = max_pos
// - min = -max_pos if signed else 0.0

#ifndef SUBYTE_HPP
#define SUBYTE_HPP

#include <array>
#include <bit>
#include <cstdint>
#include <cmath>
#include <limits>
#include <stdfloat>
#include <type_traits>

#if !defined(__STDCPP_FLOAT16_T__)
#error "This header requires std::float16_t from <stdfloat>."
#endif

/**
 * @namespace subyte
 * @brief Main namespace for the subyte library
 */
namespace subyte {

    enum class type_enum : std::uint8_t {
        ieee,
        ocp_fp,
        ocp_mx,
        fnuz
    };

    namespace detail {

        template <int S, int E, int M>
        struct layout {
            static constexpr int bits = S + E + M;

            static_assert(S == 0 || S == 1, "S must be 0 or 1.");
            static_assert(E >= 0 && M >= 0, "E and M must be non-negative.");
            static_assert(bits > 0 && bits <= 8, "Total bit-width must be in [1, 8].");

            static constexpr std::uint8_t mask =
                static_cast<std::uint8_t>((bits == 8) ? 0xFFu : ((1u << bits) - 1u));

            static constexpr std::uint8_t mant_mask =
                (M == 0) ? 0u : static_cast<std::uint8_t>((1u << M) - 1u);

            static constexpr std::uint8_t exp_mask =
                (E == 0) ? 0u : static_cast<std::uint8_t>((1u << E) - 1u);

            static constexpr int exp_shift = M;
            static constexpr int sign_shift = M + E;
        };

        [[nodiscard]] constexpr std::uint16_t fp16_bits(std::float16_t x) noexcept {
            return std::bit_cast<std::uint16_t>(x);
        }

        [[nodiscard]] constexpr std::float16_t fp16_from_bits(std::uint16_t b) noexcept {
            return std::bit_cast<std::float16_t>(b);
        }

        // Shift-right with round-to-nearest-even (RNE).
        [[nodiscard]] constexpr std::uint32_t rshift_rne(std::uint32_t x, int shift) noexcept {
            static_assert(sizeof(std::uint32_t) == 4 && sizeof(int) == 4);

            // This helper is only used with shift >= 1 in this library.
            const std::uint32_t shifted = x >> shift;

            const std::uint32_t mask = (shift >= 32) ? 0xFFFFFFFFu : ((1u << shift) - 1u);
            const std::uint32_t rem = x & mask;
            const std::uint32_t half = 1u << (shift - 1);

            if (rem > half || (rem == half && (shifted & 1u))) {
                return shifted + 1u;
            }
            return shifted;
        }

        // Convert a finite float to nearest int32 with ties-to-even (RNE).
        // This is used only for deterministic LUT construction.
        // Note: There is no standard constexpr "round-to-even to int" with saturation,
        // so we keep a minimal bit-level helper.
        [[nodiscard]] constexpr std::int32_t rne_f32_to_i32(float x) noexcept {
            static_assert(sizeof(float) == 4 && sizeof(std::int32_t) == 4);

            if (std::isnan(x)) {
                return 0;
            }
            if (std::isinf(x)) {
                if (std::signbit(x)) {
                    return std::numeric_limits<std::int32_t>::min();
                }
                else {
                    return std::numeric_limits<std::int32_t>::max();
                }
            }

            const std::uint32_t bits = std::bit_cast<std::uint32_t>(x);
            const bool sign = ((bits >> 31) != 0);

            const std::uint32_t exp = (bits >> 23) & 0xFFu;
            const std::uint32_t mant = bits & 0x007FFFFFu;

            // Zero.
            if ((bits & 0x7FFFFFFFu) == 0u) {
                return 0;
            }

            // Subnormal float32 is always < 1.0, so rounds to 0 in int32.
            if (exp == 0u) {
                return 0;
            }

            const std::int32_t e_unbiased = static_cast<std::int32_t>(exp) - 127;
            if (e_unbiased >= 31) {
                if (sign) {
                    return std::numeric_limits<std::int32_t>::min();
                }
                else {
                    return std::numeric_limits<std::int32_t>::max();
                }
            }
            if (e_unbiased < -1) {
                return 0;
            }

            const std::uint32_t sig24 = 0x00800000u | mant; // 1.mant (24 bits)
            const std::int32_t shift = 23 - e_unbiased;

            std::uint64_t abs_int = 0;
            bool round_up = false;

            if (shift <= 0) {
                abs_int = static_cast<std::uint64_t>(sig24) << static_cast<std::uint32_t>(-shift);
            }
            else {
                abs_int = static_cast<std::uint64_t>(sig24) >> static_cast<std::uint32_t>(shift);

                const std::uint32_t frac_mask = (shift >= 32) ? 0xFFFFFFFFu : ((1u << shift) - 1u);
                const std::uint32_t frac = sig24 & frac_mask;
                const std::uint32_t half = 1u << (shift - 1);

                if (frac > half) {
                    round_up = true;
                }
                else if (frac < half) {
                    round_up = false;
                }
                else {
                    // Tie -> even.
                    round_up = ((abs_int & 1u) != 0u);
                }
            }

            if (round_up) {
                abs_int += 1u;
            }

            if (!sign) {
                if (abs_int > static_cast<std::uint64_t>(std::numeric_limits<std::int32_t>::max())) {
                    return std::numeric_limits<std::int32_t>::max();
                }
                return static_cast<std::int32_t>(abs_int);
            }

            const std::uint64_t limit =
                static_cast<std::uint64_t>(std::numeric_limits<std::int32_t>::max()) + 1u;

            if (abs_int >= limit) {
                return std::numeric_limits<std::int32_t>::min();
            }
            return -static_cast<std::int32_t>(abs_int);
        }

        template <int S, int E, int M, type_enum K>
        struct float_codec {
            using L = layout<S, E, M>;

            [[nodiscard]] static constexpr std::int32_t bias() noexcept {
                if constexpr (E == 0) {
                    return 0;
                }
                else if constexpr (K == type_enum::fnuz) {
                    return (1 << (E - 1));
                }
                else {
                    return (1 << (E - 1)) - 1;
                }
            }

            [[nodiscard]] static constexpr bool supports_inf() noexcept {
                // Only IEEE kind supports Inf, and only when it can represent it.
                if constexpr (K != type_enum::ieee) {
                    return false;
                }
                return (M > 0) && (E > 0);
            }

            [[nodiscard]] static constexpr bool supports_nan() noexcept {
                if constexpr (K == type_enum::ocp_mx) {
                    return false;
                }
                // fnuz "NaN" exists as a canonical pattern when S > 0 (float mode).
                if constexpr (K == type_enum::fnuz) {
                    return (S > 0);
                }
                // ieee and ocp_fp: NaN requires E > 0 and M > 0.
                return (E > 0) && (M > 0);
            }

            // Canonical NaN bit-pattern for kinds that support NaN.
            // For ocp_mx this is unused and returns 0.
            [[nodiscard]] static constexpr std::uint8_t canonical_nan_bits() noexcept {
                if constexpr (K == type_enum::ocp_mx) {
                    return 0u;
                }

                if constexpr (K == type_enum::fnuz) {
                    // NaN pattern (float mode): sign=1, exp=0, mant=0 -> 0b1000...0
                    if constexpr (S == 0) {
                        return 0u;
                    }
                    return static_cast<std::uint8_t>(1u << (L::bits - 1));
                }

                if constexpr (K == type_enum::ocp_fp) {
                    if constexpr (E == 0) {
                        return 0u;
                    }
                    const std::uint8_t exp = static_cast<std::uint8_t>(L::exp_mask);
                    const std::uint8_t man = static_cast<std::uint8_t>(L::mant_mask);
                    return static_cast<std::uint8_t>((exp << L::exp_shift) | man);
                }

                // IEEE: exp=all1, mant!=0 (use mant=1).
                if constexpr (E == 0) {
                    return 0u;
                }
                const std::uint8_t exp = static_cast<std::uint8_t>(L::exp_mask);
                return static_cast<std::uint8_t>((exp << L::exp_shift) | 1u);
            }

            [[nodiscard]] static constexpr std::uint8_t pos_inf_bits() noexcept {
                const std::uint8_t exp = static_cast<std::uint8_t>(L::exp_mask);
                return static_cast<std::uint8_t>(exp << L::exp_shift);
            }

            [[nodiscard]] static constexpr std::uint8_t neg_inf_bits() noexcept {
                const std::uint8_t exp = static_cast<std::uint8_t>(L::exp_mask);
                if constexpr (S > 0) {
                    return static_cast<std::uint8_t>((1u << L::sign_shift) | (exp << L::exp_shift));
                }
                else {
                    return 0u;
                }
            }

            [[nodiscard]] static constexpr std::uint8_t max_finite_bits(bool negative) noexcept {
                std::uint8_t sbit = 0u;
                if constexpr (S > 0) {
                    sbit = negative ? static_cast<std::uint8_t>(1u << L::sign_shift) : 0u;
                }

                if constexpr (E == 0) {
                    // "Fraction" / integer-only exponentless encoding uses mantissa bits only.
                    return static_cast<std::uint8_t>(sbit | L::mant_mask);
                }
                else {
                    if constexpr (K == type_enum::ocp_fp) {
                        // OCP FP: exp=all1, mant=all1-1 (all1/all1 is NaN).
                        const std::uint8_t exp = static_cast<std::uint8_t>(L::exp_mask);
                        const std::uint8_t man = static_cast<std::uint8_t>(L::mant_mask - 1u);
                        return static_cast<std::uint8_t>(sbit | (exp << L::exp_shift) | man);
                    }
                    else if constexpr (K == type_enum::ocp_mx) {
                        // OCP finite: no NaN/Inf; exp=all1, mant=all1 is numeric and used as max finite.
                        const std::uint8_t exp = static_cast<std::uint8_t>(L::exp_mask);
                        const std::uint8_t man = static_cast<std::uint8_t>(L::mant_mask);
                        return static_cast<std::uint8_t>(sbit | (exp << L::exp_shift) | man);
                    }
                    else {
                        // IEEE: exp=all1-1, mant=all1.
                        // FNUZ: exp=all1, mant=all1 (no Inf).
                        const std::uint8_t exp =
                            (K == type_enum::fnuz) ? static_cast<std::uint8_t>(L::exp_mask)
                            : static_cast<std::uint8_t>(L::exp_mask - 1u);
                        const std::uint8_t man = static_cast<std::uint8_t>(L::mant_mask);
                        return static_cast<std::uint8_t>(sbit | (exp << L::exp_shift) | man);
                    }
                }
            }

            // Decode sub-byte bits -> float32.
            [[nodiscard]] static constexpr float decode(std::uint8_t bits) noexcept {
                const std::uint8_t b = static_cast<std::uint8_t>(bits & L::mask);

                // M == 0 has two interpretations:
                // - ocp_mx with E > 0: exponent-only scale (E8M0-like).
                // - otherwise: integer mode (original behavior, plus signed-int fnuz special NaN).
                if constexpr (M == 0) {
                    // --- decode(): ocp_mx exponent-only (E8M0-like) branch replacement ---
                    if constexpr (K == type_enum::ocp_mx && E > 0) {
                        // E8M0-like: the all-ones bit-pattern is the single reserved NaN encoding.
                        if (b == L::mask) {
                            return std::numeric_limits<float>::quiet_NaN();
                        }

                        // Layout:
                        // - Unsigned: bits = [exp]
                        // - Signed  : bits = [sign][exp]
                        const std::uint32_t sign32 = (S > 0) ? ((b >> L::sign_shift) & 1u) ? 0x80000000u : 0u : 0u;

                        const std::uint8_t exp_field = static_cast<std::uint8_t>(b & L::exp_mask);
                        const int e_unbiased = static_cast<int>(exp_field) - bias();

                        // Produce an exact power-of-two float32 using bit construction.
                        // Handle 2^-127 specially (float32 subnormal); this keeps results exact without math.
                        if (e_unbiased == -127) {
                            return std::bit_cast<float>(sign32 | 0x00400000u); // +/-2^-127
                        }
                        if (e_unbiased < -127) {
                            return std::bit_cast<float>(sign32); // underflow to +/-0.0f (should not occur for E8M0-like inputs)
                        }

                        const std::uint32_t exp32 = static_cast<std::uint32_t>(e_unbiased + 127);
                        return std::bit_cast<float>(sign32 | (exp32 << 23)); // mantissa=0 => exact +/-2^e
                    }

                    if constexpr (S > 0 && K == type_enum::fnuz) {
                        // Special requirement: signed integer fnuz, MSB = 1 (others = 0) is treated as NaN.
                        const std::uint8_t msb = static_cast<std::uint8_t>(1u << (L::bits - 1));
                        if (b == msb) {
                            return std::numeric_limits<float>::quiet_NaN();
                        }
                    }

                    if constexpr (S == 0) {
                        return static_cast<float>(b);
                    }
                    else {
                        // Two's complement sign extension within L::bits.
                        const std::uint8_t sh = static_cast<std::uint8_t>(8 - L::bits);
                        const std::int8_t se = static_cast<std::int8_t>(static_cast<std::uint8_t>(b << sh));
                        const std::int8_t v = static_cast<std::int8_t>(se >> sh);
                        return static_cast<float>(v);
                    }
                }

                const std::uint8_t man =
                    (M == 0) ? 0u : static_cast<std::uint8_t>(b & L::mant_mask);
                const std::uint8_t exp =
                    (E == 0) ? 0u : static_cast<std::uint8_t>((b >> L::exp_shift) & L::exp_mask);
                const std::uint8_t sgn =
                    (S == 0) ? 0u : static_cast<std::uint8_t>((b >> L::sign_shift) & 1u);

                const float sign = (sgn == 0u) ? 1.0f : -1.0f;

                // FNUZ float-mode special: canonical NaN and +0 only.
                if constexpr (K == type_enum::fnuz) {
                    if constexpr (S > 0) {
                        if (b == canonical_nan_bits()) {
                            return std::numeric_limits<float>::quiet_NaN();
                        }
                    }
                    if constexpr (E == 0) {
                        if (man == 0u) {
                            return 0.0f;
                        }
                    }
                    else {
                        if (exp == 0u && man == 0u) {
                            return 0.0f;
                        }
                    }
                }

                // exp==all1 handling.
                if constexpr (E > 0) {
                    if (exp == L::exp_mask) {
                        if constexpr (K == type_enum::ieee) {
                            if (man == 0u) {
                                return sign * std::numeric_limits<float>::infinity();
                            }
                            if (sgn && (S > 0)) {
                                return -std::numeric_limits<float>::quiet_NaN();
                            }
                            return std::numeric_limits<float>::quiet_NaN();
                        }
                        else if constexpr (K == type_enum::ocp_fp) {
                            // OCP FP: exp all-ones and mant all-ones is NaN, otherwise treated as normal.
                            if (man == L::mant_mask) {
                                if (sgn && (S > 0)) {
                                    return -std::numeric_limits<float>::quiet_NaN();
                                }
                                return std::numeric_limits<float>::quiet_NaN();
                            }
                        }
                        else {
                            // ocp_mx and fnuz: exp all-ones is treated as normal (finite).
                        }
                    }
                }

                // E == 0: signed fraction encoding: value = sign * (mant / 2^M).
                if constexpr (E == 0) {
                    const float frac = static_cast<float>(man) / static_cast<float>(1u << M);
                    return sign * frac;
                }

                const int b0 = bias();

                // Zero / subnormal.
                if (exp == 0u) {
                    if (man == 0u) {
                        if constexpr (K == type_enum::fnuz) {
                            return 0.0f;
                        }
                        else {
                            return sign * 0.0f;
                        }
                    }

                    const float frac = static_cast<float>(man) / static_cast<float>(1u << M);
                    // value = sign * 2^(1-bias) * frac
                    return sign * std::ldexp(frac, 1 - b0);
                }

                // Normal.
                const float frac = static_cast<float>(man) / static_cast<float>(1u << M);
                const float sig = 1.0f + frac;
                const int e_unb = static_cast<int>(exp) - b0;
                return sign * std::ldexp(sig, e_unb);
            }

            // Encode float32 -> sub-byte bits (nearest, ties-to-even), with kind-specific rules.
            [[nodiscard]] static constexpr std::uint8_t encode(float x) noexcept {
                // (1) Integer mode first.
                if constexpr (M == 0) {
                    // --- encode(): ocp_mx exponent-only (E8M0-like) branch replacement ---
                    if constexpr (K == type_enum::ocp_mx && E > 0) {
                        // E8M0-like conversion rules (with signed support when S > 0):
                        // - NaN encodes to all-ones.
                        // - +/-Inf saturates to the maximum finite exponent (while avoiding the all-ones NaN pattern).
                        // - Zero has no representation; map both +0 and -0 to the minimum exponent (stored = 0, sign = 0).
                        // - Negative finite values are representable only if S > 0 (sign bit present).
                        if (std::isnan(x)) {
                            return L::mask;
                        }

                        if (x == 0.0f || x == -0.0f) {
                            return 0u;
                        }

                        const std::uint32_t xb = std::bit_cast<std::uint32_t>(x);
                        const bool neg = ((xb >> 31) != 0u);

                        if constexpr (S == 0) {
                            if (neg) {
                                return 0u;
                            }
                        }

                        if (std::isinf(x)) {
                            std::uint8_t exp_out = static_cast<std::uint8_t>(L::exp_mask);
                            std::uint8_t out = exp_out;

                            if constexpr (S > 0) {
                                if (neg) {
                                    out = static_cast<std::uint8_t>(out | (1u << L::sign_shift));
                                }
                            }

                            // Ensure we never emit the reserved all-ones NaN pattern.
                            if (out == L::mask) {
                                out = static_cast<std::uint8_t>(L::mask - 1u);
                            }
                            return out;
                        }

                        // Work with |x| via bit-masking to avoid calling fabs().
                        const std::uint32_t axb = xb & 0x7FFFFFFFu;
                        const std::uint32_t exp32 = (axb >> 23) & 0xFFu;
                        const std::uint32_t man32 = axb & 0x007FFFFFu;

                        int e_unbiased = 0;

                        if (exp32 != 0u) {
                            e_unbiased = static_cast<int>(exp32) - 127;
                        }
                        else {
                            // Subnormal: exponent = -149 + floor(log2(mantissa)).
                            if (man32 == 0u) {
                                return 0u;
                            }
                            const int k = 31 - static_cast<int>(std::countl_zero(man32));
                            e_unbiased = -149 + k;
                        }

                        int stored = e_unbiased + bias();

                        // Clamp stored exponent into [0, exp_mask]. The all-ones *full pattern* stays reserved for NaN.
                        if (stored < 0) {
                            stored = 0;
                        }
                        const int max_stored = static_cast<int>(L::exp_mask);
                        if (stored > max_stored) {
                            stored = max_stored;
                        }

                        std::uint8_t out = static_cast<std::uint8_t>(stored) & L::exp_mask;

                        if constexpr (S > 0) {
                            if (neg) {
                                out = static_cast<std::uint8_t>(out | (1u << L::sign_shift));
                            }
                        }

                        // Ensure we never emit the reserved all-ones NaN pattern.
                        if (out == L::mask) {
                            out = static_cast<std::uint8_t>(L::mask - 1u);
                        }

                        return out;
                    }

                    // Original integer-mode behavior (with your signed-int fnuz NaN mapping).
                    if (x == 0.0f || x == -0.0f) {
                        return 0u;
                    }

                    if (std::isnan(x)) {
                        if constexpr (S > 0 && K == type_enum::fnuz) {
                            // Special requirement: signed integer fnuz, NaN maps to MSB = 1 (others = 0).
                            const std::uint8_t msb = static_cast<std::uint8_t>(1u << (L::bits - 1));
                            return msb;
                        }
                        else {
                            return 0u;
                        }
                    }

                    const int bits = L::bits;
                    const bool neg = std::signbit(x);

                    const std::int32_t minv = (S == 0) ? 0 : -(1 << (bits - 1));
                    const std::int32_t maxv = (S == 0) ? ((1 << bits) - 1) : ((1 << (bits - 1)) - 1);

                    if (std::isinf(x)) {
                        const std::int32_t y = neg ? minv : maxv;
                        return static_cast<std::uint8_t>(static_cast<std::uint32_t>(y) & L::mask);
                    }

                    std::int32_t y = rne_f32_to_i32(x);

                    if (y < minv) {
                        y = minv;
                    }
                    if (y > maxv) {
                        y = maxv;
                    }

                    // Store as truncated raw bits in the field width.
                    return static_cast<std::uint8_t>(static_cast<std::uint32_t>(y) & L::mask);
                }

                // (2) NaN.
                if (std::isnan(x)) {
                    if constexpr (K == type_enum::ocp_mx) {
                        // ocp_mx: NaN is not representable; map to deterministic numeric 0.
                        return 0u;
                    }

                    const bool neg_nan = std::signbit(x);

                    if (!neg_nan) {
                        return canonical_nan_bits();
                    }

                    if constexpr (S > 0) {
                        if constexpr (K == type_enum::fnuz) {
                            // fnuz does not distinguish -NaN; map to canonical NaN.
                            return canonical_nan_bits();
                        }
                        // Preserve sign for negative NaN when representable.
                        return static_cast<std::uint8_t>(canonical_nan_bits() | (1u << L::sign_shift));
                    }

                    // Unsigned formats: "negative NaN" maps to NaN.
                    return canonical_nan_bits();
                }

                // (3) Inf.
                if (std::isinf(x)) {
                    const bool neg_inf = std::signbit(x);

                    if constexpr (K == type_enum::ocp_mx) {
                        // ocp_mx: Inf is not representable; saturate to max finite.
                        return max_finite_bits(neg_inf);
                    }

                    if (neg_inf) {
                        if constexpr (S == 0) {
                            // Unsigned formats: negative saturates to 0.
                            return 0u;
                        }
                        if (supports_inf()) {
                            return neg_inf_bits();
                        }
                        return max_finite_bits(true);
                    }
                    else {
                        if (supports_inf()) {
                            return pos_inf_bits();
                        }
                        return max_finite_bits(false);
                    }
                }

                // (4) Unsigned finite negatives => 0.
                if constexpr (S == 0) {
                    if (std::signbit(x)) {
                        return 0u;
                    }
                }

                // (5) Quantize finite values.

                // E == 0: signed fraction mode, clamp by mantissa only.
                if constexpr (E == 0) {
                    const bool neg = std::signbit(x);
                    const float ax = std::fabs(x);

                    // Scale by 2^M and round-to-even to an integer mantissa.
                    const float scaled = std::ldexp(ax, M);
                    std::int32_t mi = rne_f32_to_i32(scaled);

                    if (mi < 0) {
                        mi = 0;
                    }
                    if (mi > static_cast<std::int32_t>(L::mant_mask)) {
                        mi = static_cast<std::int32_t>(L::mant_mask);
                    }

                    std::uint8_t out = static_cast<std::uint8_t>(mi) & L::mant_mask;

                    if constexpr (S > 0) {
                        // Preserve signed zero when it is representable.
                        // Note: For FNUZ, (sign=1, exp=0, mant=0) is the canonical NaN pattern, so a true "-0"
                        // would collide with NaN. Therefore, we only emit signed zero for non-FNUZ kinds.
                        if constexpr (K != type_enum::fnuz) {
                            if (neg) {
                                out = static_cast<std::uint8_t>(out | (1u << L::sign_shift));
                            }
                        }
                    }

                    // For fnuz, avoid generating the canonical NaN pattern from finite numbers.
                    if constexpr (K == type_enum::fnuz) {
                        if constexpr (S > 0) {
                            if (out == canonical_nan_bits()) {
                                out = 0u;
                            }
                        }
                    }

                    return static_cast<std::uint8_t>(out & L::mask);
                }

                // General E > 0 case: quantize based on float32 exponent/significand.
                const bool neg = std::signbit(x);
                const float ax = std::fabs(x);

                // Saturate finite overflow by comparing to decoded max finite.
                // This avoids producing out-of-range exponents and keeps behavior stable.
                const float maxv = std::fabs(decode(max_finite_bits(false)));
                if (ax > maxv) {
                    return max_finite_bits(neg);
                }

                const std::uint32_t ub = std::bit_cast<std::uint32_t>(ax);
                const std::uint32_t exp32 = (ub >> 23) & 0xFFu;
                const std::uint32_t man32 = ub & 0x007FFFFFu;

                const int b0 = bias();

                // Subnormal float32 (or extremely tiny): map via target subnormal formula.
                if (exp32 == 0u) {
                    // mant = round_to_even(ax * 2^(bias-1+M))
                    const float scaled = std::ldexp(ax, (b0 - 1) + M);
                    std::int32_t mi = rne_f32_to_i32(scaled);

                    if (mi <= 0) {
                        return 0u;
                    }
                    if (mi > static_cast<std::int32_t>(L::mant_mask)) {
                        mi = static_cast<std::int32_t>(L::mant_mask);
                    }

                    std::uint8_t out = static_cast<std::uint8_t>(mi) & L::mant_mask;

                    if constexpr (S > 0) {
                        out = static_cast<std::uint8_t>(out | (neg ? (1u << L::sign_shift) : 0u));
                    }
                    return static_cast<std::uint8_t>(out & L::mask);
                }

                // Normal float32: sig24 = 1.mant (24 bits), e = exp32 - 127.
                const std::uint32_t sig24 = 0x00800000u | man32;
                const int e_unbiased = static_cast<int>(exp32) - 127;

                int exp_field = e_unbiased + b0;

                // Too small for normal target -> target subnormal.
                if (exp_field <= 0) {
                    const float scaled = std::ldexp(ax, (b0 - 1) + M);
                    std::int32_t mi = rne_f32_to_i32(scaled);

                    if (mi <= 0) {
                        return 0u;
                    }
                    if (mi > static_cast<std::int32_t>(L::mant_mask)) {
                        mi = static_cast<std::int32_t>(L::mant_mask);
                    }

                    std::uint8_t out = static_cast<std::uint8_t>(mi) & L::mant_mask;
                    if constexpr (S > 0) {
                        out = static_cast<std::uint8_t>(out | (neg ? (1u << L::sign_shift) : 0u));
                    }
                    return static_cast<std::uint8_t>(out & L::mask);
                }

                // Quantize significand from 24 bits -> (1+M) bits with RNE.
                const int shift = 23 - M; // shift >= 1 for supported M.
                std::uint32_t q = rshift_rne(sig24, shift);

                // Rounding overflow: 1.111.. -> 10.000..
                const std::uint32_t overflow = (1u << (M + 1));
                if (q >= overflow) {
                    q >>= 1;
                    exp_field += 1;
                }

                // Exponent overflow: saturate
                const int max_exp_field =
                    (K == type_enum::ieee) ? static_cast<int>(L::exp_mask - 1u)
                                           : static_cast<int>(L::exp_mask);

                if (exp_field > max_exp_field) {
                    return max_finite_bits(neg);
                }

                std::uint8_t man = static_cast<std::uint8_t>(q) & L::mant_mask;
                std::uint8_t exp = static_cast<std::uint8_t>(static_cast<std::uint32_t>(exp_field) & L::exp_mask);

                // IEEE: exp all-ones reserved for Inf/NaN.
                if constexpr (K == type_enum::ieee) {
                    if (exp == L::exp_mask) {
                        return max_finite_bits(neg);
                    }
                }

                // OCP FP: exp all-ones and mant all-ones reserved for NaN; bump down to max finite.
                if constexpr (K == type_enum::ocp_fp) {
                    if (exp == L::exp_mask && man == L::mant_mask) {
                        man = static_cast<std::uint8_t>(L::mant_mask - 1u);
                    }
                }

                std::uint8_t out = static_cast<std::uint8_t>((exp << L::exp_shift) | man);

                if constexpr (S > 0) {
                    out = static_cast<std::uint8_t>(out | (neg ? (1u << L::sign_shift) : 0u));
                }

                // fnuz: avoid generating the canonical NaN pattern from finite values.
                if constexpr (K == type_enum::fnuz) {
                    if constexpr (S > 0) {
                        if (out == canonical_nan_bits()) {
                            out = 0u;
                        }
                    }
                }

                return static_cast<std::uint8_t>(out & L::mask);
            }
        };

        template <int S, int E, int M, type_enum K>
        struct lut {
            using L = layout<S, E, M>;

            [[nodiscard]] static constexpr auto build_fp16_to_sb() noexcept {
                constexpr std::size_t n =
                    static_cast<std::size_t>(std::numeric_limits<std::uint16_t>::max()) + 1u;

                std::array<std::uint8_t, n> t{};

                for (std::size_t i = 0; i < n; ++i) {
                    const std::uint16_t hb = static_cast<std::uint16_t>(i);
                    const std::float16_t h = fp16_from_bits(hb);
                    const float x = static_cast<float>(h);

                    // Keep Inf mapping only if supported; otherwise, encode() defines saturation.
                    if (std::isinf(x) && float_codec<S, E, M, K>::supports_inf()) {
                        if (std::signbit(x)) {
                            t[i] = float_codec<S, E, M, K>::neg_inf_bits();
                        }
                        else {
                            t[i] = float_codec<S, E, M, K>::pos_inf_bits();
                        }
                    }
                    else {
                        t[i] = float_codec<S, E, M, K>::encode(x);
                    }
                }

                return t;
            }

            [[nodiscard]] static constexpr auto build_sb_to_fp16_bits() noexcept {
                constexpr std::size_t n = static_cast<std::size_t>(1u << L::bits);
                std::array<std::uint16_t, n> t{};

                for (std::size_t i = 0; i < n; ++i) {
                    const std::uint8_t b = static_cast<std::uint8_t>(i);
                    const float v = float_codec<S, E, M, K>::decode(b);

                    // Convert to fp16 via standard conversion.
                    // For kinds that decode NaN/Inf, fp16 conversion behavior follows implementation.
                    const std::float16_t h = static_cast<std::float16_t>(v);
                    t[i] = fp16_bits(h);
                }

                return t;
            }

            // Only 2 LUTs in this simplified build.
            static constexpr auto fp16_to_sb = build_fp16_to_sb();
            static constexpr auto sb_to_fp16_bits = build_sb_to_fp16_bits();
        };

    } // namespace detail

    template <int S, int E, int M, type_enum K>
    struct subyte_t {
        using L = detail::layout<S, E, M>;
        using LUT = detail::lut<S, E, M, K>;

        static constexpr int s = S;
        static constexpr int e = E;
        static constexpr int m = M;
        static constexpr type_enum kind = K;

        constexpr subyte_t() noexcept : v_(0) {}

        // Raw bits (masked).
        explicit constexpr subyte_t(std::uint8_t raw_bits) noexcept
            : v_(static_cast<std::uint8_t>(raw_bits& L::mask)) {
        }

        // FP16 -> subyte via LUT (65536-entry).
        explicit constexpr subyte_t(std::float16_t h) noexcept
            : v_(LUT::fp16_to_sb[detail::fp16_bits(h)]) {
        }

        // subyte -> FP16 via LUT (<=256-entry).
        explicit constexpr operator std::float16_t() const noexcept {
            const std::uint16_t hb = LUT::sb_to_fp16_bits[v_];
            return detail::fp16_from_bits(hb);
        }

        [[nodiscard]] constexpr std::uint8_t raw_bits() const noexcept {
            return v_;
        }

    private:
        std::uint8_t v_;
    };

} // namespace subyte

#endif // SUBYTE_HPP
