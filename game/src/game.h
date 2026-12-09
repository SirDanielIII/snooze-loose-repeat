#pragma once

#include "engine/config/config.h"
#include "levels/level.h"
#include "ui/menu/menu.h"
#include <memory>
#include <string>
#include <vector>

namespace rage {
    enum class ScreenId { MainMenu, LevelSelect, Settings, Playing, Paused, ModeSelect, GameOver, Jumpscare };

    // The level handler, implemented in main.cpp. Owns navigation and the active level.
    // Can also run without a window so navigation and gameplay can be tested.
    class Game {
    public:
        explicit Game(GameConfig &config);

        bool Update(float dt, const InputFrame &input); // true for discrete menu click feedback
        // Draw directly to the active framebuffer, using a physical-pixel destination.
        void DrawFrame(Resources &resources, Rectangle physical) const;
        bool HasVisibleWorld() const;
        void DrawScene(const Resources &resources) const;
        void DrawUi(const Resources &resources) const;

        ScreenId Screen() const { return screen; }
        const Level *ActiveLevel() const { return activeLevel.get(); }
        const Menu &Navigation() const { return confirmOpen ? confirmationMenu : menu; }
        bool WantsQuit() const { return quit; }
        // True while a reset or leave-run confirmation is open.
        bool ConfirmOpen() const { return confirmOpen; }

        bool TakeSettingsDirty();
        void SetFullscreenPreference(bool enabled);

        // Menu and gameplay cues since the last call, including outgoing level cues.
        std::vector<SoundRequest> TakeSoundRequests();
        // Music for the current screen: main menu, level selector, pause, or active level.
        // Settings retain the track of the screen they were opened from.
        std::string MusicTrack() const;
        // True while a level is loaded but not being played (paused, or Settings from pause).
        bool IsLevelPaused() const { return activeLevel && (screen == ScreenId::Paused || screen == ScreenId::Settings); }

        // Separate from preferences: life losses must reach disk even during a mouse drag.
        bool TakeSaveDirty();

    private:
        void Enter(ScreenId next);
        void CollectLevelSounds();

        void Apply(Action action);

        void SaveTutorialCheckpoint();
        void BuildMenu(bool preserveFocus = false);

        void OpenConfirm(ConfirmKind kind);
        void CloseConfirm();

        GameConfig &config;
        ScreenId screen = ScreenId::MainMenu;
        ScreenId settingsReturn = ScreenId::MainMenu;
        bool debugSettingsOpen = false;
        std::unique_ptr<Level> activeLevel;
        Menu menu;
        Menu confirmationMenu;
        std::vector<SoundRequest> soundRequests;
        bool quit = false;
        bool settingsDirty = false;
        bool saveDirty = false;
        float gameOverTime = 0;
        int pendingLevel = 0;
        ScreenId modeReturn = ScreenId::MainMenu;
        // Confirmation keeps the current screen and run alive until accepted.
        bool confirmOpen = false;
        ConfirmKind confirmKind = ConfirmKind::NewGame;
    };
}
