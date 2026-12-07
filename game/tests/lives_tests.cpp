#include "test_support.h"
#include "levels/progression.h"
#include "ui/hud/gameplay_hud.h"
#include "engine/window/game_window.h"
#include "ui/menus/menus.h"
#include "ui/theme.h"

#include <fstream>
#include <iostream>

namespace rage {
    namespace {
        using namespace test;

        void Click(Game &game, ActionKind action, int value = 0) {
            game.Update(0, ClickAction(game, action, value));
        }

        void Kill(Game &game) {
            auto &player = const_cast<Player &>(game.ActiveLevel()->GetPlayer());
            player.RecordDamageSource("fall");
            player.Kill();
            game.Update(0, {});
            Check(game.ActiveLevel()->IsDying(), "Death fixture did not start the animation");
        }

        void Wait(Game &game, float seconds) {
            while (seconds > 0) {
                const float dt = std::min(seconds, 0.05f);
                game.Update(dt, {});
                seconds -= dt;
            }
        }

        void Leave(Game &game) {
            game.Update(0, {.pause = true});
            Click(game, ActionKind::MainMenu);
            Click(game, ActionKind::ConfirmMainMenu);
        }

        void TestModeAndSave() {
            ConfigStore store;
            Game game(store.values);
            Click(game, ActionKind::OpenLevels);
            Check(game.Screen() == ScreenId::MainMenu, "Level Select opened before a save was created");
            GameConfig stale;
            stale.gameStarted = true;
            stale.unlockAllLevels = true;
            Game staleMenu(stale);
            stale.gameStarted = false;
            Click(staleMenu, ActionKind::OpenLevels);
            Check(staleMenu.Screen() == ScreenId::MainMenu, "A stale menu/debug unlock bypassed the save requirement");
            Click(game, ActionKind::StartLevel);
            Check(game.Screen() == ScreenId::ModeSelect && !store.values.gameStarted,
                  "A fresh game skipped mode selection or changed the save too early");
            game.Update(0, {.back = true});
            Check(game.Screen() == ScreenId::MainMenu && !store.values.gameStarted, "Mode selection could not be cancelled");
            Click(game, ActionKind::StartLevel);
            Click(game, ActionKind::ChooseMode, static_cast<int>(GameMode::Hardcore));
            Check(store.values.gameStarted && store.values.gameMode == GameMode::Hardcore && LivesRemaining(store.values) == 1,
                  "Hardcore did not start with one life");
            Leave(game);
            // Seed a completed run, including its progression, checkpoint and preferences.
            store.values.lastLevel = 3;
            store.values.highestUnlockedLevel = 3;
            store.values.highestPlayedLevel = 3;
            store.values.gameCompleted = true;
            store.values.livesLost = 1;
            store.values.tutorialCheckpoint = TutorialCheckpoint::Garage;
            store.values.charactersPerSecond = 52;
            store.values.masterVolume = 0.25f;
            Click(game, ActionKind::NewGame);
            Click(game, ActionKind::ConfirmNewGame);
            game.Update(0, {.back = true});
            Check(store.values.gameStarted && store.values.gameMode == GameMode::Hardcore &&
                  store.values.highestPlayedLevel == 3 && store.values.gameCompleted && store.values.livesLost == 1 &&
                  store.values.lastLevel == 3 && store.values.tutorialCheckpoint == TutorialCheckpoint::Garage,
                  "Cancelling mode selection reset the old save");
            Click(game, ActionKind::NewGame);
            Click(game, ActionKind::ConfirmNewGame);
            Click(game, ActionKind::ChooseMode, static_cast<int>(GameMode::Regular));
            Check(LivesRemaining(store.values) == 67 && store.values.livesLost == 0, "Regular did not start with 67 lives");
            Check(store.values.gameStarted && store.values.lastLevel == 0 && store.values.highestUnlockedLevel == 0 &&
                  store.values.highestPlayedLevel == 0 && !store.values.gameCompleted &&
                  store.values.tutorialCheckpoint == TutorialCheckpoint::Bed && !HasInfiniteLives(store.values, 0) &&
                  store.values.gameMode == GameMode::Regular && game.ActiveLevel()->Definition().id == LevelId::Level0 &&
                  game.TakeSaveDirty(), "New Game did not reset the run and mark it for saving");
            Check(store.values.charactersPerSecond == 52 && Near(store.values.masterVolume, 0.25f),
                  "New Game changed settings or tuning");

            TestDirectory directory;
            const auto resetSave = directory.path / "new-game.yaml";
            Check(store.SaveFile(resetSave, ConfigFile::SaveData), "New Game save failed");
            ConfigStore fresh;
            Check(fresh.LoadFile(resetSave, ConfigFile::SaveData) && fresh.values.gameStarted &&
                  fresh.values.highestPlayedLevel == 0 && fresh.values.highestUnlockedLevel == 0 && fresh.values.lastLevel == 0 &&
                  !fresh.values.gameCompleted && fresh.values.livesLost == 0 &&
                  fresh.values.tutorialCheckpoint == TutorialCheckpoint::Bed && LivesRemaining(fresh.values) == 67 &&
                  !HasInfiniteLives(fresh.values, 0), "New Game reset did not survive reload");
            const auto tuning = directory.path / "config.yaml";
            { std::ofstream file(tuning); file << "lives:\n  regular: 12\n  hardcore: 2\n"; }
            Check(store.LoadFile(tuning, ConfigFile::Tuning) && store.values.regularLives == 12 && store.values.hardcoreLives == 2,
                  "Developer life counts did not load");
            { std::ofstream file(tuning); file << "lives:\n  regular: 0\n  hardcore: -8\n"; }
            Check(!store.LoadFile(tuning, ConfigFile::Tuning) && store.values.regularLives == 12 && store.values.hardcoreLives == 2,
                  "Invalid life counts replaced valid tuning");
            { std::ofstream file(tuning); file << "lives:\n  regular: 999\nprogress:\n  lives_lost: 0\n"; }
            store.values.livesLost = 5;
            Check(store.LoadFile(tuning, ConfigFile::Settings) && store.values.regularLives == 12 && store.values.livesLost == 5,
                  "Preferences could override life tuning or restore lives");
            store.values.gameMode = GameMode::Hardcore;
            const auto save = directory.path / "game.yaml";
            Check(store.SaveFile(save, ConfigFile::SaveData), "Lives did not save");
            ConfigStore loaded;
            Check(loaded.LoadFile(save, ConfigFile::SaveData) && loaded.values.livesLost == 5 &&
                  loaded.values.gameMode == GameMode::Hardcore, "Saved deaths/mode did not survive reload");
            { std::ofstream file(save); file << "progress:\n  lives_lost: -1\n  game_mode: easy\n"; }
            Check(!loaded.LoadFile(save, ConfigFile::SaveData) && loaded.values.livesLost == 5 &&
                  loaded.values.gameMode == GameMode::Hardcore, "Invalid save data restored lives");
            // Unlocking a level and entering it are different progression milestones.
            { std::ofstream file(save); file << "progress:\n  game_started: true\n  highest_unlocked_level: 2\n  highest_played_level: 1\n"; }
            ConfigStore recorded;
            Check(recorded.LoadFile(save, ConfigFile::SaveData) && recorded.values.highestPlayedLevel == 1 &&
                  HasInfiniteLives(recorded.values, 0) && !HasInfiniteLives(recorded.values, 1), "Explicit played level did not control infinite lives");
        }

