add_executable(lama-vm
    main.cpp
)

target_link_libraries(lama-vm PRIVATE
    lvm::core
)