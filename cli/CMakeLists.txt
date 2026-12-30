# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
add_executable(chaos-headless main.cpp)
target_compile_features(chaos-headless PRIVATE cxx_std_17)
target_link_libraries(chaos-headless PRIVATE chaos-tools)
