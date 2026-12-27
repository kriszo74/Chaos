cmake_minimum_required(VERSION 3.21)
project(s0-capture LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CHAOS_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../../..")
find_package(Qt6 6.12.1 REQUIRED COMPONENTS Widgets Test)
add_executable(s0-capture s0-capture.cpp)
target_include_directories(s0-capture PRIVATE "${CHAOS_ROOT}/src")
target_link_libraries(s0-capture PRIVATE
    "${CHAOS_ROOT}/build/space-view/libspace-view.a"
    Qt6::Widgets Qt6::Test)
