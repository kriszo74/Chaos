# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
add_library(chaos-simulation INTERFACE)
target_include_directories(chaos-simulation INTERFACE
    "${PROJECT_SOURCE_DIR}/src/simulation/values/include")
