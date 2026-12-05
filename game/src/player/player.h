#pragma once

#include "engine/config/config.h"
#include "engine/collision/collision_system.h"
#include "engine/input/input.h"
#include "raylib.h"
#include <optional>
#include <span>

namespace rage {
    enum class PlayerState { Idle, Walking, Sliding, Airborne, Dead };
    class Player {
    public:
        void Reset(Vector2 spawn);
        void Reset(Vector2 spawn, const GameConfig &config);
        void Bounce(Vector2 launchVelocity);
        // Consumed by the level to emit a burst at the actual takeoff point.
        std::optional<Vector2> TakeCrouchJump();

        void Update(float dt, const InputFrame &input, const GameConfig &config,
                    std::span<const Rectangle> platforms, Rectangle world,
                    std::span<const Rectangle> oneWayPlatforms = {});

        void Update(float dt, const InputFrame &input, const GameConfig &config, CollisionSystem &collisions);
        const CollisionResult &LastCollision() const { return lastCollision; }
        const std::string &LastDamageSource() const { return lastDamageSource; }
        void RecordDamageSource(std::string id) { lastDamageSource = std::move(id); }

        Rectangle Bounds() const { return {position.x + collisionOffset.x, position.y + collisionOffset.y, standingSize.x, bodyHeight}; }
        Rectangle StandingBounds() const {
            return {position.x + collisionOffset.x, position.y + collisionOffset.y + bodyHeight - standingSize.y, standingSize.x, standingSize.y};
        }
        Rectangle VisualBounds() const { return {position.x, position.y, standingSize.x, bodyHeight}; }
        Rectangle VisualStandingBounds() const {
            return {position.x, position.y + bodyHeight - standingSize.y, standingSize.x, standingSize.y};
        }
        Vector2 Position() const { return position; }
        void SetPosition(Vector2 value) { position = value; }
        Vector2 Velocity() const { return velocity; }
        bool Grounded() const { return grounded; }
        bool Climbing() const { return climbing; }
        bool Crouching() const { return crouching; }
        // Kept through landing so camera follow can settle using the same jump mode.
        bool LastJumpWasCrouched() const { return lastJumpWasCrouched; }
        bool Exhausted() const { return exhausted; }
        bool LowStamina(const GameConfig &config) const { return StaminaPercent() < config.lowStaminaThreshold; }
        float StaminaPercent() const { return StaminaPercent(staminaCapacity); }
        float StaminaPercent(float maxStamina) const { return maxStamina > 0.0f ? stamina / maxStamina : 0.0f; }
        void TakeDamage(int amount);
        void ApplyKnockback(Vector2 force);
        void Kill();
        void EmptyStamina() { stamina = 0; exhausted = true; }
        void SetStaminaPercent(float fraction);
        int GetHealth() const { return health; }
        int GetMaxHealth() const { return maxHealth; }
        bool IsDead() const { return health <= 0; }
        PlayerState State() const;

    private:
        Vector2 collisionOffset{};
        CollisionResult lastCollision;
        std::string lastDamageSource;
        Vector2 position = {};
        Vector2 velocity = {};
        bool grounded = false;
        bool climbing = false;
        bool crouching = false;
        bool lastJumpWasCrouched = false;
        bool exhausted = false;
        Vector2 standingSize = {GameConfig{}.standingWidth, GameConfig{}.standingHeight};
        float bodyHeight = GameConfig{}.standingHeight;
        float climbLockSeconds = 0.0f;
        float bounceClimbLock = GameConfig{}.bounceClimbLock;
        float staminaCapacity = GameConfig{}.maxStamina;
        float stamina = GameConfig{}.maxStamina;
        int maxHealth = 1;
        int health = 1;
        float moveInput = 0.0f;
        std::optional<Vector2> crouchJumpOrigin;
    };
}
