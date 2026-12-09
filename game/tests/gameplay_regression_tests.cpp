#include "test_support.h"
#include "levels/level_0/level_0.h"
#include "engine/graphics/layout.h"
#include "ui/menus/menus.h"
#include <algorithm>
#include <array>
#include <iostream>

namespace rage {
namespace {
using test::Check;
using CP = TutorialCheckpoint;

void TestTrafficCorners() {
    for (int carIndex : {2, 3, 4}) {
        for (bool rear : {false, true}) {
            for (bool roofHit : {false, true}) {
                GameConfig config;
                auto level = CreateLevel(LevelId::Level1, config);
                const auto bounds = level->Objects().Get("car-" + std::to_string(carIndex))->Bounds();
                const float center = bounds.x + bounds.width / 2;
                const float top = bounds.y + bounds.height / 2 - 26;
                auto& player = const_cast<Player&>(level->GetPlayer());
                // The feet overlap the old rectangular roof corners by 12px.
                player.Reset({roofHit ? center - 10 : center + (rear ? 30 : -60), top + 12 - player.Bounds().height});
                level->Update(0, {}, config);
                Check(level->IsDying() == roofHit, roofHit ? "Car roof stopped causing a traffic hit" :
                      "Level 1 still kills players overlapping a transparent car roof corner");
                if (roofHit) Check(player.LastDamageSource().starts_with("traffic-"), "Car roof hit lost its traffic damage source");
            }
        }
        for (bool rear : {false, true}) {
            GameConfig config;
            auto level = CreateLevel(LevelId::Level1, config);
            const auto bounds = level->Objects().Get("car-" + std::to_string(carIndex))->Bounds();
            const Vector2 sprite{bounds.x + bounds.width / 2 - 60, bounds.y + bounds.height / 2 - 26};
            auto& player = const_cast<Player&>(level->GetPlayer());
            // These body contacts fell just outside the old trapezoid.
            player.Reset({sprite.x + (rear ? 104 : -16), sprite.y + (rear ? 32 : 36) - player.Bounds().height});
            level->Update(0, {}, config);
            Check(level->IsDying() && player.LastDamageSource().starts_with("traffic-"),
                  rear ? "Car hitbox still misses the rear body" : "Car hitbox still misses the hood shoulder");
        }
    }
}

void TestRoadSpringLaunch(float dt) {
    for (const InputFrame held : {InputFrame{}, InputFrame{.jump = true, .climb = true},
                                  InputFrame{.move = -1, .jump = true, .duck = true}}) {
        GameConfig config;
        config.invincible = true; // Ignore unrelated hazards, not the void.
        auto level = CreateLevel(LevelId::Level1, config);
        config.checkpointShortcuts = true;
        level->Update(0, {.checkpointShortcut = 2}, config);
        Check(test::Near(level->RespawnPoint().x, 2700), "Could not reach the post-cinematic spring checkpoint");
        const auto spring = level->Objects().Get("road-edge-spring")->Bounds();
        auto& player = const_cast<Player&>(level->GetPlayer());
        player.Reset({spring.x + 5, spring.y + spring.height - player.StandingBounds().height}, config);
        level->TakeSoundRequests();
        int bounces = 0;
        bool sawSpring = false;
        float elapsed = 0;
        while (elapsed < 0.32f) {
            level->Update(dt, held, config);
            elapsed += dt;
            sawSpring |= level->Objects().Get("spring-floor")->IsVisible();
            for (const auto& sound : level->TakeSoundRequests())
                if (sound.id == "spring") ++bounces;
        }
        Check(bounces == 1 && player.Position().x > spring.x + spring.width + 70,
              "Held input prevented the spring from throwing the player beyond the road");
        Check(test::Near(player.Velocity().x, 760.0f), "Player input cancelled the spring's launch momentum");
        Check(sawSpring, "Spring art never appeared during the launch");
        Check(!level->Objects().Get("spring-floor")->IsVisible(), "Spring art lingered after its quick recoil");
        const auto art = level->Objects().Get("spring-floor")->Bounds();
        Check(test::Near(art.y + art.height, spring.y + spring.height), "Spring art is not anchored at road height");
        while (elapsed < 1.2f && !level->IsDying()) {
            level->Update(dt, held, config);
            elapsed += dt;
        }
        Check(level->IsDying(), "Held jump allowed the player to escape the spring's void fall");
        level->RestartCheckpoint();
        Check(!level->Objects().Get("spring-floor")->IsVisible(), "Spring art survived a checkpoint restart");
        level->Update(0.1f, {.move = -1}, config);
        Check(player.Velocity().x < 0, "Spring input lock survived a checkpoint restart");
    }
}

void TestInvincibleSkyFall() {
    for (const bool replayOverride : {false, true}) {
        GameConfig config;
        config.invincible = !replayOverride;
        config.gameCompleted = replayOverride;
        if (replayOverride) config.TogglePostgameDebug(DebugOption::Invincible);
        auto level = CreateLevel(LevelId::Level1, config);
        auto& player = const_cast<Player&>(level->GetPlayer());
        player.Reset({4000, 1565}, config);
        level->Update(1.0f / 60, {}, config);
        Check(level->IsDying() && player.LastDamageSource() == "sky-fall",
              "Invincibility blocked Level 1's sky-fall death");
    }
}

void TestHouseHazards(float dt) {
    GameConfig config;
    config.invincible = true;
    Level0 level;
    level.Reset(config);
    Check(level.Objects().IsActive("gas") && level.Objects().Get("gas-line")->State() == "burst",
          "Visible garage gas waited for its checkpoint");
    level.ResumeAt(CP::Garage);
    level.TakeSoundRequests();
    std::vector<float> shots;
    bool pillarBurned = false;
    for (int i = 0; i < static_cast<int>(15 / dt); ++i) {
        level.Update(dt, {}, config);
        pillarBurned |= level.Objects().IsActive("fire-pillar-a");
        for (const auto& sound : level.TakeSoundRequests())
            if (sound.id == "fireball") shots.push_back(level.ElapsedSeconds());
    }
    Check(pillarBurned && shots.size() == 9, "Garage checkpoint stopped the fireplace or changed its volleys");
    const std::array expected{1.0f, 3.2f, 6.9f, 7.08f, 7.26f, 9.86f, 13.96f, 14.14f, 14.32f};
    for (std::size_t i = 0; i < expected.size(); ++i)
        Check(test::Near(shots[i], expected[i], dt + 0.002f), "Fireball singles/triples lost their fixed uneven timing");
}

void TestFireballImpacts(float dt) {
    GameConfig config;
    config.invincible = true;
    for (bool counterIntact : {true, false}) {
        Level0 level;
        level.Reset(config);
        level.ResumeAt(CP::Garage);
        if (!counterIntact) level.Objects().Get("kitchen-counter")->SetActive(false);
        auto* ball = level.Objects().Get("fireball-0");
        const auto target = level.Objects().Get(counterIntact ? "kitchen-counter" : "kitchen-sink")->CollisionBounds();
        bool launched = false, impacted = false;
        for (int i = 0; i < static_cast<int>(5 / dt); ++i) {
            level.Update(dt, {}, config);
            if (ball->IsActive()) launched = true;
            else if (launched) {
                Check(test::Near(ball->Bounds().x + ball->Bounds().width, target.x),
                      "Fireball vanished before reaching an intact kitchen fixture");
                impacted = true;
                break;
            }
        }
        Check(launched && impacted, "Fireball did not travel to and burst at a kitchen fixture");
    }
}

void TestFireballsDuringDeath(float dt) {
    GameConfig config;
    Level0 level;
    level.Reset(config);
    level.ResumeAt(CP::LivingRoom);
    auto &player = const_cast<Player &>(level.GetPlayer());
    // Between the fireplace and the first fire pillar, away from other hazards.
    player.Reset({374, 384});
    auto *ball = level.Objects().Get("fireball-0");
    ball->SetPosition({374, 396});
    ball->SetActive(true);
    level.Update(0, {}, config);
    Check(level.IsDying() && player.LastDamageSource() == "fireball-0",
          "Fireball death regression did not hit the intended hazard");
    Check(ball->IsActive(), "The fatal fireball disappeared on death");
    const float x = ball->Position().x;
    level.Update(dt, {}, config);
    Check(ball->IsActive() && ball->Position().x > x, "Fireball froze during death");
    // The initial volley is due one second after restart, before respawn at two seconds.
    bool newShot = false;
    for (int i = 0; i < static_cast<int>(1.2f / dt); ++i) {
        level.Update(dt, {}, config);
        newShot |= level.Objects().IsActive("fireball-1");
    }
    Check(level.IsDying() && newShot, "The fireplace stopped spawning fireballs during death");
}

void TestLevel3AnvilCleanup(float dt) {
    GameConfig config;
    config.invincible = true;
    auto level = CreateLevel(LevelId::Level3, config);
    for (const auto* id : {"fall-1", "drop-1"}) {
        auto* anvil = level->Objects().Get(id);
        anvil->SetActive(true);
        anvil->SetPosition({id[0] == 'f' ? 430.0f : 1900.0f, 610.0f});
        level->Objects().StartFall(id);
        anvil->OnBlocked({.grounded = true});
        Check(anvil->State() == "land", "Anvil cleanup fixture did not land");
    }
    for (int i = 0; i < static_cast<int>(0.1f / dt); ++i) level->Update(dt, {}, config);
    Check(level->Objects().IsActive("fall-1") && level->Objects().IsActive("drop-1"),
          "Anvil disappeared immediately on impact");
    for (int i = 0; i < static_cast<int>(0.6f / dt); ++i) level->Update(dt, {}, config);
    Check(!level->Objects().IsActive("fall-1") && !level->Objects().IsActive("drop-1"),
          "Landed Level 3 anvils did not disappear within the shortened lifetime");
}

void TestLevel3BirdsDuringDeath(float dt) {
    GameConfig config;
    config.invincible = true;
    auto level = CreateLevel(LevelId::Level3, config);
    auto& player = const_cast<Player&>(level->GetPlayer());
    for (const auto* id : {"book-6", "book-7"}) {
        const auto book = level->Objects().Get(id)->CollisionBounds();
        player.Reset({book.x, book.y - player.StandingBounds().height});
        level->Update(dt, {}, config);
    }
    for (const auto* id : {"bird-1", "bird-2", "bird-3"})
        Check(level->Objects().IsActive(id), "Level 3 bird fixture did not wake up");

    config.invincible = false;
    player.RecordDamageSource("spikes-2");
    player.Kill();
    level->Update(0, {}, config);
    Check(level->IsDying(), "Bird flight fixture did not enter the death animation");
    level->TakeSoundRequests();
    for (int i = 0; i < static_cast<int>(1.5f / dt); ++i) {
        std::array<Vector2, 3> before;
        for (int b = 0; b < 3; ++b) before[b] = level->Objects().Get("bird-" + std::to_string(b + 1))->Position();
        level->Update(dt, {}, config);
        for (int b = 0; b < 3; ++b) {
            const auto* bird = level->Objects().Get("bird-" + std::to_string(b + 1));
            const auto after = bird->Position();
            Check(bird->IsActive() && (std::abs(after.x - before[b].x) + std::abs(after.y - before[b].y) > 0.01f),
                  "Level 3 bird stopped flying during the death animation");
        }
    }
    Check(std::ranges::none_of(level->TakeSoundRequests(), [](const auto& sound) { return sound.id == "goose_honk"; }),
          "Level 3 birds attacked the dead player");
    for (int i = 0; i < static_cast<int>(1 / dt) && level->IsDying(); ++i) level->Update(dt, {}, config);
    Check(!level->IsDying(), "Bird flight fixture did not respawn");
    for (const auto* id : {"bird-1", "bird-2", "bird-3"})
        Check(!level->Objects().IsActive(id), "Level 3 respawn did not rearm the bird encounters");
}

void TestHouseBacktracking(float dt) {
    GameConfig config;
    for (const auto checkpoint : {CP::Refreshed, CP::Bathroom}) {
        Level0 level;
        level.Reset(config);
        level.ResumeAt(checkpoint);
        auto& player = const_cast<Player&>(level.GetPlayer());
        player.Reset({232, 160});
        level.Update(0, {}, config);
        player.Reset({64, 160});
        level.Update(dt, {}, config);
        Check(!level.IsDying(), "Bedroom retreat still triggered the Entity");
    }
    for (const auto& [checkpoint, retreat] : std::array{
             std::pair{CP::LivingRoom, Vector2{724, 297}},
             std::pair{CP::Garage, Vector2{444, 384}}}) {
        Level0 level;
        level.Reset(config);
        level.ResumeAt(checkpoint);
        auto& player = const_cast<Player&>(level.GetPlayer());
        if (checkpoint == CP::LivingRoom) {
            player.Reset({700, 297});
            level.Update(0, {}, config);
            Check(!level.IsDying(), "Kitchen retreat triggered the Entity too early");
        }
        player.Reset(retreat);
        level.Update(0, {}, config);
        Check(level.IsDying() && player.LastDamageSource() == "entity-backtrack",
              "Deep retreat missed the Entity");
    }
}

void TestSchoolRespawn(float dt) {
    GameConfig config;
    auto level = CreateLevel(LevelId::Level3, config);
    auto* book = level->Objects().Get("book-1");
    const auto initial = book->Position();
    auto& player = const_cast<Player&>(level->GetPlayer());
    // Let a real book fall while the player waits on safe ground.
    level->Objects().StartFall("book-1");
    for (int i = 0; i < static_cast<int>(0.8f / dt); ++i) level->Update(dt, {}, config);
    const auto fallen = book->Position();
    Check(fallen.y > initial.y + 200, "School fixture did not drop its book");
    // A real hazard hit used to reset every book on the first death frame.
    player.SetPosition({350, 590});
    level->Update(dt, {}, config);
    Check(level->IsDying() && book->Position().y >= fallen.y, "A hazard hit reset books before respawn");
    for (int i = 0; i < static_cast<int>(1.5f / dt); ++i) level->Update(dt, {}, config);
    Check(level->IsDying() && book->Position().y >= fallen.y, "Death animation restored a fallen book");
    for (int i = 0; i < static_cast<int>(0.6f / dt) && level->IsDying(); ++i) level->Update(dt, {}, config);
    Check(!level->IsDying() && test::Near(book->Position().y, initial.y), "Respawn did not restore fallen books");
}

void ReachCampus(Level& level, const GameConfig& config, float dt);
void CheckCampusChicken(Level& level, const GameConfig& config, float dt);

void TestChickenRetreat(float dt) {
    GameConfig config;
    config.invincible = true;
    auto level = CreateLevel(LevelId::Level1, config);
    auto& player = const_cast<Player&>(level->GetPlayer());
    // Allow the actual crash to settle, then revisit the road.
    player.Reset({2700, 1436}, config);
    for (int i = 0; i < static_cast<int>(24 / dt); ++i) level->Update(dt, {}, config);
    Check(level->Objects().IsActive("pileup-step-1"), "Chicken fixture did not finish the crash");
    for (int i = 1; i <= 5; ++i)
        Check(!level->Objects().Get("car-" + std::to_string(i))->IsVisible(), "Crash returned traffic to the road");
    auto* chicken = level->Objects().Get("chicken");
    // Road progress is capped at the tunnel entrance, even when the checkpoint is beyond it.
    const float retreatBoundary = level->Objects().Get("road-edge-wall")->Bounds().x - 480;
    player.Reset({retreatBoundary + 1, 1436}, config);
    for (int i = 0; i < static_cast<int>(1 / dt); ++i) level->Update(dt, {}, config);
    Check(!chicken->IsVisible(), "Waiting short of the chicken's retreat distance triggered an attack");
    level->TakeSoundRequests();
    player.Reset({retreatBoundary - 1, 1436}, config);
    level->Update(0, {}, config);
    Check(chicken->IsVisible() && chicken->Bounds().x < player.Bounds().x, "Retreat did not launch a chicken from the left");
    const auto attackSounds = level->TakeSoundRequests();
    Check(std::ranges::count_if(attackSounds, [](const auto &s) { return s.id == "chicken_scream"; }) == 1 &&
          std::ranges::none_of(attackSounds, [](const auto &s) { return s.id == "goose_honk"; }), "Retreat ambush used the wrong chicken cue");
    const float startX = chicken->Position().x;
    config.invincible = false;
    level->Update(dt, {}, config);
    Check(chicken->Position().x > startX + 1000 * dt, "Returning chicken did not fly quickly to the right");
    for (int i = 0; i < static_cast<int>(1.5f / dt) && !level->IsDying(); ++i) level->Update(dt, {}, config);
    Check(level->IsDying() && player.LastDamageSource() == "chicken-return" &&
          DeathEffect::FromSource(player.LastDamageSource()) == DeathKind::Impact,
          "Returning chicken did not ram and kill the retreating player");
    for (int i = 1; i <= 5; ++i)
        Check(!level->Objects().Get("car-" + std::to_string(i))->IsVisible(), "Backtracking revived crashed traffic");
    for (int i = 0; i < static_cast<int>(2.1f / dt) && level->IsDying(); ++i) level->Update(dt, {}, config);
    Check(!level->IsDying() && level->Objects().IsActive("pileup-step-1"), "Respawn undid the settled crash");
    for (int i = 1; i <= 5; ++i)
        Check(!level->Objects().Get("car-" + std::to_string(i))->IsVisible(), "Respawn revived crashed traffic");
    ReachCampus(*level, config, dt);
    CheckCampusChicken(*level, config, dt);
}

void TestFixedStarWarnings(float dt) {
    GameConfig config;
    config.invincible = true;
    auto level = CreateLevel(LevelId::Level1, config);
    auto& player = const_cast<Player&>(level->GetPlayer());
    auto* warning = level->Objects().Get("star-warning-4");
    auto* star = level->Objects().Get("falling-star-4");
    Check(warning && star && !warning->IsVisible() && !star->IsVisible(),
          "Star fixture did not start hidden");
    player.Reset({4740, 656}, config);
    level->TakeSoundRequests();
    level->Update(0, {}, config);
    Check(warning->IsVisible() && !star->IsVisible() && test::Near(warning->Bounds().x + 14, 4810),
          "Cloud star did not warn at its authored X position");
    const auto sounds = level->TakeSoundRequests();
    Check(std::ranges::count_if(sounds, [](const auto& sound) { return sound.id == "star_warning"; }) == 1,
          "Cloud star did not play its warning sound once");
    // Move to a different cloud before release; the marked column must not follow us.
    player.Reset({5000, 671}, config);
    for (int i = 0; i < static_cast<int>(0.3f / dt); ++i) level->Update(dt, {}, config);
    Check(warning->IsVisible() && !star->IsVisible(), "Star dropped before its warning delay");
    for (int i = 0; i < static_cast<int>(0.5f / dt); ++i) level->Update(dt, {}, config);
    Check(!warning->IsVisible() && star->IsVisible() && test::Near(star->Bounds().x + 17, 4810),
          "Star followed the player instead of falling down its warned column");
    const float y = star->Bounds().y;
    level->Update(dt, {}, config);
    Check(test::Near(star->Bounds().x + 17, 4810) && test::Near(star->Bounds().y - y, 720 * dt),
          "Star stopped falling vertically at its original speed");
    level->RestartCheckpoint();
    Check(!warning->IsVisible() && !star->IsVisible(), "Checkpoint restart did not rearm the stars");
}

void TestCloudRetreat(float dt) {
    GameConfig config;
    config.invincible = true;
    auto level = CreateLevel(LevelId::Level1, config);
    auto& player = const_cast<Player&>(level->GetPlayer());
    player.Reset({5400, 620}, config);
    for (int i = 0; i < static_cast<int>(1.5f / dt); ++i) level->Update(dt, {.move = -1}, config);
    Check(player.Velocity().x < 0 && level->Objects().Get("pig-1")->IsVisible(),
          "Backtracking stopped flying-pig spawns");
}

void TestPauseRestarts() {
    GameConfig config;
    config.gameStarted = true;
    config.tutorialCheckpoint = CP::Garage;
    config.livesLost = 4;
    Game game(config);
    game.Update(0, test::ClickAction(game, ActionKind::ContinueGame));
    auto* level = const_cast<Level*>(game.ActiveLevel());
    auto& player = const_cast<Player&>(level->GetPlayer());
    player.SetPosition({16, 384});
    game.Update(0, {});
    game.Update(0, {.pause = true});
    const std::array labels{"RESUME", "RESTART CHECKPOINT", "RESTART LEVEL", "SETTINGS", "MAIN MENU"};
    const auto& items = game.Navigation().Items();
    Check(items.size() == labels.size(), "Pause menu has the wrong number of actions");
    for (std::size_t i = 0; i < labels.size(); ++i)
        Check(std::get<Button>(items[i]).label == labels[i], "Pause menu actions are in the wrong order");
    const auto deaths = level->DeathCount();
    game.Update(0, test::ClickAction(game, ActionKind::RestartCheckpoint));
    const auto* house = dynamic_cast<const Level0*>(level);
    Check(game.Screen() == ScreenId::Playing && house->Checkpoint() == CP::Garage &&
          test::Near(player.Position().x, 270) && !level->Objects().IsActive("key-light") &&
          level->DeathCount() == deaths && config.livesLost == 4,
          "Checkpoint restart lost the checkpoint, retained its trap, or changed lives");
    game.Update(0.2f, {});
    const float elapsed = level->ElapsedSeconds();
    game.Update(0, {.pause = true});
    game.Update(0, test::ClickAction(game, ActionKind::RestartLevel));
    Check(game.ConfirmOpen() && house->Checkpoint() == CP::Garage && config.livesLost == 4,
          "Full restart acted before its warning was confirmed");
    game.Update(0, {.confirm = true});
    Check(!game.ConfirmOpen() && game.Screen() == ScreenId::Paused &&
          test::Near(level->ElapsedSeconds(), elapsed), "Default Cancel restarted or advanced the run");
    game.Update(0, test::ClickAction(game, ActionKind::RestartLevel));
    game.Update(0, test::ClickAction(game, ActionKind::ConfirmRestartLevel));
    Check(game.Screen() == ScreenId::Playing && house->Checkpoint() == CP::Bed &&
          level->Objects().IsActive("sleeper") && level->ElapsedSeconds() == 0 &&
          config.tutorialCheckpoint == CP::Bed && config.livesLost == 4 && level->DeathCount() == deaths,
          "Full restart failed to start over or restored previously lost lives");
}

void TestCrashSequence(float dt) {
    GameConfig config;
    auto level = CreateLevel(LevelId::Level1, config);
    Check(level->Objects().Get("car-2")->AssetId() == "car_2",
          "Normal road traffic lost its original sprite assignment");
    auto& player = const_cast<Player&>(level->GetPlayer());
    player.Reset({2180, 1436}, config);
    level->Update(0, {}, config);
    player.SetPosition({2190, 1436});
    level->Update(0, {}, config);
    level->Update(dt, {.move = 1}, config);
    Check(player.Velocity().x > 0 && level->RespawnPoint().x < 2700,
          "Chicken cutscene interrupted the player before the next checkpoint");
    player.Reset({2690, 1436}, config);
    level->Update(0, {}, config);
    player.SetPosition({2700, 1436});
    level->Update(0, {}, config);
    Check(test::Near(level->RespawnPoint().x, 2700), "Chicken cutscene started before recording the road checkpoint");
    const auto held = player.Position();
    bool crashed = false, returned = false;
    bool flewLeft = false, leftScreen = false;
    bool heardClucking = false;
    int screams = 0;
    int crashCues = 0;
    float crashCueAt = -1;
    float impactAt = -1;
    float previousLeadX = level->Objects().Get("car-2")->Position().x;
    const float tunnelEntrance = level->Objects().Get("road-edge-wall")->Position().x;
    const auto* chicken = level->Objects().Get("chicken");
    auto previousChicken = chicken->Bounds();
    bool wasVisible = chicken->IsVisible();
    for (int i = 0; i < static_cast<int>(15 / dt); ++i) {
        level->Update(dt, {.move = 1, .jump = true}, config);
        Check(!level->IsDying(), "Crash camera sequence let traffic kill the held player");
        for (const auto& sound : level->TakeSoundRequests()) {
            if (sound.id == "car_crash") {
                ++crashCues;
                crashCueAt = level->ElapsedSeconds();
                Check(level->Objects().Get("car-2")->AssetId() == "car_1" &&
                      level->Objects().Get("car-3")->AssetId() == "car_3",
                      "The braking car did not use the original red sprite or the follower changed art");
                Check(previousLeadX >= tunnelEntrance && level->Objects().Get("car-2")->Position().x < tunnelEntrance,
                      "Crash audio did not start as the first car emerged from the tunnel");
            }
            if (sound.id == "chicken_scream") ++screams;
        }
        previousLeadX = level->Objects().Get("car-2")->Position().x;
        if (!crashed && level->Objects().Get("crash-blast")->IsVisible()) {
            crashed = true;
            impactAt = level->ElapsedSeconds();
            Check(crashCueAt >= 0 && impactAt - crashCueAt >= 2.25f - 0.0002f &&
                  impactAt - crashCueAt <= 2.25f + dt + 0.0002f,
                  "Pile-up impact did not line up with the crash cue's 2.25-second climax");
            const auto lead = level->Objects().Get("car-2")->Bounds();
            Check(test::Near(level->Objects().Get("car-3")->Position().x, lead.x + lead.width),
                  "The crash climax fired before the cars met");
        }
        const auto sceneSounds = level->SceneSounds();
        const bool clucking = std::ranges::any_of(sceneSounds, [](const auto &s) { return s.id == "chicken_clucking"; });
        heardClucking |= clucking;
        if (screams > 0) Check(!clucking, "Chicken kept clucking after taking off");
        const auto chickenBounds = chicken->Bounds();
        if (crashed && chicken->IsVisible() && wasVisible &&
            chickenBounds.x < previousChicken.x && chickenBounds.y < previousChicken.y)
            flewLeft = true;
        if (flewLeft && wasVisible && !chicken->IsVisible()) {
            leftScreen = true;
        }
        previousChicken = chickenBounds;
        wasVisible = chicken->IsVisible();
        if (std::abs(player.Position().x - held.x) > 0.1f) {
            Check(crashed && level->Objects().IsActive("pileup-step-1"),
                  "Controls resumed before the crash and platform formation finished");
            returned = true;
            break;
        }
        Check(test::Near(player.Position().y, held.y) && player.Velocity().x == 0 && player.Velocity().y == 0,
              "Movement or jumping escaped the safe crash pose");
    }
    Check(crashed && returned, "Crash sequence did not finish and resume gameplay");
    Check(flewLeft && leftScreen, "Chicken did not fly away to the left after the crash");
    Check(heardClucking && screams == 1, "Crash cutscene did not cluck then scream exactly once at takeoff");
    Check(crashCues == 1 && impactAt > crashCueAt, "Crash audio repeated at impact or never led into the pile-up");
    level->Reset(config);
    Check(level->Objects().Get("car-2")->AssetId() == "car_2",
          "Restart retained the cinematic red sprite on normal traffic");
}

void ReachCampus(Level& level, const GameConfig& config, float dt) {
    auto& player = const_cast<Player&>(level.GetPlayer());
    // Establish the real first-cloud checkpoint before skipping the preceding route.
    player.Reset({4690, 656}, config);
    level.Update(dt, {}, config);
    Check(test::Near(level.RespawnPoint().x, 4690), "First cloud checkpoint was not recorded");
    player.Reset({6490, 556}, config);
    for (int i = 0; i < static_cast<int>(8 / dt); ++i) {
        level.Update(dt, {.move = 1}, config);
        Check(!level.IsDying(), "Rainbow route killed the player");
        if (player.Grounded() && player.Position().x >= 6990) return;
    }
    Check(false, "Rainbow slide did not reach campus");
}

void CheckCampusChicken(Level& level, const GameConfig& config, float dt) {
    auto& player = const_cast<Player&>(level.GetPlayer());
    const auto* sidewalk = level.Objects().Get("campus-sidewalk");
    const auto* chicken = level.Objects().Get("chicken");
    Check(sidewalk && sidewalk->AssetId() == "campus_sidewalk", "Campus art is not attached to its collider");
    const auto edge = sidewalk->CollisionBounds();
    const Vector2 edgeSpawn{edge.x + 20, edge.y - player.StandingBounds().height};
    player.Reset(edgeSpawn, config);
    for (int i = 0; i < static_cast<int>(1.0f / dt); ++i) level.Update(dt, {}, config);
    Check(!chicken->IsVisible(), "Campus chicken attacked before two seconds");
    // Leaving the edge clears the accumulated wait, even without dying.
    player.Reset({edge.x + 130, edgeSpawn.y}, config);
    level.Update(dt, {}, config);
    player.Reset(edgeSpawn, config);
    for (int i = 0; i < static_cast<int>(1.8f / dt); ++i) level.Update(dt, {}, config);
    Check(!chicken->IsVisible() && !level.IsDying(), "Campus chicken did not reset its wait when leaving the edge");
    level.TakeSoundRequests();
    // Jumping within the strip must not reset the wait.
    for (int i = 0; i < static_cast<int>(0.35f / dt) && !chicken->IsVisible(); ++i)
        level.Update(dt, {.jump = true}, config);
    Check(chicken->IsVisible() && chicken->Bounds().x > player.Bounds().x,
          "Campus chicken did not arrive from the right");
    const auto attackSounds = level.TakeSoundRequests();
    Check(std::ranges::count_if(attackSounds, [](const auto &s) { return s.id == "chicken_scream"; }) == 1 &&
          std::ranges::none_of(attackSounds, [](const auto &s) { return s.id == "goose_honk"; }), "Campus ambush used the wrong chicken cue");
    const auto aligned = [&] {
        const auto body = player.Bounds(), ram = chicken->Bounds();
        return std::abs((ram.y + ram.height / 2) - (body.y + body.height / 2)) < 0.1f;
    };
    Check(aligned() && !player.Grounded(), "Campus chicken did not spawn at the airborne player's height");
    const auto before = chicken->Bounds();
    level.Update(dt, {}, config);
    Check(test::Near(before.x - chicken->Bounds().x, 1650.0f * dt),
          "Campus chicken did not use the faster flight speed");
    Check(aligned() && chicken->Bounds().x < before.x &&
          std::abs(chicken->Bounds().y - before.y) > 0.1f,
          "Campus chicken did not track the player's changing height while flying left");
    // Restore the grounded fixture for the original knockback/death assertions.
    player.Reset(edgeSpawn, config);
    bool knockedLeft = false, fell = false;
    for (int i = 0; i < static_cast<int>(2 / dt) && !level.IsDying(); ++i) {
        level.Update(dt, {}, config);
        knockedLeft |= std::abs(player.Velocity().x + 900.0f) < 1.0f;
        fell |= player.Bounds().x + player.Bounds().width < edge.x && player.Bounds().y > edgeSpawn.y;
    }
    Check(knockedLeft && fell && level.IsDying() && player.LastDamageSource() == "chicken-campus",
          "Campus chicken did not physically knock the player off the sidewalk");

    // It must fly far beyond the edge even while the player is dying, not
    // teleport back to the road or vanish inside the camera after contact.
    Check(chicken->IsVisible(), "Campus chicken vanished on player death");
    const float exitY = chicken->Bounds().y;
    float furthestLeft = chicken->Bounds().x;
    for (int i = 0; i < static_cast<int>(1.8f / dt) && chicken->IsVisible() && level.IsDying(); ++i) {
        const float before = chicken->Bounds().x;
        level.Update(dt, {}, config);
        if (chicken->IsVisible()) {
            Check(chicken->Bounds().x < before, "Campus chicken stopped flying left after death");
            Check(std::abs(chicken->Bounds().y - exitY) < 0.1f, "Campus chicken changed height after impact");
            furthestLeft = std::min(furthestLeft, chicken->Bounds().x);
        }
    }
    Check(!chicken->IsVisible() && level.IsDying() && furthestLeft < edge.x - 1700.0f,
          "Campus chicken did not fly far offscreen before despawning");
}

void TestStaminaDeathDialogue() {
    GameConfig config;
    config.infiniteStamina = false;
    auto level = CreateLevel(LevelId::Level2, config);
    auto& player = const_cast<Player&>(level->GetPlayer());
    // Test both zero stamina and the red slowdown zone after exhaustion clears.
    for (float fraction : {0.0f, 0.2f}) {
        level->Reset(config);
        player.SetStaminaPercent(fraction);
        level->Update(1.0f / 120, {}, config);
        Check(fraction == 0.0f ? player.Exhausted() : !player.Exhausted(),
              "Stamina death fixture did not reach the expected recovery state");
        player.RecordDamageSource("world-fall");
        player.Kill();
        level->Update(0, {}, config);
        const auto& text = level->Dialogue().Text();
        Check(level->IsDying() && level->Dialogue().IsComplete() &&
              (text.find("stamina") != std::string::npos || text.find("Stamina") != std::string::npos ||
               text.find("energy") != std::string::npos), "Stamina death did not reveal its full quip");
    }
}

void TestLevel2Intro(float dt) {
    GameConfig config;
    config.charactersPerSecond = 0;
    auto level = CreateLevel(LevelId::Level2, config);
    const auto intro = level->Definition().intro.text;
    for (int i = 0; i < static_cast<int>(9.5f / dt); ++i) level->Update(dt, {}, config);
    Check(!level->IsDying() && level->Dialogue().Text() == intro,
          "Level 2 intro was replaced too early");
    for (int i = 0; i < static_cast<int>(1.0f / dt); ++i) level->Update(dt, {}, config);
    Check(level->Dialogue().Text() != intro, "Level 2 intro blocked later banter");
}

void TestIdlePunishment(float dt) {
    GameConfig config;
    auto level = CreateLevel(LevelId::Level2, config);
    for (int i = 0; i < static_cast<int>(19.8f / dt); ++i) level->Update(dt, {}, config);
    Check(!level->Objects().Get("punishment-anvil") && !level->IsDying(),
          "Idle punishment appeared before twenty seconds");
    for (int i = 0; i < static_cast<int>(0.4f / dt); ++i) level->Update(dt, {}, config);
    Check(level->Objects().IsActive("punishment-anvil"), "Idle punishment did not appear at twenty seconds");
    for (int i = 0; i < static_cast<int>(2.0f / dt) && !level->IsDying(); ++i)
        level->Update(dt, {}, config);
    Check(level->IsDying() && level->GetPlayer().LastDamageSource() == "punishment-anvil",
          "Idle punishment did not kill the stationary player");
}

void TestCampusChicken(float dt) {
    GameConfig config;
    auto level = CreateLevel(LevelId::Level1, config);
    ReachCampus(*level, config, dt);
    CheckCampusChicken(*level, config, dt);
    for (int i = 0; i < static_cast<int>(2.2f / dt) && level->IsDying(); ++i)
        level->Update(dt, {}, config);
    Check(!level->IsDying(), "Campus chicken death did not respawn");
    ReachCampus(*level, config, dt);
    CheckCampusChicken(*level, config, dt);
}

void TestAnvilCheckpoint(float dt) {
    GameConfig config;
    auto level = CreateLevel(LevelId::Level1, config);
    ReachCampus(*level, config, dt);
    const auto checkpoint = level->RespawnPoint();
    Check(test::Near(checkpoint.x, 4690), "Rainbow exit incorrectly replaced the cloud checkpoint");
    auto& player = const_cast<Player&>(level->GetPlayer());
    const auto* anvil = level->Objects().Get("doorway-anvil");
    const auto resetVelocity = anvil->Velocity();
    player.Reset({anvil->Position().x + 10, 1436}, config);
    for (int i = 0; i < static_cast<int>(1 / dt) && !level->IsDying(); ++i) level->Update(dt, {}, config);
    Check(level->IsDying() && player.LastDamageSource() == "doorway-anvil", "Final anvil fixture did not kill the player");
    for (int i = 0; i < static_cast<int>(1.4f / dt); ++i) {
        level->Update(dt, {}, config);
        const auto* anvil = level->Objects().Get("doorway-anvil");
        Check(anvil->IsActive() && test::Near(anvil->Bounds().y + anvil->Bounds().height, 1480),
              "Crushing doorway anvil did not stay grounded throughout the death");
    }
    for (int i = 0; i < static_cast<int>(2.1f / dt) && level->IsDying(); ++i) level->Update(dt, {}, config);
    Check(!level->IsDying() && test::Near(player.Position().x, checkpoint.x) && test::Near(player.Position().y, checkpoint.y)
          && !anvil->IsActive() && !level->Objects().IsActive("exit-level1"),
          "Final anvil sent the player to the level start or did not reset its trap on respawn");

    level->Reset(config);
    Check(!anvil->IsActive() && test::Near(anvil->Position().y, 1108) && !level->Objects().IsActive("exit-level1"),
          "A full level restart did not reset the doorway trap");
    ReachCampus(*level, config, dt);
    player.Reset({anvil->Position().x - player.Bounds().width - 3, 1436}, config);
    level->Update(0, {}, config);
    Check(!anvil->IsActive(), "Doorway anvil triggered before the player entered its footprint");
    player.Reset({anvil->Position().x - player.Bounds().width + 1, 1436}, config);
    level->Update(0, {}, config);
    Check(anvil->IsActive(), "Doorway anvil did not trigger directly under its footprint");
    float dropSeconds = 0;
    while (!anvil->IsTriggered() && dropSeconds < 0.6f) {
        level->Update(dt, {.move = -1}, config);
        dropSeconds += dt;
    }
    Check(!level->IsDying() && anvil->IsActive() && anvil->IsTriggered() && dropSeconds <= 0.36f,
          "The doorway anvil did not land promptly after being baited");
    for (int i = 0; i < static_cast<int>(5 / dt); ++i) level->Update(dt, {}, config);
    Check(anvil->IsActive() && anvil->State() == "land" && anvil->Velocity().y == 0 &&
          test::Near(anvil->Bounds().y + anvil->Bounds().height, 1480) && level->Objects().Get("anvil")->IsVisible(),
          "A missed doorway anvil disappeared or moved after landing");
    level->RestartCheckpoint();
    Check(!anvil->IsActive() && test::Near(anvil->Position().y, 1108) && anvil->Velocity().y == resetVelocity.y &&
          !level->Objects().Get("anvil")->IsVisible() && !level->Objects().IsActive("exit-level1"),
          "Restarting the checkpoint did not rearm the doorway anvil and close the exit");
    ReachCampus(*level, config, dt);
    player.Reset({anvil->Position().x + 10, 1436}, config);
    for (int i = 0; i < static_cast<int>(0.5f / dt) && !level->IsDying(); ++i) level->Update(dt, {}, config);
    Check(level->IsDying() && player.LastDamageSource() == "doorway-anvil",
          "The doorway anvil did not drop again after restarting the checkpoint");
}

void TestAnvilWalkAndBait(float dt) {
    GameConfig config;
    for (const float speed : {1.0f, 0.5f}) {
        for (const bool bait : {false, true}) {
            auto level = CreateLevel(LevelId::Level1, config);
            ReachCampus(*level, config, dt);
            const auto* anvil = level->Objects().Get("doorway-anvil");
            // Approach at normal or slow walking speed, then continue or retreat.
            for (int i = 0; i < static_cast<int>(3 / dt) && !anvil->IsActive(); ++i)
                level->Update(dt, {.move = speed}, config);
            Check(anvil->IsActive() && !level->IsDying(), "Doorway anvil did not trigger on approach");
            const auto body = level->GetPlayer().Bounds();
            const auto footprint = anvil->CollisionBounds();
            Check(body.x + body.width > footprint.x && body.x < footprint.x + footprint.width,
                  "The anvil triggered outside its visible horizontal footprint");
            if (bait) {
                for (int i = 0; i < static_cast<int>(0.5f / dt); ++i) level->Update(dt, {.move = -1}, config);
                Check(!level->IsDying() && anvil->IsTriggered() && level->Objects().IsActive("exit-level1"),
                      "Retreating to bait the doorway anvil did not safely open the exit");
            }
            for (int i = 0; i < static_cast<int>(5 / dt) && !level->IsDying() && !level->IsComplete(); ++i)
                level->Update(dt, {.move = speed}, config);
            if (bait) Check(level->IsComplete() && !level->IsDying(), "Baiting the anvil did not allow leaving for Level 2");
            else Check(level->IsDying() && level->GetPlayer().LastDamageSource() == "doorway-anvil" && !level->IsComplete(),
                       "Walking straight through the doorway anvil did not kill the player");
        }
    }
}

void TestAboveRainbow(float dt) {
    GameConfig config;
    for (const float height : {360.0f, 540.0f, 690.0f}) {
        auto level = CreateLevel(LevelId::Level1, config);
        auto& player = const_cast<Player&>(level->GetPlayer());
        player.Reset({6600, height}, config);
        player.Bounce({220, -100});
        bool caught = false, descended = false, arrived = false;
        float catchY = 0;
        for (int i = 0; i < static_cast<int>(7 / dt); ++i) {
            level->Update(dt, {.move = 1, .jump = true}, config);
            Check(!level->IsDying(), "Catching the rainbow pole killed the player");
            if (!caught && test::Near(player.Position().x, 6638) && player.Velocity().x == 0) {
                caught = true;
                catchY = player.Position().y;
            }
            if (caught && player.Position().y < 741) {
                Check(test::Near(player.Position().x, 6638) && player.Velocity().x == 0,
                      "Horizontal input escaped the rainbow catch");
                descended |= player.Position().y > catchY + 20;
            }
            if (test::Near(player.Position().x, 6990) && player.Position().y >= 1435) { arrived = true; break; }
        }
        Check(caught && descended && arrived, "Overshooting the pole did not catch, descend and enter the slide");
        level->Update(dt, {.move = 1}, config);
        Check(player.Velocity().x > 0 && player.Position().x > 6990, "Rainbow catch did not restore horizontal controls");
    }
}

void TestDebugCheckpointShortcuts() {
    GameConfig config;
    auto level = CreateLevel(LevelId::Level1, config);
    const auto start = level->RespawnPoint();
    level->Update(0, {.checkpointShortcut = 4}, config);
    Check(test::Near(level->RespawnPoint().x, start.x), "Disabled checkpoint shortcuts changed progression");
    config.checkpointShortcuts = true;
    for (const auto [key, x] : std::array<std::pair<int, float>, 3>{{{2, 2700}, {3, 3720}, {4, 4690}}}) {
        level->Update(0, {.checkpointShortcut = key}, config);
        Check(test::Near(level->RespawnPoint().x, x) && test::Near(level->GetPlayer().Position().x, x) &&
              level->Objects().IsActive("pileup-step-1"), "Debug checkpoint did not restore the Level 1 state");
    }
    level->Update(0, {.checkpointShortcut = 6}, config);
    Check(test::Near(level->GetPlayer().Position().x, 6990) && test::Near(level->RespawnPoint().x, 4690),
          "Campus debug shortcut created a real checkpoint");
    level->RestartCheckpoint();
    Check(test::Near(level->GetPlayer().Position().x, 4690), "Campus debug shortcut did not respawn at the cloud");
    level = CreateLevel(LevelId::Level3, config);
    level->Update(0, {.checkpointShortcut = 2}, config);
    Check(test::Near(level->RespawnPoint().x, 1515), "Level 3 debug checkpoint did not restore its respawn point");
    level = CreateLevel(LevelId::Level0, config);
    level->Update(0, {.checkpointShortcut = 6}, config);
    Check(static_cast<const Level0&>(*level).Checkpoint() == CP::Garage, "Tutorial debug checkpoint did not restore room state");
}

void TestCheckpointDuringScripts() {
    GameConfig config;
    auto level = CreateLevel(LevelId::Level1, config);
    auto& player = const_cast<Player&>(level->GetPlayer());
    for (const auto start : {Vector2{2190, 1436}, Vector2{6630, 500}}) {
        player.Reset(start, config);
        level->Update(0.1f, {}, config);
        level->RestartCheckpoint();
        Check(test::Near(player.Position().x, level->RespawnPoint().x) && !level->IsDying(),
              "Checkpoint restart retained a scripted player pose");
        level->Update(0.1f, {.move = 1}, config);
        Check(player.Velocity().x > 0, "Checkpoint restart retained the crash or rainbow control lock");
    }
    level = CreateLevel(LevelId::Level3, config);
    auto* seat = level->Objects().Get("exit-lecture-hall");
    seat->SetActive(true);
    auto& student = const_cast<Player&>(level->GetPlayer());
    student.Reset({4440, 606}, config);
    level->Update(0, {}, config);
    level->Update(1, {}, config);
    level->RestartCheckpoint();
    level->Update(0.1f, {.move = 1}, config);
    Check(student.Position().x < 200 && student.Velocity().x > 0 && !seat->IsActive(),
          "Checkpoint restart retained the classroom ending");
}

void TestHouseTrapTiming(float dt) {
    GameConfig config;
    Level0 level;
    level.Reset(config);
    level.ResumeAt(CP::Garage);
    auto& player = const_cast<Player&>(level.GetPlayer());
    player.Reset({360, 337});
    for (int i = 0; i < static_cast<int>(0.8f / dt); ++i) level.Update(dt, {}, config);
    Check(!level.IsDying(), "Returning to the fireplace triggered the Entity before halfway back");
    level.TakeSoundRequests();
    player.Reset({444, 304});
    level.Update(0, {}, config);
    Check(level.IsDying() && player.LastDamageSource() == "entity-backtrack", "Halfway retreat did not trigger the Entity");
    const auto cues = level.TakeSoundRequests();
    Check(std::ranges::count_if(cues, [](const auto& r) { return r.id == "death_entity_jumpscare"; }) == 1,
          "The Entity appeared before requesting its death sound");

    level.Reset(config);
    level.ResumeAt(CP::Bathroom);
    player.ResetCrouched({700, 48}, 16);
    level.Update(0, {}, config);
    player.Reset({620, 64});
    level.Update(0, {}, config);
    auto* anvil = level.Objects().Get("vent-anvil");
    Check(anvil->IsActive() && anvil->Bounds().y + anvil->Bounds().height < player.Bounds().y - 80 && !level.IsDying(),
          "Vent anvil spawned on the player instead of above them");
    const float startX = player.Position().x;
    level.Update(dt, {.move = -1}, config);
    Check(!level.IsDying() && player.Position().x < startX,
          "Vent anvil froze the retreating player before impact");
    float elapsed = dt;
    while (elapsed < 0.25f && !level.IsDying()) {
        level.Update(dt, {.move = -1}, config);
        elapsed += dt;
    }
    Check(level.IsDying() && player.LastDamageSource() == "vent-anvil", "Fast vent anvil did not crush the moving player");
    level.Update(0.2f, {}, config);
    const float restingY = anvil->Bounds().y;
    for (int i = 0; i < static_cast<int>(1.4f / dt); ++i) level.Update(dt, {}, config);
    Check(level.IsDying() && anvil->IsActive() && test::Near(anvil->Bounds().y, restingY) && anvil->Velocity().y == 0,
          "Vent anvil disappeared or kept moving after crushing the player");
}
}

void TestGameplayRegressions() {
    TestTrafficCorners();
    TestStaminaDeathDialogue();
    TestInvincibleSkyFall();
    TestPauseRestarts();
    TestCheckpointDuringScripts();
    TestDebugCheckpointShortcuts();
    for (const int fps : {30, 60, 144}) {
        const float dt = 1.0f / fps;
        TestHouseHazards(dt);
        TestFireballImpacts(dt);
        TestFireballsDuringDeath(dt);
        TestLevel3AnvilCleanup(dt);
        TestLevel3BirdsDuringDeath(dt);
        TestHouseBacktracking(dt);
        TestSchoolRespawn(dt);
        TestChickenRetreat(dt);
        TestCloudRetreat(dt);
        TestFixedStarWarnings(dt);
        TestCrashSequence(dt);
        TestAnvilCheckpoint(dt);
        TestAnvilWalkAndBait(dt);
        TestCampusChicken(dt);
        TestRoadSpringLaunch(dt);
        TestLevel2Intro(dt);
        TestIdlePunishment(dt);
        TestAboveRainbow(dt);
        TestHouseTrapTiming(dt);
    }
    for (const int fps : {240, 1000}) TestAnvilWalkAndBait(1.0f / fps);
    std::cout << "PASS: checkpoint/level restarts, crash sequence, anvil checkpoints, rainbow catches and persistent hazards\n";
}
}
