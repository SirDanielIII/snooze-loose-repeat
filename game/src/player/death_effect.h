#pragma once

#include "raylib.h"
#include <string_view>

namespace rage {
    class Resources;
    class Animator;
    enum class Facing;

    enum class DeathKind { Fall, Trip, Impact, Crush, Gas, Electric, Fire, Vanish };

    class DeathEffect {
    public:
        static DeathKind FromSource(std::string_view source);
        void Start(Rectangle body, DeathKind cause, Vector2 impulse, float dropDistance = 0);
        void Clear() { active = false; }
        void Update(float dt);
        bool Active() const { return active; }
        bool Finished() const { return active && age >= 2.0f; }
        float DropOffset() const;
        bool Slamming() const { return kind == DeathKind::Crush && age < slamSeconds; }
        void Draw(const Resources &resources, const Animator &animator, Facing facing, float spriteScale = 2.0f) const;

    private:
        Rectangle body{};
        DeathKind kind = DeathKind::Fall;
        Vector2 launch{};
        float slamDistance = 0;
        float slamSeconds = 0;
        float age = 0;
        bool active = false;
    };
}