        void TestPersistentDeathsAndCompletion() {
            ConfigStore store;
            auto &config = store.values;
            config.gameStarted = true;
            config.highestUnlockedLevel = config.lastLevel = 2;
            Game game(config);
            Click(game, ActionKind::ContinueGame);
            Kill(game);
            Check(config.livesLost == 1 && game.TakeSaveDirty(), "A death was not charged/saved immediately");
            Wait(game, 0.3f);
            Check(config.livesLost == 1 && !game.TakeSaveDirty(), "Death animation charged more than once");
            game.Update(0, {.pause = true});
            Click(game, ActionKind::RestartCheckpoint);
            Check(config.livesLost == 1, "Pause/restart refunded a death");
            Kill(game);
            Leave(game); // Leaving during the animation cannot avoid its already-saved cost.
            Check(config.livesLost == 2, "Leaving during death refunded a life");
            TestDirectory directory;
            const auto path = directory.path / "game.yaml";
            Check(store.SaveFile(path, ConfigFile::SaveData), "Death persistence save failed");
            ConfigStore loaded;
            Check(loaded.LoadFile(path, ConfigFile::SaveData), "Death persistence load failed");
            Game resumed(loaded.values);
            Click(resumed, ActionKind::ContinueGame);
            Check(LivesRemaining(loaded.values) == 65, "Relaunch restored spent lives");
            Kill(resumed);
            Wait(resumed, 2.1f);
            Check(!resumed.ActiveLevel()->IsDying() && loaded.values.livesLost == 3, "A surviving death did not respawn normally");

            // A real exit advances to the next unbeaten level without refilling the pool.
            auto &player = const_cast<Player &>(resumed.ActiveLevel()->GetPlayer());
            const auto *exit = resumed.ActiveLevel()->Objects().Get("exit-level2");
            player.Reset(exit->Position(), loaded.values);
            resumed.Update(0, {});
            Check(resumed.ActiveLevel()->Definition().id == LevelId::Level3 && loaded.values.highestUnlockedLevel == 3 &&
                  LivesRemaining(loaded.values) == 64, "Level transition refilled lives or failed to record completion");
            Kill(resumed);
            Check(loaded.values.livesLost == 4, "Deaths on the next unbeaten level were free");
            Leave(resumed);
            Click(resumed, ActionKind::OpenLevels);
            Click(resumed, ActionKind::StartLevel, 2);
            Kill(resumed);
            Check(loaded.values.livesLost == 4 && HasInfiniteLives(loaded.values, 2), "Replaying a beaten level spent a life");
            Wait(resumed, 2.1f);
            Check(!resumed.ActiveLevel()->IsDying(), "Beaten level did not respawn with infinite lives");
            Leave(resumed);
            Click(resumed, ActionKind::OpenLevels);
            Click(resumed, ActionKind::StartLevel, 3);
            auto *final = const_cast<Level *>(resumed.ActiveLevel());
            auto *finalExit = final->Objects().Get("exit-lecture-hall");
            finalExit->SetActive(true);
            const_cast<Player &>(final->GetPlayer()).Reset(finalExit->Position(), loaded.values);
            resumed.Update(0, {});
            test::FinishCredits(resumed);
            Check(loaded.values.gameCompleted && HasInfiniteLives(loaded.values, 3), "Beating the game did not grant infinite lives");
            Click(resumed, ActionKind::ContinueGame);
            Kill(resumed);
            Check(loaded.values.livesLost == 4 && !OutOfLives(loaded.values), "A completed game spent lives");
            ResetProgression(loaded.values);
            Check(loaded.values.livesLost == 0 && !loaded.values.gameCompleted && !HasInfiniteLives(loaded.values, 0),
                  "Progress reset did not clear the spent lives/completions");
        }

