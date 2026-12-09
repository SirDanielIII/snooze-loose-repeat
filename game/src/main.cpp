// Start here: level registration, screen transitions and the game loop.
// Each level's layout and behavior live in levels/level_<number>/level_<number>.cpp.
#include "game.h"
#include "engine/window/game_window.h"
#include "levels/progression.h"
#include "levels/level_0/level_0.h"
#include "levels/level_3/level_3.h"
#include "ui/menus/menus.h"
#include "rlgl.h"

#include <algorithm>
#include <cmath>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>

// Read DOM mouse coordinates rather than relying on GLFW's CSS/DPI scaling.
EM_JS(int, ReadBrowserMouse, (float *x, float *y, int width, int height), {
    const mouse = Module['rageReadMouse'](width, height);
    HEAPF32[x >> 2] = mouse[0];
    HEAPF32[y >> 2] = mouse[1];
    return mouse[2];
});
#endif

namespace rage {
    // Add new levels to this list. The selector and factory use the same entries.
    namespace {
        constexpr float gameOverFadeSeconds = 1.0f;
        constexpr float gameOverTextFadeSeconds = 1.0f;
        constexpr float gameOverPromptAt = gameOverFadeSeconds + gameOverTextFadeSeconds + 2.0f;
        constexpr float jumpscareSeconds = 0.75f;
        struct Registration {
            const LevelDefinition & (*definition)();

            std::unique_ptr<Level> (*create)();
        };

        // Register new stages here; content and behavior stay in their own files.
        const Registration registrations[] = {
            {Level0Definition, MakeLevel0},
            {Level1Definition, MakeLevel1},
            {Level2Definition, MakeLevel2},
            {Level3Definition, MakeLevel3}
        };
    }

    const std::vector<LevelDefinition> &LevelCatalog() {
        static const auto levels = [] {
            std::vector<LevelDefinition> result;
            for (const auto &entry: registrations) result.push_back(entry.definition());
            return result;
        }();
        return levels;
    }

    const LevelDefinition &FindLevel(LevelId id) {
        const auto &levels = LevelCatalog();
        const auto found = std::find_if(levels.begin(), levels.end(), [id](const auto &level) { return level.id == id; });
        if (found == levels.end()) throw std::invalid_argument("Unknown level id");
        return *found;
    }

    std::unique_ptr<Level> CreateLevel(LevelId id, const GameConfig &config) {
        for (const auto &entry: registrations) {
            if (entry.definition().id != id) continue;
            auto activeLevel = entry.create();
            for (const auto &thing : activeLevel->UnmatchedSprites())
                TraceLog(LOG_WARNING, "Sprites: %s has no object named \"%s\"", activeLevel->Definition().title, thing.c_str());
            activeLevel->Reset(config); // Virtual hooks run after full construction.
            return activeLevel;
        }
        throw std::invalid_argument("Unknown level id");
    }

    // Screen and level handler. Pause and Settings keep the current level alive.
    Game::Game(GameConfig &config) : config(config) { BuildMenu(); }

    void Game::Enter(ScreenId next) {
        if (next == ScreenId::Paused) soundRequests.push_back({"ui_pause"});
        screen = next;
        debugSettingsOpen = false;
        confirmOpen = false;
        if (screen == ScreenId::MainMenu || screen == ScreenId::LevelSelect) {
            if (activeLevel && config.tutorialCheckpoint != TutorialCheckpoint::Bed) {
                config.tutorialCheckpoint = TutorialCheckpoint::Bed;
                settingsDirty = true;
            }
            CollectLevelSounds();
            activeLevel.reset();
        }
        BuildMenu();
    }

    void Game::OpenConfirm(ConfirmKind kind) {
        confirmKind = kind;
        confirmOpen = true;
        confirmationMenu.SetItems(ConfirmItems(kind));
    }

    void Game::CloseConfirm() {
        confirmOpen = false;
    }

