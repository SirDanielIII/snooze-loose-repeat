#pragma once

#include "raylib.h"

namespace rage {
    // Shared centre-screen introduction followed by a slide into the HUD.
    class HudEntrance {
    public:
        void Reset(bool showEntrance = true);
        float Update(float dt);
        float Progress() const;
        bool Holding() const { return age < holdSeconds; }
        bool Docked() const { return age >= duration; }
        bool Flashing() const;
        Rectangle Bounds() const;

    private:
        static constexpr float holdSeconds = 1.2f;
        static constexpr float travelSeconds = 0.65f;
        static constexpr float duration = holdSeconds + travelSeconds;
        float age = 0;
    };
}
