# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
add_library(chaos-source-interaction STATIC
    internal/boundary.cpp)
target_compile_features(chaos-source-interaction PUBLIC cxx_std_17)
target_include_directories(chaos-source-interaction PUBLIC
    "${PROJECT_SOURCE_DIR}/src/source-interaction/include")
