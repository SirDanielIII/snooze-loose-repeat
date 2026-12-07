#pragma once

#include <filesystem>
#include "raylib.h"

namespace rage {
    class Resources;
    class Game;

    // Shared declarations for the window-free and rendering test runners.
    void TestConfigData();
    void TestUi();
    void TestSessionFlow();
    void TestLives();
    void TestDoorControls();
    void TestLevelAuthoring();
    void TestLevel0();
    void TestGameplayRegressions();
    void TestEventManager();
    void TestGameData();
    void TestAudioData();
    void TestObjects();
    void TestCollisions();
    void TestBirds();
    void TestPlayerMovement();
    void TestCrouchJumps();

    void TestAssetRendering();
    void TestAudioPlayback();
    void TestCollisionDebugRendering();
    void TestDeathParticleRendering();
    void TestLevel0ScareRendering();
    void TestLevel0KitchenRendering(Resources &resources, const std::filesystem::path &captures);
    void TestBirdRendering();
    void TestJumpParticleRendering();
    void TestSignRendering(Resources &resources, const std::filesystem::path &captures);
    void TestLivesRendering(Resources &resources, const std::filesystem::path &captures);
    void TestPresentation(Resources &resources);
    void TestWindowPresentation(Resources &resources, const Game &game, Rectangle destination);
#if defined(_WIN32) && defined(RAGE_DESKTOP_GLFW)
    void TestWindowResize(void *handle);
#endif
}
