cmake_minimum_required(VERSION 3.20)

project(lama-vm LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# global compiler options
add_compile_options(-m32)
add_link_options(-m32)

# options
option(BUILD_TESTING "Build tests" ON)

# cmake dir
include(cmake/LamaRuntime.cmake)

# lama-vm
add_subdirectory(vm)
add_subdirectory(app)

# tests
include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()