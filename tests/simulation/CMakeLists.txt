# Created by GPT-6.3 Astra (openai/gpt-6.3-astra).
function(add_simulation_test target test_name)
    add_executable(${target} ${target}.cpp)
    target_link_libraries(${target} PRIVATE chaos-simulation)
    add_test(NAME ${test_name} COMMAND ${target} WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
endfunction()

add_simulation_test(geometry-test chaos-simulation)
add_simulation_test(roles-test chaos-simulation-roles)
add_simulation_test(startup-test chaos-simulation-startup)
add_simulation_test(schedule-test chaos-simulation-schedule)
add_simulation_test(state-test chaos-simulation-state)
add_simulation_test(snapshot-test chaos-simulation-snapshot)

add_test(
    NAME chaos-simulation-parameter-definitions-io
    COMMAND "${CMAKE_COMMAND}" -E env "CXX=${CMAKE_CXX_COMPILER}"
        "${PROJECT_SOURCE_DIR}/tests/simulation/verify-parameter-definitions-io.sh"
        "${PROJECT_BINARY_DIR}"
    WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
