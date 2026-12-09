#include "ui/menus/menus.h"
#include "engine/graphics/layout.h"
#include "engine/graphics/placeholder_art.h"
#include "levels/progression.h"
#include "ui/theme.h"
#include "ui/text/text.h"
#include "ui/hud/gameplay_hud.h"

#include <initializer_list>
#include <algorithm>
#include <string_view>

namespace rage {
    std::vector<MenuItem> MainMenuItems(const GameConfig &config) {
        if (!config.gameStarted) {
            return {
                Button{"START GAME", {ActionKind::StartLevel, 0}, {84, 438, 540, 82}, {73, 57, 108, 255}, ButtonStyle::Filled, false, 30, theme::menuPlay},
                Button{"LEVEL SELECT", {ActionKind::OpenLevels}, {84, 542, 258, 66}, theme::panel, ButtonStyle::Filled, false, 18, theme::menuLevels, true},
                Button{"SETTINGS", {ActionKind::OpenSettings}, {366, 542, 258, 66}, theme::panel, ButtonStyle::Filled, false, 24, theme::menuDisplay},
#if !defined(PLATFORM_WEB)
                Button{"QUIT", {ActionKind::Quit}, {84, 630, 540, 60}, {57, 32, 47, 255}, ButtonStyle::Filled, false, 22, theme::danger}
#endif
            };
        }
        // A save exists: Continue replaces Start Game as the full-width
        // primary action, and New Game shares a row with Level Select
        // (35% / 65% of the 540 px row).
        return {
            Button{"CONTINUE GAME", {ActionKind::ContinueGame}, {84, 438, 540, 82}, {73, 57, 108, 255}, ButtonStyle::Filled, false, 30, theme::menuPlay, OutOfLives(config, LastPlayedLevel(config, static_cast<int>(LevelCatalog().size())))},
            Button{"NEW GAME", {ActionKind::NewGame}, {84, 542, 189, 66}, theme::panel, ButtonStyle::Filled, false, 20, theme::danger},
            Button{"LEVEL SELECT", {ActionKind::OpenLevels}, {273, 542, 351, 66}, theme::panel, ButtonStyle::Filled, false, 18, theme::menuLevels},
            Button{"SETTINGS", {ActionKind::OpenSettings}, {84, 630, 540, 60}, theme::panel, ButtonStyle::Filled, false, 24, theme::menuDisplay},
#if !defined(PLATFORM_WEB)
            Button{"QUIT", {ActionKind::Quit}, {84, 702, 540, 60}, {57, 32, 47, 255}, ButtonStyle::Filled, false, 22, theme::danger}
#endif
        };
    }

    namespace {
        struct Confirmation {
            const char *title;
            const char *message;
            const char *button;
            ActionKind action;
        };

        Confirmation ConfirmationFor(ConfirmKind kind) {
            switch (kind) {
                case ConfirmKind::NewGame:
                    return {"START A NEW GAME?",
                        "Choose a mode, then start over at Level 0 with fresh lives. Your unlocked levels will be lost.",
                        "NEW GAME", ActionKind::ConfirmNewGame};
                case ConfirmKind::ResetProgress:
                    return {"RESET PROGRESS?",
                        "Your lives will reset and levels 1-3 will lock again. Your settings will be kept.",
                        "RESET", ActionKind::ConfirmReset};
                case ConfirmKind::MainMenu:
                    return {"RETURN TO MAIN MENU?",
                        "Your current run and checkpoints will be lost! Spent lives will not be restored.",
                        "MAIN MENU", ActionKind::ConfirmMainMenu};
                case ConfirmKind::RestartLevel:
                    return {"RESTART LEVEL?",
                        "Restart from the beginning of this level. Previously lost lives will not be restored.",
                        "RESTART", ActionKind::ConfirmRestartLevel};
            }
            return {};
        }
    }

