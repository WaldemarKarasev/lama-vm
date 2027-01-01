add_library(lvm-core STATIC 
    src/lama_std.cpp
    src/vm.cpp
    src/disassembler.cpp
    src/analysis/frequency.cpp
    src/bytecode/file.cpp
    src/bytecode/decoder.cpp
)
add_library(lvm::core ALIAS lvm-core)

target_include_directories(lvm-core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_options(lvm-core
    PUBLIC
        -m32
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

target_link_options(lvm-core PUBLIC
    -m32
)

target_link_libraries(lvm-core PRIVATE
    Lama::Runtime
)