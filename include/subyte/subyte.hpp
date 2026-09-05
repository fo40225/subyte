/**
 * @file subyte.hpp
 * @brief subyte v2 - Sub-byte floating-point codec library
 *
 * A modern C++23 header-only library providing compile-time generic,
 * zero-runtime-overhead sub-byte floating-point encoding/decoding.
 * Single-byte storage with LUT-based conversions to fp16/bf16.
 *
 * Design principles:
 * - Encode/decode only: arithmetic delegated to hardware fp16/bf16
 * - Fully compile-time: both LUTs are static constexpr, built by integer
 *   bit manipulation only, so conversions work inside constant expressions
 * - Pay-for-what-you-use: LUTs instantiate on first conversion use only
 * - Implicit conversion to 16-bit floats for natural arithmetic
 * - All floating-point behaviors are independent compile-time switches
 *
 * @author subyte
 * @version 0.0.2
 */

#ifndef SUBYTE_HPP
#define SUBYTE_HPP

#include "subyte/version.hpp"

#include <array>
#include <bit>
#include <cstdint>
#include <limits>
#include <type_traits>

// libc++ ships no <stdfloat> at all, so including it unconditionally turns an
// unsupported toolchain into "fatal error: 'stdfloat' file not found" and the
// explanatory diagnostic below is never reached. Probe for the header instead
// and let the feature-test macros be the single place that decides.
#if __has_include(<stdfloat>)
#include <stdfloat>
#endif

#if !defined(__STDCPP_FLOAT16_T__) || !defined(__STDCPP_BFLOAT16_T__)

// The rest of the header is skipped entirely on an unsupported toolchain.
// Emitting the diagnostic and then letting the body be parsed anyway buries
// this message under a hundred cascading template errors.
#error "subyte requires the C++23 extended floating-point types std::float16_t and std::bfloat16_t from <stdfloat>. GCC 13 or newer provides them. Clang does not implement P1467R9 as of Clang 22, and MSVC ships an intentionally empty <stdfloat>."

#else

namespace subyte {

// ============================================================================
// section 2.1 Enumeration types
// ============================================================================

// NaN encoding scheme
enum class nan_enc : std::uint8_t {
    none,   // No NaN representation; NaN input maps to 0
    ieee,   // exp=all-1, mant!=0 (multiple NaN bit-patterns)
    ocp,    // exp=all-1, mant=all-1 (single canonical NaN)
    fnuz    // sign=1, exp=0, mant=0 (single canonical NaN)
};

// Rounding modes - all deterministic modes known in hardware/software/IEEE 754
enum class round_mode : std::uint8_t {
    // IEEE 754-2019 (5 modes)
    rne,    // roundTiesToEven - IEEE default
    rtz,    // roundTowardZero - truncation
    rtp,    // roundTowardPositive - ceiling
    rtn,    // roundTowardNegative - floor
    rmm,    // roundTiesToAway - ties to max magnitude
    // Non-IEEE deterministic
    rto     // Round to Odd (jamming) - avoids double-rounding
};

// Overflow behavior (value exceeds target range)
enum class overflow_mode : std::uint8_t {
    error,       // Conversion does not exist - compile error
    saturate,    // Clamp to max/min finite representable value
    saturate_nan,// Overflow -> NaN
    wrap,        // Modular wrap-around
    inf          // Return +/-Inf (requires has_inf)
};

// Underflow behavior (result is subnormal)
enum class underflow_mode : std::uint8_t {
    gradual,     // Keep subnormals - IEEE 754 default
    ftz          // Flush To Zero: subnormal results -> zero
};

// Tininess detection (IEEE 754 leaves this implementation-defined)
enum class tininess_mode : std::uint8_t {
    after_rounding,  // Detect underflow after rounding (most hardware)
    before_rounding  // Detect underflow before rounding
};

// FTZ sign behavior (when flushing subnormals to zero)
enum class ftz_sign : std::uint8_t {
    preserve,   // Flush to +/-0 preserving sign
    positive    // Always flush to +0
};

// Input denormal handling
enum class denorm_input : std::uint8_t {
    ieee,       // Treat subnormal inputs normally - IEEE 754 default
    daz         // Denormals Are Zero: subnormal inputs -> +/-0 before conversion
};

// NaN sign behavior on encode
enum class nan_sign : std::uint8_t {
    canonical,  // All NaN -> single canonical NaN, sign ignored
    preserve    // Preserve input NaN sign bit when encoding
};

// ============================================================================
// section 2.2 fp_config (C++20 structural NTTP)
// ============================================================================

struct fp_config {
    static constexpr int auto_bias = -1;

    // Format definition (5)
    int            bias         = auto_bias;
    bool           has_inf      = true;
    nan_enc        nan          = nan_enc::ieee;
    bool           has_neg_zero = true;
    bool           has_subnorm  = true;

    // Rounding (1)
    round_mode     round        = round_mode::rne;

    // Overflow (1)
    overflow_mode  overflow     = overflow_mode::saturate;

    // Underflow & subnormal handling (4)
    underflow_mode underflow    = underflow_mode::gradual;
    tininess_mode  tininess     = tininess_mode::after_rounding;
    ftz_sign       ftz_sign_    = ftz_sign::preserve;
    denorm_input   denorm_in    = denorm_input::ieee;

