# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
add_library(chaos-tools STATIC
    include/chaos/tools/case.h
    internal/shared.h
    internal/case.cpp
    internal/compare.cpp
    internal/replay.cpp
    internal/scenario_document.cpp)
target_compile_features(chaos-tools PUBLIC cxx_std_17)
target_include_directories(chaos-tools PUBLIC
    "${PROJECT_SOURCE_DIR}/src/tools/include")
target_link_libraries(chaos-tools PRIVATE chaos-simulation)
