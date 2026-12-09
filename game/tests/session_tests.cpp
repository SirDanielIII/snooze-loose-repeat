#include "test_support.h"
#include "test_suites.h"
#include "levels/progression.h"
#include "levels/level_0/level_0.h"
#include <fstream>
#include <iostream>

namespace rage {
namespace {
using test::Check;
using test::ClickAction;
using test::ClickSlider;
using test::Near;
using test::TestDirectory;
void TestProgression()
    {
        const int count = static_cast<int>(LevelCatalog().size());
        Check(count == 4, "Progression tests expect four levels");
        GameConfig config;
        Check(!config.gameStarted && config.highestUnlockedLevel == 0 && !config.gameCompleted, "Fresh game is not at Level 0");
        Check(IsLevelUnlocked(config, 0, count) && !IsLevelUnlocked(config, 1, count), "Only Level 0 is unlocked at first");
        Check(CompleteLevel(config, 0, count) && config.gameStarted && config.highestUnlockedLevel == 1, "Completing Level 0 did not unlock Level 1");
        Check(!CompleteLevel(config, 0, count) && config.highestUnlockedLevel == 1, "Replaying Level 0 changed progression");
        Check(CompleteLevel(config, 2, count) && config.highestUnlockedLevel == 3, "Completing a level did not unlock the next one");
        Check(CompleteLevel(config, 3, count) && config.highestUnlockedLevel == 3 && config.gameCompleted, "Completing the final level did not record completion");
        Check(!CompleteLevel(config, 0, count) && config.gameCompleted && config.highestUnlockedLevel == 3,
              "Replaying the tutorial cleared a completed save");
        // Debug access does not grant progress until a level is played.
        // Entering or completing a level persists progress with debug enabled.
        GameConfig debug;
        debug.unlockAllLevels = true;
        Check(IsLevelUnlocked(debug, 3, count), "Debug override did not unlock every level");
        Check(debug.highestUnlockedLevel == 0, "Debug access alone changed saved progression");
        debug.unlockAllLevels = false;
        Check(!IsLevelUnlocked(debug, 1, count), "Disabling unused debug access did not restore restrictions");
        debug.unlockAllLevels = true;
        debug.invincible = true;
        Check(RecordLevelPlayed(debug, 2, count) && debug.highestPlayedLevel == 2 && debug.highestUnlockedLevel == 2,
              "Debug play did not record progression");
        Check(CompleteLevel(debug, 2, count) && debug.gameStarted && debug.highestUnlockedLevel == 3 && !debug.gameCompleted,
              "Debug completion did not unlock the next level");
        Check(CompleteLevel(debug, 3, count) && debug.gameCompleted, "Debug final completion was not saved");
        debug.unlockAllLevels = false;
        Check(IsLevelUnlocked(debug, 3, count) && HasInfiniteLives(debug, 3), "Debug progress did not persist after disabling the override");
        ResetProgression(config);
        Check(!config.gameStarted && config.highestUnlockedLevel == 0 && !config.gameCompleted, "Reset did not return to Level 0 only");
        // Progression persists through the save file, the debug flag through
        // tuning, and neither leaks into the settings file.
        TestDirectory directory;
        ConfigStore store;
        store.values.gameStarted = true;
        store.values.highestUnlockedLevel = 2;
        store.values.unlockAllLevels = true;
        const auto gamePath = directory.path / "game.yaml";
        const auto tuningPath = directory.path / "config.yaml";
        const auto settingsPath = directory.path / "settings.yaml";
        Check(store.SaveFile(gamePath, ConfigFile::SaveData), "Progression save failed");
        Check(store.SaveFile(tuningPath, ConfigFile::Tuning), "Debug override save failed");
        Check(store.SaveFile(settingsPath, ConfigFile::Settings), "Settings save failed");
        { std::ifstream input(settingsPath); const std::string contents((std::istreambuf_iterator<char>(input)), {});
          Check(contents.find("progress:") == std::string::npos, "Settings save leaked progression"); }
        ConfigStore reloaded;
        Check(reloaded.LoadFile(gamePath, ConfigFile::SaveData) && reloaded.values.gameStarted &&
              reloaded.values.highestUnlockedLevel == 2 && !reloaded.values.gameCompleted, "Progression round trip failed");
        Check(reloaded.LoadFile(tuningPath, ConfigFile::Tuning) && reloaded.values.unlockAllLevels, "Debug override round trip failed");
        { std::ofstream output(settingsPath);
          output << "window:\n  width: 1280\nprogress:\n  highest_unlocked_level: 3\n"; }
        ConfigStore settingsOnly;
        Check(settingsOnly.LoadFile(settingsPath, ConfigFile::Settings) && settingsOnly.values.windowWidth == 1280 &&
              settingsOnly.values.highestUnlockedLevel == 0, "A settings file picked up progression");
        // Missing or invalid save data is ignored, never a crash.
        { std::ofstream output(gamePath);
          output << "progress:\n  game_started: yes\n  highest_unlocked_level: -5\n  game_completed: maybe\n  highest_unlocked_level: 99\n"; }
        ConfigStore broken;
        Check(!broken.LoadFile(gamePath, ConfigFile::SaveData), "Invalid progression should report ignored values");
        Check(!broken.values.gameStarted && broken.values.highestUnlockedLevel == 0 && !broken.values.gameCompleted,
              "Invalid progression replaced the defaults");
        std::cout << "PASS: progression rules, save round trip and invalid save data\n";
    }

void TestPostgameDebugSettings() {
    const auto hasAction = [](const Game &game, ActionKind kind) {
        for (const auto &item : game.Navigation().Items())
            if (const auto *button = std::get_if<Button>(&item); button && button->action.kind == kind) return true;
        return false;
    };
    ConfigStore store;
    auto &config = store.values;
    config.showHitboxes = true; // Existing developer tuning stays independent.
    {
        Game fresh(config);
        fresh.Update(0, ClickAction(fresh, ActionKind::OpenSettings));
        Check(!hasAction(fresh, ActionKind::OpenDebugSettings) && !config.TogglePostgameDebug(DebugOption::Invincible),
              "Debug settings unlocked before completion");
    }
    CompleteLevel(config, 3, 4);
    Game game(config);
    game.Update(0, ClickAction(game, ActionKind::OpenSettings));
    game.Update(0, ClickAction(game, ActionKind::OpenDebugSettings));
    for (std::size_t i = 0; i < debugOptions.size(); ++i) {
        const auto option = static_cast<DebugOption>(i);
        const bool before = config.DebugEnabled(option);
        game.Update(0, ClickAction(game, ActionKind::TogglePostgameDebug, static_cast<int>(i)));
        Check(config.DebugEnabled(option) != before && game.TakeSaveDirty(), "Debug checkbox failed to toggle or mark save dirty");
        for (const auto &item : game.Navigation().Items())
            if (const auto *button = std::get_if<Button>(&item); button && button->action.kind == ActionKind::TogglePostgameDebug && button->action.value == static_cast<int>(i))
                Check(button->checked == config.DebugEnabled(option), "Debug checkbox was stale");
    }
    Check(config.showHitboxes && !config.invincible, "Replay debug toggle modified developer tuning");
    game.Update(0, {.back = true});
    Check(game.Screen() == ScreenId::Settings && hasAction(game, ActionKind::OpenDebugSettings), "Debug Back did not return to Settings");
    game.Update(0, ClickAction(game, ActionKind::Back));
    Check(game.Screen() == ScreenId::MainMenu, "Settings Back did not return to main menu");

    TestDirectory directory;
    Check(store.SaveFile(directory.path / "game.yaml", ConfigFile::SaveData), "Could not save replay debug toggles");
    ConfigStore loaded;
    loaded.values.showHitboxes = true;
    Check(loaded.LoadFile(directory.path / "game.yaml", ConfigFile::SaveData), "Could not reload replay debug toggles");
    for (std::size_t i = 0; i < debugOptions.size(); ++i)
        Check(loaded.values.DebugEnabled(static_cast<DebugOption>(i)) == config.DebugEnabled(static_cast<DebugOption>(i)), "Replay debug override failed to round trip");
    // The nested page must also preserve a paused run and return to Pause.
    game.Update(0, ClickAction(game, ActionKind::ContinueGame));
    const auto *level = game.ActiveLevel();
    Check(level != nullptr, "Completed save could not continue");
    game.Update(0, {.pause = true});
    game.Update(0, ClickAction(game, ActionKind::OpenSettings));
    game.Update(0, ClickAction(game, ActionKind::OpenDebugSettings));
    game.Update(0, ClickAction(game, ActionKind::TogglePostgameDebug, static_cast<int>(DebugOption::Invincible)));
    Check(!config.DebugEnabled(DebugOption::Invincible) && game.IsLevelPaused() && game.ActiveLevel() == level,
          "Debug options changed or advanced a paused run");
    game.Update(0, ClickAction(game, ActionKind::Back));
    game.Update(0, {.back = true});
    Check(game.Screen() == ScreenId::Paused && game.ActiveLevel() == level, "Debug settings did not return to Pause");
    game.Update(0, ClickAction(game, ActionKind::MainMenu));
    game.Update(0, ClickAction(game, ActionKind::ConfirmMainMenu));
    game.Update(0, ClickAction(game, ActionKind::OpenLevels));
    game.Update(0, ClickAction(game, ActionKind::ResetProgress));
    game.Update(0, ClickAction(game, ActionKind::ConfirmReset));
    game.Update(0, ClickAction(game, ActionKind::OpenSettings));
    Check(!hasAction(game, ActionKind::OpenDebugSettings) && config.DebugEnabled(DebugOption::Hitboxes) && !config.DebugEnabled(DebugOption::Invincible),
          "Reset failed to clear replay overrides or preserve developer tuning");
    Check(CompleteLevel(config, 3, 4) && !config.DebugEnabled(DebugOption::Invincible), "Re-completion restored old replay toggles");
}

void TestProgressionMenus()
    {
        const auto has = [](const Game &game, ActionKind kind, int value = 0) {
            for (const auto &item : game.Navigation().Items()) {
                const auto *button = std::get_if<Button>(&item);
                if (button && button->action.kind == kind && button->action.value == value) return true;
            }
            return false;
        };
        const auto locked = [](const Game &game, int levelId) {
            for (const auto &item : game.Navigation().Items()) {
                const auto *button = std::get_if<Button>(&item);
                if (button && button->action.kind == ActionKind::StartLevel && button->action.value == levelId) return button->disabled;
            }
            throw std::runtime_error("Requested level button is missing");
        };
        GameConfig config;
        Game game(config);
        // No save: Start Game only, no Continue or New Game.
        Check(has(game, ActionKind::StartLevel) && !has(game, ActionKind::ContinueGame) && !has(game, ActionKind::NewGame),
              "Main menu did not reflect the missing save");
        game.Update(0, {.down = true});
        game.Update(0, {.confirm = true});
        Check(game.Screen() == ScreenId::MainMenu, "Keyboard opened Level Select without a save");
        game.Update(0, ClickAction(game, ActionKind::OpenLevels));
        Check(game.Screen() == ScreenId::MainMenu, "Mouse opened Level Select without a save");
        game.Update(0, ClickAction(game, ActionKind::StartLevel, 0));
        if (game.Screen() == ScreenId::ModeSelect)
            game.Update(0, ClickAction(game, ActionKind::ChooseMode, static_cast<int>(GameMode::Regular)));
        Check(game.Screen() == ScreenId::Playing && game.ActiveLevel(), "Level 0 did not launch");
        Check(config.gameStarted && game.TakeSettingsDirty(), "Starting a level did not create a save");
        // A save exists: Continue replaces Start Game, New Game shares its
        // row with Level Select, and Continue loads the last played level.
        game.Update(0, {.pause = true});
        game.Update(0, ClickAction(game, ActionKind::MainMenu));
        game.Update(0, ClickAction(game, ActionKind::ConfirmMainMenu));
        game.Update(0, ClickAction(game, ActionKind::OpenLevels));
        Check(game.Screen() == ScreenId::LevelSelect && locked(game, 1) && !locked(game, 0),
              "Creating a save did not enable Level Select with Level 1 locked");
        game.Update(0, ClickAction(game, ActionKind::StartLevel, 1));
        Check(game.Screen() == ScreenId::LevelSelect && !game.ActiveLevel(), "A locked level launched");
        game.Update(0, {.back = true});
        Check(game.Screen() == ScreenId::MainMenu, "Back to main menu failed");
        Check(has(game, ActionKind::ContinueGame) && has(game, ActionKind::NewGame) && !has(game, ActionKind::StartLevel),
              "Main menu did not reflect the save");
        game.Update(0, ClickAction(game, ActionKind::ContinueGame));
        Check(game.Screen() == ScreenId::Playing && game.ActiveLevel() && game.ActiveLevel()->Definition().id == LevelId::Level0,
              "Continue did not load the last played level");
        // Unlock Level 1, then Reset Progress: Cancel leaves progression
        // alone, Confirm clears it, returns to the main menu and
        // preserves settings.
        game.Update(0, {.pause = true});
        config.highestUnlockedLevel = 1;
        game.Update(0, ClickAction(game, ActionKind::MainMenu));
        game.Update(0, ClickAction(game, ActionKind::ConfirmMainMenu));
        game.Update(0, ClickAction(game, ActionKind::OpenLevels));
        Check(!locked(game, 1), "An unlocked level stayed locked");
        Check(has(game, ActionKind::ResetProgress), "Reset Progress missing with a save");
        game.Update(0, ClickAction(game, ActionKind::ResetProgress));
        Check(game.ConfirmOpen(), "Reset Progress did not ask for confirmation");
        game.Update(0, {.confirm = true}); // Cancel is selected by default.
        Check(!game.ConfirmOpen() && config.gameStarted && config.highestUnlockedLevel == 1, "Cancelling the reset changed progression");
        config.masterVolume = 0.3f;
        game.Update(0, ClickAction(game, ActionKind::ResetProgress));
        game.Update(0, ClickAction(game, ActionKind::ConfirmReset));
        Check(!game.ConfirmOpen() && game.Screen() == ScreenId::MainMenu, "Reset did not return to the main menu");
        Check(!config.gameStarted && config.highestUnlockedLevel == 0 && !config.gameCompleted, "Reset did not clear progression");
        Check(Near(config.masterVolume, 0.3f, 0.001f) && game.TakeSettingsDirty(), "Reset changed a setting");
        Check(!has(game, ActionKind::ResetProgress), "Reset Progress stayed visible without a save");
        // New Game: Esc cancels, confirming resets and starts Level 0.
        game.Update(0, {.back = true});
        game.Update(0, ClickAction(game, ActionKind::StartLevel, 0));
        if (game.Screen() == ScreenId::ModeSelect)
            game.Update(0, ClickAction(game, ActionKind::ChooseMode, static_cast<int>(GameMode::Regular)));
        config.highestUnlockedLevel = 2;
        game.Update(0, {.pause = true});
        game.Update(0, ClickAction(game, ActionKind::MainMenu));
        game.Update(0, ClickAction(game, ActionKind::ConfirmMainMenu));
        game.Update(0, ClickAction(game, ActionKind::NewGame));
        Check(game.ConfirmOpen(), "New Game did not ask for confirmation");
        game.Update(0, {.back = true});
        Check(!game.ConfirmOpen() && config.highestUnlockedLevel == 2, "Esc did not cancel the new game");
        game.Update(0, ClickAction(game, ActionKind::NewGame));
        game.Update(0, ClickAction(game, ActionKind::ConfirmNewGame));
        if (game.Screen() == ScreenId::ModeSelect)
            game.Update(0, ClickAction(game, ActionKind::ChooseMode, static_cast<int>(GameMode::Regular)));
        Check(game.Screen() == ScreenId::Playing && game.ActiveLevel() && game.ActiveLevel()->Definition().id == LevelId::Level0,
              "Confirmed New Game did not start Level 0");
        Check(config.gameStarted && config.highestUnlockedLevel == 0, "Confirmed New Game did not reset progression");
        // Debug override: entering a level records progression normally.
        config.unlockAllLevels = true;
        game.Update(0, {.pause = true});
        game.Update(0, ClickAction(game, ActionKind::MainMenu));
        game.Update(0, ClickAction(game, ActionKind::ConfirmMainMenu));
        game.Update(0, ClickAction(game, ActionKind::OpenLevels));
        game.Update(0, ClickAction(game, ActionKind::StartLevel, 3));
        if (game.Screen() == ScreenId::ModeSelect)
            game.Update(0, ClickAction(game, ActionKind::ChooseMode, static_cast<int>(GameMode::Regular)));
        Check(game.Screen() == ScreenId::Playing && game.ActiveLevel() && game.ActiveLevel()->Definition().id == LevelId::Level3,
              "Debug override did not open Level 3");
        Check(config.lastLevel == 3 && config.highestPlayedLevel == 3 && config.highestUnlockedLevel == 3 &&
              HasInfiniteLives(config, 2) && !HasInfiniteLives(config, 3), "Debug entry did not record progression");
        std::cout << "PASS: main menu, locked levels, reset confirmation and debug override\n";
    }

void TestSession()
{
    GameConfig config;
    config.gameStarted = true;
    Game game(config);
    game.Update(0, {.down = true});
    game.Update(0, {.confirm = true});
    Check(game.Screen() == ScreenId::LevelSelect, "Keyboard menu selection failed");
    const auto& definition = Level0Definition();
    game.Update(0, ClickAction(game, ActionKind::StartLevel, static_cast<int>(definition.id)));
    if (game.Screen() == ScreenId::ModeSelect)
        game.Update(0, ClickAction(game, ActionKind::ChooseMode, static_cast<int>(GameMode::Regular)));
    const auto* level = game.ActiveLevel();
    Check(game.Screen() == ScreenId::Playing && level && level->Definition().id == definition.id, "Stage selection failed");
    game.Update(0.1f, {.move = 1});
    const auto position = level->GetPlayer().Position();
    const auto bytes = level->Dialogue().VisibleBytes();
    const auto elapsed = level->ElapsedSeconds();
    game.Update(0.1f, {.move = 1, .pause = true});
    game.Update(0.1f, {.move = 1});
    Check(game.Screen() == ScreenId::Paused && game.ActiveLevel() == level && level->GetPlayer().Position().x == position.x &&
          level->Dialogue().VisibleBytes() == bytes && level->ElapsedSeconds() == elapsed, "Pause advanced the level");

    game.Update(0, ClickAction(game, ActionKind::OpenSettings));
    game.TakeSettingsDirty(); // Stage selection also changes a setting.
    game.Update(0.1f, ClickAction(game, ActionKind::ToggleFps));
    Check(game.Screen() == ScreenId::Settings && config.showFps && game.TakeSettingsDirty(), "Settings mutation failed");
#if !defined(PLATFORM_WEB)
    game.Update(0.1f, ClickAction(game, ActionKind::ToggleFullscreen));
    Check(config.fullscreen && game.TakeSettingsDirty(), "Paused settings fullscreen toggle failed");
    game.Update(0.1f, {.toggleFullscreen = true});
    Check(!config.fullscreen && game.TakeSettingsDirty(), "Paused settings fullscreen shortcut failed");
#endif
    Check(game.ActiveLevel() == level && level->ElapsedSeconds() == elapsed, "Settings advanced or replaced the paused level");
    game.Update(0, ClickAction(game, ActionKind::Back));
    Check(game.Screen() == ScreenId::Paused, "Settings did not return to pause");
    game.Update(0, ClickAction(game, ActionKind::RestartLevel));
    game.Update(0, ClickAction(game, ActionKind::ConfirmRestartLevel));
    level = game.ActiveLevel();
    Check(game.Screen() == ScreenId::Playing && level && level->GetPlayer().Position().x == definition.spawn.x &&
          level->Dialogue().VisibleBytes() == 0 && level->ElapsedSeconds() == 0, "Restart failed to reset the stage");

    game.Update(0.25f, {});
    const auto runPosition = level->GetPlayer().Position();
    const auto runElapsed = level->ElapsedSeconds();
    const auto unlocked = config.highestUnlockedLevel;
    game.TakeSettingsDirty();
    game.Update(0, {.pause = true});
    // Enter defaults to Cancel. Esc, Backspace and P dismiss the warning while staying paused.
    for (const auto cancel : {InputFrame{.confirm = true}, InputFrame{.pause = true, .back = true},
                              InputFrame{.back = true}, InputFrame{.pause = true}}) {
        game.Update(0, ClickAction(game, ActionKind::RestartLevel));
        Check(game.ConfirmOpen() && game.Screen() == ScreenId::Paused && game.ActiveLevel() == level,
              "Restart level discarded the run before confirmation");
        game.Update(0.5f, {.move = 1});
        game.Update(0, cancel);
        Check(!game.ConfirmOpen() && game.Screen() == ScreenId::Paused && game.ActiveLevel() == level &&
              level->GetPlayer().Position().x == runPosition.x && level->GetPlayer().Position().y == runPosition.y &&
              level->ElapsedSeconds() == runElapsed, "Cancelling the leave warning changed or resumed the run");
    }
    game.Update(0, ClickAction(game, ActionKind::RestartLevel));
    game.Update(0, ClickAction(game, ActionKind::CancelDialog));
    Check(!game.ConfirmOpen() && game.ActiveLevel() == level && game.Screen() == ScreenId::Paused,
          "Mouse cancellation lost the paused run");
    // The visible background buttons must not receive clicks through a modal.
    const auto mainMenuClick = ClickAction(game, ActionKind::MainMenu);
    game.Update(0, mainMenuClick);
    Check(game.ConfirmOpen() && game.Screen() == ScreenId::Paused && game.ActiveLevel() == level,
          "Returning to the main menu did not ask for confirmation");
    game.Update(0, mainMenuClick);
    Check(game.ConfirmOpen() && game.Screen() == ScreenId::Paused && game.ActiveLevel() == level,
          "A background menu button received a click through the confirmation");
    game.Update(0, {.confirm = true});
    Check(!game.ConfirmOpen() && game.Screen() == ScreenId::Paused && game.ActiveLevel() == level,
          "Enter did not default to cancelling the main-menu warning");
    game.Update(0, ClickAction(game, ActionKind::MainMenu));
    game.Update(0, {.pause = true, .back = true});
    Check(!game.ConfirmOpen() && game.Screen() == ScreenId::Paused && game.ActiveLevel() == level,
          "Escape did not cancel the main-menu warning while staying paused");
    game.Update(0, ClickAction(game, ActionKind::MainMenu));
    game.Update(0, ClickAction(game, ActionKind::ConfirmMainMenu));
    game.Update(0, ClickAction(game, ActionKind::OpenLevels));
    Check(game.Screen() == ScreenId::LevelSelect && !game.ActiveLevel() && !game.ConfirmOpen(),
          "Confirmed level selection retained the scene");
    Check(config.highestUnlockedLevel == unlocked && config.gameStarted && !game.TakeSettingsDirty(),
          "Leaving a run changed saved progression");
    game.Update(0, {.back = true});
    Check(game.Screen() == ScreenId::MainMenu, "Selection back navigation failed");
    game.Update(0, ClickAction(game, ActionKind::Quit));
    Check(game.WantsQuit(), "Quit action failed");
    std::cout << "PASS: keyboard/mouse menus, pause, settings, restart and quit\n";
}

void TestSettingsPreserveCheckpoints()
{
    TestDirectory directory;
    ConfigStore store;
    auto &config = store.values;
    config.gameStarted = true;
    config.tutorialCheckpoint = TutorialCheckpoint::Kitchen;
    Game game(config);
    game.Update(0, ClickAction(game, ActionKind::ContinueGame));
    const auto *level = dynamic_cast<const Level0 *>(game.ActiveLevel());
    Check(level && level->Checkpoint() == TutorialCheckpoint::Kitchen, "Saved checkpoint fixture did not resume");
    const auto point = level->RespawnPoint();
    const auto position = level->GetPlayer().Position();
    const auto elapsed = level->ElapsedSeconds();
    game.Update(0, {.pause = true});
    game.Update(0, ClickAction(game, ActionKind::OpenSettings));
    const auto verify = [&] {
        Check(game.ActiveLevel() == level && level->Checkpoint() == TutorialCheckpoint::Kitchen &&
              level->RespawnPoint().x == point.x && level->RespawnPoint().y == point.y &&
              level->GetPlayer().Position().x == position.x && level->GetPlayer().Position().y == position.y &&
              level->ElapsedSeconds() == elapsed && config.tutorialCheckpoint == TutorialCheckpoint::Kitchen,
              "A settings change moved or reset the active checkpoint");
        // Match GameWindow's preference-save path and then simulate loading on a new launch.
        Check(store.SaveFile(directory.path / "settings.yaml", ConfigFile::Settings) &&
              store.SaveFile(directory.path / "game.yaml", ConfigFile::SaveData), "Checkpoint fixture could not save");
        ConfigStore reloaded;
        Check(reloaded.LoadFile(directory.path / "game.yaml", ConfigFile::SaveData) &&
              reloaded.LoadFile(directory.path / "settings.yaml", ConfigFile::Settings) &&
              reloaded.values.tutorialCheckpoint == TutorialCheckpoint::Kitchen && reloaded.values.gameStarted &&
              reloaded.values.highestUnlockedLevel == 0, "Saving settings deleted checkpoint progress");
    };
    std::vector<ActionKind> checkboxes;
    for (const auto &item : game.Navigation().Items())
        if (const auto *button = std::get_if<Button>(&item); button && button->style == ButtonStyle::Checkbox)
            checkboxes.push_back(button->action.kind);
    Check(!checkboxes.empty(), "No settings checkboxes tested");
    for (const auto action : checkboxes)
        for (int i = 0; i < 2; ++i) {
            game.Update(0, ClickAction(game, action));
            verify();
        }
    for (const auto action : {ActionKind::SetTargetFps, ActionKind::SetVolume, ActionKind::SetMusicVolume, ActionKind::SetSfxVolume}) {
        game.Update(0, ClickSlider(game, action, 0.4f));
        game.Update(0, {});
        verify();
    }
    game.Update(0, ClickAction(game, ActionKind::Back));
    game.Update(0, ClickAction(game, ActionKind::MainMenu));
    game.Update(0, ClickAction(game, ActionKind::ConfirmMainMenu));
    Check(game.Screen() == ScreenId::MainMenu && !game.ActiveLevel(), "Confirmed main menu did not release the run");
    Check(config.tutorialCheckpoint == TutorialCheckpoint::Bed, "Returning to main menu kept the abandoned run's checkpoint");
    game.Update(0, ClickAction(game, ActionKind::OpenSettings));
    game.Update(0, ClickAction(game, ActionKind::ToggleFps));
    Check(config.tutorialCheckpoint == TutorialCheckpoint::Bed, "Settings resurrected an abandoned checkpoint");
    game.Update(0, ClickAction(game, ActionKind::Back));
    game.Update(0, ClickAction(game, ActionKind::ContinueGame));
    level = dynamic_cast<const Level0 *>(game.ActiveLevel());
    Check(level && level->Checkpoint() == TutorialCheckpoint::Bed, "Continue restored the abandoned run's checkpoint");
    std::cout << "PASS: all settings checkboxes and sliders preserve live and saved checkpoints\n";
}

void TestContinueLastPlayed()
{
    TestDirectory directory;
    ConfigStore store;
    auto &config = store.values;
    config.gameStarted = true;
    config.highestUnlockedLevel = 3;
    config.lastLevel = 3;
    Game game(config);
    const auto start = [&](int level) {
        game.Update(0, ClickAction(game, ActionKind::OpenLevels));
        game.Update(0, ClickAction(game, ActionKind::StartLevel, level));
        if (game.Screen() == ScreenId::ModeSelect)
            game.Update(0, ClickAction(game, ActionKind::ChooseMode, static_cast<int>(GameMode::Regular)));
    };
    const auto leave = [&] {
        game.Update(0, {.pause = true});
        game.Update(0, ClickAction(game, ActionKind::MainMenu));
        game.Update(0, ClickAction(game, ActionKind::ConfirmMainMenu));
    };
    const auto reload = [&] {
        Check(store.SaveFile(directory.path / "game.yaml", ConfigFile::SaveData), "Last-played level did not save");
        ConfigStore loaded;
        Check(loaded.LoadFile(directory.path / "game.yaml", ConfigFile::SaveData), "Last-played level did not reload");
        return loaded;
    };
    start(1);
    Check(config.lastLevel == 1 && config.highestUnlockedLevel == 3, "Replaying an earlier level did not record it");
    leave();
    {
        auto loaded = reload();
        Game continued(loaded.values);
        continued.Update(0, ClickAction(continued, ActionKind::ContinueGame));
        Check(continued.ActiveLevel()->Definition().id == LevelId::Level1,
              "Continue loaded the highest unlocked level instead of the saved last-played level");
    }

    start(0);
    auto *tutorial = dynamic_cast<Level0 *>(const_cast<Level *>(game.ActiveLevel()));
    Check(tutorial != nullptr, "Tutorial replay fixture missing");
    tutorial->ResumeAt(TutorialCheckpoint::Kitchen);
    game.Update(0, {});
    Check(config.tutorialCheckpoint == TutorialCheckpoint::Kitchen, "Replayed tutorial did not save its live checkpoint");
    game.Update(0, {.pause = true});
    game.Update(0, ClickAction(game, ActionKind::MainMenu));
    game.Update(0, ClickAction(game, ActionKind::CancelDialog));
    Check(game.ActiveLevel() == tutorial && config.tutorialCheckpoint == TutorialCheckpoint::Kitchen,
          "Cancelling the main-menu warning cleared the checkpoint");
    game.TakeSettingsDirty();
    game.Update(0, ClickAction(game, ActionKind::MainMenu));
    game.Update(0, ClickAction(game, ActionKind::ConfirmMainMenu));
    Check(config.tutorialCheckpoint == TutorialCheckpoint::Bed && config.lastLevel == 0 &&
          config.highestUnlockedLevel == 3 && game.TakeSettingsDirty(), "Main menu did not save a checkpoint-free restart of the last level");
    {
        auto loaded = reload();
        Check(loaded.values.tutorialCheckpoint == TutorialCheckpoint::Bed, "Abandoned checkpoint survived save/reload");
        Game continued(loaded.values);
        continued.Update(0, ClickAction(continued, ActionKind::ContinueGame));
        const auto *house = dynamic_cast<const Level0 *>(continued.ActiveLevel());
        Check(house && house->Checkpoint() == TutorialCheckpoint::Bed, "Continue skipped the beginning of the abandoned tutorial run");
    }
    start(0);
    tutorial = dynamic_cast<Level0 *>(const_cast<Level *>(game.ActiveLevel()));
    tutorial->ResumeAt(TutorialCheckpoint::Garage);
    game.Update(0, {});
    game.Update(0, {.pause = true});
    game.Update(0, ClickAction(game, ActionKind::MainMenu));
    game.Update(0, ClickAction(game, ActionKind::ConfirmMainMenu));
    game.Update(0, ClickAction(game, ActionKind::OpenLevels));
    Check(config.tutorialCheckpoint == TutorialCheckpoint::Bed, "Leaving through Level Select kept the abandoned checkpoint");
    game.Update(0, ClickAction(game, ActionKind::StartLevel, 3));
    if (game.Screen() == ScreenId::ModeSelect)
        game.Update(0, ClickAction(game, ActionKind::ChooseMode, static_cast<int>(GameMode::Regular)));
    auto *finalLevel = const_cast<Level *>(game.ActiveLevel());
    auto *exit = finalLevel->Objects().Get("exit-lecture-hall");
    Check(exit != nullptr, "Final-level exit fixture missing");
    exit->SetActive(true);
    const_cast<Player &>(finalLevel->GetPlayer()).Reset(exit->Position(), config);
    game.Update(0, {});
    test::FinishCredits(game);
    Check(game.Screen() == ScreenId::MainMenu && !game.ActiveLevel() && config.gameCompleted && config.lastLevel == 3,
          "Completing Level 3 did not leave it as the last-played level");
    {
        auto loaded = reload();
        Game continued(loaded.values);
        continued.Update(0, ClickAction(continued, ActionKind::ContinueGame));
        Check(continued.ActiveLevel()->Definition().id == LevelId::Level3 && loaded.values.gameCompleted,
              "Continue after beating the game did not return to Level 3");
    }
    config.lastLevel = 99;
    Check(LastPlayedLevel(config, 4) == 3, "Out-of-range saved level was not clamped");
    config.lastLevel = -1;
    Check(LastPlayedLevel(config, 4) == 0, "Negative saved level was not clamped");
    config.lastLevel = 3;
    config.highestUnlockedLevel = 1;
    Check(LastPlayedLevel(config, 4) == 1, "An invalid saved level bypassed level locks");
    ResetProgression(config);
    Check(config.lastLevel == 0, "Reset Progress retained the last played level");
    std::cout << "PASS: Continue saves the last played level, discards abandoned checkpoints and replays Level 3 after completion\n";
}
}
void TestSessionFlow() {
    TestProgression();
    TestProgressionMenus();
    TestPostgameDebugSettings();
    TestSession();
    TestSettingsPreserveCheckpoints();
    TestContinueLastPlayed();
}
}
