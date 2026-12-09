#include "engine/window/game_window.h"
#include "ui/theme.h"
#include "ui/text/text.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

#if defined(RAGE_DESKTOP_GLFW)
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#endif

namespace rage {
    RaylibContext::RaylibContext(const GameConfig &config, bool hidden) {
#if defined(PLATFORM_WEB)
        // CSS alone controls the displayed size. Keep the WebGL buffer and game
        // coordinate system fixed, regardless of browser size or device DPI.
        SetConfigFlags(hidden ? FLAG_WINDOW_HIDDEN : 0);
        InitWindow(canvasWidth, canvasHeight, "Snooze. Lose. Repeat");
#else
        SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI | (hidden ? FLAG_WINDOW_HIDDEN : 0));
        InitWindow(config.windowWidth, config.windowHeight, "Snooze. Lose. Repeat");
#endif
        if (!IsWindowReady()) throw std::runtime_error("Raylib could not create a window");
#if !defined(PLATFORM_WEB)
        SetWindowMinSize(640, 360);
#endif
#if defined(RAGE_DESKTOP_GLFW)
        // Native resize constraints affect dragging, while maximize/fullscreen use the desktop size.
        glfwSetWindowAspectRatio(glfwGetCurrentContext(), canvasWidth, canvasHeight);
        const int monitor = GetCurrentMonitor();
        if (GetRenderWidth() >= GetMonitorWidth(monitor) || GetRenderHeight() >= GetMonitorHeight(monitor))
            MaximizeWindow();
        PollInputEvents();
#endif
        SetExitKey(KEY_NULL);
#if defined(PLATFORM_WEB)
        // requestAnimationFrame owns browser pacing; do not sleep inside EndDrawing().
        SetTargetFPS(0);
#else
        SetTargetFPS(hidden ? 0 : config.EffectiveTargetFps());
#endif
        InitAudioDevice();
    }

    RaylibContext::~RaylibContext() {
        if (IsAudioDeviceReady()) CloseAudioDevice();
        if (IsWindowReady()) CloseWindow();
    }

    GameWindow::GameWindow(ConfigStore configuration, std::filesystem::path directory,
                           std::filesystem::path settings, bool test)
        : config(std::move(configuration)), settingsPath(std::move(settings)), smokeTest(test),
          context(config.values, test), resources(directory, !test), game(config.values), startupComplete(test) {
#if defined(RAGE_DESKTOP_GLFW)
        // Use the same resource directory for loose and embedded desktop builds.
        const auto iconPath = directory / "icon.png";
        if (!test && FileExists(iconPath.string().c_str())) {
            Image icon = LoadImage(iconPath.string().c_str());
            if (icon.data) {
                SetWindowIcon(icon);
                UnloadImage(icon);
            }
        }
#endif
        for (const auto &diagnostic: config.diagnostics) TraceLog(LOG_WARNING, "%s", diagnostic.c_str());
        // Smoke tests begin windowed; the desktop preference is restored on normal startup.
#if !defined(PLATFORM_WEB)
        if (smokeTest) game.SetFullscreenPreference(false);
        else ApplyFullscreenPreference();
#endif
    }

    void GameWindow::ApplyFullscreenPreference() {
#if !defined(PLATFORM_WEB)
        if (config.values.fullscreen == fullscreenApplied) return;
        const bool entering = config.values.fullscreen;
        if (entering) {
            restoreMaximized = IsWindowMaximized();
            // Save the restored window rectangle before covering the desktop.
            if (restoreMaximized) {
                RestoreWindow();
                PollInputEvents();
            }
            windowedPosition = GetWindowPosition();
            windowedSize = {static_cast<float>(GetScreenWidth()), static_cast<float>(GetScreenHeight())};
#if defined(RAGE_DESKTOP_GLFW)
            glfwSetWindowAspectRatio(glfwGetCurrentContext(), GLFW_DONT_CARE, GLFW_DONT_CARE);
#endif
            // Keep a normal desktop window so Alt+Tab can put other applications above it.
            const int monitor = GetCurrentMonitor();
            const auto origin = GetMonitorPosition(monitor);
            SetWindowState(FLAG_WINDOW_UNDECORATED);
            SetWindowSize(GetMonitorWidth(monitor), GetMonitorHeight(monitor));
            SetWindowPosition(static_cast<int>(origin.x), static_cast<int>(origin.y));
        } else {
            ClearWindowState(FLAG_WINDOW_UNDECORATED);
            SetWindowSize(static_cast<int>(windowedSize.x), static_cast<int>(windowedSize.y));
            SetWindowPosition(static_cast<int>(windowedPosition.x), static_cast<int>(windowedPosition.y));
#if defined(RAGE_DESKTOP_GLFW)
            glfwSetWindowAspectRatio(glfwGetCurrentContext(), canvasWidth, canvasHeight);
#endif
            if (restoreMaximized) {
                MaximizeWindow();
                restoreMaximized = false;
            }
        }
        fullscreenApplied = entering;
#endif
    }

    Rectangle GameWindow::Destination() const {
        // Always fit the logical 16:9 layout, including non-16:9 window sizes,
        // programmatic resizes and fractional DPI. Never stretch one axis.
        const Rectangle bounds = CanvasDestination(static_cast<float>(GetRenderWidth()),
                                                   static_cast<float>(GetRenderHeight()));
        const auto dpi = WindowPixelScale();
        return {bounds.x / dpi.x, bounds.y / dpi.y, bounds.width / dpi.x, bounds.height / dpi.y};
    }

    Vector2 GameWindow::MouseOnCanvas() const {
        return CanvasCoordinates(GetMousePosition(), Destination());
    }

    void GameWindow::Frame(float dt, const InputFrame &input) {
        const float delta = std::isfinite(dt) ? std::clamp(dt, 0.0f, 0.1f) : 0.0f;
        auto &audio = resources.Audio();
        if (IsAudioDeviceReady()) SetMasterVolume(1.0f);
        if (!startupComplete) {
            audio.SetMasterGain(config.values.muted ? 0.0f : config.values.masterVolume);
            audio.SetVolumes(config.values.musicVolume, config.values.sfxVolume);
            const double now = GetTime();
            if (loadingStartedAt < 0) loadingStartedAt = now;
            // Render before bulk loading. Bound work per frame, keeping all GPU/audio
            // calls on the main thread (a single large file can still exceed the budget).
            if (loadingFrameDrawn && !resources.Ready()) {
                const double deadline = GetTime() + 0.004;
                for (int i = 0; i < 8 && !resources.Ready(); ++i) {
                    resources.LoadNext();
                    if (GetTime() >= deadline) break;
                }
            }
            if (resources.Ready() && now - loadingStartedAt >= 1.2) {
                startupComplete = true;
                audio.SetSceneSounds({});
                audio.Update(delta);
            } else {
                audio.SetSceneSounds({{"chicken_clucking", 1, 0.5f}});
                audio.Update(delta);
                Draw();
                loadingFrameDrawn = true;
                return; // Ignore game/menu input while resources are incomplete.
            }
            Draw();
            return; // Do not forward loading-screen input to the menu.
        }
#if !defined(PLATFORM_WEB)
        const int previousFps = config.values.EffectiveTargetFps();
#endif
        const bool previousFullscreen = config.values.fullscreen;
        game.Update(delta, input);
        if (previousFullscreen != config.values.fullscreen) ApplyFullscreenPreference();
#if !defined(PLATFORM_WEB)
        if (!smokeTest && previousFps != config.values.EffectiveTargetFps()) SetTargetFPS(config.values.EffectiveTargetFps());
#endif
        // Audio: volumes, pause ducking, the screen's music, then the sounds requested this frame.
        audio.SetMasterGain(config.values.muted ? 0.0f : config.values.masterVolume);
        audio.SetVolumes(config.values.musicVolume, config.values.sfxVolume);
        audio.SetPaused(game.IsLevelPaused()); // Before the click, so pausing doesn't cut its own click.
        const auto music = game.MusicTrack();
        if (music.empty()) audio.StopMusic(0);
        else audio.PlayMusic(music, 1, music == menuMusic ? "you_win" : "");
        for (const auto &request: game.TakeSoundRequests()) {
            if (request.action == SoundAction::StopEffects) audio.StopEffects();
            else audio.Play(request.id, request.fadeInSeconds, request.fadeOutSeconds, request.maxSeconds, request.fullVolume);
        }
        audio.SetSceneSounds(game.HasVisibleWorld() && !game.ActiveLevel()->IsDying()
            ? game.ActiveLevel()->SceneSounds() : std::vector<SceneSound>{});
        audio.Update(delta);
        if (game.TakeSaveDirty() && !smokeTest) gameSavePending = true;
        if (gameSavePending) {
            // A held mouse button must never delay recording a death. Retry failures next frame.
            gameSavePending = !config.SaveFile(settingsPath.parent_path() / "game.yaml", ConfigFile::SaveData);
            if (gameSavePending) TraceLog(LOG_WARNING, "%s", config.diagnostics.back().c_str());
        }
        if (game.TakeSettingsDirty() && !smokeTest) {
            preferencesPending = true;
        }
        if (preferencesPending && (!input.mouseDown || game.WantsQuit())) SavePreferences();
        Draw();
    }

    void GameWindow::SavePreferences() {
        const bool settingsSaved = config.SaveFile(settingsPath, ConfigFile::Settings);
        const bool gameSaved = config.SaveFile(settingsPath.parent_path() / "game.yaml", ConfigFile::SaveData);
        const bool saved = settingsSaved && gameSaved;
        if (!saved) TraceLog(LOG_WARNING, "%s", config.diagnostics.back().c_str());
        preferencesPending = false;
    }

    void GameWindow::DrawLoading(Rectangle physical) {
        static constexpr const char *jokes[] = {
            "Teaching the chicken how to cross the road...",
            "Calculating how late you are for class...",
            "Installing helicopter hats on the birds...",
            "Teaching the Entity how to be annoying...",
            "Charging the electrical wires...",
            "Waiting for the stairs to finish construction...",
            "Checking whether pigs can actually fly...",
            "Downloading more academic pressure...",
            "Loading an irresponsible number of anvils...",
            "Giving the chicken right of way...",
            "Preparing your next excuse for missing class...",
            "Making sure gravity still works...",
            "Negotiating with campus geese...",
            "Putting the rainbow in the slide...",
            "Looking for the snooze button...",
            "Rendering your poor life choices..."
        };
        constexpr int jokeCount = sizeof(jokes) / sizeof(jokes[0]);
        const double elapsed = std::max(0.0, GetTime() - loadingStartedAt);
        if (loadingJoke < 0 || elapsed >= nextLoadingJokeAt) {
            int next = GetRandomValue(0, jokeCount - 1);
            if (next == loadingJoke) next = (next + 1) % jokeCount;
            loadingJoke = next;
            nextLoadingJokeAt = elapsed + 1.6;
        }
        resources.BeginFrame();
        resources.SetViewport(physical);
        const ScopedModelview viewport(ViewportMatrix(physical));
        DrawRectangle(0, 0, canvasWidth, canvasHeight, Color{19, 25, 39, 255});
        DrawGameTitle(resources, {0, 148, canvasWidth, 70}, 52);
        const auto &assets = resources.Assets();
        if (const auto *chicken = assets.Find("chicken"); chicken && assets.HasTexture(*chicken))
            assets.Draw(*chicken, FrameAt(*chicken, elapsed), {canvasWidth / 2.0f, 420}, Facing::Right, {}, 10);
        resources.DrawCenteredText(jokes[loadingJoke], {60, 540, canvasWidth - 120, 52}, 30, 1, theme::gold);
        resources.DrawCenteredText(resources.LoadingStatus(), {0, 630, canvasWidth, 40}, 22, 1, theme::menuPlay);
    }

    void GameWindow::Draw() {
        const Rectangle destination = Destination();
        const auto dpi = WindowPixelScale();
        const Rectangle physical{destination.x * dpi.x, destination.y * dpi.y,
                                 destination.width * dpi.x, destination.height * dpi.y};
        if (physical.width <= 0 || physical.height <= 0) return;

        BeginDrawing();
        ClearBackground(BLACK);
        if (startupComplete) game.DrawFrame(resources, physical);
        else DrawLoading(physical);
        EndDrawing();
    }
}
