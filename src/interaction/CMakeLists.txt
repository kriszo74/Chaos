# Created by GPT-6.3 Astra (openai/gpt-6.3-astra).
add_library(chaos-interaction STATIC
    include/chaos/interaction/values.h
    include/chaos/interaction/input.h
    include/chaos/interaction/session.h
    internal/camera.cpp internal/camera.h
    internal/input.cpp internal/input.h
    internal/session.cpp)
target_compile_features(chaos-interaction PUBLIC cxx_std_17)
target_include_directories(chaos-interaction PUBLIC
    "${PROJECT_SOURCE_DIR}/src/interaction/include"
    "${PROJECT_SOURCE_DIR}/src/simulation/values/include")
target_link_libraries(chaos-interaction PRIVATE chaos-simulation)
