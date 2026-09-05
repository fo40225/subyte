cmake_minimum_required(VERSION 3.20)

# Project configuration
project(subyte VERSION 0.0.2 LANGUAGES CXX)

# Emit compile_commands.json so clangd and other tooling can resolve the
# C++23 headers; without it editors fall back to a default standard and
# report spurious errors for <stdfloat> and class-type template parameters.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
endif()

# Option to build examples
option(SUBYTE_BUILD_EXAMPLES "Build subyte examples" OFF)

# Option to build tests (default ON when top-level project)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    option(SUBYTE_BUILD_TESTS "Build subyte tests" ON)
else()
    option(SUBYTE_BUILD_TESTS "Build subyte tests" OFF)
endif()

# Option for native architecture optimization
option(SUBYTE_NATIVE_ARCH "Enable -march=native optimization" OFF)

# Library type: header-only
add_library(${PROJECT_NAME} INTERFACE)

# Alias for namespaced usage (for in-tree builds)
add_library(subyte::subyte ALIAS subyte)

# C++ standard
target_compile_features(${PROJECT_NAME} INTERFACE cxx_std_23)

# Native architecture optimization (opt-in only)
if(SUBYTE_NATIVE_ARCH)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        target_compile_options(${PROJECT_NAME} INTERFACE -march=native)
    endif()
endif()

# Include directories
target_include_directories(${PROJECT_NAME}
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

# Installation rules
include(GNUInstallDirs)

install(TARGETS ${PROJECT_NAME}
    EXPORT ${PROJECT_NAME}Targets
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(EXPORT ${PROJECT_NAME}Targets
    FILE ${PROJECT_NAME}Targets.cmake
    NAMESPACE ${PROJECT_NAME}::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

# Export configuration
include(CMakePackageConfigHelpers)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/subyteConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/subyteConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/subyteConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/subyteConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/subyteConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)

# Enable testing
if(SUBYTE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# Build examples if requested
if(SUBYTE_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
