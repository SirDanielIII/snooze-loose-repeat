#include "ui/hud/hud_entrance.h"
#include "engine/graphics/layout.h"
#include <algorithm>
#include <cmath>

namespace rage {
    void HudEntrance::Reset(bool showEntrance)
    {
        age = showEntrance ? 0 : duration;
    }

    float HudEntrance::Update(float dt)
    {
        const float previous = age;
        age = std::min(duration, age + dt);
        return std::max(0.0f, dt - (age - previous));
    }

    float HudEntrance::Progress() const
    {
        const float t = std::clamp((age - holdSeconds) / travelSeconds, 0.0f, 1.0f);
        return t * t * (3 - 2 * t);
    }

    bool HudEntrance::Flashing() const
    {
        return age < 0.14f || (age >= 0.5f && age < 0.64f);
    }

    Rectangle HudEntrance::Bounds() const
    {
        const auto snap = [](float v) { return std::round(v / 2) * 2; };
        const float t = Progress();
        Rectangle b{0, 0, snap(std::lerp(440.0f, 248.0f, t)), snap(std::lerp(168.0f, 100.0f, t))};
        b.x = snap(std::lerp(canvasWidth / 2.0f, canvasWidth - 160.0f, t) - b.width / 2);
        b.y = snap(std::lerp(canvasHeight / 2.0f, 98.0f, t) - b.height / 2);
        return b;
    }
}