    void Game::BuildMenu(bool preserveFocus) {
        std::vector<MenuItem> items;
        switch (screen) {
            case ScreenId::MainMenu: items = MainMenuItems(config);
                break;
            case ScreenId::LevelSelect: items = LevelSelectItems(config);
                break;
            case ScreenId::Settings: items = debugSettingsOpen ? DebugSettingsMenuItems(config) : SettingsMenuItems(config);
                break;
            case ScreenId::Paused: items = PauseMenuItems();
                break;
            case ScreenId::ModeSelect: items = ModeMenuItems(config);
                break;
            case ScreenId::Playing: case ScreenId::GameOver: case ScreenId::Jumpscare: break;
        }
        menu.SetItems(std::move(items), preserveFocus);
        if (confirmOpen) confirmationMenu.SetItems(ConfirmItems(confirmKind), preserveFocus);
    }

    bool Game::Update(float dt, const InputFrame &input) {
        // Consume the shortcut before any gameplay or menu action (Alt+Enter
        // must not also confirm a button or skip credits).
        if (input.toggleFullscreen) {
            SetFullscreenPreference(!config.fullscreen);
            return false;
        }
        if (screen == ScreenId::GameOver) {
            if (gameOverTime >= gameOverPromptAt && input.confirm) {
                gameOverTime = 0;
                soundRequests.push_back({"death_entity_jumpscare", 0, 0, jumpscareSeconds, true});
                Enter(ScreenId::Jumpscare);
            } else if (std::isfinite(dt) && dt > 0) gameOverTime += dt;
            return false;
        }
        if (screen == ScreenId::Jumpscare) {
            if (std::isfinite(dt) && dt > 0) gameOverTime += dt;
            if (gameOverTime >= jumpscareSeconds) Enter(ScreenId::MainMenu);
            return false;
        }
        if (screen == ScreenId::Playing) {
            if (!activeLevel) return false;
            const int levelId = static_cast<int>(activeLevel->Definition().id);
            if (input.pause && !OutOfLives(config, levelId)) {
                Enter(ScreenId::Paused);
                return true;
            }
            if (activeLevel) {
                const auto deaths = activeLevel->DeathCount();
                // Exhaustion locks all shortcuts until the death animation and loss sequence finish.
                activeLevel->Update(dt, OutOfLives(config, levelId) ? InputFrame{} : input, config);
                if (activeLevel->DeathCount() != deaths && LoseLife(config, levelId)) saveDirty = true;
                SaveTutorialCheckpoint();
                if (OutOfLives(config, levelId) && activeLevel->DeathAnimationFinished()) {
                    CollectLevelSounds();
                    gameOverTime = 0;
                    Enter(ScreenId::GameOver);
                    return false;
                }
                if (activeLevel->IsComplete()) {
                    // Completing a level unlocks the next one and saves.
                    // Replaying an earlier level cannot reduce progress.
                    // Debug options do not suppress progression.
                    const int id = static_cast<int>(activeLevel->Definition().id);
                    const int count = static_cast<int>(LevelCatalog().size());
                    if (CompleteLevel(config, id, count)) settingsDirty = true;
                    if (id + 1 < count && !OutOfLives(config, id + 1)) Apply({ActionKind::StartLevel, id + 1});
                    else Enter(ScreenId::MainMenu);
                }
            }
            return false;
        }
        if (confirmOpen && (input.back || (screen == ScreenId::Paused && input.pause))) {
            CloseConfirm();
            return true;
        }
        if (screen == ScreenId::Paused && (input.pause || input.back)) {
            Enter(ScreenId::Playing);
            return true;
        }
        if (input.back) {
            if (screen == ScreenId::Settings) Apply({ActionKind::Back});
            else if (screen == ScreenId::LevelSelect) Enter(ScreenId::MainMenu);
            else if (screen == ScreenId::ModeSelect) Enter(modeReturn);
            return true;
        }
        auto &navigation = confirmOpen ? confirmationMenu : menu;
        const auto action = navigation.Update(input);
        if (navigation.HoverEntered()) soundRequests.push_back({"ui_highlight"});
        if (navigation.SliderReleased()) soundRequests.push_back({"ui_enable"});
        if (navigation.Clicked()) soundRequests.push_back({uiClickSound});
        if (!action) return false;
        Apply(*action);
        // Continuous slider changes are silent; ordinary button actions play one click.
        return action->kind != ActionKind::SetVolume && action->kind != ActionKind::SetMusicVolume
               && action->kind != ActionKind::SetSfxVolume && action->kind != ActionKind::SetTargetFps;
    }

