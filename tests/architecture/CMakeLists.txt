# Qt-free architecture guard fixture suite.
# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
find_program(CHAOS_PYTHON3_EXECUTABLE NAMES python3 REQUIRED)
add_test(
    NAME chaos-architecture-guards
    COMMAND "${CHAOS_PYTHON3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_guards.py"
            --root "${PROJECT_SOURCE_DIR}"
    WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
