#pragma once

#include <array>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace rage {
    inline constexpr int minTargetFps = 30;
    inline constexpr int maxTargetFps = 360;

    // Stable game.yaml values. Append new checkpoints to preserve existing saves.
    enum class TutorialCheckpoint { Bed, Refreshed, Bathroom, Kitchen, LivingRoom, Garage };
    enum class GameMode { Regular, Hardcore };
    enum class DebugOption { Hitboxes, UnlockLevels, Invincible, InfiniteStamina, CheckpointShortcuts, Count };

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
        // Debug (config.yaml, `debug.invincible`): hazards cannot kill the player, but void falls remain lethal.
        bool invincible = false;
        bool infiniteStamina = false; // Debug: keep stamina full and prevent exhaustion.
        bool checkpointShortcuts = false; // Debug number-key checkpoint jumps.
        // Optional replay overrides belong to the completed save, not developer tuning.
        std::array<std::optional<bool>, static_cast<std::size_t>(DebugOption::Count)> postgameDebug{};
        bool DebugEnabled(DebugOption option) const;
        bool TogglePostgameDebug(DebugOption option);
        int EffectiveTargetFps() const { return unlimitedFps ? 0 : targetFps; }
    };

    struct DebugOptionInfo {
        const char *key;
        const char *label;
        const char *description;
        bool GameConfig::*tuning;
    };

    inline constexpr std::array<DebugOptionInfo, static_cast<std::size_t>(DebugOption::Count)> debugOptions{{
        {"show_hitboxes", "SHOW HITBOXES", "Draw collision boxes and labels.", &GameConfig::showHitboxes},
        {"unlock_all_levels", "UNLOCK ALL LEVELS", "Bypass level locks (already unlocked after completion).", &GameConfig::unlockAllLevels},
        {"invincible", "INVINCIBILITY", "Prevent hazard deaths; falling into the void is still fatal.", &GameConfig::invincible},
        {"infinite_stamina", "INFINITE STAMINA", "Keep stamina full and prevent exhaustion.", &GameConfig::infiniteStamina},
        {"checkpoint_shortcuts", "CHECKPOINT SHORTCUTS", "Number keys jump to checkpoints; 1 restarts the level.", &GameConfig::checkpointShortcuts}
    }};

    inline bool GameConfig::DebugEnabled(DebugOption option) const {
        const auto index = static_cast<std::size_t>(option);
        if (index >= debugOptions.size()) return false;
        const bool tuning = this->*debugOptions[index].tuning;
        return gameCompleted ? postgameDebug[index].value_or(tuning) : tuning;
    }

    inline bool GameConfig::TogglePostgameDebug(DebugOption option) {
        const auto index = static_cast<std::size_t>(option);
        if (!gameCompleted || index >= debugOptions.size()) return false;
        postgameDebug[index] = !DebugEnabled(option);
        return true;
    }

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
        // Normal startup seeds absent files; smoke tests only read tuning.
        void LoadStartupFiles(const std::filesystem::path &configPath,
                              const std::filesystem::path &settingsPath, bool smoke = false);
        static std::filesystem::path DefaultSettingsPath();
        static std::filesystem::path DefaultGamePath();
    private:
        ConfigFile fileKind = ConfigFile::All;
    };
}
