# Created by GPT-6.3 Astra (openai/gpt-6.3-astra).
function(add_interaction_test target test_name)
    add_executable(${target} ${target}.cpp)
    target_link_libraries(${target} PRIVATE chaos-interaction)
    add_test(NAME ${test_name} COMMAND ${target} WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
endfunction()

add_interaction_test(camera-test chaos-interaction-camera)
add_interaction_test(input-test chaos-interaction-input)
add_interaction_test(session-test chaos-interaction-session)
target_link_libraries(input-test PRIVATE chaos-simulation)
