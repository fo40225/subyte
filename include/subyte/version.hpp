/**
 * @file version.hpp
 * @brief Version information for the subyte library
 *
 * This file provides compile-time and runtime version information for the
 * subyte library, including major, minor, and patch version numbers.
 */

#ifndef SUBYTE_VERSION_HPP
#define SUBYTE_VERSION_HPP

#define SUBYTE_VERSION_MAJOR 0
#define SUBYTE_VERSION_MINOR 0
#define SUBYTE_VERSION_PATCH 2
#define SUBYTE_VERSION_STRING "0.0.2"

namespace subyte {

constexpr int version_major = 0;
constexpr int version_minor = 0;
constexpr int version_patch = 2;
constexpr const char* version_string = "0.0.2";

} // namespace subyte

#endif // SUBYTE_VERSION_HPP
