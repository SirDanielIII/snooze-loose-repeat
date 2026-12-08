#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace rage {
    inline constexpr int minTargetFps = 30;
    inline constexpr int maxTargetFps = 360;

    // Stable game.yaml values. Append new checkpoints to preserve existing saves.
    enum class TutorialCheckpoint { Bed, Refreshed, Bathroom, Kitchen, LivingRoom, Garage };
    enum class GameMode { Regular, Hardcore };

    struct GameConfig {
        std::string version = "v1.1";
        int windowWidth = 1600;
        int windowHeight = 900;
        int targetFps = 60;
        bool unlimitedFps = false;
        bool showFps = false;
        bool fullscreen = false;
        float masterVolume = 0.5f;
        bool muted = false;
        float musicVolume = 0.8f; // Music slider; multiplied by the master volume.
        float sfxVolume = 1.0f;   // Sound effects, UI and voice slider.
        bool showHitboxes = false;
        float collisionOffsetX = 0;
        float collisionOffsetY = 0;
        float moveSpeed = 220.0f;
        float groundAcceleration = 1100.0f;
        float counterStrafeAcceleration = 1800.0f;
        float groundFriction = 500.0f;
        float startSpeed = 90.0f;
        float jumpSpeed = 580.0f;
        float gravity = 1750.0f;
        float climbSpeed = 180.0f;
        float climbContactDistance = 2.0f;
        float bounceClimbLock = 0.2f;
        float standingWidth = 30.0f;
        float standingHeight = 44.0f;
        float crouchHeightMultiplier = 0.5f;
        float crouchSpeedMultiplier = 0.2f;
        float crouchJumpMultiplier = 1.2f;
        float charactersPerSecond = 40.0f; // Developer tuning (config.yaml, dialogue.characters_per_second).
        float maxStamina = 100.0f;
        float climbStaminaDrain = 45.0f;
        float jumpStaminaCost = 18.0f;
        float crouchJumpStaminaCost = 30.0f;
        float crouchStaminaDrain = 2.0f;
        float staminaRegen = 40.0f;
        float lowStaminaThreshold = 0.3f; // Red bar and horizontal slowdown; fraction of max stamina.
        float exhaustionRecoveryThreshold = 0.15f; // Fraction of max stamina.
        float exhaustedSpeedMultiplier = 0.5f;
        int lastLevel = 0; // Saved in session.last_level; Continue restarts/resumes this level.
        // Persistent progression (game.yaml, `progress:`). All new games
        // begin at Level 0; completing a level unlocks the next one.
        bool gameStarted = false;
        TutorialCheckpoint tutorialCheckpoint = TutorialCheckpoint::Bed;
        int highestUnlockedLevel = 0;
        int highestPlayedLevel = 0; // Furthest level actually entered.
        bool gameCompleted = false;
        GameMode gameMode = GameMode::Regular;
        int livesLost = 0; // Shared across unbeaten levels; saved at the start of every death.
        int regularLives = 67; // Developer tuning only (config.yaml).
        int hardcoreLives = 1;
        // Debug override (config.yaml, `debug.unlock_all_levels`).
        // Allows selecting every level; gameplay progression is saved normally.
        bool unlockAllLevels = false;
        // Debug (config.yaml, `debug.invincible`): hazards and falls can't kill the player.
        bool invincible = false;
        bool infiniteStamina = false; // Debug: keep stamina full and prevent exhaustion.
        bool checkpointShortcuts = false; // Debug number-key checkpoint jumps.
        int EffectiveTargetFps() const { return unlimitedFps ? 0 : targetFps; }
    };

    // A deliberately small YAML subset: section maps with numbers, bools and named game modes.
    // Load overlays valid keys onto the current values; bad/missing keys keep their defaults.
    // Runtime user preferences exclude player tuning so packaged edits always apply.
    enum class ConfigFile { All, Tuning, Settings, SaveData };

    class ConfigStore {
    public:
        GameConfig values;
        std::vector<std::string> diagnostics;

        bool Load(const std::filesystem::path &path, bool optional = false, bool preferencesOnly = false);

        bool Save(const std::filesystem::path &path, bool preferencesOnly = false);

        bool LoadFile(const std::filesystem::path &path, ConfigFile kind, bool optional = false);
        bool SaveFile(const std::filesystem::path &path, ConfigFile kind);
        static std::filesystem::path DefaultSettingsPath();
        static std::filesystem::path DefaultGamePath();
    private:
        ConfigFile fileKind = ConfigFile::All;
    };
}
