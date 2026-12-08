#pragma once

#include "levels/level.h"
#include "levels/level_1/fake_timer.h"
#include "objects/bird.h"

#include <array>
#include <cstdint>
#include <vector>

namespace rage {
    // Asset IDs for Level 1's things, one organized list: level_1_sprites.cpp.
    std::vector<SpriteAssignment> Level1Sprites();

    class Level1 final : public Level {
    public:
        Level1();
        std::vector<SceneSound> SceneSounds() const override;

    private:
        struct Vehicle {
            Rectangle bounds;
            float speed;
            Color color;
        };

        struct FallingStar {
            float x;
            float triggerX;
            float y = 0;
            float warningSeconds = 0;
            bool warned = false;
            bool falling = false;
            bool finished = false;
        };

        struct FlyingPig {
            Rectangle bounds;
            int route;
            float waveAmplitude;
            float waveRate;
            float wavePhase;
            float speed = 165;
            float steerSeconds = 0;
            float fartSeconds = 0;
            std::uint64_t id = 0;
        };

        struct GasPuff {
            Vector2 center;
            float age = 0;
            std::uint64_t id = 0;
        };

        bool DebugJumpToCheckpoint(int number) override;
        void OnReset() override;
        void OnRespawn() override;
        void SayCheckpointHint();
        void OnPlayerDeath() override;
        void OnDeathUpdate(float dt) override { UpdateScript(dt, {}); SyncObjects(); }
        void OnUpdate(float dt, const InputFrame& input) override;
        void OnTrigger(GameObject& object) override;
        void UpdateScript(float dt, const InputFrame& input);
        bool SimulatePlayer() const override { return (crashView == CrashView::None || crashView == CrashView::Approaching) && !sliding; }
        bool TrackIdle() const override { return crashView == CrashView::None && !sliding; }
        InputFrame PlayerControls(const InputFrame& input) const override;
        Rectangle CameraRegion() const override;
        void StartCrashView();
        void BeginCrashPan();
        void UpdateCrashView(float dt);
        void StartRainbowSlide();
        // Every visible thing is an object (see WithArtObjects in level_1.cpp). SyncObjects
        // keeps the moving ones on the hitboxes this script moves and shows each only while
        // it is on screen; it runs after every update and reset. SetUpStandIns gives each
        // its original drawing, used until its sprite exists in Game Data.
        void SyncObjects();
        bool InCameraView(Rectangle bounds, float margin = 0) const;
        void SetUpStandIns();
        bool LightGreen(int x) const;
        Vector2 CrashImpact() const;
        // Where a scrap car or a wreck roof car is during the pile-up; `progress` gets 0-1.
        Rectangle ScrapBody(std::size_t piece, float* progress = nullptr) const;
        Rectangle WreckBody(std::size_t roof, float* progress = nullptr) const;
        // Only text: every drawing is an object now, so words stay on top of sprites.
        void DrawWorldFront(const Resources& resources) const override;
        void DrawWorldOverlay(const Resources& resources) const override;
        void SubmitSprites(RenderQueue& queue, const Resources& resources) const override;
        void DrawHud(const Resources& resources) const override;
        std::vector<Event> CreateEvents();
        void Hit(Vector2 impulse = {});
        void ResetTraffic();
        void UpdateSpeederSound();
        void UpdateChicken(float dt);
        void CheckHazards();
        void ResetStars();
        void UpdatePigs(float dt);
        void UpdateCampus();

        std::array<Vehicle, 5> traffic = {}; // The last car waits in the tunnel between speeding runs.
        float speederDelay = 0.0f;
        bool speederSoundPlayed = false;
        std::vector<FlyingPig> pigs;
        std::vector<GasPuff> gasPuffs;
        std::array<Bird, 3> birds;
        std::uint64_t nextHazardId = 1;
        float pigSpawnSeconds = 0;
        // Keep attribution through the entire fall, including a spring bounce.
        enum class PoleFall { None, Bird, BirdSpring };
        PoleFall poleFall = PoleFall::None;
        bool crashImpact = false;
        std::array<FallingStar, 9> stars = {};
        FakeTimer timer;

        Vector2 checkpoint = {};
        float collisionCooldown = 0.0f;
        float roadSpringEndsAt = 0.0f;
        float pileupSeconds = 0.0f;
        float crashSoundSeconds = -1.0f; // Starts as the lead car emerges; impact is 2.25 seconds later.
        float slideProgress = 0.0f;
        float chickenX = 0.0f;
        float chickenAnimationStartedAt = -1.0f;
        float furthestRoadX = 0.0f;
        Rectangle chickenRam = {};
        bool chickenRamming = false;
        bool chickenAttackUsed = false;
        bool campusChickenAttack = false;
        bool campusChickenPushed = false;
        bool diedToChicken = false;
        float campusEdgeSeconds = 0.0f;
        bool roadCheckpointReached = false;
        bool replayingCrash = false;
        bool skyCheckpointReached = false;
        bool pileupStarted = false;
        bool pileupSettled = false;
        bool sliding = false;
        bool slideFinished = false;
        bool catchingRainbow = false;
        enum class CrashView { None, Approaching, PanToChicken, Watching, ChickenFlyingAway, PanToPlayer };
        CrashView crashView = CrashView::None;
        float crashViewSeconds = 0;
        Vector2 crashCameraFrom{};
        Vector2 crashCameraPosition{};
        Vector2 crashCameraHome{};
        Vector2 crashPlayerPosition{};
    };
}
