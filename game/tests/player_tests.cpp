#include "test_support.h"

#include <iostream>

namespace rage {
namespace {
using test::Check;
using test::Near;

constexpr float tick = 1.0f / 120.0f;
constexpr Rectangle world = {0, -2000, 20000, 2700};
const std::vector<Rectangle> floor = {{0, 650, 20000, 50}};

void Advance(Player &player, const GameConfig &config, int frames, InputFrame input = {}) {
    for (int i = 0; i < frames; ++i) player.Update(tick, input, config, floor, world);
}

void TestSlidingAndCrouch() {
    GameConfig config;
    Player moving;
    moving.Reset({100, 606}, config);
    Advance(moving, config, 60, {.move = 1});
    Player coasting = moving;
    Player braking = moving;
    Advance(coasting, config, 12);
    Advance(braking, config, 12, {.move = -1});
    Check(coasting.Velocity().x > 0 && coasting.Position().x > moving.Position().x,
          "Releasing movement no longer preserves the slide");
    Check(braking.Velocity().x < coasting.Velocity().x, "Counter-strafing did not brake faster than coasting");
    Advance(braking, config, 12, {.move = -1});
    Check(braking.Velocity().x < 0, "Counter-strafing did not reverse direction");

    const float feet = moving.Bounds().y + moving.Bounds().height;
    moving.Update(tick, {.move = 1, .duck = true}, config, floor, world);
    Check(moving.Crouching() && moving.Grounded() && Near(moving.Bounds().height, config.standingHeight / 2)
          && Near(moving.Bounds().width, config.standingWidth)
          && Near(moving.Bounds().y + moving.Bounds().height, feet), "Crouch did not halve the feet-anchored hitbox");
    Check(moving.Velocity().x > 0 && moving.Velocity().x <= config.moveSpeed * config.crouchSpeedMultiplier,
          "Crouch did not limit existing horizontal momentum");

    Player crouched;
    crouched.Reset({100, 606}, config);
    Advance(crouched, config, 120, {.duck = true});
    Check(Near(crouched.StaminaPercent() * config.maxStamina, config.maxStamina - config.crouchStaminaDrain),
          "Stationary crouch did not slowly drain stamina");
    const float before = crouched.StaminaPercent() * config.maxStamina;
    Advance(crouched, config, 120, {.move = 1, .duck = true});
    Check(Near(crouched.Velocity().x, config.moveSpeed * config.crouchSpeedMultiplier)
          && Near(crouched.StaminaPercent() * config.maxStamina,
                  before - config.crouchStaminaDrain),
          "Crouch movement speed or stamina drain is wrong");

    const std::vector<Rectangle> tunnel = {floor[0], {80, 600, 80, 26}};
    crouched.Reset({100, 606}, config);
    crouched.Update(tick, {.duck = true}, config, tunnel, world);
    crouched.Update(tick, {}, config, tunnel, world);
    Check(crouched.Crouching() && crouched.Bounds().y >= 626, "Standing up clipped into a ceiling");
    for (int i = 0; i < 240; ++i) crouched.Update(tick, {.move = 1}, config, tunnel, world);
    Check(!crouched.Crouching() && Near(crouched.Bounds().height, config.standingHeight)
          && crouched.Grounded(), "Player did not stand after leaving the low ceiling");
}

void TestJumpCostsAndRepetition() {
    GameConfig config;
    Player regular;
    regular.Reset({100, 606}, config);
    regular.Update(tick, {.jump = true}, config, floor, world);
    Check(Near(regular.StaminaPercent() * config.maxStamina, config.maxStamina - config.jumpStaminaCost),
          "Jump did not charge its cost at takeoff");
    const float afterJump = regular.StaminaPercent();
    Advance(regular, config, 12);
    Check(Near(regular.StaminaPercent(), afterJump, 0.001f), "Airborne time charged an additional jump cost");

    Player boosted;
    boosted.Reset({100, 606}, config);
    boosted.Update(tick, {.duck = true}, config, floor, world);
    const float before = boosted.StaminaPercent() * config.maxStamina;
    boosted.Update(tick, {.jump = true}, config, floor, world); // Release crouch and jump together.
    Check(Near(boosted.Velocity().y, -config.jumpSpeed * config.crouchJumpMultiplier + config.gravity * tick)
          && Near(boosted.StaminaPercent() * config.maxStamina, before - config.crouchJumpStaminaCost),
          "Leaving crouch did not boost jump speed and pay the larger cost");

    config.staminaRegen = 0;
    Player hopping;
    hopping.Reset({100, 606}, config);
    Advance(hopping, config, 1200, {.jump = true});
    Check(hopping.Grounded() && hopping.StaminaPercent() * config.maxStamina < config.jumpStaminaCost
          && hopping.StaminaPercent() * config.maxStamina > 0,
          "Held jump did not repeat until the next jump was unaffordable");
    const float leftover = hopping.StaminaPercent();
    Advance(hopping, config, 120, {.jump = true});
    Check(hopping.Grounded() && hopping.StaminaPercent() == leftover, "Unaffordable jumps spent stamina");

    Player cloudHopping;
    cloudHopping.Reset({100, 606}, config);
    const std::vector<Rectangle> clouds = {{0, 650, 20000, 20}};
    for (int i = 0; i < 240; ++i) cloudHopping.Update(tick, {.jump = true}, config, {}, world, clouds);
    Check(cloudHopping.StaminaPercent() * config.maxStamina <= config.maxStamina - 3 * config.jumpStaminaCost,
          "Held jump did not repeat on one-way platforms");
}

void TestLowStaminaSpeed() {
    GameConfig config;
    config.maxStamina = 200;
    config.staminaRegen = 0;
    config.crouchStaminaDrain = 0;
    const auto atStamina = [&](float remaining) {
        GameConfig spending = config;
        spending.jumpStaminaCost = config.maxStamina - remaining;
        Player player;
        player.Reset({1000, 606}, spending);
        player.Update(tick, {.jump = true}, spending, floor, world);
        Advance(player, spending, 120);
        Check(player.Grounded() && !player.Exhausted(), "Low-stamina fixture must never hit zero");
        return player;
    };

    // Exercise both sides and the exact boundary, with a custom capacity and threshold too.
    for (const float threshold: {0.3f, 0.45f}) {
        config.lowStaminaThreshold = threshold;
        for (const float offset: {-0.01f, 0.0f, 0.01f}) {
            const Player initial = atStamina(config.maxStamina * (threshold + offset));
            Check(initial.LowStamina(config) == (offset < 0), "Low stamina did not match the red threshold");
            for (const bool crouch: {false, true}) {
                for (const float direction: {-1.0f, 1.0f}) {
                    Player player = initial;
                    Advance(player, config, 60, {.move = direction, .duck = crouch});
                    const float expected = direction * config.moveSpeed
                        * (crouch ? config.crouchSpeedMultiplier : 1.0f)
                        * (offset < 0 ? config.exhaustedSpeedMultiplier : 1.0f);
                    Check(Near(player.Velocity().x, expected),
                          "Walking/crouch speed did not follow the red threshold before reaching zero");
                }
            }
        }
    }

    config.lowStaminaThreshold = 0.3f;
    Player recovering = atStamina(40); // 20%: above exhaustion recovery, still red.
    config.staminaRegen = 20;
    Advance(recovering, config, 60, {.move = 1});
    Check(recovering.LowStamina(config) && !recovering.Exhausted()
          && recovering.StaminaPercent() > 0.2f
          && Near(recovering.Velocity().x, config.moveSpeed * config.exhaustedSpeedMultiplier),
          "Walking recovery cleared the slowdown while stamina was still red");
    Advance(recovering, config, 120, {.move = 1});
    Check(!recovering.LowStamina(config) && Near(recovering.Velocity().x, config.moveSpeed),
          "Walking did not regain normal speed after recovering past the red threshold");

    config.staminaRegen = 0;
    Player jumping;
    jumping.Reset({100, 606}, config);
    Advance(jumping, config, 60, {.move = 1});
    config.jumpStaminaCost = 150;
    jumping.Update(tick, {.move = 1, .jump = true}, config, floor, world);
    Check(jumping.LowStamina(config) && !jumping.Exhausted()
          && Near(jumping.Velocity().x, config.moveSpeed * config.exhaustedSpeedMultiplier),
          "A jump into the red range did not immediately slow existing movement");
}

void TestExhaustionAndClimb() {
    GameConfig config;
    config.crouchStaminaDrain = 1000;
    config.exhaustionRecoveryThreshold = 0.25f;
    config.staminaRegen = 10;
    Player player;
    player.Reset({100, 606}, config);
    Advance(player, config, 24, {.duck = true});
    Check(player.Exhausted() && player.StaminaPercent() == 0, "Stamina depletion did not trigger exhaustion");
    Advance(player, config, 12, {.move = 1});
    Check(player.Exhausted() && Near(player.StaminaPercent() * config.maxStamina, 1.0f)
          && Near(player.Velocity().x, config.moveSpeed * config.exhaustedSpeedMultiplier),
          "Exhausted walking did not regenerate stamina while slowing movement");
    Advance(player, config, 120, {.move = 1});
    Check(player.StaminaPercent() > 0 && player.StaminaPercent() < config.exhaustionRecoveryThreshold
          && player.Exhausted(), "Exhaustion cleared before its recovery threshold");
    Advance(player, config, 360, {.move = 1});
    Check(!player.Exhausted(), "Walking did not recover enough stamina to clear exhaustion");
    Advance(player, config, 60, {.move = 1});
    Check(Near(player.Velocity().x, config.moveSpeed), "Recovered player did not regain regular speed");
    Advance(player, config, 1200, {.move = 1});
    Check(player.StaminaPercent() == 1, "Walking depleted stamina instead of recovering to full");

    config.climbStaminaDrain = 100;
    const std::vector<Rectangle> wall = {floor[0], {150, -1500, 30, 2150}};
    player.Reset({120, 606}, config);
    for (int i = 0; i < 60; ++i) player.Update(tick, {.climb = true}, config, wall, world);
    Check(player.Climbing() && Near(player.StaminaPercent(), 0.5f, 0.001f), "Climbing ignored its drain rate");
    for (int i = 0; i < 70; ++i) player.Update(tick, {.climb = true}, config, wall, world);
    Check(player.Exhausted() && !player.Climbing() && player.Velocity().y > 0,
          "Depleted climber did not release the wall and fall");
    player.Reset({120, 606});
    Check(!player.Exhausted() && !player.Crouching() && player.StaminaPercent() == 1,
          "Respawn retained exhaustion or crouch");
}

void TestInfiniteStamina() {
    for (const int fps : {30, 60, 144}) {
        const float dt = 1.0f / fps;
        GameConfig config;
        config.infiniteStamina = true;
        config.staminaRegen = 0;
        // Costs above capacity must still allow jumps with the override enabled.
        config.jumpStaminaCost = config.crouchJumpStaminaCost = config.maxStamina * 2;
        config.crouchStaminaDrain = config.climbStaminaDrain = config.maxStamina * 10;
        Player player;
        player.Reset({100, 606}, config);
        player.EmptyStamina();
        player.Update(0, {}, config, floor, world);
        Check(player.StaminaPercent() == 1 && !player.Exhausted(),
              "Infinite stamina did not refill an exhausted player");
        for (int i = 0; i < fps * 2; ++i) player.Update(dt, {.move = 1, .duck = true}, config, floor, world);
        Check(player.Crouching() && player.StaminaPercent() == 1 && !player.Exhausted() &&
              Near(player.Velocity().x, config.moveSpeed * config.crouchSpeedMultiplier),
              "Infinite stamina allowed crouching to drain stamina or slow movement from exhaustion");
        for (const bool crouch : {false, true}) {
            player.Reset({100, 606}, config);
            player.EmptyStamina();
            player.Update(dt, {.jump = true, .duck = crouch}, config, floor, world);
            Check(player.TakeJump() == (crouch ? JumpKind::Super : JumpKind::Normal) &&
                  player.Velocity().y < 0 && player.StaminaPercent() == 1 && !player.Exhausted(),
                  "Infinite stamina blocked or charged a normal/crouch jump");
        }
        const std::vector<Rectangle> wall = {floor[0], {150, -1500, 30, 2150}};
        player.Reset({120, 606}, config);
        player.EmptyStamina();
        for (int i = 0; i < fps * 2; ++i) player.Update(dt, {.climb = true}, config, wall, world);
        Check(player.Climbing() && player.Position().y < 606 && player.StaminaPercent() == 1 && !player.Exhausted(),
              "Infinite stamina did not sustain wall climbing");
        config.infiniteStamina = false;
        for (int i = 0; i < fps / 2; ++i) player.Update(dt, {.climb = true}, config, wall, world);
        Check(player.StaminaPercent() == 0 && player.Exhausted() && !player.Climbing(),
              "Disabling infinite stamina did not restore drain and exhaustion");
    }
}

void TestLevelClimbingRestrictions() {
    GameConfig config;
    for (const auto &source: LevelCatalog()) {
        auto definition = source;
        definition.world = world;
        definition.spawn = {120, 606};
        definition.objects = {
            {.id = "floor", .type = ObjectType::Static, .collision = CollisionType::Solid,
             .position = {0, 650}, .size = {20000, 50}},
            {.id = "wall", .type = ObjectType::Static, .collision = CollisionType::Solid,
             .position = {150, -1500}, .size = {30, 2150}},
        };
        Level level(definition);
        level.Reset(config);
        level.Update(0.1f, {.climb = true}, config);
        const bool allowed = definition.id == LevelId::Level2;
        Check(level.CanClimb() == allowed && level.GetPlayer().Climbing() == allowed,
              "Climbing must be enabled only in Level 2");
        if (!allowed) {
            Check(level.GetPlayer().Grounded() && level.GetPlayer().StaminaPercent() == 1,
                  "Disabled climbing moved the player or spent stamina");
        }
        // CaptureInput sends both flags for W/Up; disabling climbing must preserve jumping.
        level.Reset(config);
        level.Update(tick, {.jump = true, .climb = true}, config);
        Check(level.GetPlayer().Climbing() == allowed && level.GetPlayer().Velocity().y < 0,
              "W/Up did not retain jumping outside Level 2 or climbing priority within it");
    }
}
}

namespace {
void TestMovement()
{
    GameConfig config;
    const Rectangle world = {0, 0, 2000, 700};
    const std::vector<Rectangle> platforms = {{0, 650, 2000, 50}};
    InputFrame right;
    right.move = 1;
    Player player;
    player.Reset({100, 606});
    player.Update(1.0f / 60, {}, config, platforms, world);
    Check(player.Grounded(), "Initial floor contact failed");
    for (int i = 0; i < 60; ++i) player.Update(1.0f / 60, right, config, platforms, world);
    Check(player.Position().x > 100 + config.moveSpeed * 0.9f && player.Position().x < 100 + config.moveSpeed
          && Near(player.Velocity().x, config.moveSpeed), "Movement does not accelerate toward moveSpeed");
    Player slowFrames;
    slowFrames.Reset({100, 606});
    for (int i = 0; i < 30; ++i) slowFrames.Update(1.0f / 30, right, config, platforms, world);
    Check(Near(player.Position().x, slowFrames.Position().x, 0.15f), "Horizontal movement depends on frame rate");
    InputFrame jump;
    jump.jump = true;
    player.Update(1.0f / 60, jump, config, platforms, world);
    Check(player.Position().y < 606 && !player.Grounded(), "Jump did not leave the floor");
    for (int i = 0; i < 120; ++i) player.Update(1.0f / 60, {}, config, platforms, world);
    Check(player.Grounded() && Near(player.Position().y, 606) && player.Velocity().y == 0, "Landing did not settle the player");
    player.Reset({1955, 606});
    for (int i = 0; i < 60; ++i) player.Update(1.0f / 60, right, config, platforms, world);
    Check(Near(player.Position().x, 1970), "World boundary clamp failed");
    player.Reset({100, 606});
    const std::vector<Rectangle> wall = {{0, 650, 2000, 50}, {150, 550, 30, 100}};
    for (int i = 0; i < 60; ++i) player.Update(1.0f / 60, right, config, wall, world);
    Check(Near(player.Position().x, 120), "Side collision failed");
    Check(player.Velocity().x == 0, "Wall contact did not stop horizontal speed");
    player.Reset({100, 606});
    Check(player.Velocity().x == 0 && player.Velocity().y == 0 && !player.Grounded(), "Player reset retained motion");
    for (const float irregularDt : {1.0f / 60 + 0.00001f, 0.017f, 0.00834f, 0.01668f})
    {
        Player irregular;
        irregular.Reset({100, 606});
        for (int i = 0; i < 4; ++i) irregular.Update(irregularDt, {}, config, platforms, world);
        const float before = irregular.Position().y;
        irregular.Update(irregularDt, jump, config, platforms, world);
        Check(irregular.Position().y < before, "Irregular frame interval lost floor contact and rejected jump");
    }
    player.Reset({100, 606});
    player.Update(0.017f, jump, config, platforms, world);
    Check(player.Position().y < 606, "Jump immediately after spawn/reset failed");
    std::cout << "PASS: frame-independent walking, jump/landing, collision, bounds and reset\n";
}

void TestPlayerHealth()
{
    GameConfig config;
    const Rectangle world = {0, 0, 2000, 700};
    const std::vector<Rectangle> platforms = {{0, 650, 2000, 50}};
    InputFrame right;
    right.move = 1;
    Player player;
    player.Reset({100, 606});
    Check(player.GetHealth() == player.GetMaxHealth() && !player.IsDead(), "Player did not start at full health");
    player.TakeDamage(1);
    Check(player.GetHealth() == 0 && player.IsDead(), "TakeDamage did not reduce health");
    player.TakeDamage(5);
    Check(player.GetHealth() == 0, "Health dropped below zero");
    const float deadX = player.Position().x;
    for (int i = 0; i < 30; ++i) player.Update(1.0f / 60, right, config, platforms, world);
    Check(Near(player.Position().x, deadX), "Dead player moved");
    player.Reset({100, 606});
    Check(!player.IsDead() && player.GetHealth() == player.GetMaxHealth(), "Reset did not restore health");
    player.Kill();
    Check(player.IsDead(), "Kill did not set the dead state");
    std::cout << "PASS: health, damage, death and reset\n";
}
void TestClimbingAndStamina()
{
    GameConfig config;
    const Rectangle world = {0, 0, 2000, 700};
    const std::vector<Rectangle> floor = {{0, 650, 2000, 50}};
    Check(config.maxStamina == 100.0f, "Default max stamina changed");
    Player player;
    player.Reset({100, 606});
    Check(player.StaminaPercent() == 1.0f && player.StaminaPercent(config.maxStamina) == 1.0f,
          "Player did not start at full stamina");
    // Climb a wall: the player starts flush against the left side of
    // a pillar and holds W/UP. Stamina drains while climbing.
    const std::vector<Rectangle> wall = {{0, 650, 2000, 50}, {150, 550, 30, 100}};
    player.Reset({120, 606});
    InputFrame climb;
    climb.climb = true;
    for (int i = 0; i < 30; ++i) player.Update(1.0f / 60, climb, config, wall, world);
    Check(player.Climbing() || player.Position().y < 606, "Climbing did not move the player up the wall");
    Check(player.StaminaPercent() < 1.0f, "Climbing did not drain stamina");
    Check(player.Position().x == 120.0f, "Climbing moved the player sideways");
    // Let go, land, and stand still: stamina regenerates to full.
    for (int i = 0; i < 180; ++i) player.Update(1.0f / 60, {}, config, floor, world);
    Check(player.Grounded() && player.StaminaPercent() == 1.0f, "Stamina did not regenerate on the ground");
    // Reset restores stamina.
    player.Reset({120, 606});
    Check(player.StaminaPercent() == 1.0f && !player.Climbing(), "Reset did not restore stamina");
    std::cout << "PASS: wall climbing, stamina drain, ground regen and reset\n";
}
}

void TestPlayerMovement() {
    TestMovement();
    TestPlayerHealth();
    TestClimbingAndStamina();
    TestSlidingAndCrouch();
    TestJumpCostsAndRepetition();
    TestLowStaminaSpeed();
    TestExhaustionAndClimb();
    TestInfiniteStamina();
    TestLevelClimbingRestrictions();
    std::cout << "PASS: counter-strafing, crouch clearance, jump costs, "
                 "held jumps, red-threshold slowdown, walking recovery, exhaustion and Level 2 climbing restriction\n";
}
}
