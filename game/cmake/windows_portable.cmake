# Package source defaults, never the developer's runtime settings or save.
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION . COMPONENT GameRuntime)
if (NOT GAME_EMBED_ASSETS)
    install(DIRECTORY "${PROJECT_SOURCE_DIR}/resources/"
        DESTINATION resources COMPONENT GameRuntime
        PATTERN "config.yaml" EXCLUDE
        PATTERN "settings.yaml" EXCLUDE
        PATTERN "game.yaml" EXCLUDE
        PATTERN ".gitkeep" EXCLUDE)
endif()
install(FILES
    "${PROJECT_SOURCE_DIR}/resources/config.yaml"
    "${PROJECT_SOURCE_DIR}/resources/settings.yaml"
    DESTINATION . COMPONENT GameRuntime)

set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_NAME "${PROJECT_NAME}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Snooze. Lose. Repeat")
set(CPACK_PACKAGE_FILE_NAME "${PROJECT_NAME}-windows")
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/dist")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
# Exclude raylib's development libraries, headers and CMake package files.
set(CPACK_INSTALL_CMAKE_PROJECTS
    "${CMAKE_BINARY_DIR};${PROJECT_NAME};GameRuntime;/")
include(CPack)