    std::vector<MenuItem> ConfirmItems(ConfirmKind kind) {
        const auto confirmation = ConfirmationFor(kind);
        return {
            Button{"CANCEL", {ActionKind::CancelDialog}, {560, 480, 180, 64}, theme::panel, ButtonStyle::Filled, false, 22, theme::muted},
            Button{confirmation.button, {confirmation.action},
                   {860, 480, 180, 64}, {57, 32, 47, 255}, ButtonStyle::Filled, false, 22, theme::danger}
        };
    }

    void DrawConfirmDialog(const Resources &resources, ConfirmKind kind) {
        using namespace theme;
        const auto confirmation = ConfirmationFor(kind);
        DrawRectangle(0, 0, canvasWidth, canvasHeight, Color{0, 0, 0, 160});
        constexpr Rectangle panel{480, 300, 640, 260};
        DrawRectangleRec(panel, theme::panel);
        DrawRectangleRec({panel.x, panel.y, panel.width, 4}, theme::danger);
        DrawTextFit(resources, confirmation.title,
                    {panel.x + 40, panel.y + 28, panel.width - 80, 36}, 30, paper, FontRole::Heading);
        DrawParagraph(resources,
                      confirmation.message,
                      {panel.x + 40, panel.y + 84, panel.width - 80, 80}, 20, paper, FontRole::Typewriter);
    }

    void DrawMainMenu(const Resources &resources, const GameConfig &config) {
        using namespace theme;
        art::MenuBackdrop(resources, "menu_main");
        // Cover art on the right, at a whole-number scale (144 x 192 at 4x).
        art::DrawMenuArt(resources, "menu_cover", {900, 66, 576, 768});
        DrawTextFit(resources, "SNOOZE.", {80, 149, 555, 78}, 68, paper, FontRole::Heading);
        DrawTextFit(resources, "LOSE.", {80, 227, 555, 78}, 68, danger, FontRole::Heading);
        DrawTextFit(resources, "REPEAT", {84, 307, 540, 57}, 50, paper, FontRole::Heading);
        DrawParagraph(resources, "University simulator ahhh.", {86, 378, 530, 52}, 22, muted);
        if (OutOfLives(config))
            DrawParagraph(resources, HighestPlayedLevel(config) > 0
                          ? "Out of lives. Replay earlier levels or start a new game."
                          : "Out of lives. Start a new game.", {84, 790, 590, 64}, 20, danger);
    }

    std::vector<MenuItem> ModeMenuItems(const GameConfig &config) {
        return {
            Button{TextFormat("REGULAR - %d LIVES", std::max(1, config.regularLives)),
                   {ActionKind::ChooseMode, static_cast<int>(GameMode::Regular)}, {400, 330, 800, 90},
                   theme::panel, ButtonStyle::Filled, false, 32, theme::mint},
            Button{TextFormat("HARDCORE - %d %s", std::max(1, config.hardcoreLives), config.hardcoreLives == 1 ? "LIFE" : "LIVES"),
                   {ActionKind::ChooseMode, static_cast<int>(GameMode::Hardcore)}, {400, 450, 800, 90},
                   theme::panel, ButtonStyle::Filled, false, 32, theme::danger},
            Button{"BACK", {ActionKind::Back}, {600, 690, 400, 64},
                   theme::panel, ButtonStyle::Filled, false, 24, theme::muted}
        };
    }

    void DrawModeMenu(const Resources &resources, const GameConfig &) {
        art::MenuBackdrop(resources, "menu_main");
        resources.DrawCenteredText("CHOOSE YOUR MODE", {0, 180, canvasWidth, 64}, 48, 1, theme::paper, FontRole::Heading);
        DrawParagraph(resources, "Lives are shared across new levels. Earlier levels have infinite lives.\nOut of lives? Replay earlier levels or start a new game.",
                      {400, 570, 800, 90}, 22, theme::paper);
    }

