#pragma once

#include "engine/config/config.h"

#include <algorithm>

namespace rage {
    inline int StartingLives(const GameConfig &config) {
        return std::max(1, config.gameMode == GameMode::Hardcore ? config.hardcoreLives : config.regularLives);
    }

    inline int LivesRemaining(const GameConfig &config) {
        return std::max(0, StartingLives(config) - std::max(0, config.livesLost));
    }

    inline bool HasInfiniteLives(const GameConfig &config, int levelId) {
        return config.gameCompleted || (levelId >= 0 && levelId < config.highestUnlockedLevel);
    }

    inline bool OutOfLives(const GameConfig &config) {
        return !config.gameCompleted && LivesRemaining(config) == 0;
    }

    inline bool LoseLife(GameConfig &config, int levelId) {
        if (HasInfiniteLives(config, levelId) || OutOfLives(config)) return false;
        ++config.livesLost;
        return true;
    }

    // Persistent level progression, shared by the game, the menus and
    // the tests. The rules live here so no screen can invent its own:
    // - Level 0 is always unlocked; a level unlocks when the previous
    //   one is completed, and only by completing it.
    // - Unlocks are monotonic: replaying an earlier level never
    //   reduces progression, and completing a level never skips ahead.
    // - The debug override (config.unlock_all_levels) opens every
    //   level for play but never writes progression.
    // - Resetting only touches progression; settings are untouched.
    inline int HighestUnlockedLevel(const GameConfig &config, int levelCount) {
        if (levelCount <= 0) return 0;
        return std::clamp(config.highestUnlockedLevel, 0, levelCount - 1);
    }

    inline bool IsLevelUnlocked(const GameConfig &config, int levelId, int levelCount) {
        if (levelId < 0 || levelId >= levelCount) return false;
        if (config.unlockAllLevels) return true;
        return levelId <= HighestUnlockedLevel(config, levelCount);
    }

    // Continue returns to the last played level, including replays. Clamp old or invalid
    // save values to the available levels; completing the final level never selects Level 4.
    inline int LastPlayedLevel(const GameConfig &config, int levelCount) {
        if (levelCount <= 0) return 0;
        const int lastAvailable = config.unlockAllLevels ? levelCount - 1 : HighestUnlockedLevel(config, levelCount);
        return std::clamp(config.lastLevel, 0, lastAvailable);
    }

    // Returns true when the save changed (so the caller can mark it dirty).
    inline bool CompleteLevel(GameConfig &config, int levelId, int levelCount) {
        if (levelCount <= 0 || levelId < 0 || levelId >= levelCount) return false;
        // Out-of-sequence completions under the debug override must
        // not artificially advance the save.
        if (config.unlockAllLevels) return false;
        const bool started = config.gameStarted;
        config.gameStarted = true;
        const int unlocked = std::max(HighestUnlockedLevel(config, levelCount), std::min(levelId + 1, levelCount - 1));
        const bool completed = config.gameCompleted || levelId == levelCount - 1;
        if (started && unlocked == config.highestUnlockedLevel && completed == config.gameCompleted) return false;
        config.highestUnlockedLevel = unlocked;
        config.gameCompleted = completed;
        return true;
    }

    inline void ResetProgression(GameConfig &config) {
        config.lastLevel = 0;
        config.tutorialCheckpoint = TutorialCheckpoint::Bed;
        config.gameStarted = false;
        config.highestUnlockedLevel = 0;
        config.gameCompleted = false;
        config.livesLost = 0;
        config.gameMode = GameMode::Regular;
    }
}
