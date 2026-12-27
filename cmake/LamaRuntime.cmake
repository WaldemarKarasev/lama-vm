cmake_minimum_required(VERSION 3.20)

set(LAMA_RUNTIME_DIR
    "${PROJECT_SOURCE_DIR}/third_party/Lama/runtime"
)

add_library(Lama::Runtime STATIC IMPORTED)

set_target_properties(Lama::Runtime PROPERTIES
    IMPORTED_LOCATION
        "${LAMA_RUNTIME_DIR}/runtime.a"

    INTERFACE_INCLUDE_DIRECTORIES
        "${LAMA_RUNTIME_DIR}"
)