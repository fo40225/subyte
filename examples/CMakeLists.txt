# Example configuration for subyte

add_executable(example example.cpp)
target_link_libraries(example PRIVATE subyte::subyte)

# Apply warning flags privately
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(example PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wsign-conversion
    )
elseif(MSVC)
    # /utf-8: see tests/CMakeLists.txt -- the sources contain non-ASCII
    # notation and MSVC would otherwise decode them with the system code page.
    target_compile_options(example PRIVATE /W4 /utf-8)
endif()

# Raise constexpr budget for large compile-time lookup tables
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(example PRIVATE -fconstexpr-ops-limit=335544320)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(example PRIVATE -fconstexpr-steps=335544320)
elseif(MSVC)
    target_compile_options(example PRIVATE /constexpr:steps335544320)
endif()
