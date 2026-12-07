#include "test_support.h"

#include <iostream>

namespace rage {
namespace {
using test::Check;
using test::Near;

constexpr float tick = 1.0f / 120.0f;
constexpr Rectangle world{0, -2000, 20000, 2700};
const std::vector<Rectangle> floor{{0, 650, 20000, 50}};

void TestGroundedCrouch() {
    GameConfig config;
    Player player;
    player.Reset({100, 606}, config);
    player.Update(tick, {.duck = true}, config, floor, world);
    Check(player.Grounded() && player.Crouching(), "Ground contact after reset did not allow crouching");
    player.Update(tick, {.jump = true, .duck = true}, config, floor, world);
    Check(!player.Grounded() && !player.Crouching() && player.Bounds().height == config.standingHeight,
          "Holding crouch kept the player compact after takeoff");
    Check(Near(player.Velocity().y, -config.jumpSpeed * config.crouchJumpMultiplier + config.gravity * tick),
          "Ground-only crouch removed the crouch-jump boost");
    const float stamina = player.StaminaPercent();
    for (int i = 0; i < 12; ++i) {
        player.Update(tick, {.duck = true}, config, floor, world);
        Check(!player.Crouching() && player.Bounds().height == config.standingHeight,
              "Duck input crouched the player while rising");
    }
    Check(Near(player.StaminaPercent(), stamina, 0.0001f), "Ignored airborne crouch still drained stamina");

    Player regular;
    regular.Reset({100, 606}, config);
    regular.Update(tick, {.jump = true}, config, floor, world);
    Player ducking = regular;
    for (int i = 0; i < 50; ++i) {
        regular.Update(tick, {}, config, floor, world);
        ducking.Update(tick, {.duck = true}, config, floor, world);
        Check(!ducking.Crouching() && Near(ducking.Position().y, regular.Position().y) &&
                  Near(ducking.StaminaPercent(), regular.StaminaPercent(), 0.0001f),
              "Pressing crouch in the air changed the hitbox, trajectory or stamina");
    }
    Check(ducking.Velocity().y > 0, "Airborne crouch test did not exercise falling");
    for (int i = 0; i < 100 && !ducking.Crouching(); ++i)
        ducking.Update(tick, {.duck = true}, config, floor, world);
    Check(ducking.Grounded() && ducking.Crouching(), "Held crouch did not work again after landing");

    const std::vector<Rectangle> ledge{{0, 650, 130, 50}};
    player.Reset({129.9f, 606}, config);
    player.Update(tick, {.move = 1, .duck = true}, config, ledge, world);
    player.Update(tick, {.move = 1, .duck = true}, config, ledge, world);
    Check(!player.Grounded() && !player.Crouching() && player.Bounds().height == config.standingHeight,
          "Walking off a ledge retained crouch");

    const std::vector<Rectangle> clouds{{0, 650, 20000, 20}};
    player.Reset({100, 606}, config);
    player.Update(tick, {.jump = true, .duck = true}, config, {}, world, clouds);
    Check(!player.Crouching() && player.Velocity().y < 0, "One-way support lost crouch jumps");
}

}

void TestCrouchJumps() {
    TestGroundedCrouch();
    std::cout << "PASS: ground-only crouching, standing clearance and one-way jump support\n";
}

}
