#pragma once

#include "levels/level.h"
#include "ui/hud/hud_entrance.h"

namespace rage {
    std::vector<SpriteAssignment> Level0Sprites();

    class Level0 final : public Level {
    public:
        Level0();
        TutorialCheckpoint Checkpoint() const { return checkpoint; }
        void ResumeAt(TutorialCheckpoint point);
        std::string_view AmbientSound() const override;

    private:
        enum class Phase { Sleeping, Alarm, Briefing, Unsteady, Exploring };
        void RegisterEvents();
        void InstallStandIns();
        void OnReset() override;
        void OnUpdate(float dt, const InputFrame &input) override;
        void OnDeathUpdate(float dt) override { UpdateEnvironment(dt); }
        void OnTrigger(GameObject &object) override;
        void OnPlayerDeath() override;
        void OnRespawn() override { ResumeAt(checkpoint); }
        bool SimulatePlayer() const override { return phase == Phase::Exploring; }
        float CameraVerticalOffset() const override { return -65.0f; }
        Vector2 CameraFocus() const override;
        bool RecoveringStamina() const override { return checkpoint == TutorialCheckpoint::Bed; }
        bool ShowPlayer() const override;
        void DrawWorld(const Resources &resources) const override;
        void DrawHud(const Resources &resources) const override;
        void SetCheckpoint(TutorialCheckpoint point);
        void Fail(const char *source, const char *quip);
        void Tell(const char *text);
        void UpdateFire(float dt);
        void UpdateEnvironment(float dt);
        void DropFromAbove(const char *id, float x);
        void UpdateGarage(const InputFrame &input);

        static constexpr int wakePresses = 8;
        static constexpr float garageSeconds = 18;
        Phase phase = Phase::Sleeping;
        TutorialCheckpoint checkpoint = TutorialCheckpoint::Bed;
        TutorialCheckpoint restartAt = TutorialCheckpoint::Bed;
        DialogueMessageId briefing = 0;
        float phaseStart = 0;
        int presses = 0;
        bool hallEntered = false;
        bool hasKey = false;
        bool enteredVent = false;
        bool ventTrapDropped = false;
        HudEntrance wakePrompt;
        float garageDeadline = 0;
        float fireClock = 0;
        float breathClock = 0;
        float hallLightDropsAt = 0;
        float kitchenLightDropsAt = 0;
        float shelfSeconds = 0;
        const char *deathQuip = nullptr;
    };
}
