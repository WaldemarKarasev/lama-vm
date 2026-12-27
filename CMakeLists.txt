cmake_minimum_required(VERSION 3.16)

project(lama-vm LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


# options
option(BUILD_TESTING "Build tests" ON)


# lama-vm
add_subdirectory(vm)


# tests
include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()