#include "test_support.h"
#include "test_suites.h"
#include <fstream>
#include <iostream>

namespace rage {
namespace {
using test::Check;
using test::ClickAction;
using test::Near;
using test::TestDirectory;
void TestConfig()
{
    Check(ConfigStore::DefaultSettingsPath() == std::filesystem::path(GetApplicationDirectory()) / "settings.yaml",
          "Default settings should be beside the executable");
    TestDirectory directory;
    ConfigStore store;
    Check(store.values.windowWidth == 1600 && store.values.windowHeight == 900, "Default resolution is incorrect");
    Check(!store.Load(directory.path / "missing.yaml") && store.values.moveSpeed == GameConfig{}.moveSpeed, "Missing config defaults failed");
    const auto file = directory.path / "input.yaml";
    {
        std::ofstream output(file);
        output << "window:\n  width: 1280\n  target_fps: 120\n  show_fps: true\n"
               << "player:\n  move_speed: 310 # pixels per second\n  gravity: broken\n  jump_speed: -3\n"
               << "audio:\n  master_volume: 0.7\n  muted: FALSE\n"
               << "dialogue:\n  characters_per_second: 0\nsession:\n  last_level: 3\n";
    }
    Check(!store.Load(file), "Malformed config should report ignored values");
    Check(store.values.windowWidth == 1280 && store.values.targetFps == 120 && store.values.showFps, "Valid display settings were lost");
    Check(store.values.moveSpeed == 310 && store.values.gravity == GameConfig{}.gravity && store.values.jumpSpeed == -3, "Player config fallback failed");
    Check(Near(store.values.masterVolume, 0.7f, 0.001f) && !store.values.muted && store.values.charactersPerSecond == 0 && store.values.lastLevel == 3, "Valid audio/dialogue/session config failed");
    store.values.fullscreen = true;
    store.values.unlimitedFps = true;
    store.values.targetFps = maxTargetFps;
    const auto saved = directory.path / "preferences/settings.yaml";
    Check(store.Save(saved), "Settings save failed");
    ConfigStore reloaded;
    Check(reloaded.Load(saved) && reloaded.values.windowWidth == 1280 && reloaded.values.moveSpeed == 310 && reloaded.values.lastLevel == 3, "Settings round trip failed");
    Check(reloaded.values.fullscreen, "Fullscreen preference round trip failed");
    Check(reloaded.values.unlimitedFps && reloaded.values.EffectiveTargetFps() == 0 && reloaded.values.targetFps == maxTargetFps, "Unlimited/cap preferences round trip failed");
    {
        std::ofstream output(file);
        output << "window:\n  width: 900\n  width: 1000\n  height: 99999\n\tbad: true\n  width: 1100\n"
               << "audio:\n  master_volume: nan\nunknown:\n  move_speed: 600\n";
    }
    Check(!reloaded.Load(file) && reloaded.values.windowWidth == 900 && reloaded.values.windowHeight == 99999 &&
          reloaded.values.moveSpeed == 310 && Near(reloaded.values.masterVolume, 0.7f, 0.001f),
          "Invalid or duplicate settings replaced valid values");
    // Old mode preferences remain readable but are discarded on save.
    for (const auto* mode : {"hybrid", "native", "performance"}) {
        { std::ofstream output(file); output << "window:\n  rendering_mode: " << mode << "\n  target_fps: 120\n"; }
        Check(reloaded.LoadFile(file, ConfigFile::Settings) && reloaded.values.targetFps == 120,
              "Legacy rendering mode prevented settings migration");
    }
    Check(reloaded.SaveFile(saved, ConfigFile::Settings), "Migrated settings save failed");
    { std::ifstream input(saved); const std::string contents((std::istreambuf_iterator<char>(input)), {});
      Check(contents.find("rendering_mode") == std::string::npos, "Obsolete rendering mode persisted"); }
    std::cout << "PASS: defaults, valid/malformed YAML subset and preferences round trip\n";
}

void TestTuningConfig() {
    constexpr float tick = 1.0f / 120.0f;
    constexpr Rectangle world{0, -2000, 20000, 2700};
    const std::vector<Rectangle> floor{{0, 650, 20000, 50}};
    test::TestDirectory directory;
    const auto tuning = directory.path / "tuning.yaml";
    {
        std::ofstream file(tuning);
        file << "player:\n  ground_acceleration: 1300\n  counter_strafe_acceleration: 2100\n"
             << "  start_speed: 105\n  ground_friction: 450\n  standing_width: 32\n  standing_height: 48\n"
             << "  crouch_height_multiplier: 0.4\n  crouch_speed_multiplier: 0.12\n  crouch_jump_multiplier: 1.4\n"
             << "  climb_speed: 170\n  climb_contact_distance: 3\n  bounce_climb_lock: 0.3\n"
             << "  max_stamina: 160\n  climb_stamina_drain: 55\n  jump_stamina_cost: 24\n"
             << "  crouch_jump_stamina_cost: 42\n  crouch_stamina_drain: 3\n"
             << "  stamina_regen: 35\n  low_stamina_threshold: 0.4\n"
             << "  exhaustion_recovery_threshold: 0.25\n  exhausted_speed_multiplier: 0.35\n"
             << "debug:\n  checkpoint_shortcuts: true\n";
    }
    ConfigStore store;
    Check(store.Load(tuning), "Custom player tuning failed to load");
    Check(store.Save(directory.path / "roundtrip.yaml"), "Player tuning failed to save");
    ConfigStore reloaded;
    Check(reloaded.Load(directory.path / "roundtrip.yaml"), "Saved tuning failed to load");
    const auto &c = reloaded.values;
    Check(c.checkpointShortcuts && !GameConfig{}.checkpointShortcuts, "Debug checkpoint shortcut config did not round trip");
    Check(c.groundAcceleration == 1300 && c.counterStrafeAcceleration == 2100 && c.startSpeed == 105
          && c.groundFriction == 450 && c.standingWidth == 32 && c.standingHeight == 48
          && Near(c.crouchHeightMultiplier, 0.4f) && Near(c.crouchSpeedMultiplier, 0.12f)
          && Near(c.crouchJumpMultiplier, 1.4f) && c.climbSpeed == 170 && c.climbContactDistance == 3
          && Near(c.bounceClimbLock, 0.3f) && c.maxStamina == 160 && c.climbStaminaDrain == 55
          && c.jumpStaminaCost == 24 && c.crouchJumpStaminaCost == 42 && c.crouchStaminaDrain == 3
          && c.staminaRegen == 35 && Near(c.lowStaminaThreshold, 0.4f)
          && Near(c.exhaustionRecoveryThreshold, 0.25f) && Near(c.exhaustedSpeedMultiplier, 0.35f),
          "Movement/stamina tuning did not survive loading and saving");
    Player player;
    player.Reset({100, 602}, c);
    Check(player.Bounds().height == 48 && player.StaminaPercent() == 1, "Reset ignored custom body/stamina");
    player.Update(tick, {.jump = true}, c, floor, world);
    Check(Near(player.StaminaPercent(), (160.0f - 24) / 160, 0.001f), "Jump ignored custom stamina capacity");
    player.Reset({100, 602});
    Check(player.Bounds().height == 48 && player.StaminaPercent() == 1, "Respawn lost configured values");

    ConfigStore preferences;
    Check(preferences.Load(tuning, false, true) && preferences.values.maxStamina == GameConfig{}.maxStamina,
          "Legacy user preferences overrode player tuning");
    Check(store.Save(directory.path / "preferences.yaml", true), "Preference save failed");
    Check(preferences.Load(directory.path / "preferences.yaml")
          && preferences.values.startSpeed == GameConfig{}.startSpeed,
          "Runtime preferences saved gameplay tuning");
    {
        std::ofstream file(tuning);
        file << "player:\n  max_stamina: 0\n  crouch_height_multiplier: 2\n"
             << "  exhaustion_recovery_threshold: 1.1\n  low_stamina_threshold: -0.1\n  ground_acceleration: -5\n";
    }
    Check(store.Load(tuning) && store.values.maxStamina == 0 && store.values.groundAcceleration == -5
          && Near(store.values.exhaustionRecoveryThreshold, 1.1f) && Near(store.values.lowStaminaThreshold, -0.1f)
          && store.values.crouchHeightMultiplier == 2,
          "Numeric tuning was restricted beyond its scalar type");
}

void TestConfigFiles() {
    test::TestDirectory directory;
    ConfigStore store;
    store.values.version = "v1.2";
    store.values.lastLevel = 3; store.values.moveSpeed = -123; store.values.targetFps = 900;
    store.values.charactersPerSecond = -40; store.values.showHitboxes = true;
    Check(!store.values.infiniteStamina, "Infinite stamina should default to disabled");
    store.values.infiniteStamina = true;
    Check(store.SaveFile(directory.path / "settings.yaml", ConfigFile::Settings) &&
          store.SaveFile(directory.path / "config.yaml", ConfigFile::Tuning) &&
          store.SaveFile(directory.path / "game.yaml", ConfigFile::SaveData), "Split YAML files did not save");
    // Tuning and save comments belong on separate lines immediately above each key.
    for (const auto *name : {"config.yaml", "game.yaml"}) {
        std::ifstream file(directory.path / name);
        std::string previous, line;
        while (std::getline(file, line)) {
            if (line.starts_with("  ") && !line.starts_with("  #")) {
                Check(previous.starts_with("  # ") && line.find('#') == std::string::npos,
                      "YAML key has no separate preceding comment");
            }
            previous = line;
        }
    }
    ConfigStore loaded;
    Check(loaded.LoadFile(directory.path / "settings.yaml", ConfigFile::Settings), "Settings did not load");
    Check(loaded.values.lastLevel == 0 && loaded.values.version == "v1.1" && loaded.values.moveSpeed == GameConfig{}.moveSpeed &&
          loaded.values.targetFps == 900 && loaded.values.charactersPerSecond == GameConfig{}.charactersPerSecond &&
          !loaded.values.infiniteStamina, "Preferences contain save/tuning data or restrict numeric values");
    Check(loaded.LoadFile(directory.path / "config.yaml", ConfigFile::Tuning) && loaded.values.moveSpeed == -123 && loaded.values.showHitboxes && loaded.values.version == "v1.2" &&
          loaded.values.charactersPerSecond == -40 && loaded.values.infiniteStamina, "Tuning/debug/dialogue values did not load");
    { std::ofstream f(directory.path / "settings.yaml");
      f << "dialogue:\n  characters_per_second: 0\ndebug:\n  infinite_stamina: false\n"; }
    Check(loaded.LoadFile(directory.path / "settings.yaml", ConfigFile::Settings) && loaded.values.charactersPerSecond == -40 &&
          loaded.values.infiniteStamina, "Legacy player settings overrode dialogue/debug tuning");
    Check(loaded.SaveFile(directory.path / "settings.yaml", ConfigFile::Settings), "Settings save failed");
    { std::ifstream f(directory.path / "settings.yaml"); const std::string contents((std::istreambuf_iterator<char>(f)), {});
      Check(contents.find("characters_per_second") == std::string::npos && contents.find("infinite_stamina") == std::string::npos,
            "Dialogue/debug tuning leaked into player settings"); }
    Check(loaded.LoadFile(directory.path / "game.yaml", ConfigFile::SaveData) && loaded.values.lastLevel == 3, "Save data did not load");
    { std::ofstream f(directory.path / "settings.yaml"); f << "audio:\n  master_volume: 1.1\n  music_volume: -1\n  sfx_volume: 0.3\n"; }
    Check(!loaded.LoadFile(directory.path / "settings.yaml", ConfigFile::Settings) && Near(loaded.values.sfxVolume, 0.3f) &&
          loaded.values.masterVolume == GameConfig{}.masterVolume && loaded.values.musicVolume == GameConfig{}.musicVolume, "Volume validation did not preserve valid values");
}
void TestStartupConfigFiles() {
    TestDirectory directory;
    const auto tuning = directory.path / "config.yaml";
    const auto settings = directory.path / "settings.yaml";
    const auto save = directory.path / "game.yaml";
    ConfigStore smoke;
    smoke.LoadStartupFiles(tuning, settings, true);
    Check(!std::filesystem::exists(tuning) && !std::filesystem::exists(settings) &&
          !std::filesystem::exists(save), "Smoke test created runtime files");
    ConfigStore fresh;
    fresh.LoadStartupFiles(tuning, settings);
    Check(std::filesystem::is_regular_file(tuning) && std::filesystem::is_regular_file(settings) &&
          std::filesystem::is_regular_file(save), "Startup did not create all three files");
    Check(fresh.diagnostics.empty() && fresh.values.version == "v1.1" &&
          fresh.values.jumpSpeed == 620 && fresh.values.groundAcceleration == 1000 &&
          fresh.values.counterStrafeAcceleration == 2000 && Near(fresh.values.crouchJumpMultiplier, 1.5f) &&
          fresh.values.crouchJumpStaminaCost == 50 && fresh.values.targetFps == 120 &&
          fresh.values.masterVolume == 1 && fresh.values.musicVolume == 1 && !fresh.values.gameStarted,
          "Fresh startup did not use release defaults");
    for (const auto &option : debugOptions)
        Check(!(fresh.values.*option.tuning), "Fresh startup enabled a developer cheat");
    ConfigStore reload;
    reload.LoadStartupFiles(tuning, settings);
    Check(reload.diagnostics.empty() && reload.values.jumpSpeed == fresh.values.jumpSpeed &&
          reload.values.targetFps == fresh.values.targetFps, "Generated files did not reload");

    const auto read = [](const auto &path) {
        std::ifstream input(path, std::ios::binary);
        return std::string((std::istreambuf_iterator<char>(input)), {});
    };
    { std::ofstream f(tuning); f << "player:\n  jump_speed: 555\n"; }
    { std::ofstream f(settings); f << "window:\n  target_fps: 90\n"; }
    { std::ofstream f(save); f << "progress:\n  game_started: true\n  highest_unlocked_level: 2\n"; }
    const auto tuningBefore = read(tuning), settingsBefore = read(settings), saveBefore = read(save);
    ConfigStore existing;
    existing.LoadStartupFiles(tuning, settings);
    Check(existing.values.jumpSpeed == 555 && existing.values.targetFps == 90 &&
          existing.values.gameStarted && existing.values.highestUnlockedLevel == 2 &&
          read(tuning) == tuningBefore && read(settings) == settingsBefore && read(save) == saveBefore,
          "Startup rewrote existing files or lost saved values");
    std::filesystem::remove(settings);
    ConfigStore missingSettings;
    missingSettings.LoadStartupFiles(tuning, settings);
    Check(missingSettings.values.targetFps == 120 && missingSettings.values.jumpSpeed == 555 &&
          missingSettings.values.highestUnlockedLevel == 2 && read(save) == saveBefore,
          "Missing preferences reset tuning or progress");
    std::filesystem::remove(tuning);
    ConfigStore missingTuning;
    missingTuning.LoadStartupFiles(tuning, settings);
    Check(missingTuning.values.jumpSpeed == 620 && missingTuning.values.highestUnlockedLevel == 2 &&
          read(save) == saveBefore, "Missing tuning reset progress");
    std::filesystem::remove(save);
    { std::ofstream f(settings); f << "window:\n  target_fps: 75\nsession:\n  last_level: 2\n"
                                    "progress:\n  game_started: true\n  highest_unlocked_level: 2\n"; }
    const auto legacyBefore = read(settings);
    ConfigStore migrated;
    migrated.LoadStartupFiles(tuning, settings);
    ConfigStore migratedReload;
    Check(migratedReload.LoadFile(save, ConfigFile::SaveData) && migratedReload.values.gameStarted &&
          migratedReload.values.lastLevel == 2 && migratedReload.values.highestUnlockedLevel == 2 &&
          read(settings) == legacyBefore, "Legacy save migration lost progression or changed preferences");
    { std::ofstream f(tuning); f << "invalid config\n"; }
    const auto invalidBefore = read(tuning);
    ConfigStore malformed;
    malformed.LoadStartupFiles(tuning, settings);
    Check(!malformed.diagnostics.empty() && read(tuning) == invalidBefore,
          "Malformed existing tuning was overwritten");
    std::filesystem::remove(tuning);
    std::filesystem::create_directory(tuning);
    ConfigStore blocked;
    blocked.LoadStartupFiles(tuning, settings);
    Check(std::filesystem::is_directory(tuning), "Startup replaced an existing directory");
    std::cout << "PASS: startup configuration generation, preservation and migration\n";
}
}
void TestConfigData() {
    TestConfig();
    TestTuningConfig();
    TestConfigFiles();
    TestStartupConfigFiles();
}
}
