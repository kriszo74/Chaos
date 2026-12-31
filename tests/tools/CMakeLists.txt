# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
add_executable(case-test case-test.cpp)
target_link_libraries(case-test PRIVATE chaos-tools)
add_test(NAME chaos-tools-case COMMAND case-test WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")

add_executable(cli-test cli-test.cpp)
target_link_libraries(cli-test PRIVATE chaos-tools)
add_test(NAME chaos-tools-cli
    COMMAND cli-test "${PROJECT_BINARY_DIR}/chaos-headless"
    WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")

add_executable(replay-test replay-test.cpp)
target_link_libraries(replay-test PRIVATE chaos-tools)
add_test(NAME chaos-tools-replay COMMAND replay-test WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")

add_executable(preset-test preset-test.cpp)
target_link_libraries(preset-test PRIVATE chaos-tools)
target_compile_definitions(preset-test PRIVATE
    CHAOS_TOOLS_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
    CHAOS_CXX_COMPILER="${CMAKE_CXX_COMPILER}")
add_test(NAME chaos-tools-preset COMMAND preset-test WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
