#include "engine/config/config.h"
#include "raylib.h"

#include <charconv>
#include <algorithm>
#include <limits>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <locale>
#include <set>
#include <sstream>
#include <string_view>

namespace rage {
    namespace {
        struct PlayerSetting {
            std::string_view key;
            float GameConfig::*field;
            std::string_view comment;
        };

        // One registry keeps player tuning and serialization in sync.
        constexpr PlayerSetting playerSettings[] = {
            {"collision_offset_x", &GameConfig::collisionOffsetX, "Horizontal offset of the collision box from the player position (px)."},
            {"collision_offset_y", &GameConfig::collisionOffsetY, "Vertical offset of the collision box from the player position (px)."},
            {"move_speed", &GameConfig::moveSpeed, "Maximum normal horizontal movement speed (px/s)."},
            {"ground_acceleration", &GameConfig::groundAcceleration, "Acceleration toward the intended horizontal speed (px/s^2)."},
            {"counter_strafe_acceleration", &GameConfig::counterStrafeAcceleration, "Braking acceleration when moving in the opposite direction (px/s^2)."},
            {"ground_friction", &GameConfig::groundFriction, "Coasting deceleration when no movement input is held (px/s^2)."},
            {"start_speed", &GameConfig::startSpeed, "Minimum initial horizontal speed when movement begins (px/s)."},
            {"jump_speed", &GameConfig::jumpSpeed, "Initial upward speed of a normal jump (px/s)."},
            {"gravity", &GameConfig::gravity, "Downward acceleration while not climbing (px/s^2)."},
            {"climb_speed", &GameConfig::climbSpeed, "Upward wall-climbing speed (px/s)."},
            {"climb_contact_distance", &GameConfig::climbContactDistance, "Maximum distance from a wall at which climbing can latch on (px)."},
            {"bounce_climb_lock", &GameConfig::bounceClimbLock, "Delay after a bounce before wall climbing is allowed (s)."},
            {"standing_width", &GameConfig::standingWidth, "Width of the player collision box (px)."},
            {"standing_height", &GameConfig::standingHeight, "Height of the standing player collision box (px)."},
            {"crouch_height_multiplier", &GameConfig::crouchHeightMultiplier, "Fraction of standing height while crouching; feet stay in place."},
            {"crouch_speed_multiplier", &GameConfig::crouchSpeedMultiplier, "Fraction of normal movement speed while crouching."},
            {"crouch_jump_multiplier", &GameConfig::crouchJumpMultiplier, "Multiplier applied to normal jump speed for a crouch jump."},
            {"max_stamina", &GameConfig::maxStamina, "Maximum stamina capacity; restored on respawn."},
            {"climb_stamina_drain", &GameConfig::climbStaminaDrain, "Stamina consumed per second while climbing."},
            {"jump_stamina_cost", &GameConfig::jumpStaminaCost, "Stamina consumed once when a normal jump begins."},
            {"crouch_jump_stamina_cost", &GameConfig::crouchJumpStaminaCost, "Total stamina cost of a crouch jump, replacing the normal jump cost."},
            {"crouch_stamina_drain", &GameConfig::crouchStaminaDrain, "Stamina consumed per second while crouching; stacks with climbing drain."},
            {"stamina_regen", &GameConfig::staminaRegen, "Stamina recovered per second while grounded and not crouching or climbing."},
            {"low_stamina_threshold", &GameConfig::lowStaminaThreshold, "Fraction of maximum stamina below which the bar turns red and movement slows."},
            {"exhaustion_recovery_threshold", &GameConfig::exhaustionRecoveryThreshold, "Fraction of maximum stamina needed to recover from exhaustion."},
            {"exhausted_speed_multiplier", &GameConfig::exhaustedSpeedMultiplier, "Horizontal speed multiplier while exhausted or low on stamina."},
        };

        std::string Trim(std::string text) {
            const auto first = text.find_first_not_of(" \r\n");
            if (first == std::string::npos) return {};
            return text.substr(first, text.find_last_not_of(" \r\n") - first + 1);
        }

        bool Number(const std::string &text, int &output) {
            int value = 0;
            const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
            if (result.ec != std::errc{} || result.ptr != text.data() + text.size()) return false;
            output = value;
            return true;
        }

        bool Number(const std::string &text, float &output) {
            std::istringstream input(text);
            input.imbue(std::locale::classic());
            float value = 0.0f;
            if (!(input >> value) || !input.eof() || !std::isfinite(value)) return false;
            output = value;
            return true;
        }

        bool Volume(const std::string &text, float &output) {
            float value;
            if (!Number(text, value) || value < 0 || value > 1) return false;
            output = value;
            return true;
        }

        bool Boolean(const std::string &text, bool &output) {
            if (text != "true" && text != "false") return false;
            output = text == "true";
            return true;
        }
    }

