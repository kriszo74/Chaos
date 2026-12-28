# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
add_library(chaos-interaction STATIC src/session.cpp)
target_include_directories(chaos-interaction PUBLIC
    "${PROJECT_SOURCE_DIR}/src/interaction/include"
    "${PROJECT_SOURCE_DIR}/src/simulation/values/include")
target_link_libraries(chaos-interaction PRIVATE chaos-simulation)
