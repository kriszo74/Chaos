# Created by GPT-6.3 Astra (openai/gpt-6.3-astra).
find_package(Qt6 6.12.1 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

# The desktop sources stay in src/ until the GUI migration.
add_library(space-view STATIC
    ../colors.cpp ../colors.h
    ../emission.cpp ../emission.h
    ../run-controls.cpp ../run-controls.h
    session-driver.cpp session-driver.h
    ../space-view.cpp ../space-view.h)
target_compile_features(space-view PUBLIC cxx_std_17)
target_link_libraries(space-view PUBLIC Qt6::Widgets chaos-simulation chaos-interaction)

set(chaos_config_path "${PROJECT_SOURCE_DIR}/src/config.toml")
qt_add_executable(chaos ../main.cpp)
target_link_libraries(chaos PRIVATE space-view)
target_compile_definitions(chaos PRIVATE CHAOS_CONFIG_PATH="${chaos_config_path}")

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    qt_add_executable(space-view-test
        ../space-view-test.cpp
        ../session-driver-test.cpp
        ../session-input-presentation-test.cpp
        ../session-popup-test.cpp)
    target_link_libraries(space-view-test PRIVATE space-view Qt6::Test chaos-interaction)
    qt_add_executable(chaos-session-probe ../main.cpp)
    target_link_libraries(chaos-session-probe PRIVATE space-view)
    target_compile_definitions(chaos-session-probe PRIVATE
        CHAOS_CONFIG_PATH="${chaos_config_path}"
        CHAOS_SESSION_PROBE=1)
    add_test(NAME space-view COMMAND space-view-test -platform offscreen
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
    add_test(NAME space-view-dpr2 COMMAND space-view-test -platform offscreen
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
    set_tests_properties(space-view-dpr2 PROPERTIES ENVIRONMENT "QT_SCALE_FACTOR=2")
endif()
