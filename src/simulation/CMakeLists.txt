# Created by GPT-6.3 Astra (openai/gpt-6.3-astra).
add_library(chaos-simulation STATIC
    geometry.cpp geometry.h
    roles.cpp roles.h
    schedule.cpp schedule.h
    simulation.cpp simulation.h
    snapshot.h
    startup.cpp startup.h)
target_compile_features(chaos-simulation PUBLIC cxx_std_17)
target_include_directories(chaos-simulation PUBLIC "${PROJECT_SOURCE_DIR}/src")
