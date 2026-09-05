# Changelog

All notable changes to the subyte library will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.0.2] - 2026-08-26

### Added
- Complete v2 codec implementation per design.md: `fp_config` as C++20 structural NTTP with 12 independent compile-time switches controlling floating-point behavior.
- Six rounding modes: roundTiesToEven (rne), roundTowardZero (rtz), roundTowardPositive (rtp), roundTowardNegative (rtn), roundTiesToAway (rmm), and roundToOdd (rto).
- Five overflow modes: error, saturate, saturate_nan, wrap, and inf.
- Gradual/FTZ underflow modes, tininess detection before/after rounding, FTZ sign control, denormal-input handling (DAZ), and NaN sign preservation policy.
- Compile-time round-trip correctness verification via static_assert for all predefined types.
- `std::numeric_limits` specialization and `subyte::traits` type metadata facility.
- Free classification functions: `isnan`, `isinf`, `isfinite`, `iszero`, `signbit`.
- Predefined types: OCP OFP8 E5M2/E4M3, AMD CDNA3 FNUZ variants (E4M3FNUZ/E5M2FNUZ), OCP MX formats (FP6 E3M2/E2M3, FP4 E2M1, INT8, E8M0), and plain integer modes (uint8, int8, uint4, int4, uint2).
- Comprehensive test suite: 11 unit-test executables driven by CTest, validated against independently-derived numeric oracle (tests/oracle_data.hpp, regenerable via tests/tools/generate_oracle_data.py) covering all 3,330 bit patterns of the 14 predefined formats.
- Example program demonstrating predefined formats, metadata introspection, round-trip verification, configurable fp_config behavior, and implicit conversions (examples/example.cpp).

### Changed
- **BREAKING**: API rewrite from v1's single packed `type_enum` to `fp_config` structural NTTP with independent compile-time switches. All client code using v1 must migrate.
- All lookup tables are now `static constexpr` and reside in .rodata; runtime conversion is a single branch-free array index (no thread-safe-initialization guard overhead).
- C++ standard corrected from invalid `-std=c++2c` to `-std=c++23` (g++ 13.3.0 requirement).
- Build system: `-march=native` changed from forced global to opt-in `SUBYTE_NATIVE_ARCH` CMake option.
- Build system: warning flags including MSVC `/WX` moved from INTERFACE target to PRIVATE scope for tests and examples (no longer pushed to downstream consumers).
- Build system: added `enable_testing()` and `add_subdirectory(tests)` to enable CTest (tests were previously never built or run).
- CI reworked to manual (`workflow_dispatch`) triggering only, and the broken `cd subyte/cmake-build` paths removed. One GCC target is active (`ubuntu-latest`); the macOS/Clang and Windows/MSVC targets are present but commented out, because neither toolchain implements P1467R9 and so they can only ever fail. Verified against Clang 21.1.8/22.1.2 and MSVC 19.51.36256.
- The unsupported-toolchain guard now skips the entire header body and probes for `<stdfloat>` with `__has_include`, so any toolchain lacking the C++23 extended floating-point types emits exactly one readable `#error`. Previously the message was buried under ~127 cascading template errors with libstdc++, and was never reached at all with libc++ (which ships no `<stdfloat>`, so the build died on `fatal error: 'stdfloat' file not found`). Verified with Clang 21.1.8 and 22.1.2 against both libstdc++ and libc++.

### Fixed
- `numeric_limits::max()` returned NaN for OCP-NaN formats (fp8_e4m3 now 448, e8m0 now 2^127).
- E8M0 raw 0x00 decoded as zero although E8M0 has no zero representation (now 2^-127).
- E8M0 `quiet_NaN()` returned 0x00 instead of 0xFF.
- Encoding of finite inputs above maximum saturated incorrectly to NaN due to mis-computed threshold.
- Encoding of negative infinity saturated to -1 instead of minimum for integer-mode targets.
- Encoding from `float`/`double`/`float32_t`/`float64_t` did not compile due to C++23 [conv.double] forbidding implicit narrowing to `std::float16_t`; added constrained converting constructor to restore conversion table promised by design.md 4.2.

### Removed
- v1 implementation and `type_enum` API entirely removed.

## [0.0.1] - 2026-04-01

### Added
- Initial release
- Version information
- CMake build system
- GitHub Actions CI/CD