    // NaN behavior (1)
    nan_sign       nan_sign_    = nan_sign::canonical;
};

// ============================================================================
// Forward declarations
// ============================================================================

template <int S, int E, int M, fp_config Config = {}>
struct subyte_t;

// ============================================================================
// section 5.2 traits (forward declaration for use in subyte_t)
// ============================================================================

template <typename T>
struct traits; // Primary undefined; specialized for subyte_t

// ============================================================================
// Namespace detail - implementation helpers
// ============================================================================

namespace detail {

// Compute effective bias for a format
template <int E, fp_config Config>
[[nodiscard]] constexpr int compute_bias() noexcept {
    if constexpr (Config.bias != fp_config::auto_bias) {
        return Config.bias;
    } else {
        if constexpr (E == 0) {
            return 0;
        } else {
            return (1 << (E - 1)) - 1;
        }
    }
}

// Check if format range fits in fp16 (max value <= 65504)
template <int S, int E, int M, fp_config Config>
[[nodiscard]] constexpr bool fits_in_fp16() noexcept {
    if constexpr (E == 0) {
        // Integer or fixed-point mode
        return true; // Always fits in fp16 range
    } else {
        constexpr int bias = compute_bias<E, Config>();
        constexpr int max_exp_bits = (1 << E) - 1;

        // For formats with Inf, max finite exponent is max_exp_bits - 1
        // For formats without Inf, max exponent is max_exp_bits
        constexpr int max_finite_exp = Config.has_inf ? (max_exp_bits - 1) : max_exp_bits;
        constexpr int max_unbiased_exp = max_finite_exp - bias;

        // fp16 max is 2^15 * (1 + 1023/1024) ~= 65504
        // Max unbiased exponent in fp16 is 15 (for finite values)
        // Conservative check: max_unbiased_exp <= 15
        return max_unbiased_exp <= 15;
    }
}

// Select bridge type: fp16 if range fits, otherwise bf16
template <int S, int E, int M, fp_config Config>
struct bridge_type_selector {
    using type = std::conditional_t<fits_in_fp16<S, E, M, Config>(),
                                     std::float16_t,
                                     std::bfloat16_t>;
};

template <int S, int E, int M, fp_config Config>
using bridge_t = typename bridge_type_selector<S, E, M, Config>::type;

// ============================================================================
// Exact value decomposition
//
// Every value handled by this library (a sub-byte pattern or a 16-bit bridge
// pattern) is decomposed into an exact integer triple:
//
//     magnitude = sig * 2^exp        (sig == 0 means zero)
//
// The bridge formats (fp16: 11-bit significand, bf16: 8-bit significand) and
// every S/E/M sub-byte format have significands of at most a few bits, so this
// representation is exact and needs no floating-point arithmetic at all.
// That is what makes both tables usable in a constant expression: design section 3.4
// prescribes bit-level table construction, and std::bit_cast is the only
// language facility required - no <cmath> function is involved anywhere.
// ============================================================================

enum class fp_kind : std::uint8_t {
    finite,
    infinite,
    not_a_number
};

struct fp_parts {
    std::uint32_t sig       = 0;      // Integral significand; 0 means zero
    int           exp       = 0;      // Binary exponent: magnitude = sig * 2^exp
    bool          neg       = false;  // Sign bit (meaningful even when sig == 0)
    bool          subnormal = false;  // Value was subnormal in its source format
    fp_kind       kind      = fp_kind::finite;
};

// Layout description of the 16-bit bridge formats
template <typename T>
struct bridge_format;

template <>
struct bridge_format<std::float16_t> {
    static constexpr int exp_bits  = 5;
    static constexpr int mant_bits = 10;
    static constexpr int bias      = 15;
};

template <>
struct bridge_format<std::bfloat16_t> {
    static constexpr int exp_bits  = 8;
    static constexpr int mant_bits = 7;
    static constexpr int bias      = 127;
};

// ============================================================================
// Integer rounding core - the single place where round_mode is interpreted
//
// The exact magnitude is sig * 2^exp; the destination grid has step 2^q.
// Returns n such that the rounded magnitude is exactly n * 2^q.
//
//   rne  round to nearest, ties to even n (IEEE 754 default)
//   rtz  truncate toward zero  (always the smaller magnitude)
//   rtp  toward +infinity      (larger magnitude only for positive values)
//   rtn  toward -infinity      (larger magnitude only for negative values)
//   rmm  round to nearest, ties away from zero
//   rto  round to odd: when inexact, force the low bit of n to 1 (jamming)
// ============================================================================

template <round_mode R>
[[nodiscard]] constexpr std::uint64_t round_quantum(std::uint64_t sig, int exp,
                                                    int q, bool neg) noexcept {
    if (sig == 0u) {
        return 0u;
    }
    if (exp >= q) {
        // The value already is an exact multiple of the destination step.
        return sig << (exp - q);
    }

    const int shift = q - exp;                          // >= 1
    const std::uint64_t trunc = (shift >= 64) ? 0u : (sig >> shift);

    // Classify the discarded part against half a step:
    //   cmp < 0 below half, cmp == 0 exactly half, cmp > 0 above half.
    // shift >= 64 implies sig < 2^63 <= half, i.e. below half and inexact.
    int  cmp   = -1;
    bool exact = false;
    if (shift < 64) {
        const std::uint64_t rem  = sig & ((std::uint64_t{1} << shift) - 1u);
        const std::uint64_t half = std::uint64_t{1} << (shift - 1);
        cmp   = (rem > half) ? 1 : ((rem == half) ? 0 : -1);
        exact = (rem == 0u);
    }

    if constexpr (R == round_mode::rto) {
        // Jamming: an inexact result must have an odd significand.
        return exact ? trunc : (trunc | 1u);
    } else {
        bool up = false;
        if constexpr (R == round_mode::rne) {
            up = (cmp > 0) || (cmp == 0 && (trunc & 1u) != 0u);
        } else if constexpr (R == round_mode::rmm) {
            up = (cmp >= 0);
        } else if constexpr (R == round_mode::rtz) {
            up = false;
        } else if constexpr (R == round_mode::rtp) {
            up = !neg && !exact;    // toward +inf grows positive magnitudes only
        } else if constexpr (R == round_mode::rtn) {
            up = neg && !exact;     // toward -inf grows negative magnitudes only
        }
        return trunc + (up ? 1u : 0u);
    }
}

// ============================================================================
// Round an exact magnitude onto a binary floating-point value grid.
//
// Returns the "biased significand" field: the integer whose low `mant` bits
// are the mantissa field and whose remaining bits are the exponent field.
//
//     field <  2^mant   -> subnormal, magnitude = field * 2^(1-bias-mant)
//     field >= 2^mant   -> normal, exponent field = field >> mant
//
// Mantissa carry-out is absorbed by the (k-1) << mant term, so crossing a
// binade boundary while rounding needs no special case. `subnorm_ok == false`
// selects the grid {0, 2^(1-bias)}, the value set of a format declared
// without subnormals.
// ============================================================================

template <round_mode R>
[[nodiscard]] constexpr std::uint64_t round_field(std::uint32_t sig, int exp,
                                                  int mant, int bias, bool neg,
                                                  bool subnorm_ok) noexcept {
    if (sig == 0u) {
        return 0u;
    }
    const int e_val = std::bit_width(sig) - 1 + exp;    // floor(log2(magnitude))
    const int k_nat = e_val + bias;                     // natural exponent field

    if (k_nat <= 0) {
        if (subnorm_ok) {
            // One fixed step 2^(1-bias-mant) across the whole subnormal range.
            return round_quantum<R>(sig, exp, 1 - bias - mant, neg);
        }
        // No subnormals: the only candidates are 0 and the smallest normal.
        return round_quantum<R>(sig, exp, 1 - bias, neg) << mant;
    }

    const std::uint64_t n = round_quantum<R>(sig, exp, k_nat - bias - mant, neg);
    return (static_cast<std::uint64_t>(k_nat - 1) << mant) + n;
}

// ============================================================================
// Bridge format <-> exact parts
// ============================================================================

template <typename Bridge>
[[nodiscard]] constexpr fp_parts bridge_to_parts(std::uint16_t bits) noexcept {
    using fmt = bridge_format<Bridge>;
    constexpr unsigned exp_all   = (1u << fmt::exp_bits) - 1u;
    constexpr unsigned mant_mask = (1u << fmt::mant_bits) - 1u;

    fp_parts p{};
    p.neg = (bits >> 15) != 0u;

    const unsigned ef = (static_cast<unsigned>(bits) >> fmt::mant_bits) & exp_all;
    const unsigned mf = static_cast<unsigned>(bits) & mant_mask;

    if (ef == exp_all) {
        p.kind = (mf == 0u) ? fp_kind::infinite : fp_kind::not_a_number;
        return p;
    }
    if (ef == 0u) {
        p.sig       = mf;
        p.exp       = 1 - fmt::bias - fmt::mant_bits;
        p.subnormal = (mf != 0u);
    } else {
        p.sig = mf | (1u << fmt::mant_bits);
        p.exp = static_cast<int>(ef) - fmt::bias - fmt::mant_bits;
    }
    return p;
}

// Encode exact parts into a 16-bit bridge pattern (round to nearest, ties to
// even). Every value produced by a sub-byte decode has at most 8 significant
// bits (fp16 holds 11, bf16 holds 8), so this rounding never actually fires on
// the decode path - the bridge value is always exact.
template <typename Bridge>
[[nodiscard]] constexpr std::uint16_t parts_to_bridge(const fp_parts& p) noexcept {
    using fmt = bridge_format<Bridge>;
    constexpr unsigned exp_all  = (1u << fmt::exp_bits) - 1u;
    constexpr unsigned inf_mag  = exp_all << fmt::mant_bits;
    constexpr unsigned sign_bit = 1u << 15;

    const unsigned sign = p.neg ? sign_bit : 0u;

    if (p.kind == fp_kind::not_a_number) {
        // Quiet NaN: exponent all ones, mantissa MSB set.
        return static_cast<std::uint16_t>(sign | inf_mag | (1u << (fmt::mant_bits - 1)));
    }
    if (p.kind == fp_kind::infinite) {
        return static_cast<std::uint16_t>(sign | inf_mag);
    }

    const std::uint64_t field =
        round_field<round_mode::rne>(p.sig, p.exp, fmt::mant_bits, fmt::bias, p.neg, true);

    if (field >= inf_mag) {
        return static_cast<std::uint16_t>(sign | inf_mag);   // overflow -> infinity
    }
    return static_cast<std::uint16_t>(sign | static_cast<unsigned>(field));
}

// ============================================================================
// Sub-byte format layout
// ============================================================================

template <int S, int E, int M, fp_config Config>
struct sb_layout {
    static constexpr int B = S + E + M;