    std::vector<MenuItem> LevelSelectItems(const GameConfig &config) {
        std::vector<MenuItem> items;
        const auto &levels = LevelCatalog();
        for (const auto &level: levels) {
            const int id = static_cast<int>(level.id);
            Button button{
                level.title, {ActionKind::StartLevel, id},
                {84, 220.0f + items.size() * 116.0f, 630, 84}, theme::panel, ButtonStyle::Filled, false, 28, level.accent
            };
            // Level 0 is always available. Locked levels stay selectable
            // (description and preview remain visible) but cannot launch.
            button.disabled = OutOfLives(config, id) || !IsLevelUnlocked(config, id, static_cast<int>(levels.size()));
            items.emplace_back(button);
        }
        // Reset Progress lives in the top-right corner and only appears
        // once a save exists. It comes after the level buttons so the
        // level accents stay at the front of the list.
        if (config.gameStarted)
            items.emplace_back(Button{"RESET PROGRESS", {ActionKind::ResetProgress}, {1300, 78, 220, 48},
                                      theme::panel, ButtonStyle::Filled, false, 18, theme::danger});
        items.emplace_back(Button{"BACK TO MAIN MENU", {ActionKind::MainMenu}, {84, 708, 630, 72}, theme::panel, ButtonStyle::Filled, false, 24, theme::muted});
        return items;
    }

    namespace {
        // Player-facing previews, separate from the short in-game objective text.
        std::string_view LevelPreviewDescription(LevelId id) {
            switch (id) {
                case LevelId::Level0:
                    return "Late for class and barely awake, escape a house full of hallucinations while a mysterious Entity offers dubious advice.";
                case LevelId::Level1:
                    return "Your walk to school takes a surreal turn. Dodge traffic, cross electrified wires and leap through the clouds to reach campus.";
                case LevelId::Level2:
                    return "The stairs are gone, but your class is on the top floor. Scale the walls and find a way up before you lose focus.";
                case LevelId::Level3:
                    return "The lecture hall is within reach, but the Entity stands in your way. Survive its increasingly chaotic obstacles to get to class.";
            }
            return {};
        }
    }

    void DrawLevelSelect(const Resources &resources, int selected, const GameConfig &config) {
        using namespace theme;
        art::MenuBackdrop(resources, "menu_level_select");
        DrawTextFit(resources, "LEVEL SELECT", {84, 70, 1380, 60}, 48, paper, FontRole::Heading);
        resources.DrawText(config.gameCompleted ? "GAME FINISHED WITH" : "LIVES LEFT", {84, 144}, 20, 1, muted);
        DrawLivesHeart({84, 178}, config.gameStarted ? danger : muted);
        const int lives = LivesRemaining(config);
        DrawTextFit(resources, !config.gameStarted ? "N/A"
                    : TextFormat("%d %s", lives, lives == 1 ? "Life" : "Lives"), {128, 174, 240, 32}, 28, paper);
        constexpr Rectangle detailPanel{790, 220, 730, 560};
        // Keep the 16:9 artwork and description in one fixed content column.
        constexpr float verticalPadding = 56;
        constexpr Rectangle preview{detailPanel.x + (detailPanel.width - 576) / 2,
                                    detailPanel.y + detailPanel.height - verticalPadding - 324, 576, 324};
        constexpr float descriptionTop = detailPanel.y + verticalPadding;
        constexpr float descriptionGap = 32;
        // Reserve a few pixels for rasterized glyph overhang at fractional scales.
        constexpr float textInset = 4;
        constexpr Rectangle description{preview.x + textInset, descriptionTop, preview.width - 2 * textInset,
                                        preview.y - descriptionGap - descriptionTop};
        constexpr float descriptionSize = 20;
        DrawRectangleRec(detailPanel, panel);
        if (selected >= 0 && selected < static_cast<int>(LevelCatalog().size())) {
            const auto &level = LevelCatalog()[selected];
            DrawRectangleRec({detailPanel.x, detailPanel.y, detailPanel.width, 4}, level.accent);
            DrawParagraph(resources, LevelPreviewDescription(level.id), description, descriptionSize, paper, FontRole::Typewriter);

            // Preview art is independent of world backdrops.
            DrawRectangleRec(preview, background);
            const auto previewId = [](LevelId id) -> std::string_view {
                switch (id) {
                    case LevelId::Level0: return "menu_preview_level_0";
                    case LevelId::Level1: return "menu_preview_level_1";
                    case LevelId::Level2: return "menu_preview_level_2";
                    case LevelId::Level3: return "menu_preview_level_3";
                }
                return {}; // A newly registered level can use the placeholder until art is assigned.
            };
            art::DrawMenuArt(resources, previewId(level.id), preview);
            DrawRectangleLinesEx(preview, 1, border);
        } else if (config.gameStarted && selected == static_cast<int>(LevelCatalog().size())) {
            DrawParagraph(resources, "Reset your progression. Levels 1-3 will lock again and you will start over at Level 0. Your settings will be kept.",
                          description, descriptionSize, paper, FontRole::Typewriter);
        } else {
            DrawParagraph(resources, "Return to the main menu.", description, descriptionSize, paper, FontRole::Typewriter);
        }
    }

