#pragma once
#include <array>
#include "levels/level.h"

namespace rage {
    // Asset IDs for Level 3's things, one organized list: level_3_sprites.cpp.
    std::vector<SpriteAssignment> Level3Sprites();

    class Level3 final : public Level {
    public:
        Level3();

    private:
        std::vector<Event> CreateEvents();
        void OnReset() override;
        void OnUpdate(float dt, const InputFrame &input) override;
        void DrawWorld(const Resources &resources) const override;
        void SetUpStandIns();
        float BookShake(const std::string &id) const;
        void UpdateBooks(float dt);
        void ResetBooks();
        void UpdateFallingObjects(float dt);
        void ResetFallingObjects();

        bool AnvilWarningShowing() const;
        bool AnyBookCounting() const;
        bool AnyBookFallen() const;
        bool StandingOnChair() const;

        Vector2 entityPosition = {};
        std::array<float, 3> bookTimers = {};
        float fallTimer = 0.0f;
        int fallIndex = 0;
        std::array<float, 3> fallAge = {-1.0f, -1.0f, -1.0f};
        int deaths = 0; 
    };
}
