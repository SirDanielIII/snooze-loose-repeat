# Stage a clean, private virtual filesystem, then preload it using absolute paths.
# Relink for any changed, added or deleted asset, even without C++ changes.
set(webStage "${CMAKE_CURRENT_BINARY_DIR}/web_resources")
set(webStamp "${webStage}/ready.stamp")
set(webManifest "${CMAKE_CURRENT_BINARY_DIR}/web_asset_list.txt")
string(JOIN "\n" webAssetList ${GAME_ASSET_FILES})
file(CONFIGURE OUTPUT "${webManifest}" CONTENT "${webAssetList}\n" @ONLY)
add_custom_command(OUTPUT "${webStamp}"
    COMMAND ${CMAKE_COMMAND} -E rm -rf "${webStage}"
    COMMAND ${CMAKE_COMMAND}
        "-DGAME_RESOURCE_SOURCE=${GAME_RESOURCE_SOURCE}"
        "-DGAME_RUNTIME_DESTINATION=${webStage}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/stage_resources.cmake"
    COMMAND ${CMAKE_COMMAND} -E touch "${webStamp}"
    DEPENDS ${GAME_ASSET_FILES} "${webManifest}"
        "${GAME_RESOURCE_SOURCE}/config.yaml" "${GAME_RESOURCE_SOURCE}/settings.yaml"
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/stage_resources.cmake"
    VERBATIM)
add_custom_target(stage_web_resources DEPENDS "${webStamp}")
add_dependencies(${PROJECT_NAME} stage_web_resources)
# The browser reads its favicon outside the Emscripten virtual filesystem.
if (EXISTS "${GAME_RESOURCE_SOURCE}/icon.png")
    add_custom_target(stage_web_icon
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${GAME_RESOURCE_SOURCE}/icon.png" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/icon.png"
        VERBATIM)
    add_dependencies(${PROJECT_NAME} stage_web_icon)
endif()
set(webShell "${CMAKE_CURRENT_SOURCE_DIR}/cmake/web_shell.html")
set_target_properties(${PROJECT_NAME} PROPERTIES SUFFIX ".html")
set_property(TARGET ${PROJECT_NAME} APPEND PROPERTY LINK_DEPENDS "${webStamp}" "${webShell}")
target_compile_definitions(${PROJECT_NAME} PRIVATE PLATFORM_WEB)
# Replace only the web target's frame counter. The game still draws the overlay.
target_sources(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/web/fps.cpp")
target_link_options(${PROJECT_NAME} PRIVATE
    "LINKER:--wrap=EndDrawing" "LINKER:--wrap=GetFPS"
    -sUSE_GLFW=3 -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1048576
    "SHELL:--shell-file \"${webShell}\""
    "SHELL:--preload-file \"${webStage}/resources@/resources\""
    "SHELL:--preload-file \"${webStage}/config.yaml@/config.yaml\""
    "SHELL:--preload-file \"${webStage}/settings.yaml@/settings.yaml\"")
