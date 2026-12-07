#include "test_support.h"
#include "test_suites.h"
#include "levels/level_0/level_0.h"
#include <algorithm>
#include <iostream>

namespace rage {
namespace {
using test::Check;
using CP = TutorialCheckpoint;
GameConfig HouseConfig() {
    GameConfig config;
    config.charactersPerSecond = 0;
    return config;
}
void Wait(Level0 &level, const GameConfig &config, float seconds, float dt = 1.0f / 60)
{
    for (int i = 0; i < static_cast<int>(std::ceil(seconds / dt)); ++i) level.Update(dt, {}, config);
}
void Wake(Level0 &level, const GameConfig &config, float dt)
{
    level.Update(0.81f, {}, config);
    for (int i = 0; i < 8; ++i) level.Update(dt, {.interact = true}, config);
    level.Update(0, {}, config);
}
void TestOpeningAndMovement()
{
    auto config = HouseConfig();
    Level0 level;
    level.Reset(config);
    Wake(level, config, 1.0f / 60);
    Check(level.Checkpoint() == CP::Bed && !level.Objects().IsActive("entity"), "Entity should not wait beside the bed");
    Wait(level, config, 9.9f);
    Check(level.Checkpoint() == CP::Bed && level.GetPlayer().StaminaPercent() > 0.98f, "Ten-second recovery was skipped");
    level.Update(0.01f, {.move = 1}, config);
    Check(level.IsDying() && !level.Objects().IsActive("entity") &&
          level.GetPlayer().LastDamageSource() == "bedroom-trip" &&
          DeathEffect::FromSource("bedroom-trip") == DeathKind::Trip, "Early movement must cause a trip, without the Entity");
    level.Update(2.1f, {}, config);
    Check(level.Objects().IsActive("sleeper"), "Early movement did not restart in bed");
    Wake(level, config, 1.0f / 60);
    Wait(level, config, 10.02f);
    Check(level.Checkpoint() == CP::Refreshed && level.GetPlayer().StaminaPercent() == 1, "Waiting did not unlock movement");
    level.Update(0.2f, {.move = 1}, config);
    Check(test::Near(level.GetPlayer().Velocity().x, config.moveSpeed * 0.5f), "Level 0's previous movement speed was not restored");
    level.ResumeAt(CP::Refreshed);
    level.Update(0, {}, config);
    const float initialFeet = level.GetPlayer().Bounds().y + level.GetPlayer().Bounds().height;
    float highestFeet = initialFeet;
    level.Update(1.0f / 120, {.jump = true}, config);
    while (level.GetPlayer().Velocity().y < 0) {
        highestFeet = std::min(highestFeet, level.GetPlayer().Bounds().y + level.GetPlayer().Bounds().height);
        level.Update(1.0f / 120, {}, config);
    }
    const float expectedHeight = std::pow(config.jumpSpeed * 0.6f, 2) / (2 * config.gravity * 0.5f) * 0.5f;
    Check(test::Near(initialFeet - highestFeet, expectedHeight, 1.5f), "Jump height should halve, not quarter");
    auto next = CreateLevel(LevelId::Level1, config);
    Check(next->GetPlayer().Bounds().width == config.standingWidth && next->Camera().zoom == 2, "House tuning leaked into Level 1");
}

void TestHouseCheckpoints() {
    const auto config = HouseConfig();
    Level0 level;
    for (const auto point : {CP::Refreshed, CP::Bathroom, CP::Kitchen, CP::LivingRoom, CP::Garage}) {
        level.Reset(config);
        level.ResumeAt(point);
        auto &player = const_cast<Player &>(level.GetPlayer());
        const auto position = player.Position();
        player.RecordDamageSource("fall");
        player.Kill();
        level.Update(0, {}, config);
        Check(level.IsDying(), "House checkpoint skipped the death animation");
        level.Update(2.01f, {}, config);
        Check(level.Checkpoint() == point && !player.IsDead() &&
              test::Near(player.Position().x, position.x) && test::Near(player.Position().y, position.y),
              "House death did not restore the saved checkpoint");
    }
}

void StandAtDoor(Level0 &level, const GameConfig &config, const char *id) {
    auto &player = const_cast<Player &>(level.GetPlayer());
    const auto door = level.Objects().Get(id)->Bounds();
    player.SetPosition({door.x + (door.width - player.Bounds().width) / 2, 416 - player.Bounds().height});
    level.Update(0, {}, config);
}

}
void TestDoorControls()
{
    const auto config = HouseConfig();
    for (const int fps : {30, 60, 144}) {
        const float dt = 1.0f / fps;
        Level0 level;
        for (const char *id : {"side-door", "garage-door", "doors-trap"}) {
            level.Reset(config);
            level.ResumeAt(CP::Garage);
            StandAtDoor(level, config, id);
            level.Update(0, {.interact = true}, config);
            Check(level.Notification() == "Locked" && !level.IsDying() && !level.IsComplete() &&
                  level.Objects().Get(id)->State() != "open", "A door opened without its key");
        }
        const auto prepare = [&](Level0 &level) {
            level.Reset(config);
            level.ResumeAt(CP::Garage);
            // Exercise the real falling-light/key trigger without depending on the furniture route.
            auto &player = const_cast<Player &>(level.GetPlayer());
            player.SetPosition({16, 384});
            level.Update(0, {}, config);
            Wait(level, config, 0.6f, dt);
            Check(level.Objects().IsActive("key-pocket"), "The door fixture did not expose the key");
            player.SetPosition({96, 368});
            level.Update(0, {}, config);
            Check(level.Notification() == "Key get", "The door fixture did not collect the key");
            const auto exit = level.Objects().Get("exit-garage")->Bounds();
            player.SetPosition({exit.x + (exit.width - player.Bounds().width) / 2, 416 - player.Bounds().height});
            level.Update(0, {}, config);
            level.Update(dt, {.interact = true}, config);
            Check(level.Objects().Get("side-door")->State() == "open" && !level.IsComplete(),
                  "The first E press must unlock the door without leaving");
        };
        prepare(level);
        level.Update(dt, {.jump = true, .up = true, .climb = true}, config);
        Check(level.GetPlayer().Velocity().y < 0 && !level.IsComplete(), "W was intercepted at the unlocked door");
        Wait(level, config, 0.8f, dt);
        Check(!level.IsComplete(), "W or waiting automatically entered the unlocked door");
        level.Update(dt, {.interact = true}, config);
        Check(level.IsComplete(), "E did not enter a fully opened door");

        prepare(level);
        level.Update(dt, {.interact = true}, config);
        Check(!level.IsComplete(), "The queued E press skipped the door opening animation");
        Wait(level, config, 0.6f, dt);
        Check(level.IsComplete(), "An E press during opening was not remembered");

        for (const char *id : {"garage-door", "doors-trap"}) {
            prepare(level);
            StandAtDoor(level, config, id);
            const auto position = level.GetPlayer().Position();
            level.Update(0, {.interact = true}, config);
            Check(level.IsDying() && level.GetPlayer().LastDamageSource() == "side-room",
                  "A keyed bait door did not lead to its gas trap");
            const bool garage = std::string_view(id) == "garage-door";
            Check(level.Objects().IsActive(garage ? "garage-door-gas" : "side-gas") &&
                  !level.Objects().IsActive(garage ? "side-gas" : "garage-door-gas") &&
                  test::Near(level.GetPlayer().Position().x, position.x) &&
                  test::Near(level.GetPlayer().Position().y, position.y),
                  "Wrong door teleported the player or revealed gas at the other door");
            level.Update(2.01f, {}, config);
            StandAtDoor(level, config, id);
            level.Update(0, {.interact = true}, config);
            Check(level.Notification() == "Locked" && !level.IsDying(), "A respawn retained the old key");
        }

        auto save = config;
        save.gameStarted = true;
        save.tutorialCheckpoint = CP::Garage;
        Game game(save);
        game.Update(0, test::ClickAction(game, ActionKind::ContinueGame));
        auto *house = dynamic_cast<Level0 *>(const_cast<Level *>(game.ActiveLevel()));
        Check(house != nullptr, "Continue did not load the house fixture");
        prepare(*house);
        game.Update(dt, {.interact = true});
        for (int i = 0; i < fps && game.ActiveLevel()->Definition().id == LevelId::Level0; ++i)
            game.Update(dt, {});
        Check(game.ActiveLevel()->Definition().id == LevelId::Level1 && save.highestUnlockedLevel == 1 &&
              save.lastLevel == 1 && save.tutorialCheckpoint == CP::Bed, "The house exit did not save and load Level 1");
    }
    std::cout << "PASS: keyed doors, E entry/queueing, bait traps, retry relocking and Level 1 handoff at 30/60/144 FPS\n";
}
void TestLevel0() {
    TestOpeningAndMovement();
    TestHouseCheckpoints();
}
}