        void TestHighestPlayedLevel() {
            ConfigStore store;
            auto &config = store.values;
            ResetProgression(config);
            config.gameStarted = true;
            config.highestUnlockedLevel = 2;
            Check(!HasInfiniteLives(config, 1), "Unlocking a level without playing it granted free lives");
            Game game(config);
            Click(game, ActionKind::OpenLevels);
            Click(game, ActionKind::StartLevel, 2);
            Check(config.highestPlayedLevel == 2 && game.TakeSaveDirty(), "Starting a level did not save the high-water mark");
            Kill(game);
            Wait(game, 2.1f);
            const int spent = config.livesLost;
            game.Update(0, {.pause = true});
            Click(game, ActionKind::RestartCheckpoint);
            game.Update(0, {.pause = true});
            Click(game, ActionKind::RestartLevel);
            Click(game, ActionKind::ConfirmRestartLevel);
            Leave(game);
            Check(config.livesLost == spent, "Manual restarts or menu exits charged a life");
            Click(game, ActionKind::OpenLevels);
            Click(game, ActionKind::StartLevel, 1);
            Check(config.lastLevel == 1 && config.highestPlayedLevel == 2, "Replay lowered the high-water mark");
            Kill(game);
            Wait(game, 2.1f);
            Check(config.livesLost == spent && !game.ActiveLevel()->IsDying(), "Earlier level death was not free");
            TestDirectory directory;
            const auto path = directory.path / "game.yaml";
            Check(store.SaveFile(path, ConfigFile::SaveData), "High-water save failed");
            ConfigStore loaded;
            Check(loaded.LoadFile(path, ConfigFile::SaveData) && loaded.values.highestPlayedLevel == 2 &&
                  loaded.values.lastLevel == 1 && HasInfiniteLives(loaded.values, 1), "High-water mark did not survive reload");
            ResetProgression(loaded.values);
            Check(loaded.values.highestPlayedLevel == 0 && !HasInfiniteLives(loaded.values, 0), "Reset did not clear the high-water mark");
            loaded.values.unlockAllLevels = true;
            loaded.values.invincible = true;
            Check(RecordLevelPlayed(loaded.values, 3, 4) && loaded.values.highestPlayedLevel == 3 &&
                  loaded.values.highestUnlockedLevel == 3, "Debug play did not update the high-water mark");
            Check(HasInfiniteLives(loaded.values, 2) && !HasInfiniteLives(loaded.values, 3),
                  "Debug flags changed the infinite-lives boundary");
            Check(!RecordLevelPlayed(loaded.values, 1, 4) && !LoseLife(loaded.values, 1) && loaded.values.livesLost == 0,
                  "Debug replay reduced progression or spent a life");
            loaded.values.lastLevel = 3;
            loaded.values.gameStarted = true;
            Check(loaded.SaveFile(path, ConfigFile::SaveData), "Debug progression did not save");
            ConfigStore normal;
            Check(normal.LoadFile(path, ConfigFile::SaveData) && LastPlayedLevel(normal.values, 4) == 3 &&
                  HasInfiniteLives(normal.values, 2), "Debug progress did not survive reload with debug disabled");
        }

