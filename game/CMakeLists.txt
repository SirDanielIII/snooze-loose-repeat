cmake_minimum_required(VERSION 3.24...3.30)
project(snooze-lose-repeat)

# Require C++20 without compiler-specific language extensions.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Emscripten is a separate toolchain, not a mode of the native compiler.
if (EMSCRIPTEN AND NOT DEFINED PLATFORM)
    set(PLATFORM Web CACHE STRING "raylib platform")
endif()
if ("${PLATFORM}" STREQUAL "Web" AND NOT EMSCRIPTEN)
    message(FATAL_ERROR "Web builds require emcmake and a separate build directory")
endif()
if (EMSCRIPTEN AND NOT "${PLATFORM}" STREQUAL "Web")
    message(FATAL_ERROR "Emscripten requires PLATFORM=Web")
endif()

set(portableDefault OFF)
if (WIN32 AND MINGW AND "${PLATFORM}" MATCHES "^(|Desktop)$")
    set(portableDefault ON)
endif()
option(GAME_PORTABLE_BUILD "Build a standalone Windows package with MinGW" ${portableDefault})
include(CMakeDependentOption)
cmake_dependent_option(GAME_EMBED_ASSETS "Bundle runtime assets inside the Windows executable"
    ON "GAME_PORTABLE_BUILD" OFF)
if (GAME_PORTABLE_BUILD)
    if (NOT WIN32 OR NOT MINGW OR NOT "${PLATFORM}" MATCHES "^(|Desktop)$")
        message(FATAL_ERROR "GAME_PORTABLE_BUILD requires a Windows MinGW desktop toolchain")
    endif()
    # Build dependencies with this compiler instead of using installed DLLs.
    set(BUILD_SHARED_LIBS OFF)
    set(USE_EXTERNAL_GLFW OFF)
    set(FETCHCONTENT_TRY_FIND_PACKAGE_MODE NEVER)
endif()
if ("${PLATFORM}" STREQUAL "Web")
    # Never pick up an installed native raylib when cross-compiling.
    set(BUILD_SHARED_LIBS OFF)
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

# Embed the Explorer/shortcut icon independently of asset embedding.
if (WIN32)
    set(appIcon "${CMAKE_CURRENT_SOURCE_DIR}/resources/icon.ico")
    if (EXISTS "${appIcon}")
        enable_language(RC)
        set(appIconRc "${CMAKE_CURRENT_BINARY_DIR}/application_icon.rc")
        file(CONFIGURE OUTPUT "${appIconRc}" CONTENT "1 ICON \"${appIcon}\"\n" @ONLY)
        set_source_files_properties("${appIconRc}" PROPERTIES OBJECT_DEPENDS "${appIcon}")
        target_sources(${PROJECT_NAME} PRIVATE "${appIconRc}")
    endif()
endif()

if (GAME_PORTABLE_BUILD)
    # Include libstdc++, libgcc and winpthread in the executable.
    target_link_options(${PROJECT_NAME} PRIVATE -static)
    # GCC 15's MinGW runtime archives can reference CRT helpers after the
    # providing archive has already been searched. Request them up front.
    if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
        AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL "15"
        AND CMAKE_SIZEOF_VOID_P EQUAL 8)
        target_link_options(${PROJECT_NAME} PRIVATE
            "LINKER:--undefined=__intrinsic_setjmpex"
            "LINKER:--undefined=__ms_vsnprintf")
    endif()
endif()

# Register window-free desktop self-tests when BUILD_TESTING is enabled.
include(CTest)
if (BUILD_TESTING AND NOT "${PLATFORM}" STREQUAL "Web")
    add_test(NAME game_self_tests COMMAND $<TARGET_FILE:${PROJECT_NAME}> --self-test)
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/${PROJECT_NAME})

set_property(TARGET ${PROJECT_NAME} PROPERTY VS_DEBUGGER_WORKING_DIRECTORY $<TARGET_FILE_DIR:${PROJECT_NAME}>)

# The same list drives embedded resources and web relinking on asset-only edits.
if (GAME_EMBED_ASSETS OR "${PLATFORM}" STREQUAL "Web")
    set(GAME_RESOURCE_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/resources")
    file(GLOB_RECURSE GAME_ASSET_FILES CONFIGURE_DEPENDS LIST_DIRECTORIES false
        "${GAME_RESOURCE_SOURCE}/*")
    list(REMOVE_ITEM GAME_ASSET_FILES "${GAME_RESOURCE_SOURCE}/config.yaml"
        "${GAME_RESOURCE_SOURCE}/settings.yaml" "${GAME_RESOURCE_SOURCE}/game.yaml")
    list(FILTER GAME_ASSET_FILES EXCLUDE REGEX "/[.]gitkeep$")
    list(SORT GAME_ASSET_FILES)
endif()

if (GAME_EMBED_ASSETS)
    include(cmake/embedded_assets.cmake)
endif()

if (NOT "${PLATFORM}" STREQUAL "Web")
    # In embedded builds, only the two editable configuration files are staged.
    add_custom_target(stage_game_resources
        COMMAND ${CMAKE_COMMAND}
            "-DGAME_RESOURCE_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/resources"
            "-DGAME_RUNTIME_DESTINATION=$<TARGET_FILE_DIR:${PROJECT_NAME}>"
            "-DGAME_EMBED_ASSETS=${GAME_EMBED_ASSETS}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/stage_resources.cmake"
        VERBATIM)
    add_dependencies(${PROJECT_NAME} stage_game_resources)
endif()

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

# Web builds use the existing Emscripten frame loop and a virtual filesystem.
if ("${PLATFORM}" STREQUAL "Web")
    include(cmake/web_build.cmake)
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
