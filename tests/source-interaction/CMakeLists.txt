# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
function(add_source_interaction_test target test_name)
    add_executable(${target} ${target}.cpp)
    target_link_libraries(${target} PRIVATE chaos-source-interaction)
    add_test(NAME ${test_name} COMMAND ${target} WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
endfunction()

add_source_interaction_test(source-interaction-test chaos-source-interaction)
