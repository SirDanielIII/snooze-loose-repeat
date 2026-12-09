file(MAKE_DIRECTORY "${GAME_RUNTIME_DESTINATION}")

if (NOT GAME_EMBED_ASSETS)
    set(resourceDestination "${GAME_RUNTIME_DESTINATION}/resources")
    file(COPY "${GAME_RESOURCE_SOURCE}/" DESTINATION "${resourceDestination}"
        PATTERN "config.yaml" EXCLUDE
        PATTERN "settings.yaml" EXCLUDE
        PATTERN "game.yaml" EXCLUDE
        PATTERN ".gitkeep" EXCLUDE)

    # Remove copies left by older builds; runtime preferences and saves stay intact.
    file(REMOVE
        "${resourceDestination}/config.yaml"
        "${resourceDestination}/settings.yaml"
        "${resourceDestination}/game.yaml")
endif()

file(COPY_FILE "${GAME_RESOURCE_SOURCE}/config.yaml"
    "${GAME_RUNTIME_DESTINATION}/config.yaml" ONLY_IF_DIFFERENT)

# Seed preferences once. Later builds must preserve the player's settings.
if (NOT EXISTS "${GAME_RUNTIME_DESTINATION}/settings.yaml")
    file(COPY_FILE "${GAME_RESOURCE_SOURCE}/settings.yaml"
        "${GAME_RUNTIME_DESTINATION}/settings.yaml")
endif()
