# Test configuration for subyte

# Define warning flags
set(SUBYTE_WARNING_FLAGS "")
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    set(SUBYTE_WARNING_FLAGS
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wsign-conversion
    )
elseif(MSVC)
    # /utf-8: the test sources quote design.md's notation (section signs,
    # arrows, inequality symbols); without this MSVC decodes them with the
    # system code page and warns C4819.
    set(SUBYTE_WARNING_FLAGS /W4 /utf-8)
endif()

# List of test source files (one executable per test)
set(TEST_SOURCES
    test_version.cpp
    test_layout.cpp
    test_config.cpp
    test_decode.cpp
    test_encode_rounding.cpp
    test_encode_special.cpp
    test_roundtrip.cpp
    test_traits.cpp
    test_limits.cpp
    test_conversions.cpp
    test_predefined.cpp
)

# Create one executable per test file
foreach(test_source ${TEST_SOURCES})
    # Extract test name from filename (remove .cpp extension)
    get_filename_component(test_name ${test_source} NAME_WE)

    # Create executable
    add_executable(${test_name} ${test_source})

    # Link with subyte library
    target_link_libraries(${test_name} PRIVATE subyte::subyte)

    # Apply warning flags privately
    target_compile_options(${test_name} PRIVATE ${SUBYTE_WARNING_FLAGS})

    # Raise constexpr budget for large compile-time lookup tables
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(${test_name} PRIVATE -fconstexpr-ops-limit=335544320)
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        target_compile_options(${test_name} PRIVATE -fconstexpr-steps=335544320)
    elseif(MSVC)
        target_compile_options(${test_name} PRIVATE /constexpr:steps335544320)
    endif()

    # Register with CTest
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