    void Game::SaveTutorialCheckpoint() {
        const auto *tutorial = dynamic_cast<const Level0 *>(activeLevel.get());
        if (!tutorial) return;
        const auto checkpoint = tutorial->IsComplete() ? TutorialCheckpoint::Bed : tutorial->Checkpoint();
        if (config.tutorialCheckpoint != checkpoint) {
            config.tutorialCheckpoint = checkpoint;
            settingsDirty = true;
        }
    }

    void Game::Apply(Action action) {
        const auto startLevel = [&](int levelId, TutorialCheckpoint checkpoint = TutorialCheckpoint::Bed) {
            const bool fromRoof = levelId == 3 && activeLevel && activeLevel->IsComplete() &&
                                  activeLevel->Definition().id == LevelId::Level2;
            CollectLevelSounds();
            activeLevel = CreateLevel(static_cast<LevelId>(levelId), config);
            if (fromRoof) {
                static_cast<Level3 &>(*activeLevel).EnterFromRoof();
                activeLevel->Update(0, {}, config); // Set the initial camera before drawing.
            } else soundRequests.push_back({"ui_start_game"});
            if (checkpoint != TutorialCheckpoint::Bed)
                if (auto *tutorial = dynamic_cast<Level0 *>(activeLevel.get())) tutorial->ResumeAt(checkpoint);
            SaveTutorialCheckpoint();
            config.lastLevel = levelId;
            if (RecordLevelPlayed(config, levelId, static_cast<int>(LevelCatalog().size()))) saveDirty = true;
            config.gameStarted = true;
            settingsDirty = true;
            Enter(ScreenId::Playing);
        };
        switch (action.kind) {
            case ActionKind::StartLevel: {
                // Locked levels cannot be launched, by mouse or keyboard.
                // The debug override permits selecting locked levels;
                // actually entering them records progression normally.
                const int count = static_cast<int>(LevelCatalog().size());
                if (!IsLevelUnlocked(config, action.value, count)) return;
                if (OutOfLives(config, action.value)) return;
                if (!config.gameStarted) {
                    pendingLevel = action.value;
                    modeReturn = screen;
                    Enter(ScreenId::ModeSelect);
                    return;
                }
                startLevel(action.value);
                return;
            }
            case ActionKind::ContinueGame: {
                const int levelId = LastPlayedLevel(config, static_cast<int>(LevelCatalog().size()));
                if (OutOfLives(config, levelId)) return;
                startLevel(levelId, config.tutorialCheckpoint);
                return;
            }
            case ActionKind::NewGame:
                if (config.gameStarted) OpenConfirm(ConfirmKind::NewGame);
                else {
                    pendingLevel = 0;
                    modeReturn = screen;
                    Enter(ScreenId::ModeSelect);
                }
                return;
            case ActionKind::ResetProgress: OpenConfirm(ConfirmKind::ResetProgress);
                return;
            case ActionKind::CancelDialog: CloseConfirm();
                return;
            case ActionKind::ConfirmNewGame:
                pendingLevel = 0;
                modeReturn = ScreenId::MainMenu;
                Enter(ScreenId::ModeSelect);
                return;
            case ActionKind::ChooseMode:
                if (screen != ScreenId::ModeSelect ||
                    (action.value != static_cast<int>(GameMode::Regular) && action.value != static_cast<int>(GameMode::Hardcore))) return;
                // Commit the new game only after choosing a mode; Back preserves the old save.
                ResetProgression(config);
                config.gameMode = static_cast<GameMode>(action.value);
                saveDirty = true;
                startLevel(pendingLevel);
                return;
            case ActionKind::ConfirmReset:
                ResetProgression(config);
                saveDirty = true;
                settingsDirty = true;
                Enter(ScreenId::MainMenu);
                return;
            case ActionKind::OpenLevels:
                if (!config.gameStarted) return;
                Enter(ScreenId::LevelSelect);
                return;
            case ActionKind::OpenSettings: settingsReturn = screen;
                Enter(ScreenId::Settings);
                return;
            case ActionKind::Back:
                if (screen == ScreenId::Settings && debugSettingsOpen) {
                    debugSettingsOpen = false;
                    BuildMenu();
                } else Enter(screen == ScreenId::ModeSelect ? modeReturn : settingsReturn);
                return;
            case ActionKind::OpenDebugSettings:
                if (screen == ScreenId::Settings && config.gameCompleted) {
                    debugSettingsOpen = true;
                    BuildMenu();
                }
                return;
            case ActionKind::TogglePostgameDebug: {
                if (screen != ScreenId::Settings || !debugSettingsOpen) return;
                const auto option = static_cast<DebugOption>(action.value);
                if (config.TogglePostgameDebug(option)) {
                    soundRequests.push_back({config.DebugEnabled(option) ? "ui_enable" : "ui_disable"});
                    saveDirty = true;
                    BuildMenu(true);
                }
                return;
            }
            case ActionKind::MainMenu:
                if (screen == ScreenId::Paused && activeLevel) OpenConfirm(ConfirmKind::MainMenu);
                else Enter(ScreenId::MainMenu);
                return;
            case ActionKind::ConfirmMainMenu:
                if (confirmOpen && confirmKind == ConfirmKind::MainMenu && screen == ScreenId::Paused)
                    Enter(ScreenId::MainMenu);
                return;
            case ActionKind::Quit: quit = true;
                return;
            case ActionKind::Resume: Enter(ScreenId::Playing);
                return;
            case ActionKind::RestartCheckpoint:
                if (screen == ScreenId::Paused && activeLevel) {
                    activeLevel->RestartCheckpoint();
                    SaveTutorialCheckpoint();
                    Enter(ScreenId::Playing);
                }
                return;
            case ActionKind::RestartLevel:
                if (screen == ScreenId::Paused && activeLevel) OpenConfirm(ConfirmKind::RestartLevel);
                return;
            case ActionKind::ConfirmRestartLevel:
                if (confirmOpen && confirmKind == ConfirmKind::RestartLevel && screen == ScreenId::Paused && activeLevel) {
                    activeLevel->Reset(config);
                    SaveTutorialCheckpoint();
                    Enter(ScreenId::Playing);
                }
                return;
            case ActionKind::ToggleFullscreen:
                SetFullscreenPreference(!config.fullscreen);
                soundRequests.push_back({config.fullscreen ? "ui_enable" : "ui_disable"});
                return;
            case ActionKind::ToggleFps: config.showFps = !config.showFps;
                soundRequests.push_back({config.showFps ? "ui_enable" : "ui_disable"});
                break;
            case ActionKind::ToggleMute: config.muted = !config.muted;
                soundRequests.push_back({config.muted ? "ui_disable" : "ui_enable"});
                break;
            case ActionKind::ToggleUnlimitedFps: config.unlimitedFps = !config.unlimitedFps;
                soundRequests.push_back({config.unlimitedFps ? "ui_enable" : "ui_disable"});
                break;
            case ActionKind::SetTargetFps:
                config.targetFps = std::clamp(static_cast<int>(action.scalar), minTargetFps, maxTargetFps);
                settingsDirty = true;
                return; // Keep capture for the entire drag; Unlimited retains the saved cap.
            case ActionKind::SetVolume:
                config.masterVolume = std::clamp(action.scalar, 0.0f, 1.0f);
                settingsDirty = true;
                return; // Retain the widget's drag capture and keyboard focus.
            case ActionKind::SetMusicVolume:
                config.musicVolume = std::clamp(action.scalar, 0.0f, 1.0f);
                settingsDirty = true;
                return;
            case ActionKind::SetSfxVolume:
                config.sfxVolume = std::clamp(action.scalar, 0.0f, 1.0f);
                settingsDirty = true;
                return;
        }
        settingsDirty = true;
        BuildMenu(true);
    }