    bool ConfigStore::Load(const std::filesystem::path &path, bool optional, bool preferencesOnly) {
        std::ifstream file(path);
        if (!file) {
            if (!optional) diagnostics.push_back("Cannot read " + path.string() + "; using defaults.");
            return false;
        }
        std::string section;
        std::string line;
        std::set<std::string> seen;
        int lineNumber = 0;
        bool valid = true;
        while (std::getline(file, line)) {
            ++lineNumber;
            if (lineNumber == 1 && line.starts_with("\xEF\xBB\xBF")) line.erase(0, 3);
            // Comments must be separated from a scalar by whitespace, as in YAML.
            const auto comment = line.find('#');
            if (comment != std::string::npos && (comment == 0 || line[comment - 1] == ' ')) line.erase(comment);
            if (Trim(line).empty()) continue;
            const auto indent = line.find_first_not_of(' ');
            const auto colon = line.find(':');
            auto reject = [&]() {
                diagnostics.push_back(path.filename().string() + ":" + std::to_string(lineNumber) + ": ignored invalid/unknown setting.");
                valid = false;
            };
            if (line.find('\t') != std::string::npos || colon == std::string::npos || (indent != 0 && indent != 2)) {
                section.clear();
                reject();
                continue;
            }
            const std::string key = Trim(line.substr(indent, colon - indent));
            const std::string value = Trim(line.substr(colon + 1));
            if (indent == 0) {
                section = key;
                if (!value.empty() || (key != "window" && key != "audio" && key != "player" && key != "lives" && key != "dialogue" && key != "session" && key != "progress" && key != "postgame_debug" && key != "debug" && key != "game")) {
                    section.clear();
                    reject();
                }
                continue;
            }
            const std::string fullKey = section + "." + key;
            // Old settings files included gameplay values. They must not mask tuning edits.
            const auto kind = preferencesOnly ? ConfigFile::Settings : fileKind;
            if (kind == ConfigFile::Settings && (section == "game" || section == "player" || section == "dialogue" || section == "lives" || section == "debug" || section == "session" || section == "progress" || section == "postgame_debug")) continue;
            if (kind == ConfigFile::Tuning && section != "player" && section != "lives" && section != "debug" && section != "game" && section != "dialogue") continue;
            if (kind == ConfigFile::SaveData && section != "session" && section != "progress" && section != "postgame_debug") continue;
            if (section.empty() || !seen.insert(fullKey).second) {
                reject();
                continue;
            }
            bool accepted = false;
            if (fullKey == "game.version") {
                accepted = !value.empty() && value.size() <= 32;
                if (accepted) values.version = value;
            }
            else if (fullKey == "window.width") accepted = Number(value, values.windowWidth);
            else if (fullKey == "window.height") accepted = Number(value, values.windowHeight);
            else if (fullKey == "window.target_fps") accepted = Number(value, values.targetFps);
            else if (fullKey == "window.unlimited_fps") accepted = Boolean(value, values.unlimitedFps);
            else if (fullKey == "window.show_fps") accepted = Boolean(value, values.showFps);
            else if (fullKey == "window.fullscreen") accepted = Boolean(value, values.fullscreen);
            else if (fullKey == "window.rendering_mode") accepted = true; // Ignore legacy preference; native is unconditional.
            else if (fullKey == "audio.master_volume") accepted = Volume(value, values.masterVolume);
            else if (fullKey == "audio.muted") accepted = Boolean(value, values.muted);
            else if (fullKey == "audio.music_volume") accepted = Volume(value, values.musicVolume);
            else if (fullKey == "audio.sfx_volume") accepted = Volume(value, values.sfxVolume);
            else if (fullKey == "debug.show_hitboxes") accepted = Boolean(value, values.showHitboxes);
            else if (fullKey == "debug.unlock_all_levels") accepted = Boolean(value, values.unlockAllLevels);
            else if (fullKey == "debug.invincible") accepted = Boolean(value, values.invincible);
            else if (fullKey == "debug.infinite_stamina") accepted = Boolean(value, values.infiniteStamina);
            else if (fullKey == "debug.checkpoint_shortcuts") accepted = Boolean(value, values.checkpointShortcuts);
            else if (section == "postgame_debug") {
                for (std::size_t i = 0; i < debugOptions.size(); ++i) {
                    if (key != debugOptions[i].key) continue;
                    bool enabled = false;
                    accepted = Boolean(value, enabled);
                    if (accepted) values.postgameDebug[i] = enabled;
                    break;
                }
            }
            else if (fullKey == "progress.tutorial_checkpoint") {
                int checkpoint = 0;
                accepted = Number(value, checkpoint) && checkpoint >= 0 &&
                           checkpoint <= static_cast<int>(TutorialCheckpoint::Garage);
                if (accepted) values.tutorialCheckpoint = static_cast<TutorialCheckpoint>(checkpoint);
            }
            else if (fullKey == "progress.game_started") accepted = Boolean(value, values.gameStarted);
            else if (fullKey == "progress.highest_unlocked_level") {
                int level = 0;
                accepted = Number(value, level);
                if (accepted) values.highestUnlockedLevel = std::max(0, level);
            }
            else if (fullKey == "progress.highest_played_level") {
                int level = 0;
                accepted = Number(value, level) && level >= 0;
                if (accepted) values.highestPlayedLevel = level;
            }
            else if (fullKey == "progress.game_completed") accepted = Boolean(value, values.gameCompleted);
            else if (fullKey == "progress.game_mode") {
                accepted = value == "regular" || value == "hardcore";
                if (accepted) values.gameMode = value == "hardcore" ? GameMode::Hardcore : GameMode::Regular;
            }
            else if (fullKey == "progress.lives_lost" || fullKey == "lives.regular" || fullKey == "lives.hardcore") {
                int lives = 0;
                accepted = Number(value, lives) && lives >= (section == "lives" ? 1 : 0);
                if (accepted) {
                    if (section == "progress") values.livesLost = lives;
                    else if (key == "regular") values.regularLives = lives;
                    else values.hardcoreLives = lives;
                }
            }
            else if (section == "player") {
                for (const auto &setting: playerSettings) {
                    if (setting.key == key) {
                        accepted = Number(value, values.*(setting.field));
                        break;
                    }
                }
            }
            else if (fullKey == "dialogue.characters_per_second") accepted = Number(value, values.charactersPerSecond);
            else if (fullKey == "session.last_level") accepted = Number(value, values.lastLevel);
            if (!accepted) reject();
        }
        if (file.bad()) {
            diagnostics.push_back("Read failed: " + path.string());
            return false;
        }
        return valid;
    }

