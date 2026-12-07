#pragma once
#include <array>
#include "levels/level.h"

namespace rage {
    std::vector<SpriteAssignment> Level3Sprites();

    class Level3 final : public Level {
    public:
        Level3();

    private:
        std::vector<Event> CreateEvents();
        void OnReset() override;
        void OnUpdate(float dt, const InputFrame &input) override;
        void OnPlayerDeath() override;
        void OnRespawn() override;
        void OnDeathUpdate(float dt) override { UpdateAnvilFades(dt); }
        bool TrackIdle() const override { return !ending; }
        void DrawWorld(const Resources &resources) const override;
        void DrawWorldFront(const Resources &resources) const override;
        void SetUpStandIns();
        float BookShake(const std::string &id) const;
        void UpdateBooks(float dt);
        void ResetBooks();
        void UpdateFallingObjects(float dt);
        void ResetFallingObjects();
        void UpdateAnvilFades(float dt);

        bool AnvilWarningShowing() const;
        bool StandingOnChair() const;
        bool PlayerBetween(float left, float right) const;
        bool InParkour() const;
        bool InVent() const;
        bool AboveObject(float x) const;
        bool InLectureRoom() const;
        void UpdateDroppingAnvils(float dt);
        void ResetDroppingAnvils();
        void UpdateBirds(float dt);
        void ResetBirds();
        void AimBird(int i, int point);
        bool BirdOnScreen(int i) const;
        void SubmitSprites(RenderQueue &queue, const Resources &resources) const override;
        void SendEntityToDoor();
        void SendEntityToRoom();

        // Ending (level_3_ending.cpp): sit down, class is cancelled, fall asleep, credits.
        void StartEnding();
        void UpdateEnding(float dt, const InputFrame &input);
        void OnTrigger(GameObject &object) override;
        InputFrame PlayerControls(const InputFrame &input) const override;
        Rectangle CameraRegion() const override;
        bool ShowPlayer() const override;
        void DrawSleepingZs(const Resources &resources) const;
        void DrawOverlay(const Resources &resources) const override;


        Vector2 entityPosition = {};
        Vector2 entityTarget = {};
        std::array<float, 14> bookTimers = {};
        float fallTimer = 0.0f;
        int fallIndex = 0;
        std::unordered_map<std::string, float> anvilRestSeconds;
        int deaths = 0;
        float secondsSinceBookFell = 999.0f;
        float secondsSinceDeath = 999.0f;

        float idleTimer = 0.0f;
        Vector2 idleSpot = {0, 0};
        int dropNext = 0;
        std::array<bool, 4> dropTurned = {};
        std::array<float, 4> dropTargetX = {};
        bool anvilHasSwerved = false;
        int anvilDeaths = 0;

        std::array<bool, 3> birdFlying = {};
        std::array<Vector2, 3> birdPosition = {};
        std::array<int, 3> birdNextPoint = {};
        std::array<Vector2, 3> birdTarget = {};
        std::array<float, 3> birdSpeedNow = {};
        std::array<bool, 3> birdFacingRight = {true, true, true};
        bool birdHasPushed = false;
        bool birdKilledYou = false;
        float secondsSinceBirdPush = 999.0f;
        float quietSeconds = 0.0f;
        bool entityVisible = true;
        float entityAlpha = 1.0f;
        bool entityFading = false;
        bool seatOpen = false;
        bool ending = false;
        float endingTime = 0.0f;
        Vector2 panFrom = {};
        bool farewellSaid = false;
        float creditsTime = -1.0f;
        mutable bool sleepySpriteFound = false; // set while drawing, read by ShowPlayer
    };
}