    static constexpr unsigned full_mask = (1u << B) - 1u;
    static constexpr unsigned mag_mask  = (1u << (E + M)) - 1u;
    static constexpr unsigned sign_mask = (S == 1) ? (1u << (E + M)) : 0u;
    static constexpr unsigned mant_mask = (M > 0) ? ((1u << M) - 1u) : 0u;
    static constexpr unsigned exp_all   = (E > 0) ? ((1u << E) - 1u) : 0u;
    static constexpr unsigned inf_mag   = exp_all << M;

    static constexpr int bias = compute_bias<E, Config>();
};

// Is this magnitude field (sign bit excluded) a NaN pattern?
// nan_enc::fnuz is absent on purpose: its NaN is a sign-bit pattern.
template <int S, int E, int M, fp_config Config>
[[nodiscard]] constexpr bool mag_is_nan(unsigned mag) noexcept {
    using L = sb_layout<S, E, M, Config>;
    if constexpr (Config.nan == nan_enc::ieee && E > 0 && M > 0) {
        return ((mag >> M) == L::exp_all) && ((mag & L::mant_mask) != 0u);
    } else if constexpr (Config.nan == nan_enc::ocp && E > 0) {
        if constexpr (M > 0) {
            return mag == (L::inf_mag | L::mant_mask);
        } else {
            return mag == L::exp_all;
        }
    } else {
        return false;
    }
}

template <int S, int E, int M, fp_config Config>
[[nodiscard]] constexpr bool mag_is_inf(unsigned mag) noexcept {
    using L = sb_layout<S, E, M, Config>;
    if constexpr (Config.has_inf && E > 0) {
        return mag == L::inf_mag;
    } else {
        (void)mag;
        return false;
    }
}

// Top of the contiguous run of finite magnitudes that starts at zero, found
// with the very predicates the decoder uses so that encode and decode can
// never disagree about which patterns are finite. Scanning up rather than down
// matters for formats whose Inf/NaN patterns are not all at the top (e.g.
// has_inf with nan_enc::ocp, where exp=all-1 holds Inf, then finite values,
// then NaN): the encoder addresses values by exponent field, so it must stop
// below the first hole in the value set.
template <int S, int E, int M, fp_config Config>
[[nodiscard]] constexpr unsigned compute_max_finite_mag() noexcept {
    constexpr unsigned top = sb_layout<S, E, M, Config>::mag_mask;
    unsigned m = 0u;
    while (m < top && !mag_is_nan<S, E, M, Config>(m + 1u)
                   && !mag_is_inf<S, E, M, Config>(m + 1u)) {
        ++m;
    }
    return m;
}

// Canonical NaN magnitude field (fnuz encodes NaN in the sign bit instead).
template <int S, int E, int M, fp_config Config>
[[nodiscard]] constexpr unsigned compute_nan_mag() noexcept {
    using L = sb_layout<S, E, M, Config>;
    if constexpr (Config.nan == nan_enc::ieee && E > 0 && M > 0) {
        return L::inf_mag | 1u;
    } else if constexpr (Config.nan == nan_enc::ocp && E > 0) {
        return (M > 0) ? (L::inf_mag | L::mant_mask) : L::exp_all;
    } else {
        return 0u;
    }
}

template <int S, int E, int M, fp_config Config>
inline constexpr unsigned max_finite_mag_v = compute_max_finite_mag<S, E, M, Config>();

template <int S, int E, int M, fp_config Config>
inline constexpr unsigned nan_mag_v = compute_nan_mag<S, E, M, Config>();

// ============================================================================
// Decode a sub-byte bit pattern into exact parts
// ============================================================================

template <int S, int E, int M, fp_config Config>
[[nodiscard]] constexpr fp_parts subyte_to_parts(std::uint8_t raw) noexcept {
    using L = sb_layout<S, E, M, Config>;
    const unsigned bits = static_cast<unsigned>(raw) & L::full_mask;

    fp_parts p{};

    if constexpr (E == 0) {
        // Integer / fixed-point mode: the whole pattern is an integer.
        if constexpr (S == 1) {
            if ((bits & L::sign_mask) != 0u) {          // two's complement
                p.neg = true;
                p.sig = (L::full_mask + 1u - bits) & L::full_mask;
            } else {
                p.sig = bits;
            }
        } else {
            p.sig = bits;
        }
        return p;
    } else {
        const unsigned sign = (S == 1) ? (bits & L::sign_mask) : 0u;
        const unsigned ef   = (bits >> M) & L::exp_all;
        const unsigned mf   = bits & L::mant_mask;

        // NaN
        bool is_nan = false;
        if constexpr (Config.nan == nan_enc::ieee && M > 0) {
            is_nan = (ef == L::exp_all) && (mf != 0u);
        } else if constexpr (Config.nan == nan_enc::ocp) {
            is_nan = (M > 0) ? ((ef == L::exp_all) && (mf == L::mant_mask))
                             : (ef == L::exp_all);
        } else if constexpr (Config.nan == nan_enc::fnuz && S == 1) {
            is_nan = (sign != 0u) && (ef == 0u) && (mf == 0u);
        }
        if (is_nan) {
            p.kind = fp_kind::not_a_number;
            return p;
        }

        // Infinity
        if constexpr (Config.has_inf) {
            if (ef == L::exp_all && mf == 0u) {
                p.kind = fp_kind::infinite;
                p.neg  = (sign != 0u);
                return p;
            }
        }

        const bool neg = (S == 1) && (sign != 0u);

        // Zero (a negative zero collapses to +0 when the format has no -0)
        // Exception: M=0 exponent-only formats without subnormals have no zero
        // representation (e.g., e8m0). For those, exponent field 0 is a normal value.
        if (ef == 0u && mf == 0u) {
            if constexpr (M == 0 && !Config.has_subnorm) {
                // No zero representation; treat as normal value with exponent field 0
                p.sig = 1u;  // Implicit bit for M=0 format
                p.exp = 0 - L::bias;  // exponent = ef - bias (no mantissa shift for M=0)
                p.neg = neg;
                return p;
            } else {
                p.neg = neg && Config.has_neg_zero;
                return p;
            }
        }

        if (ef == 0u) {
            // Subnormal; denorm_input::daz flushes it to a signed zero.
            if constexpr (Config.denorm_in == denorm_input::daz) {
                p.neg = neg && Config.has_neg_zero;
                return p;
            } else {
                p.sig       = mf;
                p.exp       = 1 - L::bias - M;
                p.subnormal = true;
            }
        } else {
            p.sig = mf | (1u << M);
            p.exp = static_cast<int>(ef) - L::bias - M;
        }
        p.neg = neg;
        return p;
    }
}

// ============================================================================
// Encode exact parts into a sub-byte bit pattern
//
// This is the single place where round / overflow / underflow / tininess /
// ftz_sign_ / denorm_in / nan_sign_ are interpreted (design section 4.4). Everything
// is integer arithmetic, so a call is a constant expression and the whole
// table can be baked into .rodata.
// ============================================================================

template <int S, int E, int M, fp_config Config>
[[nodiscard]] constexpr std::uint8_t encode_parts(const fp_parts& p) noexcept {
    using L = sb_layout<S, E, M, Config>;
    std::uint32_t sig = p.sig;
    constexpr unsigned max_finite = max_finite_mag_v<S, E, M, Config>;

    const unsigned sign = (S == 1 && p.neg) ? L::sign_mask : 0u;

    // The three exceptional results are folded once, up front: every branch
    // below is then a plain selection, which keeps the constant evaluation of
    // the 65536-entry table cheap.

    // Canonical NaN result, honouring nan_sign_ (nan_enc::none leaves it zero).
    unsigned nan_out = 0u;
    if constexpr (Config.nan == nan_enc::fnuz && S == 1) {
        nan_out = L::sign_mask;
    } else if constexpr (Config.nan != nan_enc::none) {
        nan_out = nan_mag_v<S, E, M, Config>;
        if constexpr (S == 1) {
            if (Config.nan_sign_ == nan_sign::preserve) {
                nan_out |= sign;
            }
        }
    }

    // ---- NaN input -------------------------------------------------------
    if (p.kind == fp_kind::not_a_number) {
        return static_cast<std::uint8_t>(nan_out);
    }

    // Clamp to the extreme representable value on the side of the value.
    // Integer formats are two's complement, so the negative extreme is -2^M
    // (bit pattern 2^M) rather than a sign/magnitude combination, and a format
    // without a sign bit clamps downwards to zero.
    unsigned sat_out = max_finite | sign;
    if constexpr (E == 0 || S == 0) {
        sat_out = p.neg ? (S == 1 ? L::sign_mask : 0u) : max_finite;
    }

    // Result for a magnitude that exceeds the format. overflow_mode::wrap is
    // not folded here because it needs the rounded field, which is not
    // available yet (and does not exist at all for an infinite input, where
    // wrap falls back to saturation).
    unsigned ovf_out = sat_out;
    if constexpr (Config.overflow == overflow_mode::inf) {
        ovf_out = L::inf_mag | sign;
    } else if constexpr (Config.overflow == overflow_mode::saturate_nan) {
        ovf_out = (Config.nan == nan_enc::none) ? sat_out : nan_out;
    }

    // ---- Infinity input --------------------------------------------------
    if (p.kind == fp_kind::infinite) {
        if constexpr (Config.has_inf) {
            return static_cast<std::uint8_t>(L::inf_mag | sign);
        } else {
            return static_cast<std::uint8_t>(ovf_out);
        }
    }

    // ---- denorm_input::daz: a subnormal input becomes a signed zero -------
    if constexpr (Config.denorm_in == denorm_input::daz) {
        if (p.subnormal) {
            sig = 0u;
        }
    }

    const unsigned zero_sign = (S == 1 && Config.has_neg_zero) ? sign : 0u;

    if (sig == 0u) {
        return static_cast<std::uint8_t>(zero_sign);
    }

    // A format without a sign bit cannot represent a negative value: it clamps
    // to the smallest representable value, zero. Integer formats under
    // overflow_mode::wrap keep the modular result instead.
    if constexpr (S == 0) {
        if (p.neg && !(E == 0 && Config.overflow == overflow_mode::wrap)) {
            return 0u;
        }
    }

    const int e_val = std::bit_width(sig) - 1 + p.exp;      // floor(log2(magnitude))

    if constexpr (E == 0) {
        // ---- Integer / fixed-point mode ----------------------------------
        constexpr long long max_int = (1LL << M) - 1;
        constexpr long long min_int = (S == 1) ? -(1LL << M) : 0LL;

        // e_val >= 40 is far outside any 8-bit range and would overflow the
        // shift in round_quantum, so it is short-circuited here.
        const bool huge = (e_val >= 40);
        long long v = 0;
        if (huge) {
            v = p.neg ? min_int : max_int;
        } else {
            const long long n = static_cast<long long>(
                round_quantum<Config.round>(sig, p.exp, 0, p.neg));
            v = p.neg ? -n : n;
        }

        if (huge || v > max_int || v < min_int) {
            if constexpr (Config.overflow == overflow_mode::wrap) {
                if (!huge) {
                    return static_cast<std::uint8_t>(
                        static_cast<unsigned long long>(v) & L::full_mask);
                }
                v = p.neg ? min_int : max_int;
            } else if constexpr (Config.overflow == overflow_mode::saturate_nan &&
                                 Config.nan != nan_enc::none) {
                return static_cast<std::uint8_t>(nan_out);
            } else {
                v = p.neg ? min_int : max_int;
            }
        }
        return static_cast<std::uint8_t>(static_cast<unsigned long long>(v) & L::full_mask);
    } else {
        // ---- Floating-point mode -----------------------------------------
        // Tininess: before rounding the exact value decides, after rounding the
        // delivered result decides. They differ exactly when a value below the
        // smallest normal rounds up to it. (IEEE 754 defines tininess for the
        // underflow flag; this library has no flags, so it is used to decide
        // whether flush-to-zero applies.)
        const bool tiny_before = (e_val + L::bias) <= 0;   // exact value < 2^(1-bias)

        const std::uint64_t field = round_field<Config.round>(
            sig, p.exp, M, L::bias, p.neg, Config.has_subnorm);

        const bool tiny_after = field < (std::uint64_t{1} << M);  // result is subnormal

        const bool tiny = (Config.tininess == tininess_mode::before_rounding)
                              ? tiny_before
                              : tiny_after;

        if constexpr (Config.underflow == underflow_mode::ftz) {
            if (tiny) {
                if constexpr (S == 1) {
                    if (Config.ftz_sign_ == ftz_sign::preserve) {
                        return static_cast<std::uint8_t>(zero_sign);
                    }
                }
                return 0u;                                // ftz_sign::positive
            }
        }

        if (field == 0u) {
            return static_cast<std::uint8_t>(zero_sign);
        }
        // `field` is the result rounded with an unbounded exponent range, so
        // comparing it against the largest finite field is exactly IEEE 754's
        // overflow condition.
        if (field > max_finite) {
            if constexpr (Config.overflow == overflow_mode::wrap) {
                return static_cast<std::uint8_t>((static_cast<unsigned>(field) & L::mag_mask) | sign);
            } else {
                return static_cast<std::uint8_t>(ovf_out);
            }
        }
        return static_cast<std::uint8_t>(static_cast<unsigned>(field) | sign);
    }
}

// ============================================================================
// section 3.1 LUTs - decoupled from storage, static constexpr, .rodata only
//
// Declaring a subyte_t instantiates none of this: a static data member of a
// class template is instantiated only when it is used.
// ============================================================================

template <int S, int E, int M, fp_config Config, typename BridgeType>
[[nodiscard]] constexpr auto build_decode_table() noexcept {
    constexpr std::size_t n = std::size_t{1} << (S + E + M);
    std::array<BridgeType, n> t{};
    for (std::size_t i = 0; i < n; ++i) {
        const fp_parts p = subyte_to_parts<S, E, M, Config>(static_cast<std::uint8_t>(i));
        t[i] = std::bit_cast<BridgeType>(parts_to_bridge<BridgeType>(p));
    }
    return t;
}

template <int S, int E, int M, fp_config Config, typename BridgeType>
[[nodiscard]] constexpr auto build_encode_table() noexcept {
    std::array<std::uint8_t, 65536> t{};
    for (std::size_t i = 0; i < 65536u; ++i) {
        const fp_parts p = bridge_to_parts<BridgeType>(static_cast<std::uint16_t>(i));
        t[i] = encode_parts<S, E, M, Config>(p);
    }
    return t;
}

// Decode LUT: subyte -> bridge type (2^B entries)
template <int S, int E, int M, fp_config Config, typename BridgeType>
struct decode_lut {
    using bridge_type = BridgeType;
    static constexpr int B = S + E + M;
    static constexpr std::size_t size = std::size_t{1} << B;

