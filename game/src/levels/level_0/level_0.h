#pragma once

#include "levels/level.h"
#include "ui/hud/hud_entrance.h"
#include <array>
#include <optional>

namespace rage {
    std::vector<SpriteAssignment> Level0Sprites();

    class Level0 final : public Level {
    public:
        Level0();
        TutorialCheckpoint Checkpoint() const { return checkpoint; }
        std::string_view Notification() const {
            return ElapsedSeconds() < notificationUntil ? std::string_view(notification) : std::string_view{};
        }
        void ResumeAt(TutorialCheckpoint point);
        std::string_view AmbientSound() const override;
        std::string MusicTrack() const override;

    private:
        enum class Phase { Sleeping, Alarm, Recovering, Exploring, Jumpscare };
        void RegisterEvents();
        void InstallStandIns();
        bool DebugJumpToCheckpoint(int number) override;
        void OnReset() override;
        void OnUpdate(float dt, const InputFrame &input) override;
        void OnDeathUpdate(float dt) override;
        void OnTrigger(GameObject &object) override;
        void OnPlayerDeath() override;
        void OnRespawn() override { ResumeAt(checkpoint); }
        bool SimulatePlayer() const override { return phase == Phase::Exploring; }
        bool TrackIdle() const override { return phase != Phase::Jumpscare; }
        bool ShowPlayer() const override { return phase != Phase::Sleeping && phase != Phase::Alarm; }
        bool RecoveringStamina() const override { return phase == Phase::Recovering; }
        GameConfig PlayerTuning(const GameConfig &config) const override;
        InputFrame PlayerControls(const InputFrame &input) const override;
        Rectangle CameraRegion() const override;
        Vector2 CameraFocus() const override;
        void DrawWorld(const Resources &resources) const override;
        void DrawHud(const Resources &resources) const override;
        void DrawOverlay(const Resources &resources) const override;
        void SubmitSprites(RenderQueue &queue, const Resources &resources) const override;
        void SetCheckpoint(TutorialCheckpoint point);
        void UpdateRoomCheckpoints();
        void Fail(const char *source, const std::string &quip);
        void Tell(const std::string &text);
        void UpdateEnvironment(float dt);
        void UpdateFragileFurniture(float dt);
        bool MicrowaveInReach() const;
        void ExplodeMicrowave();
        void UpdateGarage(const InputFrame &input);
        enum class Door { None, SideExit, GarageTrap, TrapDoor };
        Door FocusedDoor() const;
        std::array<bool, 4> lockedDoorHints{};
        bool bedroomCrouchHint = false;
        void Notify(const char *text);
        void UpdateFireplace(float dt);
        void StartEntityScare();

        static constexpr int wakePresses = 8;
        static constexpr float cameraLift = 8;
        static constexpr float garageOpeningSeconds = 0.55f;
        static constexpr float entityScareSeconds = 0.65f;
        static constexpr float furnitureWarningSeconds = 0.65f;
        static constexpr float furnitureBreakSeconds = 1.4f;
        struct FragileFurniture {
            const char *id;
            float loadSeconds = 0;
            float drop = 0;
            float speed = 0;
            bool falling = false;
        };
        std::array<FragileFurniture, 8> fragileFurniture{{
            {"bath-shelf"}, {"vent-step"}, {"chair-front"}, {"kitchen-table"},
            {"kitchen-island"}, {"kitchen-cabinet"}, {"kitchen-counter"}, {"kitchen-sink"}
        }};
        PixelDebris furnitureDebris;
        float microwaveBlastAge = -1;
        bool showerHintUnlocked = false;
        static constexpr std::array fireballIds{"fireball-0", "fireball-1", "fireball-2", "fireball-3"};
        Phase phase = Phase::Sleeping;
        TutorialCheckpoint checkpoint = TutorialCheckpoint::Bed;
        TutorialCheckpoint restartAt = TutorialCheckpoint::Bed;
        int presses = 0;
        bool hasKey = false;
        bool garageUnlocked = false;
        bool exitQueued = false;
        bool stoodOnCar = false;
        bool lightDropped = false;
        bool ventTrapDropped = false;
        bool enteredVent = false;
        bool roofBroken = false;
        bool exitRoomRevealed = false;
        float exitRevealProgress = 0;
        HudEntrance wakePrompt;
        std::string notification;
        float notificationUntil = 0;
        float doorOpenedAt = 0;
        float phaseStart = 0;
        float entityUntil = 0;
        float fireClock = 0;
        float fireballCooldown = 0;
        float lastFireballAt = -1;
        int fireballInBurst = 0;
        int fireballVolley = 0;
        float hallLightDropsAt = 0;
        float kitchenLightDropsAt = 0;
        std::optional<std::string> deathQuip;
    };
}
