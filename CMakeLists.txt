# Created by GPT-6.3 Astra.
cmake_minimum_required(VERSION 3.21)
project(Chaos LANGUAGES CXX)

find_package(Qt6 6.12.1 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

add_library(space-view STATIC src/space-view.cpp src/space-view.h)
target_compile_features(space-view PUBLIC cxx_std_17)
target_link_libraries(space-view PUBLIC Qt6::Widgets)

qt_add_executable(chaos src/main.cpp)
target_link_libraries(chaos PRIVATE space-view)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    qt_add_executable(space-view-test src/space-view-test.cpp)
    target_link_libraries(space-view-test PRIVATE space-view Qt6::Test)
    add_test(NAME space-view COMMAND space-view-test -platform offscreen)
endif()
