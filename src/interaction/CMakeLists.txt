# Created by GPT-6.3 Astra (openai/gpt-6.3-astra).
add_library(chaos-interaction STATIC
    camera.cpp camera.h
    input.cpp input.h
    session.cpp session.h)
target_compile_features(chaos-interaction PUBLIC cxx_std_17)
target_include_directories(chaos-interaction PUBLIC
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/simulation/values/include")
target_link_libraries(chaos-interaction PRIVATE chaos-simulation)
