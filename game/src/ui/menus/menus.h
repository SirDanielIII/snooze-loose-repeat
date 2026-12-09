#pragma once
#include "engine/config/config.h"
#include "engine/resources/resources.h"
#include "ui/menu/menu.h"
#include "levels/level.h"

namespace rage {
    // Default config is a fresh game: no save, Level 0 only.
    std::vector<MenuItem> MainMenuItems(const GameConfig &config = GameConfig{});

    std::vector<MenuItem> SettingsMenuItems(const GameConfig &config);
    std::vector<MenuItem> DebugSettingsMenuItems(const GameConfig &config);

    std::vector<MenuItem> LevelSelectItems(const GameConfig &config = GameConfig{});

    std::vector<MenuItem> PauseMenuItems();
    std::vector<MenuItem> ModeMenuItems(const GameConfig &config);

    // Cancel is first, so it is selected by default.
    std::vector<MenuItem> ConfirmItems(ConfirmKind kind);

    void DrawMainMenu(const Resources &resources, const GameConfig &config = GameConfig{});
    void DrawModeMenu(const Resources &resources, const GameConfig &config);

    void DrawSettingsMenu(const Resources &resources, const GameConfig &config);
    void DrawDebugSettingsMenu(const Resources &resources, const GameConfig &config);

    void DrawLevelSelect(const Resources &resources, int selected, const GameConfig &config = GameConfig{});

    void DrawPauseMenu(const Resources &resources, const Level &level, const GameConfig &config);

    // Destructive-action warning panel; its buttons are menu items.
    void DrawConfirmDialog(const Resources &resources, ConfirmKind kind);
}
