# Created by GPT-6.3 Astra.
cmake_minimum_required(VERSION 3.21)
project(Chaos LANGUAGES CXX)

option(CHAOS_BUILD_GUI "Build the Qt desktop application" ON)
option(CHAOS_BUILD_TOOLS "Build the Qt-free tools library and headless CLI" ON)
include(CTest)

# Resolve output paths before entering modules so relative overrides still
# use the project build directory. Leave generator expressions to CMake.
foreach(output_dir IN ITEMS CMAKE_RUNTIME_OUTPUT_DIRECTORY CMAKE_ARCHIVE_OUTPUT_DIRECTORY)
    if(NOT DEFINED ${output_dir})
        set(${output_dir} "${PROJECT_BINARY_DIR}")
    elseif(NOT "${${output_dir}}" MATCHES "^[$]<")
        cmake_path(ABSOLUTE_PATH ${output_dir} BASE_DIRECTORY "${PROJECT_BINARY_DIR}")
    endif()
endforeach()

add_subdirectory(src/source-interaction)
add_subdirectory(src/simulation)
add_subdirectory(src/interaction)

if(CHAOS_BUILD_TOOLS)
    add_subdirectory(src/tools)
    add_subdirectory(cli)
endif()

if(BUILD_TESTING)
    add_subdirectory(tests/source-interaction)
    add_subdirectory(tests/simulation)
    add_subdirectory(tests/interaction)
    if(CHAOS_BUILD_TOOLS)
        add_subdirectory(tests/tools)
    endif()
    add_subdirectory(tests/architecture)
endif()

if(CHAOS_BUILD_GUI)
    add_subdirectory(src/gui)
endif()