        void TestExhaustion() {
            ConfigStore store;
            auto &config = store.values;
            config.gameStarted = true;
            config.highestUnlockedLevel = config.lastLevel = 2;
            config.gameMode = GameMode::Hardcore;
            Game game(config);
            Click(game, ActionKind::ContinueGame);
            Kill(game);
            Check(OutOfLives(config) && game.TakeSaveDirty() && game.Screen() == ScreenId::Playing,
                  "Last death did not spend the life before finishing its animation");
            game.Update(0.5f, {.pause = true, .back = true});
            Check(game.Screen() == ScreenId::Playing && game.ActiveLevel()->IsDying(), "Final death was bypassed by a shortcut");
            Wait(game, 1.4f);
            Check(game.Screen() == ScreenId::Playing, "Game over interrupted the death animation");
            Wait(game, 0.2f);
            Check(game.Screen() == ScreenId::GameOver && game.ActiveLevel()->GetPlayer().IsDead(), "Last death respawned instead of fading out");
            game.Update(0, {.pause = true, .confirm = true, .back = true});
            Check(game.Screen() == ScreenId::GameOver, "Loss screen accepted Enter before the prompt");
            Wait(game, 1.1f);
            Check(game.MusicTrack() == "you_lose", "Loss music did not start after fading to black");
            game.Update(0, {.confirm = true});
            Check(game.Screen() == ScreenId::GameOver, "Loss prompt appeared before the message faded in");
            Wait(game, 1.8f);
            game.Update(0, {.confirm = true});
            Check(game.Screen() == ScreenId::GameOver, "Loss prompt appeared before the two-second hold finished");
            Wait(game, 1.2f);
            game.TakeSoundRequests();
            game.Update(0, {.confirm = true});
            const auto sounds = game.TakeSoundRequests();
            Check(game.Screen() == ScreenId::Jumpscare && game.MusicTrack().empty() && sounds.size() == 1 &&
                  sounds[0].id == "death_entity_jumpscare" && sounds[0].fullVolume, "Return-to-menu jumpscare/cue missing");
            Wait(game, 0.8f);
            Check(game.Screen() == ScreenId::MainMenu && !game.ActiveLevel(), "Jumpscare did not cut to the main menu");
            Click(game, ActionKind::ContinueGame);
            Check(game.Screen() == ScreenId::MainMenu && !game.ActiveLevel(), "Continue revived an exhausted save");
            TestDirectory directory;
            Check(store.SaveFile(directory.path / "game.yaml", ConfigFile::SaveData), "Exhausted save did not persist");
            ConfigStore loaded;
            Check(loaded.LoadFile(directory.path / "game.yaml", ConfigFile::SaveData), "Exhausted save did not reload");
            Game relaunched(loaded.values);
            Click(relaunched, ActionKind::ContinueGame);
            Check(!relaunched.ActiveLevel() && OutOfLives(loaded.values), "Relaunch revived an exhausted save");
            Click(relaunched, ActionKind::OpenLevels);
            Click(relaunched, ActionKind::StartLevel, 0);
            Check(relaunched.ActiveLevel() && relaunched.ActiveLevel()->Definition().id == LevelId::Level0,
                  "Exhaustion blocked an infinite-lives replay");
            Kill(relaunched);
            Wait(relaunched, 2.1f);
            Check(relaunched.Screen() == ScreenId::Playing && !relaunched.ActiveLevel()->IsDying() && loaded.values.livesLost == 1,
                  "Exhausted replay did not respawn for free");
            Leave(relaunched);
            Click(relaunched, ActionKind::ContinueGame);
            Check(relaunched.ActiveLevel() && relaunched.ActiveLevel()->Definition().id == LevelId::Level0,
                  "Continue blocked an infinite-lives replay");
            Leave(relaunched);
            Click(relaunched, ActionKind::OpenLevels);
            Click(relaunched, ActionKind::StartLevel, 2);
            Check(!relaunched.ActiveLevel(), "Exhausted save launched the frontier level");
            Click(relaunched, ActionKind::ResetProgress);
            Click(relaunched, ActionKind::ConfirmReset);
            Click(relaunched, ActionKind::OpenLevels);
            Check(relaunched.Screen() == ScreenId::MainMenu, "Reset left Level Select accessible without a save");
            Click(relaunched, ActionKind::StartLevel, 0);
            Check(relaunched.Screen() == ScreenId::ModeSelect && !OutOfLives(loaded.values), "Reset did not restore mode selection/lives");

            Check(Near(SoundVolumeGain(0.5f, 0.5f, 0.5f, false), 0.125f) &&
                  SoundVolumeGain(1, 1, 0, false) == 0 && SoundVolumeGain(0, 0, 0, true) == 1,
                  "Scare volume did not bypass row/category/master volume and mute");
        }
    }

