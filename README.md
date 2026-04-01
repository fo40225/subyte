# subyte

[![CI](https://github.com/fo40225/subyte/actions/workflows/ci.yml/badge.svg)](https://github.com/fo40225/subyte/actions/workflows/ci.yml)

A header-only C++ library providing sub-byte formats.

## Features

- Header-only design
- C++26 compatible
- CMake integration

## Requirements

- C++26 compatible compiler
- CMake 3.15 or higher

## Installation

### As a CMake subproject

1. Add subyte as a git submodule:

```bash
git submodule add https://github.com/fo40225/subyte/subyte.git
```

2. Include in your CMakeLists.txt:

```cmake
add_subdirectory(subyte)
add_executable(myapp main.cpp)
target_link_libraries(myapp PRIVATE subyte)
```

### Header-only usage

Simply include the header:

```cpp
#include "subyte/subyte.hpp"
```

## Usage

```cpp
#include <iostream>
#include "subyte/subyte.hpp"

int main() {
    std::cout << "subyte version: " << subyte::version_string << std::endl;
    return 0;
}
```

## Building and Testing

### Build without examples

```bash
mkdir -p build
cd build
cmake ..
cmake --build .
ctest
```

### Build with examples

```bash
mkdir -p build
cd build
cmake -DSUBYTE_BUILD_EXAMPLES=ON ..
cmake --build .
ctest
```