    static constexpr auto table = build_decode_table<S, E, M, Config, BridgeType>();
};

// Encode LUT: bridge type -> subyte (65536 entries)
template <int S, int E, int M, fp_config Config, typename BridgeType>
struct encode_lut {
    using bridge_type = BridgeType;
    static constexpr std::size_t size = 65536;

    static constexpr auto table = build_encode_table<S, E, M, Config, BridgeType>();
};

// subyte -> subyte LUT (2^B entries; no 64 KB table is involved).
// The source value crosses over as an exact integer triple. That is equivalent
// to routing it through a bridge type - every sub-byte value has at most 8
// significant bits and is therefore exact in both fp16 and bf16 - while
// staying independent of which bridge either side happens to select.
template <typename FromSubyte, typename ToSubyte>
[[nodiscard]] constexpr auto build_convert_table() noexcept {
    constexpr std::size_t n = std::size_t{1} << FromSubyte::bit_width;
    std::array<std::uint8_t, n> t{};
    for (std::size_t i = 0; i < n; ++i) {
        const fp_parts p = subyte_to_parts<FromSubyte::sign_bits,
                                           FromSubyte::exponent_bits,
                                           FromSubyte::mantissa_bits,
                                           FromSubyte::config>(static_cast<std::uint8_t>(i));
        t[i] = encode_parts<ToSubyte::sign_bits,
                            ToSubyte::exponent_bits,
                            ToSubyte::mantissa_bits,
                            ToSubyte::config>(p);
    }
    return t;
}

template <typename FromSubyte, typename ToSubyte>
struct subyte_convert_lut {
    static constexpr std::size_t size = std::size_t{1} << FromSubyte::bit_width;