    void TestLives() {
        TestModeAndSave();
        TestPersistentDeathsAndCompletion();
        TestHighestPlayedLevel();
        TestExhaustion();
        std::cout << "PASS: modes, persistent lives, free beaten-level replays, exhaustion, loss sequence and forced scare volume\n";
    }

    void TestLivesRendering(Resources &resources, const std::filesystem::path &captures) {
        using namespace test;
        GameConfig config;
        Game game(config);
        TestRenderTarget target;
        const auto capture = [&](const char *name, bool selectorPreview = false) {
            BeginTextureMode(target.target);
            ClearBackground(BLACK);
            if (selectorPreview) DrawLevelSelect(resources, 0, config);
            else game.DrawFrame(resources, {0, 0, canvasWidth, canvasHeight});
            EndTextureMode();
            auto image = LoadImageFromTexture(target.target.texture);
            ImageFlipVertical(&image);
            if (!captures.empty()) {
                std::filesystem::create_directories(captures);
                Check(ExportImage(image, (captures / (std::string(name) + ".png")).string().c_str()), "Lives capture failed");
            }
            return image;
        };
        const auto peak = [](const Image &image, int top, int bottom) {
            int value = 0;
            for (int y = top; y < bottom; ++y)
                for (int x = 0; x < image.width; ++x)
                    value = std::max(value, static_cast<int>(GetImageColor(image, x, y).r));
            return value;
        };
        auto image = capture("level_select_no_save", true);
        Check(ColorIsEqual(GetImageColor(image, 90, 180), theme::muted), "Unknown lives did not use the muted heart");
        UnloadImage(image);
        Click(game, ActionKind::StartLevel);
        image = capture("mode_select");
        UnloadImage(image);
        Click(game, ActionKind::ChooseMode, static_cast<int>(GameMode::Hardcore));
        Check(resources.Assets().Find("student_portrait", "") && resources.Assets().HasTexture(*resources.Assets().Find("student_portrait", "")),
              "Student portrait did not load male_character.png");
        image = capture("hardcore_student_card");
        UnloadImage(image);
        Leave(game);
        Click(game, ActionKind::OpenLevels);
        image = capture("level_select_lives");
        Check(ColorIsEqual(GetImageColor(image, 90, 180), theme::danger), "Remaining lives did not show the heart");
        UnloadImage(image);
        config.gameCompleted = true;
        image = capture("level_select_infinite_lives", true);
        UnloadImage(image);
        config.gameCompleted = false;
        Click(game, ActionKind::MainMenu);
        Click(game, ActionKind::ContinueGame);
        Kill(game);
        Wait(game, 3.5f);
        image = capture("game_over_message_fade");
        const int fadingMessage = peak(image, 360, 424);
        Check(fadingMessage > 0 && fadingMessage < 240, "Initial loss message did not fade in");
        UnloadImage(image);
        Wait(game, 1.0f);
        image = capture("game_over_message_only");
        Check(peak(image, 360, 424) > fadingMessage && peak(image, 470, 510) == 0,
              "Loss prompt did not wait for the initial message");
        UnloadImage(image);
        Wait(game, 2.0f);
        image = capture("game_over_prompt_fade");
        const int fadingPrompt = peak(image, 470, 510);
        Check(fadingPrompt > 0 && fadingPrompt < GRAY.r, "Loss prompt did not fade in after the two-second hold");
        UnloadImage(image);
        Wait(game, 1.0f);
        image = capture("game_over");
        Check(ColorIsEqual(GetImageColor(image, 10, 10), BLACK), "Loss screen did not fade completely to black");
        Check(peak(image, 470, 510) > fadingPrompt, "Loss prompt never finished fading in");
        UnloadImage(image);
        game.Update(0, {.confirm = true});
        image = capture("game_over_jumpscare");
        int nonBlack = 0;
        for (int y = 0; y < canvasHeight; y += 10)
            for (int x = 0; x < canvasWidth; x += 10)
                if (!ColorIsEqual(GetImageColor(image, x, y), BLACK)) ++nonBlack;
        Check(nonBlack > 500, "Game-over Entity did not cover the screen");
        UnloadImage(image);
        std::cout << "PASS: mode selection, student portrait, lives/heart display, delayed text fades and Entity rendering\n";
    }