    bool ConfigStore::Save(const std::filesystem::path &path, bool preferencesOnly) {
        std::error_code error;
        if (!path.parent_path().empty()) std::filesystem::create_directories(path.parent_path(), error);
        if (error) {
            diagnostics.push_back("Cannot create settings directory: " + error.message());
            return false;
        }
        std::ofstream file(path);
        file.imbue(std::locale::classic());
        const auto kind = preferencesOnly ? ConfigFile::Settings : fileKind;
        file << std::setprecision(std::numeric_limits<float>::max_digits10);
        if (kind == ConfigFile::All || kind == ConfigFile::Settings) {
            file << "# Player preferences\nwindow:\n  width: " << values.windowWidth << "\n  height: " << values.windowHeight
                 << "\n  target_fps: " << values.targetFps << "\n  unlimited_fps: " << (values.unlimitedFps ? "true" : "false")
                 << "\n  show_fps: " << (values.showFps ? "true" : "false")
                 << "\n  fullscreen: " << (values.fullscreen ? "true" : "false")
                 << "\naudio:\n  master_volume: " << std::clamp(values.masterVolume, 0.0f, 1.0f)
                 << "\n  muted: " << (values.muted ? "true" : "false")
                 << "\n  music_volume: " << std::clamp(values.musicVolume, 0.0f, 1.0f)
                 << "\n  sfx_volume: " << std::clamp(values.sfxVolume, 0.0f, 1.0f) << '\n';
        }
        // Separate comment lines survive edits to individual YAML values.
        const auto entry = [&file](std::string_view key, const auto &value, std::string_view comment) {
            file << "  # " << comment << '\n' << "  " << key << ": " << value << '\n';
        };
        if (kind == ConfigFile::All || kind == ConfigFile::Tuning) {
            file << "game:\n";
            entry("version", values.version, "Version label displayed in Settings.");
            file << "dialogue:\n";
            entry("characters_per_second", values.charactersPerSecond, "Base typewriter speed in characters/second; 0 reveals text immediately.");
            file << "player:\n";
            for (const auto &setting : playerSettings) entry(setting.key, values.*(setting.field), setting.comment);
            file << "lives:\n";
            entry("regular", values.regularLives, "Starting life budget for Regular mode; shared across frontier levels.");
            entry("hardcore", values.hardcoreLives, "Starting life budget for Hardcore mode; earlier levels have infinite lives in either mode.");
            file << "debug:\n";
            entry("show_hitboxes", values.showHitboxes ? "true" : "false", "Draw collision boxes and debug labels during gameplay.");
            entry("unlock_all_levels", values.unlockAllLevels ? "true" : "false", "Allow selecting every level; entering and completing levels still saves progression.");
            entry("invincible", values.invincible ? "true" : "false", "Prevent hazard deaths, except void falls, without disabling progression tracking.");
            entry("infinite_stamina", values.infiniteStamina ? "true" : "false", "Keep stamina full and prevent exhaustion from jumping, crouching and climbing.");
            entry("checkpoint_shortcuts", values.checkpointShortcuts ? "true" : "false", "Enable number-key checkpoint jumps while playing; 1 restarts the level.");
        }
        if (kind == ConfigFile::All || kind == ConfigFile::SaveData) {
            file << "session:\n";
            entry("last_level", values.lastLevel, "Most recently played level ID (0-3); used by Continue.");
            file << "progress:\n";
            entry("game_started", values.gameStarted ? "true" : "false", "Whether a New Game or level entry has started a saved run.");
            entry("tutorial_checkpoint", static_cast<int>(values.tutorialCheckpoint), "Level 0 checkpoint: 0=bed, 1=refreshed, 2=bathroom, 3=kitchen, 4=living room, 5=garage.");
            entry("highest_unlocked_level", std::max(0, values.highestUnlockedLevel), "Furthest unlocked level ID (0-3).");
            entry("highest_played_level", std::max(0, values.highestPlayedLevel), "Furthest entered level ID (0-3); earlier levels have infinite lives.");
            entry("game_completed", values.gameCompleted ? "true" : "false", "Whether the final level has been completed; enables infinite-life replays.");
            entry("game_mode", values.gameMode == GameMode::Hardcore ? "hardcore" : "regular", "Selected difficulty: regular or hardcore.");
            entry("lives_lost", std::max(0, values.livesLost), "Number of lives spent on finite-life levels during the current run.");
            if (values.gameCompleted && std::ranges::any_of(values.postgameDebug, [](const auto &v) { return v.has_value(); })) {
                file << "postgame_debug:\n";
                for (std::size_t i = 0; i < debugOptions.size(); ++i) {
                    if (const auto &enabled = values.postgameDebug[i]; enabled.has_value())
                        entry(debugOptions[i].key, *enabled ? "true" : "false", "Replay override, available after game completion.");
                }
            }
        }
        file.flush();
        if (!file) {
            diagnostics.push_back("Cannot save settings: " + path.string());
            return false;
        }
        return true;
    }

