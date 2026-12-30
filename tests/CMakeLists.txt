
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

# VM examples

file(GLOB EXAMPLE_BYTECODE CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/*/*.bc"
)

foreach(bytecode IN LISTS EXAMPLE_BYTECODE)
    get_filename_component(example_dir "${bytecode}" DIRECTORY)
    get_filename_component(program "${bytecode}" NAME_WE)

    file(GLOB expected_files CONFIGURE_DEPENDS
        "${example_dir}/*.expected"
    )

    if(NOT expected_files)
        message(FATAL_ERROR "Missing expected output for ${program}")
    endif()

    foreach(expected IN LISTS expected_files)
        get_filename_component(test_case "${expected}" NAME_WE)

        set(input "${example_dir}/${test_case}.input")

        if(NOT EXISTS "${input}")
            set(input "/dev/null")
        endif()

        set(test_name "Example.${program}")

        if(NOT "${test_case}" STREQUAL "${program}")
            string(APPEND test_name ".${test_case}")
        endif()

        add_test(
            NAME "${test_name}"
            COMMAND bash
                "${CMAKE_CURRENT_SOURCE_DIR}/run-example.sh"
                $<TARGET_FILE:lama-vm>
                "${bytecode}"
                "${input}"
                "${expected}"
        )

        set_tests_properties("${test_name}" PROPERTIES
            LABELS "example"
            TIMEOUT 10
        )
    endforeach()
endforeach()