# Self-contained legal FrameView reader fixture.
# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
cmake_minimum_required(VERSION 3.21)
project(ChaosLegalFrameView LANGUAGES CXX)

add_subdirectory(src/simulation)
add_subdirectory(src/interaction)

add_executable(legal-frame-view-reader reader.cpp)
target_link_libraries(legal-frame-view-reader PRIVATE chaos-interaction)