    static constexpr auto table = build_convert_table<FromSubyte, ToSubyte>();
};


} // namespace detail

// ============================================================================
// section 2.3 subyte_t main template
// ============================================================================

template <int S, int E, int M, fp_config Config>
struct subyte_t {
    // Storage
    std::uint8_t v_;

    // Type traits
    static constexpr int sign_bits = S;
    static constexpr int exponent_bits = E;
    static constexpr int mantissa_bits = M;
    static constexpr int bit_width = S + E + M;
    static constexpr fp_config config = Config;
    static constexpr int bias = detail::compute_bias<E, Config>();

    // Bridge type selection (section 4)
    using bridge_type = detail::bridge_t<S, E, M, Config>;

    // section 2.4 Constraints
    static_assert(S == 0 || S == 1, "S must be 0 or 1");
    static_assert(E >= 0, "E must be non-negative");
    static_assert(M >= 0, "M must be non-negative");
    static_assert(bit_width >= 1 && bit_width <= 8, "Total bit-width must be in [1, 8]");
    static_assert(!Config.has_inf || E > 0, "Inf requires E > 0");
    static_assert(Config.nan != nan_enc::ieee || (E > 0 && M > 0), "IEEE NaN requires E > 0 and M > 0");
    static_assert(Config.nan != nan_enc::ocp || E > 0, "OCP NaN requires E > 0");
    static_assert(Config.nan != nan_enc::fnuz || S == 1, "FNUZ NaN requires S == 1");
    static_assert(!(Config.has_inf && Config.nan != nan_enc::none && Config.nan != nan_enc::fnuz) || M > 0,
                  "Inf + NaN (IEEE/OCP) requires M > 0 to distinguish them (except FNUZ which uses sign bit)");
    static_assert(Config.overflow != overflow_mode::inf || Config.has_inf,
                  "overflow_mode::inf requires has_inf == true");

    // Raw tag type for bit-level construction
    struct raw_t {};

    // section 4.1 Constructors and conversions

    // Default constructor (zero)
    constexpr subyte_t() noexcept : v_(0) {}

    // Raw bits constructor
    explicit constexpr subyte_t(raw_t, std::uint8_t bits) noexcept : v_(bits) {}

    // Conversion from bridge type (encode)
    // Only available if overflow mode is not 'error'
    constexpr subyte_t(bridge_type x) noexcept
        requires (Config.overflow != overflow_mode::error)
        : v_(0)
    {
        const std::uint16_t bits = std::bit_cast<std::uint16_t>(x);
        // Steady state: one array index into a .rodata table. No guard, no branch.
        v_ = detail::encode_lut<S, E, M, Config, bridge_type>::table[bits];
    }

    // Conversion from any floating-point type (except bridge_type itself)
    // C++23 [conv.double] only allows implicit conversion to a floating-point
    // type of greater-or-equal rank, so double -> std::float16_t is not a
    // standard conversion and the chain in design.md 4.2 cannot form on its
    // own. This entry point restores the documented behaviour. It adds no
    // table: it narrows to bridge_type and reuses the existing encode LUT.
    template <typename F>
        requires std::is_floating_point_v<F> && (!std::same_as<F, bridge_type>) &&
                 (Config.overflow != overflow_mode::error)
    constexpr subyte_t(F value) noexcept : subyte_t(static_cast<bridge_type>(value)) {}

    // Conversion to bridge type (decode)
    [[nodiscard]] constexpr operator bridge_type() const noexcept {
        constexpr int B = bit_width;
        constexpr std::uint8_t mask = (B == 8) ? 0xFF : ((1u << B) - 1u);
        const std::uint8_t bits = v_ & mask;
        return detail::decode_lut<S, E, M, Config, bridge_type>::table[bits];
    }

    // Conversion from another subyte_t (section 4.1, its own small pair table)
    template <int S2, int E2, int M2, fp_config C2>
    constexpr subyte_t(subyte_t<S2, E2, M2, C2> other) noexcept
        requires (Config.overflow != overflow_mode::error &&
                  !(S == S2 && E == E2 && M == M2 && Config.bias == C2.bias &&
                    Config.has_inf == C2.has_inf && Config.nan == C2.nan &&
                    Config.has_neg_zero == C2.has_neg_zero && Config.has_subnorm == C2.has_subnorm &&
                    Config.round == C2.round && Config.overflow == C2.overflow &&
                    Config.underflow == C2.underflow && Config.tininess == C2.tininess &&
                    Config.ftz_sign_ == C2.ftz_sign_ && Config.denorm_in == C2.denorm_in &&
                    Config.nan_sign_ == C2.nan_sign_))
        : v_(0)
    {
        // section 3.2: one 2^B-entry table per pair, not the 64 KB encode table.
        v_ = detail::subyte_convert_lut<subyte_t<S2, E2, M2, C2>, subyte_t>::table[other.raw_bits()];
    }

