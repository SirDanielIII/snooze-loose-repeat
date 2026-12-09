#pragma once

#include "engine/config/config.h"
#include "engine/collision/collision_system.h"
#include "engine/input/input.h"
#include "raylib.h"
#include <optional>
#include <span>

namespace rage {
    enum class PlayerState { Idle, Walking, Sliding, Airborne, Dead };
    enum class JumpKind { Normal, Super };
    class Player {
    public:
        void Reset(Vector2 spawn);
        void Reset(Vector2 spawn, const GameConfig &config);
        // Keep the standing spawn's feet fixed when a checkpoint is inside a low passage.
        void ResetCrouched(Vector2 standingSpawn, float height);
        // Optional launch protection: ignore movement and jumps while the spring throws the player.
        void Bounce(Vector2 launchVelocity, float controlLockSeconds = 0.0f);
        // Consumed by the level to emit a burst at the actual takeoff point.
        std::optional<Vector2> TakeCrouchJump();
        // One cue for an actual takeoff; bounces and failed jump attempts emit none.
        std::optional<JumpKind> TakeJump();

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
        void Stop() { velocity = {}; moveInput = 0; climbing = false; knockbackSeconds = 0; bounceControlSeconds = 0; }
        void StopHorizontal() { velocity.x = 0; moveInput = 0; }
        Vector2 Velocity() const { return velocity; }
        bool Grounded() const { return grounded; }
        bool Climbing() const { return climbing; }
        bool Crouching() const { return crouching; }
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
        bool exhausted = false;
        Vector2 standingSize = {GameConfig{}.standingWidth, GameConfig{}.standingHeight};
        float bodyHeight = GameConfig{}.standingHeight;
        float climbLockSeconds = 0.0f;
        float knockbackSeconds = 0.0f;
        float bounceControlSeconds = 0.0f;
        float bounceClimbLock = GameConfig{}.bounceClimbLock;
        float staminaCapacity = GameConfig{}.maxStamina;
        float stamina = GameConfig{}.maxStamina;
        static constexpr int maxHealth = 1; // Every damaging hit is fatal.
        int health = 1;
        float moveInput = 0.0f;
        std::optional<Vector2> crouchJumpOrigin;
        std::optional<JumpKind> jumpKind;
    };
}
