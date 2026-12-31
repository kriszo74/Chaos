# Created by GPT-6.3 Astra (openai/gpt-6.3-astra).
find_package(Qt6 6.12.1 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

add_library(space-view STATIC
    colors.cpp colors.h
    emission.cpp emission.h
    run-controls.cpp run-controls.h
    session-driver.cpp session-driver.h
    space-view.cpp space-view.h)
target_compile_features(space-view PUBLIC cxx_std_17)
target_link_libraries(space-view PUBLIC Qt6::Widgets chaos-interaction)

set(chaos_config_path "${PROJECT_SOURCE_DIR}/src/config.toml")
qt_add_executable(chaos main.cpp)
target_link_libraries(chaos PRIVATE space-view)
target_compile_definitions(chaos PRIVATE CHAOS_CONFIG_PATH="${chaos_config_path}")

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    qt_add_executable(gui-rendering-test
        gui-rendering-test.cpp
        gui-test-support.h)
    target_link_libraries(gui-rendering-test PRIVATE space-view Qt6::Test)
    qt_add_executable(gui-input-test
        gui-input-test.cpp
        session-input-presentation-test.cpp
        gui-test-support.h)
    target_link_libraries(gui-input-test PRIVATE space-view Qt6::Test)
    qt_add_executable(gui-popup-test
        gui-popup-test.cpp
        session-popup-test.cpp
        gui-test-support.h)
    target_link_libraries(gui-popup-test PRIVATE space-view Qt6::Test)
    qt_add_executable(gui-run-lifecycle-test
        gui-run-lifecycle-test.cpp
        session-driver-test.cpp
        gui-test-support.h)
    target_link_libraries(gui-run-lifecycle-test PRIVATE space-view Qt6::Test)
    qt_add_executable(space-view-test space-view-test-dispatch.cpp)
    target_link_libraries(space-view-test PRIVATE Qt6::Core)
    add_dependencies(space-view-test
        gui-rendering-test
        gui-input-test
        gui-popup-test
        gui-run-lifecycle-test)
    qt_add_executable(chaos-session-probe main.cpp)
    target_link_libraries(chaos-session-probe PRIVATE space-view)
    target_compile_definitions(chaos-session-probe PRIVATE
        CHAOS_CONFIG_PATH="${chaos_config_path}"
        CHAOS_SESSION_PROBE=1)
    add_dependencies(gui-popup-test chaos-session-probe)
    add_dependencies(gui-run-lifecycle-test chaos-session-probe)
    add_test(NAME space-view-rendering COMMAND gui-rendering-test -platform offscreen
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
    add_test(NAME space-view-rendering-dpr2 COMMAND gui-rendering-test -platform offscreen
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
    add_test(NAME space-view-input COMMAND gui-input-test -platform offscreen
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
    add_test(NAME space-view-input-dpr2 COMMAND gui-input-test -platform offscreen
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
    add_test(NAME space-view-popup COMMAND gui-popup-test -platform offscreen
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
    add_test(NAME space-view-popup-dpr2 COMMAND gui-popup-test -platform offscreen
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
    add_test(NAME space-view-run-lifecycle COMMAND gui-run-lifecycle-test -platform offscreen
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
    add_test(NAME space-view-run-lifecycle-dpr2 COMMAND gui-run-lifecycle-test -platform offscreen
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
    add_test(NAME space-view-dispatcher
        COMMAND bash "${PROJECT_SOURCE_DIR}/src/gui/dispatcher-compat-test.sh"
            "${PROJECT_BINARY_DIR}"
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
    set_tests_properties(
        space-view-rendering space-view-rendering-dpr2
        space-view-input space-view-input-dpr2
        space-view-popup space-view-popup-dpr2
        space-view-run-lifecycle space-view-run-lifecycle-dpr2
        space-view-dispatcher
        PROPERTIES RESOURCE_LOCK "desktop-display")
    set_tests_properties(space-view-run-lifecycle space-view-run-lifecycle-dpr2
        PROPERTIES RESOURCE_LOCK "desktop-display;clock")
    set_tests_properties(
        space-view-rendering-dpr2
        space-view-input-dpr2
        space-view-popup-dpr2
        space-view-run-lifecycle-dpr2
        PROPERTIES ENVIRONMENT "QT_SCALE_FACTOR=2")
endif()
