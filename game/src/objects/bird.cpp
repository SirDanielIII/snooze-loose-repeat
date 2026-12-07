#include "objects/bird.h"

#include "engine/graphics/placeholder_art.h"
#include "engine/collision/collision_system.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace rage {
    Bird::Bird(PoleFlight flight) : flight(flight) { Reset(); }
    Bird::Bird(PatrolFlight flight) : flight(flight) { Reset(); }
    Bird::Bird(PathFlight flight) : flight(std::move(flight)) { Reset(); }

    void Bird::Reset() {
        swoopTimer = 0;
        attackCooldown = 0;
        swooping = false;
        active = true;
        animator = {};
        animator.SetState("fly");
        if (const auto *patrol = std::get_if<PatrolFlight>(&flight)) {
            bounds = {patrol->position.x, patrol->position.y, 38, 22};
            facing = patrol->facingRight ? Facing::Right : Facing::Left;
            swoopCooldown = patrol->swoopDelay;
        } else if (const auto *path = std::get_if<PathFlight>(&flight)) {
            active = false;
            const Vector2 center = path->points.empty() ? Vector2{} : path->points.front();
            bounds = {center.x - 19, center.y - 11, 38, 22};
            facing = Facing::Right;
            swoopCooldown = 0;
            nextPoint = 0;
            pathTarget = center;
            pathSpeed = 0;
        } else {
            swoopCooldown = 0;
            UpdatePole(0);
        }
    }

    void Bird::Wake(Vector2 center) {
        const auto *path = std::get_if<PathFlight>(&flight);
        if (!path || path->points.empty() || active) return;
        active = true;
        bounds.x = center.x - bounds.width / 2;
        bounds.y = center.y - bounds.height / 2;
        AimAtPoint(0);
    }

    void Bird::Update(float dt, float levelSeconds, Rectangle playerBounds) {
        if (!active || !std::isfinite(dt) || dt < 0 || !std::isfinite(levelSeconds)) return;
        attackCooldown = std::max(0.0f, attackCooldown - dt);
        if (std::holds_alternative<PoleFlight>(flight)) {
            UpdatePole(levelSeconds);
        } else if (std::holds_alternative<PathFlight>(flight)) {
            if (dt > 0) UpdatePath(dt);
        } else if (dt > 0) {
            UpdatePatrol(dt, playerBounds);
        }
        animator.SetState(swooping ? "swoop" : "fly");
        animator.Update(dt);
    }

    void Bird::UpdatePole(float levelSeconds) {
        const auto &pole = std::get<PoleFlight>(flight);
        const float phase = levelSeconds * pole.rhythm + pole.phase;
        bounds = {pole.perch.x + 84 * std::sin(phase),
                  pole.perch.y - 50 * std::abs(std::sin(phase * 2)), 38, 27};
        facing = std::cos(phase) >= 0 ? Facing::Right : Facing::Left;
    }

    void Bird::UpdatePatrol(float dt, Rectangle playerBounds) {
        const auto &patrol = std::get<PatrolFlight>(flight);
        swoopCooldown -= dt;
        bounds.x += (facing == Facing::Right ? 1.0f : -1.0f) * patrol.speed * dt;
        if (bounds.x >= patrol.right) {
            bounds.x = patrol.right;
            facing = Facing::Left;
        } else if (bounds.x <= patrol.left) {
            bounds.x = patrol.left;
            facing = Facing::Right;
        }

        const float distanceX = std::abs((playerBounds.x + playerBounds.width / 2.0f)
                                       - (bounds.x + bounds.width / 2.0f));
        const float distanceY = std::abs((playerBounds.y + playerBounds.height / 2.0f)
                                       - (bounds.y + bounds.height / 2.0f));
        if (!swooping && swoopCooldown <= 0 && distanceX < 260 && distanceY < 220) {
            swooping = true;
            swoopTimer = 0;
            swoopCooldown = 3.5f;
        }
        if (swooping) {
            swoopTimer += dt;
            const float progress = std::clamp(swoopTimer / 0.8f, 0.0f, 1.0f);
            bounds.y = patrol.position.y + std::sin(progress * PI) * 100;
            if (progress >= 1) {
                swooping = false;
                bounds.y = patrol.position.y;
            }
        }
    }

    void Bird::AimAtPoint(int point) {
        const auto &path = std::get<PathFlight>(flight);
        nextPoint = point;
        pathTarget = {path.points[point].x + GetRandomValue(-path.wobble, path.wobble),
                      path.points[point].y + GetRandomValue(-path.wobble, path.wobble)};
        pathSpeed = static_cast<float>(GetRandomValue(path.minSpeed, path.maxSpeed));
    }

    void Bird::UpdatePath(float dt) {
        const float centerX = bounds.x + bounds.width / 2;
        const float centerY = bounds.y + bounds.height / 2;
        const float dx = pathTarget.x - centerX;
        const float dy = pathTarget.y - centerY;
        const float distance = std::hypot(dx, dy);
        const float step = pathSpeed * dt;
        if (dx != 0) facing = dx > 0 ? Facing::Right : Facing::Left;
        if (distance <= step) {
            bounds.x = pathTarget.x - bounds.width / 2;
            bounds.y = pathTarget.y - bounds.height / 2;
            const auto &path = std::get<PathFlight>(flight);
            AimAtPoint((nextPoint + 1) % static_cast<int>(path.points.size()));
        } else {
            bounds.x += dx / distance * step;
            bounds.y += dy / distance * step;
        }
    }

    bool Bird::TryAttack(Rectangle playerBounds) {
        return CollisionSystem::Overlaps(bounds, playerBounds) && OnContact();
    }

    bool Bird::OnContact() {
        if (!active || attackCooldown > 0) return false;
        attackCooldown = 1;
        // Keep following the current flight; a hit must not teleport the bird home.
        return true;
    }

    void Bird::SubmitSprites(RenderQueue &queue, const AssetManager &assets, float pixelsPerUnit) const {
        if (!active) return;
        const float seconds = static_cast<float>(animator.Seconds());
        const bool facingRight = facing == Facing::Right;
        const auto placeholder = [seconds, facingRight](Rectangle target, bool) {
            art::Bird(target, facingRight, seconds);
        };
        const AnimationData *animation = assets.Find("bird", animator.State());
        if (!animation) animation = assets.Find("bird", "fly");
        if (!animation) animation = assets.Find("bird", "");
        if (!animation) {
            Rectangle target = bounds;
            target.x = std::round(target.x * pixelsPerUnit) / pixelsPerUnit;
            target.y = std::round(target.y * pixelsPerUnit) / pixelsPerUnit;
            queue.Submit(Layer::Middle, [target, placeholder] { placeholder(target, false); });
            return;
        }
        float pivotX = 0;
        float pivotY = 0;
        PivotOffset(animation->pivot, bounds.width, bounds.height, pivotX, pivotY);
        const Vector2 pivot{std::round((bounds.x + pivotX) * pixelsPerUnit) / pixelsPerUnit,
                            std::round((bounds.y + pivotY) * pixelsPerUnit) / pixelsPerUnit};
        queue.Submit(assets, *animation, animator.Frame(*animation), pivot, facing, placeholder);
    }
}