    std::vector<MenuItem> PauseMenuItems() {
        return {
            Button{"RESUME", {ActionKind::Resume}, {84, 252, 630, 70}, {73, 57, 108, 255}, ButtonStyle::Filled, false, 28, theme::menuPlay},
            Button{"RESTART CHECKPOINT", {ActionKind::RestartCheckpoint}, {84, 346, 630, 70}, theme::panel, ButtonStyle::Filled, false, 28, theme::menuAudio},
            Button{"RESTART LEVEL", {ActionKind::RestartLevel}, {84, 440, 630, 70}, theme::panel, ButtonStyle::Filled, false, 28, theme::menuLevels},
            Button{"SETTINGS", {ActionKind::OpenSettings}, {84, 534, 630, 70}, theme::panel, ButtonStyle::Filled, false, 28, theme::menuDisplay},
            Button{"MAIN MENU", {ActionKind::MainMenu}, {84, 628, 630, 70}, {57, 32, 47, 255}, ButtonStyle::Filled, false, 28, theme::danger}
        };
    }

    void DrawPauseMenu(const Resources &resources, const Level &level, const GameConfig &config) {
        using namespace theme;
        art::MenuBackdrop(resources, "menu_pause");
        DrawTextFit(resources, "PAUSED", {84, 70, 1400, 60}, 48, paper, FontRole::Heading);
        const auto &definition = level.Definition();
        DrawTextFit(resources, definition.title, {86, 150, 1400, 30}, 24, definition.accent, FontRole::Heading);
        // Reuse the live HUD card at twice its normal size, centred in the right column.
        // The HUD card starts at (24, 24); the pause card starts at (836, 340).
        const Matrix local = MatrixMultiply(MatrixScale(2, 2, 1), MatrixTranslate(788, 292, 0));
        const ScopedModelview cardView(MatrixMultiply(local, rlGetMatrixModelview()));
        level.DrawStudentCard(resources, config);
    }

    namespace {
        constexpr float settingsPanelX = 75;
        constexpr float settingsPanelY = 214;
        constexpr float settingsPanelWidth = 460;
        constexpr float settingsPanelHeight = 626;
        constexpr float settingsPanelStep = 495;
        constexpr float displayX = settingsPanelX + 35;
        constexpr float audioX = displayX + settingsPanelStep;
        constexpr float controlsX = displayX + 2 * settingsPanelStep;

        // Native vector keycaps; their Jersey10 glyphs use actual ink bounds
        // for centering, rather than the font's advance box or baseline.
        void DrawKeycap(const Resources &resources, std::string_view key, Rectangle bounds) {
            DrawRectangleRec(bounds, theme::background);
            DrawRectangleLinesEx(bounds, 1.5f, theme::border);
            constexpr auto role = FontRole::Typewriter;
            float size = 16;
            while (size > 10 && resources.MeasureText(key, size, 1, role).x > bounds.width - 8)
                size -= 1;
            resources.DrawCenteredText(key, bounds, size, 1, theme::paper, role);
        }

