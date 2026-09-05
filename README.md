# subyte

[![CI](https://github.com/fo40225/subyte/actions/workflows/ci.yml/badge.svg)](https://github.com/fo40225/subyte/actions/workflows/ci.yml)

A header-only C++23 library for sub-byte floating-point encoding and decoding with compile-time lookup tables and zero runtime overhead.

## Features

**subyte v0.0.2** provides:

- **Header-only**: single include, no linking required
- **Compile-time codec**: all lookup tables are `static constexpr` in `.rodata`; runtime conversion is a single branch-free array index
- **Zero runtime overhead**: encoding/decoding happens through pre-computed 256-entry (decode) and 64 KB (encode) lookup tables built at compile time
- **Configurable floating-point behavior**: `fp_config` with 12 independent compile-time switches for rounding, overflow, underflow, NaN handling, and more
- **Six IEEE 754 rounding modes**: RNE (ties to even), RTZ (toward zero), RTP (toward positive), RTN (toward negative), RMM (ties away), RTO (round to odd)
- **Implicit conversion to fp16/bf16**: arithmetic delegates to hardware float16 via single user-defined conversion, eliminating ambiguity
- **Exhaustive compile-time verification**: all predefined formats verify round-trip correctness across all 256 bit patterns via `static_assert`
- **Complete metadata**: `std::numeric_limits` and `subyte::traits` specializations provide format properties, value counts, and classification
- **14 predefined formats**: OCP OFP8 (E5M2, E4M3), OCP Microscaling (MX FP6, FP4, INT8, E8M0), AMD FNUZ variants, and plain integer modes

Supported format families:
- IEEE 754-like formats (E5M2)
- OCP OFP8 (E4M3 with single canonical NaN)
- AMD CDNA3 FNUZ (finite-only, no negative zero)
- OCP Microscaling (MX) element types
- Sub-byte integer formats (1-8 bits, signed/unsigned)

## Requirements

**Critical**: This library requires a C++23 compiler that provides `<stdfloat>` with both `std::float16_t` **and** `std::bfloat16_t` support (i.e., `__STDCPP_FLOAT16_T__` and `__STDCPP_BFLOAT16_T__` defined).

**Compiler support status**:
- **GCC 13.3 or later**: ✓ Works (tested)
- **Clang 18**: ✗ Does not work (no `std::float16_t` support)
- **MSVC**: ⚠ Unverified

**Build requirements**:
- CMake 3.20 or later

## Installation

### As a CMake subproject

1. Add subyte as a git submodule:

```bash
git submodule add https://github.com/fo40225/subyte.git
```

2. Include in your `CMakeLists.txt`:

```cmake
add_subdirectory(subyte)
target_link_libraries(your_target PRIVATE subyte::subyte)
```

### Header-only usage

Simply include the header:

```cpp
#include <subyte/subyte.hpp>
```

## Usage

### Basic encoding and decoding

```cpp
#include <iostream>
#include <subyte/subyte.hpp>

int main() {
    // Declare a predefined OCP FP8 E5M2 format (IEEE-like)
    subyte::fp8_e5m2 x = 3.14f;
    
    // Decode to fp16 and print
    std::float16_t f = x;
    std::cout << "Encoded 3.14 -> decoded: " << static_cast<float>(f) << std::endl;
    
    // Arithmetic happens through fp16
    subyte::fp8_e5m2 y = 2.0f;
    subyte::fp8_e5m2 z = static_cast<std::float16_t>(x) + static_cast<std::float16_t>(y);
    std::cout << "3.14 + 2.0 = " << static_cast<float>(static_cast<std::float16_t>(z)) << std::endl;
    
    return 0;
}
```

### Custom formats with `fp_config`

```cpp
#include <iostream>
#include <subyte/subyte.hpp>

int main() {
    // Predefined formats
    subyte::fp8_e5m2 a = 1.5f;
    subyte::fp8_e4m3 b = 2.0f;
    
    std::cout << "fp8_e5m2: " << static_cast<float>(static_cast<std::float16_t>(a)) << std::endl;
    std::cout << "fp8_e4m3: " << static_cast<float>(static_cast<std::float16_t>(b)) << std::endl;
    
    // Custom format: round toward zero (truncation)
    using fp8_e5m2_rtz = subyte::subyte_t<1, 5, 2, {.round = subyte::round_mode::rtz}>;
    fp8_e5m2_rtz c = 3.7f;
    std::cout << "3.7 with RTZ rounding: " << static_cast<float>(static_cast<std::float16_t>(c)) << std::endl;
    
    // MX formats (no Inf, no NaN)
    subyte::mx_e3m2 d = 10.0f;
    std::cout << "MX E3M2 (10.0): " << static_cast<float>(static_cast<std::float16_t>(d)) << std::endl;
    
    return 0;
}
```

### Metadata and traits

```cpp
#include <iostream>
#include <limits>
#include <subyte/subyte.hpp>

int main() {
    using fp8 = subyte::fp8_e5m2;
    
    // std::numeric_limits
    std::cout << "fp8_e5m2 properties:" << std::endl;
    std::cout << "  max: " << static_cast<float>(static_cast<std::float16_t>(std::numeric_limits<fp8>::max())) << std::endl;
    std::cout << "  min: " << static_cast<float>(static_cast<std::float16_t>(std::numeric_limits<fp8>::min())) << std::endl;
    std::cout << "  has_infinity: " << std::numeric_limits<fp8>::has_infinity << std::endl;
    std::cout << "  has_quiet_NaN: " << std::numeric_limits<fp8>::has_quiet_NaN << std::endl;
    
    // subyte::traits
    std::cout << "\nfp8_e5m2 traits:" << std::endl;
    std::cout << "  bit_width: " << subyte::traits<fp8>::bit_width << std::endl;
    std::cout << "  exponent_bits: " << subyte::traits<fp8>::exponent_bits << std::endl;
    std::cout << "  mantissa_bits: " << subyte::traits<fp8>::mantissa_bits << std::endl;
    std::cout << "  bias: " << subyte::traits<fp8>::bias << std::endl;
    std::cout << "  total_patterns: " << subyte::traits<fp8>::total_patterns << std::endl;
    std::cout << "  finite_count: " << subyte::traits<fp8>::finite_count << std::endl;
    
    return 0;
}
```

## Building and Testing

### Configure and build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSUBYTE_BUILD_EXAMPLES=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

### CMake options

- `SUBYTE_BUILD_TESTS`: Build test suite (default: ON when top-level project, OFF otherwise)
- `SUBYTE_BUILD_EXAMPLES`: Build examples (default: OFF)
- `SUBYTE_NATIVE_ARCH`: Enable `-march=native` optimization (default: OFF)

## Continuous Integration

CI is manually triggered via `workflow_dispatch`. Two targets are active:

- `ubuntu-26.04` (GCC, x86_64)
- `ubuntu-26.04-arm` (GCC, ARM64)

Both probe for `__STDCPP_FLOAT16_T__` and `__STDCPP_BFLOAT16_T__` before building.

Four further targets (`macos-26-intel`, `macos-26`, `windows-2025-vs2026`,
`windows-11-vs2026-arm`) are present in the workflow but commented out, because
neither Clang nor MSVC provides the C++23 extended floating-point types this
library requires. See the comment block in `.github/workflows/ci.yml` for the
evidence; re-enabling them is a pure uncomment once upstream support lands.

For Windows coverage today, cross-compile with mingw-w64: GCC 13.2 targeting
`x86_64-w64-mingw32` builds this library warning-free and passes all tests.

## Predefined Formats

The library provides 14 predefined format aliases:

**OCP OFP8** (Open Compute Project 8-bit Floating Point):
- `fp8_e5m2`: E5M2, bias=15, IEEE 754 conventions (Inf + NaN)
- `fp8_e4m3`: E4M3, bias=7, no Inf, single canonical NaN (exp=all-1, mant=all-1)

**AMD FNUZ** (Finite, No Negative Zero):
- `fp8_e4m3fnuz`: E4M3, bias=8, NaN at sign=1 exp=0 mant=0
- `fp8_e5m2fnuz`: E5M2, bias=16, NaN at sign=1 exp=0 mant=0

**OCP Microscaling (MX)** element types:
- `mx_e5m2`, `mx_e4m3`: same as OFP8 E5M2/E4M3
- `mx_e3m2`: E3M2, bias=3, no Inf, no NaN
- `mx_e2m3`: E2M3, bias=1, no Inf, no NaN
- `mx_e2m1`: E2M1, bias=1, no Inf, no NaN
- `mx_int8`: signed 8-bit integer (two's complement, E=0, M=7)
- `e8m0`: unsigned exponent-only, bias=127, NaN at 0xFF

**Plain integer formats**:
- `uint8`, `int8`: 8-bit unsigned/signed
- `uint4`, `int4`: 4-bit unsigned/signed
- `uint2`: 2-bit unsigned

## Design Principles

1. **Encode/decode only**: arithmetic is delegated to hardware fp16/bf16 via implicit conversion
2. **Fully compile-time**: all lookup tables are `static constexpr` arrays; runtime path is zero-branch array indexing
3. **Pay-for-what-you-use**: LUTs instantiate only when a conversion is first used; declaring a type costs nothing
4. **Configurable behavior**: 12 independent compile-time switches in `fp_config` control all floating-point semantics

## License

See [LICENSE](LICENSE) file for details.
