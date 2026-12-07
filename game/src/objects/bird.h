#pragma once

#include "engine/assets/animator.h"
#include "engine/assets/render_queue.h"

#include <variant>
#include <vector>

namespace rage {
    // Loop around a perch using the level clock, including the initial phase.
    struct PoleFlight {
        Vector2 perch;
        float rhythm;
        float phase;
    };

    // Patrol horizontally and swoop when the player is nearby.
    struct PatrolFlight {
        Vector2 position;
        float speed;
        float left;
        float right;
        float swoopDelay;
        bool facingRight = true;
    };

    // Follow authored waypoints with a little variation on each pass.
    struct PathFlight {
        std::vector<Vector2> points;
        int minSpeed = 170;
        int maxSpeed = 230;
        int wobble = 15;
    };

    // Shared flight, animation and attack cooldown for every level.
    // Collision sizes belong to the flight modes and never depend on the sprite sheet.
    class Bird {
    public:
        explicit Bird(PoleFlight flight);
        explicit Bird(PatrolFlight flight);
        explicit Bird(PathFlight flight);

        void Reset();
        void Wake(Vector2 center);
        void Update(float dt, float levelSeconds, Rectangle playerBounds);
        // Hits never interrupt flight; each bird rearms after one second.
        bool TryAttack(Rectangle playerBounds);
        bool OnContact(); // Response after shared collision detection.
        void SubmitSprites(RenderQueue &queue, const AssetManager &assets, float pixelsPerUnit) const;

        Rectangle Bounds() const { return bounds; }
        bool IsActive() const { return active; }
        Facing Direction() const { return facing; }
        const Animator &Animation() const { return animator; }

    private:
        void UpdatePole(float levelSeconds);
        void UpdatePatrol(float dt, Rectangle playerBounds);
        void UpdatePath(float dt);
        void AimAtPoint(int point);

        std::variant<PoleFlight, PatrolFlight, PathFlight> flight;
        Rectangle bounds{};
        Facing facing = Facing::Right;
        Animator animator;
        float swoopCooldown = 0;
        float swoopTimer = 0;
        float attackCooldown = 0;
        bool swooping = false;
        bool active = true;
        int nextPoint = 0;
        Vector2 pathTarget{};
        float pathSpeed = 0;
    };
}
