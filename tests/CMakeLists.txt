
# Gtest

include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.17.0
    GIT_SHALLOW TRUE
)

set(BUILD_GMOCK OFF CACHE BOOL "")
set(INSTALL_GTEST OFF CACHE BOOL "")

FetchContent_MakeAvailable(googletest)

include(GoogleTest)


# Unit tests

add_executable(unit-tests
    unit/reader-test.cpp
    unit/file-test.cpp
    unit/opcode-test.cpp
    unit/decoder-test.cpp
)

target_link_libraries(unit-tests PRIVATE
    lvm::core
    GTest::gtest_main
)

target_include_directories(unit-tests PRIVATE
    ${PROJECT_SOURCE_DIR}/vm/src
)

gtest_discover_tests(unit-tests
    PROPERTIES LABELS "unit"
)


# smoke-test

add_executable(smoke-test
    smoke-test.cpp
)

target_link_libraries(smoke-test PRIVATE lvm::core)

add_test(
    NAME smoke-test
    COMMAND smoke-test
)

set_tests_properties(smoke-test PROPERTIES
    PASS_REGULAR_EXPRESSION "42"
    LABELS "smoke"
)