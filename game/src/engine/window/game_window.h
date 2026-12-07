#pragma once

#include "engine/config/config.h"
#include "engine/resources/resources.h"
#include "game.h"
#include <filesystem>

namespace rage {
    class RaylibContext {
    public:
        RaylibContext(const GameConfig &config, bool hidden);

        ~RaylibContext();

        RaylibContext(const RaylibContext &) = delete;

        RaylibContext &operator=(const RaylibContext &) = delete;
    };

    // Owns the window, settings, rendering resources and Game, in lifetime order.
    // Run/RunBrowser live in main.cpp; frame rendering and persistence live here.
    class GameWindow {
    public:
        GameWindow(ConfigStore config, std::filesystem::path resourceDirectory,
                   std::filesystem::path settingsPath, bool smokeTest);

        void Run();

        int RunSmokeTest(const std::filesystem::path &captureDirectory = {});
#if defined(PLATFORM_WEB)
        static void RunBrowser(std::unique_ptr<GameWindow> application);
#endif

    private:
        void Frame(float dt, const InputFrame &input);

        void Draw();
        void DrawLoading(Rectangle physical);

        void SavePreferences();
        void TestLifePersistence();

        void ApplyFullscreenPreference();

        Rectangle Destination() const; // Screen coordinates; aspect-fit at every window size.
        Vector2 MouseOnCanvas() const;

        ConfigStore config;
        std::filesystem::path settingsPath;
        bool smokeTest;
        // Declaration order is ownership order: game -> resources -> contexts on destruction.
        RaylibContext context;
        Resources resources;
        Game game;
        bool startupComplete = false;
        bool loadingFrameDrawn = false;
        double loadingStartedAt = -1;
        double nextLoadingJokeAt = 0;
        int loadingJoke = -1;
        bool preferencesPending = false;
        bool gameSavePending = false;
        bool restoreMaximized = false;
        bool fullscreenApplied = false;
        Vector2 windowedPosition{};
        Vector2 windowedSize{};
    };

    int RunSelfTests();
}