    void Game::CollectLevelSounds() {
        if (!activeLevel) return;
        auto requests = activeLevel->TakeSoundRequests();
        soundRequests.insert(soundRequests.end(), requests.begin(), requests.end());
    }

    std::vector<SoundRequest> Game::TakeSoundRequests() {
        CollectLevelSounds();
        std::vector<SoundRequest> requests;
        requests.swap(soundRequests);
        return requests;
    }

    std::string Game::MusicTrack() const {
        if (screen == ScreenId::GameOver) return gameOverTime >= gameOverFadeSeconds ? "you_lose" : "";
        if (screen == ScreenId::Jumpscare) return {};
        if (activeLevel && activeLevel->IsDying()) return {};
        if (IsLevelPaused()) return "pause_theme";
        if (screen == ScreenId::LevelSelect || (screen == ScreenId::Settings && settingsReturn == ScreenId::LevelSelect))
            return "level_select_theme";
        return activeLevel ? activeLevel->MusicTrack() : std::string(menuMusic);
    }

    void Game::SetFullscreenPreference(bool enabled) {
        if (config.fullscreen == enabled) return;
        config.fullscreen = enabled;
        settingsDirty = true;
        if (screen == ScreenId::Settings) BuildMenu(true);
    }

    bool Game::TakeSettingsDirty() {
        const bool dirty = settingsDirty;
        settingsDirty = false;
        return dirty;
    }