    void GameWindow::TestLifePersistence() {
        using namespace test;
        TestDirectory directory;
        const auto originalConfig = config.values;
        const auto originalPath = settingsPath;
        const bool originalSmoke = smokeTest;
        config.values = GameConfig{};
        config.values.regularLives = 2;
        config.values.muted = true;
        settingsPath = directory.path / "settings.yaml";
        // Exercise actual disk writes, using a temporary destination in the existing hidden window.
        smokeTest = false;
        const auto click = [&](ActionKind action, int value = 0) { Frame(0, ClickAction(game, action, value)); };
        click(ActionKind::StartLevel);
        click(ActionKind::ChooseMode, static_cast<int>(GameMode::Regular));
        auto &player = const_cast<Player &>(game.ActiveLevel()->GetPlayer());
        player.RecordDamageSource("fall");
        player.Kill();
        Frame(0, {.mouseDown = true});
        ConfigStore saved;
        Check(saved.LoadFile(directory.path / "game.yaml", ConfigFile::SaveData) && saved.values.livesLost == 1,
              "Holding the mouse delayed saving the death to disk");
        Frame(0, {.pause = true});
        click(ActionKind::MainMenu);
        click(ActionKind::ConfirmMainMenu);
        ConfigStore reloaded;
        Check(reloaded.LoadFile(directory.path / "game.yaml", ConfigFile::SaveData) && reloaded.values.livesLost == 1,
              "Restarting and leaving to the main menu restored the persisted life");
        config.values = originalConfig;
        settingsPath = originalPath;
        smokeTest = originalSmoke;
        preferencesPending = gameSavePending = false;
        // Rebuild navigation for the original packaged save without writing it.
        game.Update(0, ClickAction(game, ActionKind::OpenSettings));
        game.Update(0, {.back = true});
        game.TakeSettingsDirty();
        game.TakeSaveDirty();
        game.TakeSoundRequests();
        std::cout << "PASS: real death save writes immediately during a held mouse button and survives restart/menu\n";
    }
}