    // Raw bits accessor
    [[nodiscard]] constexpr std::uint8_t raw_bits() const noexcept {
        constexpr int B = bit_width;
        constexpr std::uint8_t mask = (B == 8) ? 0xFF : ((1u << B) - 1u);
        return v_ & mask;
    }
};

// Size and alignment checks
static_assert(sizeof(subyte_t<1,4,3>) == 1);
static_assert(alignof(subyte_t<1,4,3>) == 1);
static_assert(std::is_trivially_copyable_v<subyte_t<1,4,3>>);

// ============================================================================
// section 5.3 Classification functions (constexpr, no LUT instantiation)
// ============================================================================

template <int S, int E, int M, fp_config Config>
[[nodiscard]] constexpr bool isnan(subyte_t<S, E, M, Config> x) noexcept {
    const std::uint8_t bits = x.raw_bits();

    if constexpr (Config.nan == nan_enc::none) {
        return false;
    } else if constexpr (Config.nan == nan_enc::ieee && E > 0 && M > 0) {
        constexpr std::uint8_t exp_mask = ((1u << E) - 1u) << M;
        constexpr std::uint8_t mant_mask = (1u << M) - 1u;
        constexpr std::uint8_t exp_all_ones = exp_mask;
        return ((bits & exp_mask) == exp_all_ones) && ((bits & mant_mask) != 0);
    } else if constexpr (Config.nan == nan_enc::ocp && E > 0) {
        if constexpr (M > 0) {
            // Standard OCP: exp=all-1, mant=all-1
            constexpr std::uint8_t exp_mask = ((1u << E) - 1u) << M;
            constexpr std::uint8_t mant_mask = (1u << M) - 1u;
            constexpr std::uint8_t pattern = exp_mask | mant_mask;
            constexpr std::uint8_t sign_mask = S == 1 ? (1u << (E + M)) : 0u;
            return ((bits & ~sign_mask) == pattern);
        } else {
            // M=0 case (e.g., E8M0): all-ones pattern
            constexpr std::uint8_t pattern = (1u << E) - 1u;
            if constexpr (S == 1) {
                constexpr std::uint8_t sign_mask = 1u << E;
                return ((bits & ~sign_mask) == pattern);
            } else {
                return (bits == pattern);
            }
        }
    } else if constexpr (Config.nan == nan_enc::fnuz && S == 1) {
        constexpr std::uint8_t pattern = (1u << (E + M));
        constexpr std::uint8_t mask = (1u << (S + E + M)) - 1u;
        return ((bits & mask) == pattern);
    } else {
        return false;
    }
}

template <int S, int E, int M, fp_config Config>
[[nodiscard]] constexpr bool isinf(subyte_t<S, E, M, Config> x) noexcept {
    if constexpr (!Config.has_inf || E == 0) {
        return false;
    } else {
        const std::uint8_t bits = x.raw_bits();
        constexpr std::uint8_t exp_mask = ((1u << E) - 1u) << M;
        constexpr std::uint8_t mant_mask = (M > 0) ? ((1u << M) - 1u) : 0u;
        return ((bits & exp_mask) == exp_mask) && ((bits & mant_mask) == 0);
    }
}

template <int S, int E, int M, fp_config Config>
[[nodiscard]] constexpr bool isfinite(subyte_t<S, E, M, Config> x) noexcept {
    return !isnan(x) && !isinf(x);
}

template <int S, int E, int M, fp_config Config>
[[nodiscard]] constexpr bool iszero(subyte_t<S, E, M, Config> x) noexcept {
    // M=0 exponent-only formats without subnormals have no zero representation
    if constexpr (M == 0 && !Config.has_subnorm) {
        return false;
    }

    const std::uint8_t bits = x.raw_bits();

    if constexpr (S == 1 && Config.has_neg_zero) {
        // Check for both +0 and -0
        constexpr std::uint8_t sign_mask = (1u << (E + M));
        constexpr std::uint8_t value_mask = sign_mask - 1u;
        return (bits & value_mask) == 0;
    } else {
        return bits == 0;
    }
}

template <int S, int E, int M, fp_config Config>
[[nodiscard]] constexpr bool signbit(subyte_t<S, E, M, Config> x) noexcept {
    if constexpr (S == 0) {
        return false;
    } else {
        const std::uint8_t bits = x.raw_bits();
        constexpr std::uint8_t sign_mask = (1u << (E + M));
        return (bits & sign_mask) != 0;
    }
}

// ============================================================================
// section 5.2 traits specialization
// ============================================================================

template <int S, int E, int M, fp_config C>
struct traits<subyte_t<S, E, M, C>> {
    using value_type = subyte_t<S, E, M, C>;

    // Layout
    static constexpr int sign_bits = S;
    static constexpr int exponent_bits = E;
    static constexpr int mantissa_bits = M;
    static constexpr int bit_width = S + E + M;
    static constexpr int bias = detail::compute_bias<E, C>();
    static constexpr fp_config config = C;

    // Value set statistics
    static constexpr int total_patterns = 1 << bit_width;

    // Count NaN patterns
    static constexpr int nan_count = []() {
        if constexpr (C.nan == nan_enc::none) {
            return 0;
        } else if constexpr (C.nan == nan_enc::ieee && E > 0 && M > 0) {
            // exp=all-1, mant!=0: (2^M - 1) patterns x (S+1) signs
            return (S + 1) * ((1 << M) - 1);
        } else if constexpr (C.nan == nan_enc::ocp && E > 0) {
            // Single pattern (possibly x2 for signed)
            // For M > 0: exp=all-1, mant=all-1
            // For M == 0: exp=all-1 (e.g., e8m0)
            return (S + 1);
        } else if constexpr (C.nan == nan_enc::fnuz && S == 1) {
            // Single pattern
            return 1;
        } else {
            return 0;
        }
    }();

    static constexpr int inf_count = []() {
        if constexpr (C.has_inf && E > 0 && M >= 0) {
            return (S + 1); // +Inf and possibly -Inf
        } else {
            return 0;
        }
    }();

    static constexpr int finite_count = total_patterns - nan_count - inf_count;

    static constexpr int zero_count = []() {
        // M=0 exponent-only formats without subnormals have no zero (e.g., e8m0)
        if constexpr (M == 0 && !C.has_subnorm) {
            return 0;
        } else if constexpr (S == 1 && C.has_neg_zero) {
            return 2; // +0 and -0
        } else {
            return 1;
        }
    }();

    // Value classification enum
    enum class value_class {
        pos_zero, neg_zero,
        pos_subnorm, neg_subnorm,
        pos_normal, neg_normal,
        pos_inf, neg_inf,
        nan
    };

    [[nodiscard]] static constexpr value_class classify(value_type x) noexcept {
        if (isnan(x)) return value_class::nan;
        if (isinf(x)) {
            return signbit(x) ? value_class::neg_inf : value_class::pos_inf;
        }
        if (iszero(x)) {
            return signbit(x) ? value_class::neg_zero : value_class::pos_zero;
        }

        // Check if subnormal
        const std::uint8_t bits = x.raw_bits();
        if constexpr (E > 0) {
            constexpr std::uint8_t exp_mask = ((1u << E) - 1u) << M;
            if ((bits & exp_mask) == 0) {
                // Subnormal (exp == 0 and not zero)
                return signbit(x) ? value_class::neg_subnorm : value_class::pos_subnorm;
            }
        }

        // Normal
        return signbit(x) ? value_class::neg_normal : value_class::pos_normal;
    }

