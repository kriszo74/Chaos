# Created by GPT-6.3 Astra (openai/gpt-6.3-astra).
add_library(chaos-simulation STATIC
    internal/geometry.cpp
    internal/parameters.cpp
    internal/roles.cpp
    internal/schedule.cpp
    internal/simulation.cpp
    internal/snapshot.cpp
    internal/startup.cpp)
target_compile_features(chaos-simulation PUBLIC cxx_std_17)
target_include_directories(chaos-simulation PUBLIC
    "${PROJECT_SOURCE_DIR}/src/simulation/include"
    "${PROJECT_SOURCE_DIR}/src/simulation/values/include")
target_link_libraries(chaos-simulation PRIVATE chaos-source-interaction)