    bool Game::TakeSaveDirty() {
        const bool dirty = saveDirty;
        saveDirty = false;
        return dirty;
    }

    void Game::DrawFrame(Resources &resources, Rectangle physical) const {
        if (physical.width <= 0 || physical.height <= 0) return;
        resources.BeginFrame();
        resources.SetViewport(physical);
        // The viewport replaces Raylib's window-DPI modelview. Physical already
        // includes DPI, so applying the original window scale again would double it.
        const ScopedModelview viewport(ViewportMatrix(physical));
        // Menus already paint an opaque canvas; avoid drawing a covered full-screen rectangle.
        if (screen == ScreenId::Playing || (screen == ScreenId::Paused && !activeLevel))
            DrawRectangle(0, 0, canvasWidth, canvasHeight, Color{19, 25, 39, 255});
        DrawScene(resources);
        DrawUi(resources);
        if (config.showFps && screen != ScreenId::GameOver && screen != ScreenId::Jumpscare)
            resources.DrawText(TextFormat("%d FPS", GetFPS()), {1410, 18}, 20, 1, RAYWHITE);
    }

    bool Game::HasVisibleWorld() const {
        return activeLevel && (screen == ScreenId::Playing || (screen == ScreenId::GameOver && gameOverTime < gameOverFadeSeconds));
    }

    void Game::DrawScene(const Resources &resources) const {
        if (HasVisibleWorld()) activeLevel->DrawScene(resources, config);
    }

    void Game::DrawUi(const Resources &resources) const {
        switch (screen) {
            case ScreenId::Playing:
                if (activeLevel) activeLevel->DrawUi(resources, config);
                return;
            case ScreenId::GameOver:
                if (activeLevel && gameOverTime < gameOverFadeSeconds) activeLevel->DrawUi(resources, config);
                DrawRectangle(0, 0, canvasWidth, canvasHeight, Fade(BLACK, std::min(1.0f, gameOverTime / gameOverFadeSeconds)));
                if (gameOverTime >= gameOverFadeSeconds)
                    resources.DrawCenteredText("You didn't make it into class.", {0, 360, canvasWidth, 64}, 48, 1,
                                               Fade(RAYWHITE, std::min(1.0f, (gameOverTime - gameOverFadeSeconds) / gameOverTextFadeSeconds)));
                if (gameOverTime >= gameOverPromptAt)
                    resources.DrawCenteredText("Press enter to return to main menu", {0, 470, canvasWidth, 30}, 24, 1,
                                               Fade(GRAY, std::min(1.0f, (gameOverTime - gameOverPromptAt) / gameOverTextFadeSeconds)));
                return;
            case ScreenId::Jumpscare: {
                DrawRectangle(0, 0, canvasWidth, canvasHeight, BLACK);
                const auto &assets = resources.Assets();
                if (const auto *entity = assets.Find("the_entity", "")) {
                    // Match the close, tilted Entity crop used in the tutorial jumpscare.
                    const float scale = canvasHeight / 9.0f;
                    rlPushMatrix();
                    rlTranslatef(canvasWidth * 0.6f, canvasHeight * 0.52f, 0);
                    rlRotatef(-16, 0, 0, 1);
                    assets.Draw(*entity, 0, {0, 38 * scale}, Facing::None, {}, scale);
                    rlPopMatrix();
                }
                return;
            }
            case ScreenId::ModeSelect: DrawModeMenu(resources, config);
                break;
            case ScreenId::MainMenu: DrawMainMenu(resources, config);
                break;
            case ScreenId::Settings:
                if (debugSettingsOpen) DrawDebugSettingsMenu(resources, config);
                else DrawSettingsMenu(resources, config);
                break;
            case ScreenId::LevelSelect: DrawLevelSelect(resources, menu.Selected(), config);
                break;
            case ScreenId::Paused:
                if (activeLevel) DrawPauseMenu(resources, *activeLevel, config);
                break;
        }
        menu.Draw(resources);
        if (confirmOpen) {
            DrawConfirmDialog(resources, confirmKind);
            confirmationMenu.Draw(resources);
        }
    }

