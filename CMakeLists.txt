# Created by GPT-6.3 Astra.
cmake_minimum_required(VERSION 3.21)
project(Chaos LANGUAGES CXX)

option(CHAOS_BUILD_GUI "Build the Qt desktop application" ON)

add_library(chaos-simulation STATIC
    src/simulation/geometry.cpp src/simulation/geometry.h
    src/simulation/roles.cpp src/simulation/roles.h
    src/simulation/schedule.cpp src/simulation/schedule.h
    src/simulation/simulation.cpp src/simulation/simulation.h
    src/simulation/snapshot.h
    src/simulation/startup.cpp src/simulation/startup.h)
target_compile_features(chaos-simulation PUBLIC cxx_std_17)
target_include_directories(chaos-simulation PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

include(CTest)
if(BUILD_TESTING)
    add_executable(geometry-test tests/simulation/geometry-test.cpp)
    target_link_libraries(geometry-test PRIVATE chaos-simulation)
    add_test(NAME chaos-simulation COMMAND geometry-test)

    add_executable(roles-test tests/simulation/roles-test.cpp)
    target_link_libraries(roles-test PRIVATE chaos-simulation)
    add_test(NAME chaos-simulation-roles COMMAND roles-test)

    add_executable(startup-test tests/simulation/startup-test.cpp)
    target_link_libraries(startup-test PRIVATE chaos-simulation)
    add_test(NAME chaos-simulation-startup COMMAND startup-test)

    add_executable(schedule-test tests/simulation/schedule-test.cpp)
    target_link_libraries(schedule-test PRIVATE chaos-simulation)
    add_test(NAME chaos-simulation-schedule COMMAND schedule-test)

    add_executable(state-test tests/simulation/state-test.cpp)
    target_link_libraries(state-test PRIVATE chaos-simulation)
    add_test(NAME chaos-simulation-state COMMAND state-test)

    add_executable(snapshot-test tests/simulation/snapshot-test.cpp)
    target_link_libraries(snapshot-test PRIVATE chaos-simulation)
    add_test(NAME chaos-simulation-snapshot COMMAND snapshot-test)
endif()

if(CHAOS_BUILD_GUI)
    find_package(Qt6 6.12.1 REQUIRED COMPONENTS Widgets)
    qt_standard_project_setup()

    add_library(space-view STATIC
        src/colors.cpp src/colors.h
        src/emission.cpp src/emission.h
        src/run-controls.cpp src/run-controls.h
        src/space-view.cpp src/space-view.h)
    target_compile_features(space-view PUBLIC cxx_std_17)
    target_link_libraries(space-view PUBLIC Qt6::Widgets chaos-simulation)

    qt_add_executable(chaos src/main.cpp)
    target_link_libraries(chaos PRIVATE space-view)
    target_compile_definitions(chaos PRIVATE CHAOS_CONFIG_PATH="${CMAKE_CURRENT_SOURCE_DIR}/src/config.toml")

    if(BUILD_TESTING)
        find_package(Qt6 REQUIRED COMPONENTS Test)
        qt_add_executable(space-view-test src/space-view-test.cpp)
        target_link_libraries(space-view-test PRIVATE space-view Qt6::Test)
        qt_add_executable(chaos-session-probe src/main.cpp)
        target_link_libraries(chaos-session-probe PRIVATE space-view)
        target_compile_definitions(chaos-session-probe PRIVATE
            CHAOS_CONFIG_PATH="${CMAKE_CURRENT_SOURCE_DIR}/src/config.toml"
            CHAOS_SESSION_PROBE=1)
        add_test(NAME space-view COMMAND space-view-test -platform offscreen)
        add_test(NAME space-view-dpr2 COMMAND space-view-test -platform offscreen)
        set_tests_properties(space-view-dpr2 PROPERTIES ENVIRONMENT "QT_SCALE_FACTOR=2")
    endif()
endif()
