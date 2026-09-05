/**
 * @file test_version.cpp
 * @brief Unit tests for subyte library version information
 *
 * Verifies that compile-time macros and runtime constexpr constants
 * agree with each other and match the expected version 0.0.2.
 */

#include "subyte_test.hpp"
#include "subyte/version.hpp"

// Test 1: Verify version macro definitions
SUBYTE_TEST(version_macros_defined) {
    // These macros should be defined with the expected values
    static_assert(SUBYTE_VERSION_MAJOR == 0, "Major version must be 0");
    static_assert(SUBYTE_VERSION_MINOR == 0, "Minor version must be 0");
    static_assert(SUBYTE_VERSION_PATCH == 2, "Patch version must be 2");
}

// Test 2: Verify version string macro
SUBYTE_TEST(version_string_macro) {
    // The version string macro should be exactly "0.0.2"
    // We use SUBYTE_CHECK for runtime string comparison as instructed
    SUBYTE_CHECK_EQ(std::string(SUBYTE_VERSION_STRING), std::string("0.0.2"));
}

// Test 3: Verify constexpr version constants from version.hpp
SUBYTE_TEST(version_constants_from_header) {
    // These constants should be constexpr and accessible
    static_assert(subyte::version_major == 0, "Constant version_major must be 0");
    static_assert(subyte::version_minor == 0, "Constant version_minor must be 0");
    static_assert(subyte::version_patch == 2, "Constant version_patch must be 2");
}

// Test 4: Verify version constants match macros
SUBYTE_TEST(constants_match_macros) {
    // Verify that the macro values and constant values are in agreement
    static_assert(subyte::version_major == SUBYTE_VERSION_MAJOR,
                  "version_major constant must match SUBYTE_VERSION_MAJOR macro");
    static_assert(subyte::version_minor == SUBYTE_VERSION_MINOR,
                  "version_minor constant must match SUBYTE_VERSION_MINOR macro");
    static_assert(subyte::version_patch == SUBYTE_VERSION_PATCH,
                  "version_patch constant must match SUBYTE_VERSION_PATCH macro");
}

// Test 5: Verify version string constant
SUBYTE_TEST(version_string_constant) {
    // The version_string constexpr constant should be exactly "0.0.2"
    SUBYTE_CHECK_EQ(std::string(subyte::version_string), std::string("0.0.2"));
}

// Test 6: Verify version string from macro and constant match
SUBYTE_TEST(version_string_consistency) {
    // The string macro and string constant should be identical
    SUBYTE_CHECK_EQ(std::string(SUBYTE_VERSION_STRING),
                    std::string(subyte::version_string));
}

// Test 7: Verify version re-export via subyte.hpp
// This test includes only subyte.hpp and verifies that version symbols are accessible
SUBYTE_TEST(version_reexported_via_main_header) {
    // If this compiles, it proves that subyte.hpp includes version.hpp
    // and re-exports the version symbols, so they are accessible
    // This assertion verifies the version is correct when accessed this way
    static_assert(subyte::version_major == 0, "version_major must be accessible via subyte.hpp");
    static_assert(std::string_view(subyte::version_string) == std::string_view("0.0.2"),
                  "version_string must be accessible and correct via subyte.hpp");
}

// Test 8: Verify version string format correctness
SUBYTE_TEST(version_string_format) {
    // The version string should follow semantic versioning: MAJOR.MINOR.PATCH
    std::string version_str(subyte::version_string);

    // Verify length (should be 5 characters: "0.0.2")
    SUBYTE_CHECK_EQ(version_str.length(), size_t(5));

    // Verify each component matches the numeric values
    std::string expected = std::to_string(subyte::version_major) + "." +
                          std::to_string(subyte::version_minor) + "." +
                          std::to_string(subyte::version_patch);
    SUBYTE_CHECK_EQ(version_str, expected);
}

SUBYTE_TEST_MAIN("version")
