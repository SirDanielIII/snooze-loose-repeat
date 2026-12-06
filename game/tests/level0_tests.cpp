#include "test_support.h"
#include "levels/level_0/level_0.h"
#include "engine/assets/game_data.h"
#include <algorithm>
#include <iostream>

namespace rage {
namespace {
using test::Check;
using CP = TutorialCheckpoint;

GameConfig HouseConfig()
{
    ConfigStore store;
    Check(store.LoadFile(FindResourceDirectory() / "config.yaml", ConfigFile::Tuning), "Missing tuning");
    store.values.charactersPerSecond = 0;
    store.values.unlockAllLevels = false;
    return store.values;
}

void Wait(Level0 &level, const GameConfig &config, float seconds, float dt = 1.0f / 60)
{
    for (int i = 0; i < static_cast<int>(std::ceil(seconds / dt)); ++i) level.Update(dt, {}, config);
}

// Drive the real controller; the longer allowance is only for the slow crouch tunnel.
void ReachHouse(Level0 &level, const GameConfig &config, float x, bool jump = false,
                float dt = 1.0f / 60, bool duck = false, bool crouchTakeoff = false)
{
    for (int frame = 0; frame < static_cast<int>((duck ? 30 : 8) / dt); ++frame) {
        const auto &p = level.GetPlayer();
        const float delta = x - p.Position().x;
        const float steer = std::abs(delta) < 0.35f ? 0 : std::clamp((delta - p.Velocity().x * 0.06f) / 6, -1.0f, 1.0f);
        level.Update(dt, {.move = steer, .jump = jump && frame == 0,
                         .duck = duck || (crouchTakeoff && frame == 0)}, config);
        if (p.IsDead()) break;
        if (p.Grounded() && std::abs(x - p.Position().x) < 0.4f && std::abs(p.Velocity().x) < 4) return;
    }
    const auto &p = level.GetPlayer();
    throw std::runtime_error("House route to " + std::to_string(x) + " stopped at " +
        std::to_string(p.Position().x) + "," + std::to_string(p.Position().y) + " / " + p.LastDamageSource());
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
    Check(level.UnmatchedSprites().empty(), "A sprite assignment references a removed object");
    for (const auto &o : level.Objects().Objects())
        Check(o->Id().find("ceiling") == std::string::npos && o->Id() != "vent-left-wall" && o->Id() != "vent-right-wall",
              "Redundant roof/wall strips remain in the house");
    const auto roof = level.Objects().Get("house-roof")->Bounds();
    const auto ventRoof = level.Objects().Get("vent-roof")->Bounds();
    Check(roof.x == level.Definition().world.x && roof.x + roof.width == ventRoof.x && roof.y == ventRoof.y &&
          ventRoof.x + ventRoof.width == level.Definition().world.x + level.Definition().world.width &&
          ventRoof.y + ventRoof.height == 56, "The global roof does not join the top of the crouch vent");
    for (const char *id : {"kitchen-counter", "kitchen-table", "chair", "kitchen-island", "kitchen-sink", "stove", "dishwasher", "kitchen-cabinet"}) {
        const auto b = level.Objects().Get(id)->Bounds();
        Check(b.y + b.height == 416, "Kitchen furniture is floating above its support");
    }
    GameData data;
    Check(data.LoadFile(FindResourceDirectory() / "data/game_data.csv"), "Could not audit the house sprites");
    for (const char *asset : {"kitchen_chair", "kitchen_chair_front", "laundry", "table", "the_entity", "parked_car",
                              "dishwasher", "island", "counter", "microwave", "stove", "kitchen_cabinet", "kitchen_sink", "toilet", "bath_sink"}) {
        const auto *animation = data.Find(asset, "");
        Check(animation && !animation->fileName.empty(), "A supplied Level 0 sprite is missing its PNG mapping");
        const bool placed = std::ranges::any_of(level.Objects().Objects(), [asset](const auto &o) {
            return o->AssetId() == asset;
        });
        Check(placed, "A supplied Level 0 sprite has no placed object");
    }
    Check(data.Find(playerAssetId, "idle") != nullptr, "The supplied player sprite is not mapped");
}

void TraverseUpstairs(Level0 &level, const GameConfig &config, float dt)
{
    ReachHouse(level, config, 112, false, dt);
    ReachHouse(level, config, 143, true, dt);
    ReachHouse(level, config, 148, false, dt);
    ReachHouse(level, config, 194, true, dt);
    ReachHouse(level, config, 264, false, dt);
    ReachHouse(level, config, 274, false, dt);
    ReachHouse(level, config, 256, false, dt);
    Wait(level, config, 1.1f, dt);
    Check(level.Objects().IsTriggered("hall-light") && !level.IsDying(), "Hall light cannot be avoided at reduced speed");
    ReachHouse(level, config, 408, false, dt);
    Check(level.Checkpoint() == CP::Bathroom, "Bathroom checkpoint missing");
    ReachHouse(level, config, 420, false, dt);
    ReachHouse(level, config, 449, true, dt);
    ReachHouse(level, config, 490, true, dt);
    ReachHouse(level, config, 532, true, dt);
    ReachHouse(level, config, 570, true, dt);
    ReachHouse(level, config, 615, true, dt);
    ReachHouse(level, config, 652, true, dt);
    ReachHouse(level, config, 664, false, dt);
    // The low roof physically stops standing movement, rather than relying on an instruction.
    level.Update(0.25f, {.move = 1}, config);
    Check(level.GetPlayer().Position().x <= 664.01f, "Standing player walked through the crouch vent");
    ReachHouse(level, config, 808, false, dt, true);
    level.Update(dt, {}, config);
    Check(level.Checkpoint() == CP::Kitchen && level.GetPlayer().Crouching() &&
          test::Near(level.GetPlayer().Bounds().y + level.GetPlayer().Bounds().height, 80) &&
          level.RespawnPoint().x == 808, "Kitchen checkpoint was not saved at the top of the vent");
}

void TraverseKitchen(Level0 &level, const GameConfig &config, float dt)
{
    ReachHouse(level, config, 820, false, dt);
    Wait(level, config, 0.5f, dt);
    Check(!level.Objects().IsTriggered("vent-anvil") && !level.Objects().IsActive("vent-anvil") && !level.IsDying(),
          "The retreat anvil fired on normal forward travel");
    ReachHouse(level, config, 860, false, dt);
    ReachHouse(level, config, 852, false, dt);
    ReachHouse(level, config, 822, true, dt);
    Wait(level, config, 1.1f, dt);
    Check(level.Objects().IsTriggered("kitchen-light") && !level.IsDying(), "Kitchen light cannot be avoided from the table");
    ReachHouse(level, config, 800, false, dt);
    ReachHouse(level, config, 773, true, dt);
    ReachHouse(level, config, 768, false, dt);
    ReachHouse(level, config, 730, true, dt);
    ReachHouse(level, config, 718, false, dt);
    ReachHouse(level, config, 690, true, dt);
    ReachHouse(level, config, 654, false, dt);
    ReachHouse(level, config, 628, true, dt);
    ReachHouse(level, config, 604, false, dt);
    ReachHouse(level, config, 588, true, dt);
    ReachHouse(level, config, 552, false, dt);
    Check(level.Checkpoint() == CP::LivingRoom && !level.IsDying(), "Kitchen has an unreachable landing");
}

void TraverseFire(Level0 &level, const GameConfig &config, float dt, const std::function<void(const char *)> &capture = {})
{
    const auto cross = [&](float waitAt, const char *id, float landAt) {
        ReachHouse(level, config, waitAt, false, dt);
        bool sawFire = false;
        for (int i = 0; i < static_cast<int>(8 / dt); ++i) {
            level.Update(dt, {}, config);
            if (level.Objects().IsActive(id)) sawFire = true;
            else if (sawFire) break;
        }
        Check(sawFire && !level.IsDying(), "No safe pillar waiting pocket");
        ReachHouse(level, config, landAt, false, dt);
    };
    cross(532, "fire-pillar-a", 478);
    cross(478, "fire-pillar-b", 420);
    cross(420, "fire-pillar-c", 374); // Entire collider is clear of the final grate.
    for (int i = 0; i < static_cast<int>(3 / dt) && level.Objects().Get("fireplace")->State() != "warning"; ++i)
        level.Update(dt, {}, config);
    if (capture) capture("tutorial_fireplace_windup");
    ReachHouse(level, config, 350, true, dt, false, true);
    Check(test::Near(level.GetPlayer().Bounds().y + 32, 352), "Crouch jump did not reach the escape shelf");
    if (capture) capture("tutorial_shelf_crossing");
    ReachHouse(level, config, 300, false, dt);
    Check(level.Objects().IsActive("fireplace-shelf"), "Shelf falls too early for the slower crossing");
    ReachHouse(level, config, 260, true, dt);
    Check(level.Checkpoint() == CP::Garage && !level.IsDying(), "Shelf route did not reach the garage");
    for (const char *id : {"fireball-0", "fireball-1", "fireball-2", "fireball-3", "hearth-embers"})
        Check(!level.Objects().IsActive(id), "Fireplace attack followed the player into the garage");
}

void CrossGarage(Level0 &level, const GameConfig &config, float dt)
{
    ReachHouse(level, config, 238, true, dt);
    ReachHouse(level, config, 208, false, dt);
    ReachHouse(level, config, 176, true, dt);
    ReachHouse(level, config, 128, false, dt);
    ReachHouse(level, config, 96, true, dt);
    ReachHouse(level, config, 52, false, dt);
    Check(!level.Objects().IsActive("key-light"), "Key light dropped before leaving the car");
    ReachHouse(level, config, 44, false, dt);
    ReachHouse(level, config, 16, true, dt);
    Wait(level, config, 0.3f, dt);
    Check(level.Objects().IsTriggered("key-light") && level.Objects().IsActive("car-hole") &&
          level.Objects().IsActive("key-pocket"), "A falling light must break the roof and expose the key");
}

void CollectKey(Level0 &level, const GameConfig &config, float dt, const std::function<void(const char *)> &capture = {})
{
    ReachHouse(level, config, 24, false, dt);
    ReachHouse(level, config, 50, true, dt);
    const auto dialogue = level.CurrentDialogueId();
    ReachHouse(level, config, 72, false, dt);
    Check(level.Notification() == "Key get" && !level.Objects().IsActive("key-pocket") && level.CurrentDialogueId() == dialogue,
          "Car pocket did not produce a HUD-only key notification");
    if (capture) capture("tutorial_key_get");
    ReachHouse(level, config, 52, true, dt);
    ReachHouse(level, config, 16, true, dt);
}

void TestWholeHouse(float dt)
{
    auto config = HouseConfig();
    Level0 level;
    level.Reset(config);
    Wake(level, config, dt);
    Wait(level, config, 10.02f, dt);
    TraverseUpstairs(level, config, dt);
    TraverseKitchen(level, config, dt);
    TraverseFire(level, config, dt);
    CrossGarage(level, config, dt);
    CollectKey(level, config, dt);
    ReachHouse(level, config, -352, false, dt);
    level.Update(dt, {.interact = true}, config);
    Check(level.Objects().Get("side-door")->State() == "open" && !level.IsComplete(), "E did not unlock the original side exit");
    level.Update(dt, {.jump = true, .up = true}, config);
    Wait(level, config, 0.6f, dt);
    Check(level.IsComplete() && !level.IsDying(), "Continuous bed-to-side-door route failed");
}

void TestQuirks(float dt)
{
    auto config = HouseConfig();
    for (const auto point : {CP::Refreshed, CP::Bathroom, CP::LivingRoom, CP::Garage}) {
        Level0 level;
        level.Reset(config);
        level.ResumeAt(point);
        if (point == CP::Refreshed) {
            const_cast<Player &>(level.GetPlayer()).SetPosition({228, 160});
            level.Update(0, {}, config);
        }
        const Vector2 allowed = point == CP::Refreshed ? Vector2{200, 128} : point == CP::Bathroom ? Vector2{376, 160} :
            point == CP::LivingRoom ? Vector2{608, 320} : Vector2{300, 320};
        const_cast<Player &>(level.GetPlayer()).SetPosition(allowed);
        Wait(level, config, 3, dt);
        Check(!level.IsDying() && !level.Dialogue().Text().empty(), "Ordinary backtracking still triggers the Entity");
        const Vector2 bad = point == CP::Refreshed ? Vector2{80, 160} : point == CP::Bathroom ? Vector2{160, 128} :
            point == CP::LivingRoom ? Vector2{852, 363} : Vector2{628, 357};
        const_cast<Player &>(level.GetPlayer()).SetPosition(bad);
        Wait(level, config, 1.5f, dt);
        Check(!level.IsDying() && !level.Dialogue().Text().empty(), "The backtracking grace period was skipped");
        const_cast<Player &>(level.GetPlayer()).SetPosition(allowed);
        level.Update(0, {}, config);
        const_cast<Player &>(level.GetPlayer()).SetPosition(bad);
        Wait(level, config, 1.5f, dt);
        Check(!level.IsDying() && !level.Dialogue().Text().empty(), "Returning to safety did not reset the grace period");
        for (int i = 0; i < static_cast<int>(1 / dt) && !level.Dialogue().Text().empty(); ++i)
            level.Update(dt, {}, config);
        Check(!level.IsDying() && !level.GetPlayer().IsDead() && level.Dialogue().Text().empty(),
              "Entity killed or spoke before the screen scare");
        const auto position = level.GetPlayer().Position();
        Wait(level, config, 0.1f, dt);
        Check(!level.IsDying() && level.GetPlayer().Position().x == position.x, "Scare did not freeze the player before erasing them");
        Wait(level, config, 0.15f, dt);
        Check(level.IsDying() && level.GetPlayer().LastDamageSource() == "entity-backtrack" && level.Dialogue().VisibleText().empty(),
              "Backtracking did not silently erase the player after the scare");
    }
    Level0 level;
    level.Reset(config);
    level.ResumeAt(CP::Kitchen);
    ReachHouse(level, config, 670, false, dt, true);
    Check(!level.IsDying() && !level.Objects().IsActive("vent-anvil"), "Retreat anvil fired before reaching the vent entrance");
    for (int i = 0; i < static_cast<int>(2 / dt) && !level.IsDying(); ++i)
        level.Update(dt, {.move = -1, .duck = true}, config);
    Check(level.IsDying() && level.GetPlayer().LastDamageSource() == "vent-anvil", "Retreating out of the vent did not trigger the anvil");
    Wait(level, config, 2.1f, dt);
    Check(level.Checkpoint() == CP::Kitchen && level.RespawnPoint().x == 808, "Anvil death lost the vent checkpoint");
    level.ResumeAt(CP::LivingRoom);
    const_cast<Player &>(level.GetPlayer()).SetPosition({340, 320});
    level.Update(0, {}, config);
    Wait(level, config, 2.5f, dt);
    Check(!level.Objects().IsActive("fireplace-shelf") && level.Objects().IsActive("falling-shelf"), "Loaded shelf did not fall");
    Wait(level, config, 0.25f, dt);
    Check(level.IsDying() && level.GetPlayer().LastDamageSource() == "hearth-embers", "Lingering on the broken shelf left a safe shortcut");
}

void TestDoorLocks(float dt)
{
    auto config = HouseConfig();
    for (const auto &[id, x] : {std::pair{"side-door", -352.0f}, {"doors-trap", -112.0f}, {"garage-door", -64.0f}}) {
        Level0 level;
        level.Reset(config);
        level.ResumeAt(CP::Garage);
        CrossGarage(level, config, dt);
        ReachHouse(level, config, x, false, dt);
        if (std::string_view(id) != "side-door") {
            const auto side = level.Objects().Get("side-door")->Bounds();
            Check(GetWorldToScreen2D({side.x + side.width, side.y}, level.Camera()).x < worldViewport.x,
                  "The real side door is visible while inspecting a bait door");
        }
        const auto position = level.GetPlayer().Position();
        level.Update(dt, {.interact = true}, config);
        Check(level.Notification() == "Locked" && level.Objects().Get(id)->State() != "open" &&
              !level.Objects().IsActive("side-gas") && !level.Objects().IsActive("exit-garage") &&
              !level.IsDying() && !level.IsComplete() && test::Near(position.x, level.GetPlayer().Position().x),
              "A door without its key opened, transported the player, released gas or enabled the exit");
        level.Update(0.6f, {.up = true}, config);
        Check(!level.IsDying() && !level.IsComplete(), "W bypassed a door's key requirement");
        ReachHouse(level, config, -16, false, dt);
        ReachHouse(level, config, 24, true, dt);
        CollectKey(level, config, dt);
        ReachHouse(level, config, x, false, dt);
        level.Update(dt, {.interact = true}, config);
        Check(level.Objects().Get(id)->State() == "open", "The key did not enable this door");
        if (std::string_view(id) == "side-door") {
            Check(!level.IsComplete() && !level.IsDying(), "Unlocking the real exit should wait for W");
            level.Update(dt, {.up = true}, config);
            Wait(level, config, 0.6f, dt);
            Check(level.IsComplete(), "The keyed side exit did not complete the level");
        } else {
            Check(level.IsDying() && level.GetPlayer().LastDamageSource() == "side-room" && level.Objects().IsActive("side-gas"),
                  "The keyed bait door did not lead into the gas room");
            Wait(level, config, 2.1f, dt);
            Check(level.Checkpoint() == CP::Garage && !level.Objects().IsActive("car-hole") && level.Objects().IsActive("key-fixture"),
                  "Garage retry retained a broken roof or falling fixture");
            const_cast<Player &>(level.GetPlayer()).SetPosition({x, 384});
            level.Update(0, {}, config);
            level.Update(0, {.interact = true}, config);
            Check(level.Notification() == "Locked" && !level.IsDying() && level.Objects().Get(id)->State() != "open",
                  "A garage retry retained the previous attempt's key or open door");
        }
    }
}

void TestFireplace(float dt)
{
    auto config = HouseConfig();
    Level0 level;
    level.Reset(config);
    level.ResumeAt(CP::LivingRoom);
    const_cast<Player &>(level.GetPlayer()).SetPosition({374, 384});
    level.Update(0, {}, config);
    float highestFeet = 416;
    for (int i = 0; i < static_cast<int>(0.6f / dt); ++i) {
        level.Update(dt, {.move = -1, .jump = i == 0}, config);
        const auto b = level.GetPlayer().Bounds();
        highestFeet = std::min(highestFeet, b.y + b.height);
    }
    Check(highestFeet > 368 && level.Checkpoint() == CP::LivingRoom && level.GetPlayer().Position().x >= 352,
          "A standing jump bypassed the crouch-jump escape");
    level.ResumeAt(CP::LivingRoom);
    const_cast<Player &>(level.GetPlayer()).SetPosition({374, 384});
    level.Update(0, {}, config);
    Wait(level, config, 0.45f, dt);
    Check(!level.IsDying() && level.Objects().Get("fireplace")->State() == "warning", "Fireballs have no readable wind-up");
    Wait(level, config, 0.5f, dt);
    Check(level.IsDying() && level.GetPlayer().LastDamageSource().starts_with("fireball-"), "The fireplace's fireballs cannot hit the player");
    level.ResumeAt(CP::LivingRoom);
    const_cast<Player &>(level.GetPlayer()).SetPosition({350, 320});
    level.Update(0, {}, config);
    Wait(level, config, 1.4f, dt);
    int balls = 0;
    for (const auto &object : level.Objects().Objects()) if (object->Id().starts_with("fireball-") && object->IsActive()) {
        ++balls;
        Check(object->Position().x > 352 && object->Velocity().x > 0 &&
              object->CollisionBounds().width < object->Bounds().width, "Fireballs do not travel with a forgiving core hitbox");
    }
    Check(balls == 3 && !level.IsDying(), "The raised shelf does not safely clear the three-fireball burst");
}

void TestCheckpointAndHandoff()
{
    auto config = HouseConfig();
    Level0 level;
    level.Reset(config);
    level.ResumeAt(CP::Kitchen);
    const_cast<Player &>(level.GetPlayer()).SetPosition({836, 400});
    level.Update(0, {}, config);
    Check(level.IsDying(), "Kitchen water did not kill");
    Wait(level, config, 2.1f);
    Check(test::Near(level.GetPlayer().Position().x, 808) && level.GetPlayer().Crouching() &&
          test::Near(level.GetPlayer().Bounds().y + level.GetPlayer().Bounds().height, 80),
          "Kitchen death did not respawn at the vent before the drop");
    config.gameStarted = true;
    config.tutorialCheckpoint = CP::Garage;
    Game game(config);
    game.Update(0, test::ClickAction(game, ActionKind::ContinueGame));
    auto *house = dynamic_cast<Level0 *>(const_cast<Level *>(game.ActiveLevel()));
    CrossGarage(*house, config, 1.0f / 60);
    CollectKey(*house, config, 1.0f / 60);
    ReachHouse(*house, config, -352);
    game.Update(0, {.interact = true});
    game.Update(1.0f / 60, {.jump = true, .up = true});
    for (int i = 0; i < 40 && game.ActiveLevel()->Definition().id == LevelId::Level0; ++i) game.Update(1.0f / 60, {});
    Check(game.ActiveLevel()->Definition().id == LevelId::Level1 && config.highestUnlockedLevel == 1 && config.lastLevel == 1,
          "Side exit did not load and save Level 1");
    PixelDebris debris;
    debris.Burst({0, 0, 16, 8}, RED, 50);
    debris.Update(0.5f);
    Check(debris.Empty(), "Debris persists through the death pause");
    Check(DeathEffect::FromSource("entity-backtrack") == DeathKind::Vanish, "Entity kill still uses a normal death animation");
}
}
void CaptureLevel0Fire(Level0 &level, const GameConfig &config, const std::function<void(const char *)> &capture)
{
    level.ResumeAt(CP::LivingRoom);
    TraverseFire(level, config, 1.0f / 60, capture);
    level.ResumeAt(CP::LivingRoom);
    const_cast<Player &>(level.GetPlayer()).SetPosition({340, 320});
    level.Update(0, {}, config);
    Wait(level, config, 0.8f);
    capture("tutorial_fireballs");
    Wait(level, config, 0.7f);
    capture("tutorial_shelf_warning");
    Wait(level, config, 1.0f);
    capture("tutorial_shelf_falling");
}
void CaptureLevel0Ending(Level0 &level, const GameConfig &config, const std::function<void(const char *)> &capture)
{
    level.ResumeAt(CP::Garage);
    CrossGarage(level, config, 1.0f / 60);
    capture("tutorial_car_hole");
    CollectKey(level, config, 1.0f / 60, capture);
    ReachHouse(level, config, -352);
    level.Update(0, {.interact = true}, config);
    Wait(level, config, 0.6f);
    capture("tutorial_side_exit");
}
void TestLevel0()
{
    TestOpeningAndMovement();
    for (int fps : {30, 60, 144}) {
        TestWholeHouse(1.0f / fps);
        TestQuirks(1.0f / fps);
        TestFireplace(1.0f / fps);
        TestDoorLocks(1.0f / fps);
    }
    TestCheckpointAndHandoff();
    std::cout << "PASS: all supplied house sprites placed, full route, fireball bursts, required crouch-jump escape, forgiving backtracking, key and exit at 30/60/144 FPS\n";
}
}
