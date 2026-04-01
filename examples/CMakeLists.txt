# Example configuration for subyte
add_executable(example example.cpp)
target_link_libraries(example PRIVATE subyte::subyte)
