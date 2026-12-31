# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
add_library(chaos-tools STATIC
    include/chaos/tools/case.h
    include/chaos/tools/preset.h
    internal/shared.h
    internal/case.cpp
    internal/compare.cpp
    internal/replay.cpp
    internal/scenario_document.cpp
    internal/preset_catalogue.cpp
    internal/preset_model.h
    internal/preset_model.cpp
    internal/toml.h
    internal/toml.cpp
    internal/sqlite_api.h
    internal/preset_store.cpp
    internal/preset_replay.cpp)
target_compile_features(chaos-tools PUBLIC cxx_std_17)
target_include_directories(chaos-tools PUBLIC
    "${PROJECT_SOURCE_DIR}/src/tools/include")

find_package(SQLite3 QUIET)
if(SQLite3_FOUND)
    set(CHAOS_TOOLS_SQLITE_LIBRARY SQLite::SQLite3)
else()
    find_library(CHAOS_TOOLS_SQLITE_RUNTIME
        NAMES sqlite3 libsqlite3.so.0
        HINTS "/usr/lib/${CMAKE_LIBRARY_ARCHITECTURE}" "/lib/${CMAKE_LIBRARY_ARCHITECTURE}")
    if(NOT CHAOS_TOOLS_SQLITE_RUNTIME)
        message(FATAL_ERROR "chaos-tools requires SQLite3 (install libsqlite3-dev or the SQLite runtime library)")
    endif()
    add_library(sqlite3-runtime UNKNOWN IMPORTED)
    set_target_properties(sqlite3-runtime PROPERTIES
        IMPORTED_LOCATION "${CHAOS_TOOLS_SQLITE_RUNTIME}")
    set(CHAOS_TOOLS_SQLITE_LIBRARY sqlite3-runtime)
endif()

target_link_libraries(chaos-tools PRIVATE
    chaos-simulation
    ${CHAOS_TOOLS_SQLITE_LIBRARY})
