add_library(vm-core core.cpp)

target_compile_options(vm-core PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

# add_executable(lama-vm main.cpp)

# target_compile_options(lama-vm PRIVATE
#     -Wall
#     -Wextra
#     -Wpedantic
# )

# target_link_libraries(lama-vm PRIVATE vm-core)