    bool ConfigStore::LoadFile(const std::filesystem::path &path, ConfigFile kind, bool optional) {
        fileKind = kind;
        const bool loaded = Load(path, optional);
        fileKind = ConfigFile::All;
        return loaded;
    }

    bool ConfigStore::SaveFile(const std::filesystem::path &path, ConfigFile kind) {
        fileKind = kind;
        const bool saved = Save(path);
        fileKind = ConfigFile::All;
        return saved;
    }

    void ConfigStore::LoadStartupFiles(const std::filesystem::path &configPath,
                                       const std::filesystem::path &settingsPath, bool smoke) {
        // Do not treat an unreadable file, directory or dangling symlink as missing.
        const auto missing = [](const std::filesystem::path &path) {
            std::error_code error;
            return std::filesystem::symlink_status(path, error).type() == std::filesystem::file_type::not_found;
        };
        if (missing(configPath)) {
            // Match the shipped gameplay tuning, not the older generic GameConfig fallbacks.
            values = GameConfig{};
            values.groundAcceleration = 1000.0f;
            values.counterStrafeAcceleration = 2000.0f;
            values.jumpSpeed = 620.0f;
            values.crouchJumpMultiplier = 1.5f;
            values.crouchJumpStaminaCost = 50.0f;
            // GameConfig defaults all developer debug flags to false.
            if (!smoke) SaveFile(configPath, ConfigFile::Tuning);
        } else {
            LoadFile(configPath, ConfigFile::Tuning);
        }
        if (smoke) return;

        if (missing(settingsPath)) {
            // Match the shipped preferences for a fresh installation.
            values.targetFps = 120;
            values.masterVolume = 1.0f;
            values.musicVolume = 1.0f;
            SaveFile(settingsPath, ConfigFile::Settings);
        } else {
            LoadFile(settingsPath, ConfigFile::Settings, true);
        }
        const auto gamePath = settingsPath.parent_path() / "game.yaml";
        if (missing(gamePath)) {
            // Preserve legacy session/progress sections before creating the separate save.
            LoadFile(settingsPath, ConfigFile::SaveData, true);
            SaveFile(gamePath, ConfigFile::SaveData);
        } else {
            LoadFile(gamePath, ConfigFile::SaveData, true);
        }
    }

    std::filesystem::path ConfigStore::DefaultGamePath() {
#if defined(PLATFORM_WEB)
        return "/game.yaml";
#else
        return std::filesystem::path(GetApplicationDirectory()) / "game.yaml";
#endif
    }

    std::filesystem::path ConfigStore::DefaultSettingsPath() {
#if defined(PLATFORM_WEB)
        return "/settings.yaml";
#else
        return std::filesystem::path(GetApplicationDirectory()) / "settings.yaml";
#endif
    }
}
