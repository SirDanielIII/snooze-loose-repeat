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

    inline int HighestPlayedLevel(const GameConfig &config) {
        // Old saves used the highest unlocked level as the replay boundary.
        return std::max(0, config.highestPlayedLevel < 0 ? config.highestUnlockedLevel : config.highestPlayedLevel);
    }

    inline bool RecordLevelPlayed(GameConfig &config, int levelId, int levelCount) {
        if (levelId < 0 || levelId >= levelCount) return false;
        const int highest = std::max(std::min(HighestPlayedLevel(config), levelCount - 1), levelId);
        // Debug access allows entering locked levels; actually entering one
        // persists its unlock so Continue still works without the override.
        const int unlocked = std::max(config.highestUnlockedLevel, highest);
        const bool changed = config.highestPlayedLevel != highest || config.highestUnlockedLevel != unlocked;
        config.highestPlayedLevel = highest;
        config.highestUnlockedLevel = unlocked;
        return changed;
    }

    inline bool HasInfiniteLives(const GameConfig &config, int levelId) {
        return levelId >= 0 && (config.gameCompleted || levelId < HighestPlayedLevel(config));
    }

    inline bool OutOfLives(const GameConfig &config) {
        return !config.gameCompleted && LivesRemaining(config) == 0;
    }

    inline bool OutOfLives(const GameConfig &config, int levelId) {
        return !HasInfiniteLives(config, levelId) && OutOfLives(config);
    }

    inline bool LoseLife(GameConfig &config, int levelId) {
        if (HasInfiniteLives(config, levelId) || OutOfLives(config, levelId)) return false;
        ++config.livesLost;
        return true;
    }

    // Persistent level progression, shared by the game, the menus and
    // the tests. The rules live here so no screen can invent its own:
    // - Level 0 is always unlocked; a level unlocks when the previous
    //   one is completed, or when entered through debug access.
    // - Unlocks are monotonic: replaying an earlier level never
    //   reduces progression, and completing a level never skips ahead.
    // - The debug override opens every level for selection; entering
    //   and completing levels record progression normally.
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
        config.highestPlayedLevel = 0;
        config.gameCompleted = false;
        config.livesLost = 0;
        config.gameMode = GameMode::Regular;
    }
}