        constexpr float KeycapWidth(std::string_view key) {
            return key.size() <= 1 ? 30 : 22 + 9 * static_cast<float>(key.size());
        }

        void DrawControlRow(const Resources &resources, float y, std::string_view action,
                            std::initializer_list<std::string_view> keys) {
            // Right-align native keycaps. '+' and '/' are separators, not keys.
            float total = 0;
            for (auto key : keys) total += (key == "+" || key == "/" ? 12 : KeycapWidth(key)) + 4;
            float x = controlsX + 390 - total + 4;
            DrawTextFit(resources, action, {controlsX, y + 8, x - controlsX - 10, 23}, 16, theme::muted);
            for (auto key : keys) {
                const bool separator = key == "+" || key == "/";
                const float width = separator ? 12 : KeycapWidth(key);
                if (separator) resources.DrawCenteredText(key, {x, y, width, 34}, 15, 1, theme::muted, FontRole::Typewriter);
                else DrawKeycap(resources, key, {x, y, width, 34});
                x += width + 4;
            }
        }

        void DrawControls(const Resources &resources) {
            float y = 283;
            const auto row = [&](std::string_view action, std::initializer_list<std::string_view> keys) {
                DrawControlRow(resources, y, action, keys);
                y += 44;
            };
            row("MOVE", {"A", "D", "/", "LEFT", "RIGHT"});
            row("JUMP", {"SPACE", "W", "UP"});
            row("CROUCH", {"S", "DOWN", "SHIFT"});
            row("CLIMB", {"W", "UP"});
            row("PAUSE", {"ESC", "P"});
            row("SKIP CREDITS", {"ENTER"});
            row("INTERACT", {"E"});
            row("MENU NAV", {"W", "S", "UP", "DOWN", "TAB"});
            row("MENU CONFIRM", {"ENTER"});
            row("MENU BACK", {"ESC", "BKSP"});
#if !defined(PLATFORM_WEB)
            row("FULLSCREEN", {"ALT", "+", "ENTER", "/", "F11"});
#endif
        }
    }

    std::vector<MenuItem> SettingsMenuItems(const GameConfig &config) {
        using namespace theme;
        std::vector<MenuItem> items{
            Button{"BACK", {ActionKind::Back}, {70, 64, 150, 54}, panel, ButtonStyle::Filled, false, 24, muted},
            SliderItem{
                "FRAME RATE CAP", ActionKind::SetTargetFps,
                Slider({displayX, 385, 390, 52}, minTargetFps, maxTargetFps, 1, static_cast<float>(config.targetFps)), " FPS", 1, {}, menuDisplay
            },
            Button{"UNLIMITED FPS", {ActionKind::ToggleUnlimitedFps}, {displayX, 484, 390, 54}, menuDisplay, ButtonStyle::Checkbox, config.unlimitedFps, 25, menuDisplay},
            Button{"SHOW FPS", {ActionKind::ToggleFps}, {displayX, 564, 390, 54}, menuDisplay, ButtonStyle::Checkbox, config.showFps, 25, menuDisplay},
#if !defined(PLATFORM_WEB)
            Button{"FULLSCREEN", {ActionKind::ToggleFullscreen}, {displayX, 644, 390, 54}, menuDisplay, ButtonStyle::Checkbox, config.fullscreen, 25, menuDisplay},
#endif
            // The audio checkbox doubles as the column heading.
            Button{"AUDIO ENABLED", {ActionKind::ToggleMute}, {audioX, 236, 390, 54}, menuAudio, ButtonStyle::Checkbox, !config.muted, 25, menuAudio},
            SliderItem{
                "MASTER VOLUME", ActionKind::SetVolume,
                Slider({audioX, 388, 390, 52}, 0, 1, 0.01f, config.masterVolume), "%", 100, {}, menuAudio
            },
            SliderItem{
                "MUSIC", ActionKind::SetMusicVolume,
                Slider({audioX, 538, 390, 52}, 0, 1, 0.01f, config.musicVolume), "%", 100, {}, menuAudio
            },
            SliderItem{
                "SOUND EFFECTS", ActionKind::SetSfxVolume,
                Slider({audioX, 688, 390, 52}, 0, 1, 0.01f, config.sfxVolume), "%", 100, {}, menuAudio
            }
        };
        if (config.gameCompleted)
            items.emplace_back(Button{"DEBUG OPTIONS", {ActionKind::OpenDebugSettings}, {displayX, 724, 390, 54}, panel,
                                      ButtonStyle::Filled, false, 24, menuLevels});
        return items;
    }