    // Check if bit pattern is canonical
    [[nodiscard]] static constexpr bool is_canonical(std::uint8_t bits) noexcept {
        constexpr std::uint8_t mask = (bit_width == 8) ? 0xFF : ((1u << bit_width) - 1u);
        // For sub-byte formats, all patterns within the bit width are canonical
        return (bits & ~mask) == 0;
    }

    // Navigation functions - find value in sorted all_values array
    [[nodiscard]] static constexpr value_type next(value_type x) noexcept {
        if (!isfinite(x)) {
            return x;  // No next for non-finite values
        }

        constexpr auto values = all_values();
        const std::uint8_t bits = x.raw_bits();

        // Find x in the sorted array
        for (std::size_t i = 0; i < values.size(); ++i) {
            if (values[i].raw_bits() == bits) {
                if (i + 1 < values.size()) {
                    return values[i + 1];
                } else {
                    // Already at max finite value
                    return x;
                }
            }
        }
        return x;  // Not found (shouldn't happen for finite x)
    }

    [[nodiscard]] static constexpr value_type prev(value_type x) noexcept {
        if (!isfinite(x)) {
            return x;  // No prev for non-finite values
        }

        constexpr auto values = all_values();
        const std::uint8_t bits = x.raw_bits();

        // Find x in the sorted array
        for (std::size_t i = 0; i < values.size(); ++i) {
            if (values[i].raw_bits() == bits) {
                if (i > 0) {
                    return values[i - 1];
                } else {
                    // Already at min finite value
                    return x;
                }
            }
        }
        return x;  // Not found (shouldn't happen for finite x)
    }

    [[nodiscard]] static constexpr value_type ulp(value_type x) noexcept {
        // For integer and fixed-point formats, ULP is always 1
        if constexpr (E == 0) {
            return value_type(typename value_type::raw_t{}, 1);
        }

        // For floating-point formats, find the gap to the next value
        if (!isfinite(x)) {
            // ULP is undefined for non-finite values; return 0
            return value_type(0.0);
        }

        constexpr auto values = all_values();
        const std::uint8_t bits = x.raw_bits();

        // Find x in the sorted array and compute the gap to the next value
        for (std::size_t i = 0; i < values.size(); ++i) {
            if (values[i].raw_bits() == bits) {
                if (i + 1 < values.size()) {
                    const double curr_val = static_cast<double>(values[i]);
                    const double next_val = static_cast<double>(values[i + 1]);
                    const double gap = next_val - curr_val;
                    return value_type(gap);
                } else {
                    // At the maximum, return 0 or the gap from previous
                    if (i > 0) {
                        const double curr_val = static_cast<double>(values[i]);
                        const double prev_val = static_cast<double>(values[i - 1]);
                        const double gap = curr_val - prev_val;
                        return value_type(gap);
                    } else {
                        return value_type(0.0);
                    }
                }
            }
        }
        return value_type(0.0);  // Not found
    }

    // Enumerate all finite values (sorted ascending by numeric value)
    [[nodiscard]] static constexpr auto all_values() noexcept {
        std::array<value_type, static_cast<std::size_t>(finite_count)> result{};
        std::size_t idx = 0;

        // Collect all finite values
        for (int i = 0; i < total_patterns && static_cast<int>(idx) < finite_count; ++i) {
            value_type v(typename value_type::raw_t{}, static_cast<std::uint8_t>(i));
            if (isfinite(v)) {
                result[idx++] = v;
            }
        }

        // Sort by numeric value (ascending)
        // Use bubble sort for constexpr compatibility
        // Special handling for -0 vs +0: -0 < +0 per IEEE 754 ordering
        for (std::size_t i = 0; i < result.size(); ++i) {
            for (std::size_t j = i + 1; j < result.size(); ++j) {
                const double val_i = static_cast<double>(result[i]);
                const double val_j = static_cast<double>(result[j]);

                bool should_swap = false;
                if (val_i > val_j) {
                    should_swap = true;
                } else if (val_i == val_j) {
                    // Break ties using sign bit: negative zeros come before positive zeros
                    if (signbit(result[i]) && !signbit(result[j])) {
                        should_swap = false;  // -0 < +0, already in order
                    } else if (!signbit(result[i]) && signbit(result[j])) {
                        should_swap = true;   // +0 > -0, need to swap
                    }
                }

                if (should_swap) {
                    value_type temp = result[i];
                    result[i] = result[j];
                    result[j] = temp;
                }
            }
        }

        return result;
    }
};

// ============================================================================
// section 6 Predefined type aliases
// ============================================================================

// OCP OFP8 (arXiv:2209.05433, OCP FP8 Spec Rev 1.0 2023-12-01)

// E5M2: IEEE 754 conventions (Inf + NaN), bias=15
using fp8_e5m2 = subyte_t<1, 5, 2>;

// E4M3: no Inf, NaN=S.1111.111 only (ocp), bias=7
using fp8_e4m3 = subyte_t<1, 4, 3, {
    .has_inf = false, .nan = nan_enc::ocp
}>;

// AMD CDNA3 FNUZ (ROCm, arXiv:2206.02915)

using fp8_e4m3fnuz = subyte_t<1, 4, 3, {
    .bias = 8, .has_inf = false,
    .nan = nan_enc::fnuz, .has_neg_zero = false
}>;

using fp8_e5m2fnuz = subyte_t<1, 5, 2, {
    .bias = 16, .has_inf = false,
    .nan = nan_enc::fnuz, .has_neg_zero = false
}>;

// OCP Microscaling (MX) v1.0 element types

using mx_e5m2 = fp8_e5m2;
using mx_e4m3 = fp8_e4m3;

// MX FP6 E3M2: bias=3, no Inf, no NaN
using mx_e3m2 = subyte_t<1, 3, 2, {
    .has_inf = false, .nan = nan_enc::none
}>;

// MX FP6 E2M3: bias=1, no Inf, no NaN
using mx_e2m3 = subyte_t<1, 2, 3, {
    .has_inf = false, .nan = nan_enc::none
}>;

// MX FP4 E2M1: bias=1, no Inf, no NaN
using mx_e2m1 = subyte_t<1, 2, 1, {
    .has_inf = false, .nan = nan_enc::none
}>;

// MX INT8: two's complement, S=1, E=0, M=7
using mx_int8 = subyte_t<1, 0, 7, {
    .has_inf = false, .nan = nan_enc::none,
    .has_neg_zero = false, .has_subnorm = false
}>;

// OCP E8M0 (MX scale factor): unsigned, exponent-only, bias=127
// Pattern 0xFF (all-ones) is NaN
using e8m0 = subyte_t<0, 8, 0, {
    .bias = 127, .has_inf = false, .nan = nan_enc::ocp,
    .has_neg_zero = false, .has_subnorm = false
}>;

// Plain integer modes

using uint8 = subyte_t<0, 0, 8, {
    .has_inf = false, .nan = nan_enc::none,
    .has_neg_zero = false, .has_subnorm = false
}>;

using int8 = subyte_t<1, 0, 7, {
    .has_inf = false, .nan = nan_enc::none,
    .has_neg_zero = false, .has_subnorm = false
}>;

using uint4 = subyte_t<0, 0, 4, {
    .has_inf = false, .nan = nan_enc::none,
    .has_neg_zero = false, .has_subnorm = false
}>;

using int4 = subyte_t<1, 0, 3, {
    .has_inf = false, .nan = nan_enc::none,
    .has_neg_zero = false, .has_subnorm = false
}>;

using uint2 = subyte_t<0, 0, 2, {
    .has_inf = false, .nan = nan_enc::none,
    .has_neg_zero = false, .has_subnorm = false
}>;

} // namespace subyte

