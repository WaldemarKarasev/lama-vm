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
)