    std::vector<MenuItem> DebugSettingsMenuItems(const GameConfig &config) {
        using namespace theme;
        std::vector<MenuItem> items{
            Button{"BACK", {ActionKind::Back}, {70, 64, 150, 54}, panel, ButtonStyle::Filled, false, 24, muted}
        };
        if (!config.gameCompleted) return items;
        for (std::size_t i = 0; i < debugOptions.size(); ++i) {
            items.emplace_back(Button{debugOptions[i].label, {ActionKind::TogglePostgameDebug, static_cast<int>(i)},
                                      {345, 280.0f + 100.0f * i, 455, 54}, menuLevels, ButtonStyle::Checkbox,
                                      config.DebugEnabled(static_cast<DebugOption>(i)), 25, menuLevels});
        }
        return items;
    }

    void DrawDebugSettingsMenu(const Resources &resources, const GameConfig &config) {
        using namespace theme;
        art::MenuBackdrop(resources, "menu_settings");
        DrawTextFit(resources, "DEBUG OPTIONS", {270, 65, 1200, 44}, 44, paper, FontRole::Heading);
        DrawTextFit(resources, "Unlocked by completing the game. For replays of this save.", {272, 123, 1200, 23}, 23, muted);
        resources.DrawCenteredText(config.version, {1320, 65, 205, 44}, 24, 1, muted);
        DrawRectangleRec({300, settingsPanelY, 1000, settingsPanelHeight}, panel);
        DrawRectangleRec({300, settingsPanelY, 1000, 4}, menuLevels);
        if (!config.gameCompleted) return;
        for (std::size_t i = 0; i < debugOptions.size(); ++i)
            DrawParagraph(resources, debugOptions[i].description, {830, 280.0f + 100.0f * i, 420, 54}, 20, muted);
    }

    void DrawSettingsMenu(const Resources &resources, const GameConfig &config) {
        using namespace theme;
        art::MenuBackdrop(resources, "menu_settings");
        DrawTextFit(resources, "SETTINGS", {270, 65, 1200, 44}, 44, paper, FontRole::Heading);
        DrawTextFit(resources, "Display, audio and controls.", {272, 123, 1200, 23}, 23, muted);
        resources.DrawCenteredText(config.version, {1320, 65, 205, 44}, 24, 1, muted);
        for (int i = 0; i < 3; ++i) {
            const float x = settingsPanelX + i * settingsPanelStep;
            DrawRectangleRec({x, settingsPanelY, settingsPanelWidth, settingsPanelHeight}, panel);
            DrawRectangleRec({x, settingsPanelY, settingsPanelWidth, 4}, i == 0 ? menuDisplay : i == 1 ? menuAudio : menuPlay);
            if (i == 0 || i == 2)
                DrawTextFit(resources, i == 0 ? "DISPLAY" : "CONTROLS", {x + 35, 246, 390, 24}, 24, muted, FontRole::Heading);
        }
        DrawControls(resources);
    }
}