// ============================================================================
// section 5.1 std::numeric_limits specialization
// ============================================================================

// Suppress deprecation warnings for has_denorm
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif

template <int S, int E, int M, subyte::fp_config C>
struct std::numeric_limits<subyte::subyte_t<S, E, M, C>> {
    using T = subyte::subyte_t<S, E, M, C>;

    static constexpr bool is_specialized = true;
    static constexpr bool is_signed = (S == 1);
    static constexpr bool is_integer = false;
    static constexpr bool is_exact = false;
    static constexpr bool is_bounded = true;
    static constexpr bool is_modular = false;

    static constexpr bool has_infinity = C.has_inf;
    static constexpr bool has_quiet_NaN = (C.nan != subyte::nan_enc::none);
    static constexpr bool has_signaling_NaN = false;

    static constexpr std::float_denorm_style has_denorm =
        C.has_subnorm ? std::denorm_present : std::denorm_absent;

    static constexpr int digits = M + (E > 0 ? 1 : 0); // Mantissa bits + implicit bit
    static constexpr int digits10 = static_cast<int>(digits * 0.30102999566398119521); // floor(digits * log10(2))
    static constexpr int max_digits10 = static_cast<int>(digits * 0.30102999566398119521) + 2; // ceil((digits+1) * log10(2))

    static constexpr int radix = 2;

    static constexpr int min_exponent = (E > 0) ? (2 - subyte::detail::compute_bias<E, C>()) : 0;
    static constexpr int max_exponent = []() {
        if constexpr (E == 0) return 0;
        constexpr int bias = subyte::detail::compute_bias<E, C>();
        constexpr int max_exp_bits = (1 << E) - 1;
        constexpr int max_finite_exp = C.has_inf ? (max_exp_bits - 1) : max_exp_bits;
        return max_finite_exp - bias + 1;
    }();

    [[nodiscard]] static constexpr T min() noexcept {
        // Smallest positive normal value
        if constexpr (E == 0) {
            return T(typename T::raw_t{}, 1);
        } else {
            // For most formats, smallest normal: exp=1, mant=0 -> value = 2^(1-bias)
            // Exception: M=0 formats without subnormals have no zero, so exp=0 is
            // the smallest normal -> value = 2^(0-bias) (e.g., e8m0)
            if constexpr (M == 0 && !C.has_subnorm) {
                return T(typename T::raw_t{}, 0);
            } else {
                constexpr std::uint8_t bits = (1u << M);
                return T(typename T::raw_t{}, bits);
            }
        }
    }

    [[nodiscard]] static constexpr T max() noexcept {
        // Largest finite value
        if constexpr (E == 0) {
            // Integer mode
            if constexpr (S == 1) {
                // Signed: 01111111 (max positive)
                constexpr std::uint8_t bits = (1u << M) - 1u;
                return T(typename T::raw_t{}, bits);
            } else {
                // Unsigned: 11111111 or 1111 etc
                constexpr std::uint8_t bits = (1u << M) - 1u;
                return T(typename T::raw_t{}, bits);
            }
        } else {
            // Use the precomputed max finite magnitude, which correctly handles all
            // special cases (Inf, OCP NaN, etc.) using the same predicates as decode
            constexpr std::uint8_t bits = static_cast<std::uint8_t>(
                subyte::detail::max_finite_mag_v<S, E, M, C>);
            return T(typename T::raw_t{}, bits);
        }
    }

    [[nodiscard]] static constexpr T lowest() noexcept {
        if constexpr (S == 1) {
            // For signed types, lowest() = -max() per design.md section 5.1
            // This is the negative of the maximum positive value, not necessarily
            // the most negative representable value (e.g., for two's complement
            // integers, -127 not -128)
            double max_val = static_cast<double>(max());
            return T(-max_val);
        } else {
            return T(); // Zero for unsigned
        }
    }

    [[nodiscard]] static constexpr T epsilon() noexcept {
        // Machine epsilon: smallest value such that 1.0 + epsilon != 1.0
        if constexpr (E == 0) {
            // Integer format: epsilon = 1
            return T(typename T::raw_t{}, 1);
        } else if constexpr (M == 0) {
            // Exponent-only format (e.g., e8m0): epsilon = 2^0 = 1.0
            // 1.0 has exponent=0, so exponent field = bias
            constexpr int bias = subyte::detail::compute_bias<E, C>();
            return T(typename T::raw_t{}, static_cast<std::uint8_t>(bias));
        } else {
            // Floating-point with mantissa: epsilon = 2^(-M)
            constexpr int bias = subyte::detail::compute_bias<E, C>();
            constexpr int eps_exp = bias - M;
            if (eps_exp <= 0) {
                // Subnormal epsilon
                return T(typename T::raw_t{}, 1);
            } else {
                constexpr std::uint8_t bits = static_cast<std::uint8_t>(eps_exp) << M;
                return T(typename T::raw_t{}, bits);
            }
        }
    }

    [[nodiscard]] static constexpr T round_error() noexcept {
        // For RNE, round error is 0.5 ULP
        return T(typename T::raw_t{}, 0); // Simplified
    }

    [[nodiscard]] static constexpr T infinity() noexcept {
        if constexpr (C.has_inf && E > 0) {
            constexpr std::uint8_t exp_all_ones = (1u << E) - 1u;
            constexpr std::uint8_t bits = exp_all_ones << M;
            return T(typename T::raw_t{}, bits);
        } else {
            // No infinity support: return T{} (zero for most formats; min() for e8m0)
            return T();
        }
    }

    [[nodiscard]] static constexpr T quiet_NaN() noexcept {
        if constexpr (C.nan == subyte::nan_enc::ieee && E > 0 && M > 0) {
            constexpr std::uint8_t exp_all_ones = (1u << E) - 1u;
            constexpr std::uint8_t bits = (exp_all_ones << M) | 1u;
            return T(typename T::raw_t{}, bits);
        } else if constexpr (C.nan == subyte::nan_enc::ocp && E > 0) {
            constexpr std::uint8_t exp_all_ones = (1u << E) - 1u;
            if constexpr (M > 0) {
                constexpr std::uint8_t mant_all_ones = (1u << M) - 1u;
                constexpr std::uint8_t bits = (exp_all_ones << M) | mant_all_ones;
                return T(typename T::raw_t{}, bits);
            } else {
                // M == 0: NaN is just the all-ones exponent (e.g., e8m0)
                return T(typename T::raw_t{}, exp_all_ones);
            }
        } else if constexpr (C.nan == subyte::nan_enc::fnuz && S == 1) {
            constexpr std::uint8_t bits = (1u << (E + M));
            return T(typename T::raw_t{}, bits);
        } else {
            return T(); // Zero if no NaN support
        }
    }

    [[nodiscard]] static constexpr T denorm_min() noexcept {
        if constexpr (C.has_subnorm && E > 0 && M > 0) {
            // Smallest subnormal: exp=0, mant=1
            return T(typename T::raw_t{}, 1);
        } else {
            return min();
        }
    }
};

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

#endif // __STDCPP_FLOAT16_T__ && __STDCPP_BFLOAT16_T__

#endif // SUBYTE_HPP
