// Shared test entry points. Feature checks live in the corresponding test suites.
#include "engine/window/game_window.h"
#include "test_suites.h"
#include "test_support.h"
#if defined(RAGE_DESKTOP_GLFW)
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#endif

namespace rage {
int RunSelfTests() {
    SetTraceLogLevel(LOG_ERROR);
    test::SuiteRunner runner;
    struct Suite { const char *name; void (*run)(); };
    const Suite suites[] = {
        {"config", TestConfigData}, {"UI", TestUi}, {"session", TestSessionFlow},
        {"lives", TestLives}, {"doors", TestDoorControls}, {"player", TestPlayerMovement},
        {"crouch jumps", TestCrouchJumps}, {"levels", TestLevelAuthoring},
        {"gameplay regressions", TestGameplayRegressions},
        {"events", TestEventManager}, {"assets", TestGameData}, {"audio", TestAudioData},
        {"objects", TestObjects}, {"collisions", TestCollisions}, {"birds", TestBirds}
    };
    for (const auto &suite : suites) runner.Run(suite.name, suite.run);
    return runner.Finish("Self-tests");
}

int GameWindow::RunSmokeTest(const std::filesystem::path &captureDirectory) {
    SetTraceLogLevel(LOG_ERROR);
    test::SuiteRunner runner;
    const auto render = [&](const char *name, auto &&check) {
        runner.Run(name, [&] {
            resources.BeginFrame();
            resources.SetViewport({0, 0, canvasWidth, canvasHeight});
            check();
        });
    };
    render("presentation", [&] { TestPresentation(resources); });
    render("asset rendering", TestAssetRendering);
    render("collision debug rendering", TestCollisionDebugRendering);
    render("death rendering", TestDeathParticleRendering);
    render("Entity rendering", TestLevel0ScareRendering);
    render("kitchen rendering", [&] { TestLevel0KitchenRendering(resources, captureDirectory); });
    render("bird rendering", TestBirdRendering);
    render("jump particles", TestJumpParticleRendering);
    render("lives rendering", [&] { TestLivesRendering(resources, captureDirectory); });
    render("sign rendering", [&] { TestSignRendering(resources, captureDirectory); });
    runner.Run("audio playback", TestAudioPlayback);
    render("all levels", [&] {
        GameConfig config;
        config.showFps = false;
        const test::TestRenderTarget target;
        for (const auto &definition : LevelCatalog()) {
            auto level = CreateLevel(definition.id, config);
            for (int i = 0; i < 12; ++i) level->Update(1.0f / 60, {}, config);
            BeginTextureMode(target.target);
            ClearBackground(BLACK);
            level->DrawScene(resources, config);
            level->DrawUi(resources, config);
            EndTextureMode();
            Image image = LoadImageFromTexture(target.target.texture);
            ImageFlipVertical(&image);
            test::SaveCapture(image, captureDirectory, "level_" + std::to_string(static_cast<int>(definition.id)));
            UnloadImage(image);
        }
    });
    runner.Run("native window", [&] {
        Draw();
        Draw();
        TestWindowPresentation(resources, game, Destination());
#if defined(_WIN32) && defined(RAGE_DESKTOP_GLFW)
        TestWindowResize(GetWindowHandle());
#endif
    });
#if defined(RAGE_DESKTOP_GLFW)
    runner.Run("borderless fullscreen", [&] {
        const bool previous = config.values.fullscreen;
        config.values.fullscreen = true;
        ApplyFullscreenPreference();
        PollInputEvents();
        const bool desktopWindow = glfwGetWindowMonitor(glfwGetCurrentContext()) == nullptr;
        const bool borderless = IsWindowState(FLAG_WINDOW_UNDECORATED);
        const bool exclusive = IsWindowFullscreen();
        config.values.fullscreen = false;
        ApplyFullscreenPreference();
        PollInputEvents();
        const bool restored = !IsWindowState(FLAG_WINDOW_UNDECORATED);
        config.values.fullscreen = previous;
        ApplyFullscreenPreference();
        test::Check(desktopWindow && borderless && !exclusive && restored,
                    "Fullscreen did not stay a switchable desktop window or restore its border");
    });
#endif
    // Last: this integration case temporarily writes only to its own test directory.
    runner.Run("save persistence", [&] { TestLifePersistence(); });
    return runner.Finish("Smoke tests");
}
}