    // Desktop and browser frame loops. Window/rendering details live in engine/.
    void GameWindow::Run() {
        while (!game.WantsQuit() && !WindowShouldClose()) {
            InputFrame input = CaptureInput(MouseOnCanvas());
            if (!IsWindowFocused() && game.Screen() == ScreenId::Playing) input.pause = true;
            Frame(GetFrameTime(), input);
        }
        if (preferencesPending) SavePreferences();
    }

#if defined(PLATFORM_WEB)
    void GameWindow::RunBrowser(std::unique_ptr<GameWindow> application) {
        // This owner outlives main and releases all handles when the callback loop ends.
        static std::unique_ptr<GameWindow> owner;
        owner = std::move(application);
        emscripten_set_main_loop_arg([](void *pointer) {
            auto &instance = *static_cast<std::unique_ptr<GameWindow> *>(pointer);
            // Raylib 6.0 WindowShouldClose() sleeps on web; the browser owns this loop.
            if (instance->game.WantsQuit()) {
                emscripten_cancel_main_loop();
                if (instance->preferencesPending) instance->SavePreferences();
                instance.reset();
                return;
            }
            Vector2 mouse{};
            const int buttons = ReadBrowserMouse(&mouse.x, &mouse.y, canvasWidth, canvasHeight);
            InputFrame input = CaptureInput(mouse);
            static Vector2 previousMouse{-1.0f, -1.0f};
            input.mouseMoved = mouse.x != previousMouse.x || mouse.y != previousMouse.y;
            input.click = (buttons & 1) != 0;
            input.mouseDown = (buttons & 2) != 0;
            previousMouse = mouse;
            instance->Frame(GetFrameTime(), input);
        }, &owner, 0, 0);
    }
#endif
}

// Startup and command-line test options.
int main(int argc, char **argv) {
    try {
        bool smoke = false;
        std::filesystem::path configPath;
        std::filesystem::path settingsPath;
        std::filesystem::path captures;
        for (int i = 1; i < argc; ++i) {
            const std::string argument = argv[i];
            if (argument == "--self-test") return rage::RunSelfTests();
            if (argument == "--smoke-test") smoke = true;
            else if ((argument == "--config" || argument == "--settings" || argument == "--capture-dir") && i + 1 < argc) {
                const std::filesystem::path value = argv[++i];
                if (argument == "--config") configPath = value;
                else if (argument == "--settings") settingsPath = value;
                else captures = value;
            } else {
                std::cerr << "Usage: snooze-lose-repeat [--self-test | --smoke-test] [--config file] [--settings file] [--capture-dir dir]\n";
                return 2;
            }
        }
        const auto resources = rage::FindResourceDirectory();
#if defined(PLATFORM_WEB)
        if (configPath.empty()) configPath = "/config.yaml";
#else
        if (configPath.empty()) configPath = std::filesystem::path(GetApplicationDirectory()) / "config.yaml";
#endif
        if (settingsPath.empty()) settingsPath = rage::ConfigStore::DefaultSettingsPath();
        rage::ConfigStore config;
        config.LoadStartupFiles(configPath, settingsPath, smoke);
#if defined(PLATFORM_WEB)
        // Desktop remains the verified build; browser persistence needs an IDBFS mount.
        if (smoke) {
            rage::GameWindow app(std::move(config), resources, settingsPath, true);
            return app.RunSmokeTest(captures);
        }
        rage::GameWindow::RunBrowser(std::make_unique<rage::GameWindow>(std::move(config), resources, settingsPath, false));
#else
        rage::GameWindow app(std::move(config), resources, settingsPath, smoke);
        if (smoke) return app.RunSmokeTest(captures);
        app.Run();
#endif
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Startup/test error: " << error.what() << '\n';
        return 1;
    }
}
