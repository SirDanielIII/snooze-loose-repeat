#include "objects/bird.h"
#include "test_support.h"

#include <array>
#include <iostream>
#include <limits>

namespace rage {
namespace {
using test::Check;
using test::Near;

constexpr Rectangle distantPlayer{-10000, -10000, 30, 44};

void TestPoleFlight() {
    // Recorded positions from Level 1's original flight at 1.75 seconds.
    const std::array<PoleFlight, 3> routes{{
        {{3240, 1120}, 2.2f, 0.4f},
        {{3415, 1010}, 1.8f, 2.1f},
        {{3610, 882}, 2.5f, 4.6f}
    }};
    const std::array<Vector2, 3> expected{{
        {3164.8209f, 1080.0756f}, {3342.8495f, 966.0152f}, {3646.5203f, 842.8475f}
    }};
    const std::array<Facing, 3> directions{Facing::Left, Facing::Right, Facing::Left};
    for (std::size_t i = 0; i < routes.size(); ++i) {
        Bird bird(routes[i]);
        const Rectangle initial = bird.Bounds();
        bird.Update(1.75f, 1.75f, distantPlayer);
        const Rectangle bounds = bird.Bounds();
        Check(Near(bounds.x, expected[i].x) && Near(bounds.y, expected[i].y),
              "Level 1 bird loop, rhythm or phase changed");
        Check(bounds.width == 38 && bounds.height == 27 && bird.Direction() == directions[i],
              "Level 1 bird hitbox or facing changed");
        bird.Reset();
        Check(Near(bird.Bounds().x, initial.x) && Near(bird.Bounds().y, initial.y) &&
                  bird.Animation().Seconds() == 0 && bird.Animation().State() == "fly",
              "Pole bird restart did not restore its initial phase and animation");
        // This mode follows the absolute level clock, even when the gameplay step is capped.
        bird.Update(0.1f, 1.75f, distantPlayer);
        Check(Near(bird.Bounds().x, bounds.x) && Near(bird.Bounds().y, bounds.y),
              "Pole bird movement depended on the capped gameplay step");
    }
}

void TestPatrolFlight() {
    Bird bird(PatrolFlight{{250, 1200}, 150, 200, 520, 1.5f});
    bird.Update(1, 1, distantPlayer);
    Check(bird.Bounds().x == 400 && bird.Bounds().y == 1200 && bird.Direction() == Facing::Right,
          "Patrol bird speed or home height changed");
    bird.Update(1, 2, distantPlayer);
    Check(bird.Bounds().x == 520 && bird.Direction() == Facing::Left,
          "Patrol bird did not clamp and turn at the right edge");
    bird.Update(3, 5, distantPlayer);
    Check(bird.Bounds().x == 200 && bird.Direction() == Facing::Right,
          "Patrol bird did not clamp and turn at the left edge");
    Check(bird.Bounds().width == 38 && bird.Bounds().height == 22, "Level 2 bird hitbox changed");
    bird.Reset();
    Check(bird.Bounds().x == 250 && bird.Bounds().y == 1200 && bird.Direction() == Facing::Right &&
              bird.Animation().Seconds() == 0,
          "Patrol restart did not restore its spawn, facing and animation");

    Bird left(PatrolFlight{{650, 1080}, 170, 500, 850, 2, false});
    left.Update(0.5f, 0.5f, distantPlayer);
    Check(left.Bounds().x == 565 && left.Direction() == Facing::Left, "Left-facing patrol started in the wrong direction");
    const Rectangle paused = left.Bounds();
    for (float dt : {0.0f, -1.0f, std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()}) {
        left.Update(dt, 1, distantPlayer);
    }
    Check(left.Bounds().x == paused.x && left.Bounds().y == paused.y && left.Animation().Seconds() == 0.5,
          "Zero or invalid time advanced patrol movement or animation");
}

void TestSwoopsAndAttacks() {
    const Rectangle nearby{100, 100, 38, 22};
    Bird bird(PatrolFlight{{100, 100}, 0, 0, 1000, 0.5f});
    bird.Update(0.25f, 0.25f, nearby);
    Check(bird.Bounds().y == 100 && bird.Animation().State() == "fly", "Bird swooped before its initial delay");
    bird.Update(0.25f, 0.5f, {360, 100, 38, 22});
    bird.Update(0.1f, 0.6f, {100, 320, 38, 22});
    Check(bird.Bounds().y == 100, "Swoop proximity thresholds changed");
    bird.Update(0.2f, 0.8f, nearby);
    Check(Near(bird.Bounds().y, 170.7107f) && bird.Animation().State() == "swoop",
          "Nearby player did not trigger the original swoop curve");
    bird.Update(0.2f, 1, distantPlayer);
    Check(Near(bird.Bounds().y, 200), "Swoop did not reach its original 100-pixel depth");
    bird.Update(0.4f, 1.4f, distantPlayer);
    Check(bird.Bounds().y == 100 && bird.Animation().State() == "fly", "Swoop did not return home after 0.8 seconds");
    bird.Update(2.8f, 4.2f, nearby);
    Check(bird.Bounds().y == 100, "Bird swooped again before the 3.5-second cooldown");
    bird.Update(0.2f, 4.4f, nearby);
    Check(bird.Animation().State() == "swoop", "Bird did not rearm its swoop");
    Check(!bird.TryAttack(distantPlayer), "Bird hit a distant player");
    const auto impactBounds = bird.Bounds();
    Check(bird.TryAttack(bird.Bounds()) && bird.Bounds().y == impactBounds.y && bird.Animation().State() == "swoop",
          "Patrol attack teleported the bird out of its flight path");
    Check(!bird.TryAttack(nearby), "Patrol attack ignored its per-bird cooldown");
    bird.Update(0.9f, 5.3f, distantPlayer);
    Check(!bird.TryAttack(nearby), "Patrol bird attacked again before one second");
    bird.Update(0.11f, 5.41f, distantPlayer);
    Check(bird.TryAttack(nearby), "Patrol attack did not rearm after one second");
    bird.Reset();
    bird.Update(0.25f, 0.25f, nearby);
    Check(bird.Animation().State() == "fly" && bird.TryAttack(nearby),
          "Reset retained the previous swoop or attack cooldown");

    Bird other(PatrolFlight{{100, 100}, 0, 0, 1000, 0});
    Check(other.TryAttack(nearby), "Bird instances shared their attack cooldown");
    for (const float phase : {0.1f, 0.25f, 0.4f, 0.6f}) {
        Bird swoop(PatrolFlight{{100, 100}, 0, 0, 1000, 0});
        swoop.Update(phase, phase, nearby);
        const auto before = swoop.Bounds();
        Check(swoop.TryAttack(before) && Near(swoop.Bounds().y, before.y), "Hit teleported a swooping bird");
        swoop.Update(1.0f / 144, phase + 1.0f / 144, distantPlayer);
        Check(std::abs(swoop.Bounds().y - before.y) < 3, "Bird teleported on the frame after impact");
    }
}

void TestBirdKnockback() {
    for (const int fps : {30, 60, 144}) {
        GameConfig config;
        config.gravity = 0;
        for (const float stamina : {1.0f, 0.1f, 0.0f}) {
            Player player;
            player.Reset({300, 100}, config);
            player.SetStaminaPercent(stamina);
            player.ApplyKnockback({420, -280});
            CollisionSystem scene;
            for (int i = 0; i < static_cast<int>(0.25f * fps); ++i) {
                player.Update(1.0f / fps, {.move = -1, .climb = true}, config, scene);
                Check(Near(player.Velocity().x, 420) && Near(player.Velocity().y, -280) && !player.Climbing(),
                      "Low stamina, counter-strafing or climbing weakened bird knockback");
            }
        }
    }
    CollisionSystem scene;
    const Rectangle bird{330, 100, 38, 22};
    scene.SetColliders({{.id = "patrol-bird", .bounds = bird, .previous = bird,
                         .type = CollisionType::Trigger, .obstacleSensor = true}});
    Rectangle player{300, 100, 30, 44};
    Check(!scene.SnapToWall(player, 4), "A bird sensor could be climbed like a wall");
}

void TestBirdImmunity() {
    for (const auto id : {LevelId::Level1, LevelId::Level2}) {
        for (const bool invincible : {false, true}) {
            GameConfig config;
            config.invincible = invincible;
            auto level = CreateLevel(id, config);
            auto& player = const_cast<Player&>(level->GetPlayer());
            if (id == LevelId::Level2) player.Reset({250, 1200}, config);
            else {
                Bird bird(PoleFlight{{3240, 1120}, 2.2f, 0.4f});
                bird.Update(1.0f / 60, 1.0f / 60, distantPlayer);
                player.Reset({bird.Bounds().x, bird.Bounds().y}, config);
            }
            player.SetStaminaPercent(0);
            level->Update(1.0f / 60, {.climb = true}, config);
            Check(!player.Climbing(), "Bird contact let the player climb a bird");
            if (invincible)
                Check(player.Velocity().x == 0 && player.Velocity().y >= 0,
                      "Invincibility did not block a bird smack");
            else
                Check(Near(std::abs(player.Velocity().x), 320.0f) && Near(player.Velocity().y, -180.0f),
                      "A live bird hit lost its full force at zero stamina");
        }
    }
}

}

void TestBirds() {
    TestPoleFlight();
    TestPatrolFlight();
    TestSwoopsAndAttacks();
    TestBirdKnockback();
    TestBirdImmunity();
    std::cout << "PASS: shared birds, pole loops, patrol bounds, swoops, attack cooldowns and restart\n";
}

}
