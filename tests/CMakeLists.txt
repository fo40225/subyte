# Test configuration for subyte
cmake_minimum_required(VERSION 3.15)

# Enable CTest
enable_testing()

# Add test executable
add_executable(subyte_tests
    test_main.cpp
    # Add more test files here
)

# Set C++ standard
#set_target_properties(subyte_tests PROPERTIES
#    CXX_STANDARD 17
#    CXX_STANDARD_REQUIRED ON
#    CXX_EXTENSIONS OFF
#)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++2c")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -march=native")
set_target_properties(subyte_tests PROPERTIES INTERPROCEDURAL_OPTIMIZATION TRUE)

# Link with subyte library
target_link_libraries(subyte_tests PRIVATE subyte)

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(subyte_tests PRIVATE -Wall -Wextra -Wpedantic)
elseif(MSVC)
    target_compile_options(subyte_tests PRIVATE /W4)
endif()

# Add CTest test
add_test(NAME subyte_tests COMMAND subyte_tests)
