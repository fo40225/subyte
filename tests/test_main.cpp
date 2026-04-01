/**
 * @file test_main.cpp
 * @brief Main test file for subyte library
 */

#include <iostream>
#include <string>
#include <cassert>

#include "subyte/version.hpp"

void test_version() {
    std::cout << "Testing version..." << std::endl;
    assert(subyte::version_major == 0);
    assert(subyte::version_minor == 1);
    assert(subyte::version_patch == 0);
    assert(std::string(subyte::version_string) == "0.1.0");
    std::cout << "  Version test passed!" << std::endl;
}

int main() {
    std::cout << "Running subyte tests..." << std::endl;
    std::cout << "Library version: " << subyte::version_string << std::endl;

    test_version();

    std::cout << "All tests passed!" << std::endl;
    return 0;
}
