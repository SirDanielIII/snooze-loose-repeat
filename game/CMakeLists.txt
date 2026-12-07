cmake_minimum_required(VERSION 3.24...3.30)
project(snooze-lose-repeat)

# Require C++20 without compiler-specific language extensions.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(GAME_PORTABLE_BUILD "Build a standalone Windows package with MinGW" OFF)
if (GAME_PORTABLE_BUILD)
    if (NOT MINGW OR NOT "${PLATFORM}" MATCHES "^(|Desktop)$")
        message(FATAL_ERROR "GAME_PORTABLE_BUILD requires a Windows MinGW desktop toolchain")
    endif()
    # Build dependencies with this compiler instead of using installed DLLs.
    set(BUILD_SHARED_LIBS OFF)
    set(USE_EXTERNAL_GLFW OFF)
    set(FETCHCONTENT_TRY_FIND_PACKAGE_MODE NEVER)
endif()

include(FetchContent)

# Generate compile_commands.json with Makefile and Ninja generators.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Prefer an installed raylib package; otherwise fetch the configured release.
set(RAYLIB_VERSION 6.0)

FetchContent_Declare(
    raylib
    DOWNLOAD_EXTRACT_TIMESTAMP OFF
    URL https://github.com/raysan5/raylib/archive/refs/tags/${RAYLIB_VERSION}.tar.gz
    FIND_PACKAGE_ARGS
)

FetchContent_MakeAvailable(raylib)

# Create the executable; src/CMakeLists.txt discovers sources, headers and tests.
add_executable(${PROJECT_NAME})
add_subdirectory(src)

if (GAME_PORTABLE_BUILD)
    # Include libstdc++, libgcc and winpthread in the executable.
    target_link_options(${PROJECT_NAME} PRIVATE -static)
endif()

# Register window-free desktop self-tests when BUILD_TESTING is enabled.
include(CTest)
if (BUILD_TESTING AND NOT "${PLATFORM}" STREQUAL "Web")
    add_test(NAME game_self_tests COMMAND $<TARGET_FILE:${PROJECT_NAME}> --self-test)
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/${PROJECT_NAME})

set_property(TARGET ${PROJECT_NAME} PROPERTY VS_DEBUGGER_WORKING_DIRECTORY $<TARGET_FILE_DIR:${PROJECT_NAME}>)

# Stage assets and configuration on every build, including asset-only edits.
# Desktop: beside the executable. Web: in the build root for preloading.
if ("${PLATFORM}" STREQUAL "Web")
    set(GAME_RUNTIME_DESTINATION "${CMAKE_BINARY_DIR}")
else()
    set(GAME_RUNTIME_DESTINATION "$<TARGET_FILE_DIR:${PROJECT_NAME}>")
endif()
add_custom_target(stage_game_resources
    COMMAND ${CMAKE_COMMAND}
        "-DGAME_RESOURCE_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/resources"
        "-DGAME_RUNTIME_DESTINATION=${GAME_RUNTIME_DESTINATION}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/stage_resources.cmake"
    VERBATIM)
add_dependencies(${PROJECT_NAME} stage_game_resources)

#set(raylib_VERBOSE 1)
target_link_libraries(${PROJECT_NAME} raylib)

# Use the same GLFW backend as raylib for native window aspect-ratio constraints.
if (NOT DEFINED PLATFORM OR "${PLATFORM}" STREQUAL "Desktop")
    if (NOT TARGET glfw)
        find_package(glfw3 CONFIG REQUIRED)
    endif()
    target_link_libraries(${PROJECT_NAME} glfw)
    target_compile_definitions(${PROJECT_NAME} PRIVATE RAGE_DESKTOP_GLFW)
endif()

# Web builds require an Emscripten toolchain and PLATFORM=Web.
if ("${PLATFORM}" STREQUAL "Web")
    # Emit snooze-lose-repeat.html and preload the staged resources.
    set_target_properties(${PROJECT_NAME} PROPERTIES SUFFIX ".html")
    target_link_options(${PROJECT_NAME} PUBLIC -sUSE_GLFW=3
        "SHELL:--preload-file resources"
        "SHELL:--preload-file config.yaml"
        "SHELL:--preload-file settings.yaml")
endif()

# Link the Apple frameworks on Apple targets.
if (APPLE)
    target_link_libraries(${PROJECT_NAME} "-framework IOKit")
    target_link_libraries(${PROJECT_NAME} "-framework Cocoa")
    target_link_libraries(${PROJECT_NAME} "-framework OpenGL")
endif()

if (GAME_PORTABLE_BUILD)
    include(cmake/windows_portable.cmake)
endif()
