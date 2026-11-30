cmake_minimum_required(VERSION 3.16)
project(verify_cpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(verify_cpp main.cpp)
target_compile_options(verify_cpp PRIVATE -Wall -Wextra -g -fsanitize=address)
target_link_options(verify_cpp PRIVATE -fsanitize=address)
