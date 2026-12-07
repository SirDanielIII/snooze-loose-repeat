#pragma once

namespace rage {
    // Shared declarations for the window-free and integration test runners.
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

    void TestAssetLoading();
    void TestAudioPlayback();
}
