cmake_minimum_required(VERSION 3.10)
project(amha VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Compiler flags
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -O3")
set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} -g -O0 -DDEBUG")

# Library
add_library(amha SHARED src/amha.c)
target_include_directories(amha PUBLIC src)
target_link_libraries(amha PRIVATE pthread)

add_library(amha_static STATIC src/amha.c)
target_include_directories(amha_static PUBLIC src)
target_link_libraries(amha_static PRIVATE pthread)

# Example
add_executable(example examples/example.c)
target_link_libraries(example amha_static pthread)

# Install
install(TARGETS amha amha_static
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib)
install(FILES src/amha.h DESTINATION include)
