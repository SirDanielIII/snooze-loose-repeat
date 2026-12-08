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
    Check(next->GetPlayer().Bounds().width == config.standingWidth, "House tuning leaked into Level 1");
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

void TestKitchenDrop(float dt)
{
    auto config = HouseConfig();
    config.jumpSpeed = 620;
    config.crouchJumpMultiplier = 1.5f;
    Level0 level;
    level.Reset(config);
    for (const char *id : {"kitchen-table", "chair-front"}) {
        const auto *object = level.Objects().Get(id);
        const auto bounds = object->Bounds();
        Check(test::Near(bounds.y + bounds.height, level.Objects().Get("downstairs-floor")->Bounds().y) &&
              object->Collision() == CollisionType::Solid, "The dining table or a chair floated above the floor or lacked a hitbox");
    }
    for (const bool strafe : {false, true}) {
        level.ResumeAt(CP::Kitchen);
        bool landed = false;
        for (int frame = 0; frame < static_cast<int>(4 / dt) && !level.IsDying(); ++frame) {
            const auto body = level.GetPlayer().Bounds();
            float move = body.y < 88 ? (body.x < 840 ? 1.0f : 0.0f) : strafe ? -1.0f : 0.0f;
            if (strafe && body.y > 280 && body.x < 804) move = 0;
            level.Update(dt, {.move = move, .duck = body.y < 88}, config);
            const auto fridge = level.Objects().Get("fridge")->CollisionBounds();
            const auto feet = level.GetPlayer().Bounds();
            if (level.GetPlayer().Grounded() && test::Near(feet.y + feet.height, fridge.y, 0.5f)) {
                landed = true;
                break;
            }
        }
        Check(strafe ? landed && !level.IsDying() : level.IsDying() &&
              level.GetPlayer().LastDamageSource() == "water-kitchen",
              strafe ? "Steering left from the vent did not reach the fridge" : "A straight vent drop avoided the electrified water");
    }

    // Follow the route with grounded dining furniture and a crouch jump back onto the appliances.
    level.Objects().Deactivate("bait-kitchen-light");
    level.Objects().Deactivate("kitchen-fixture");
    level.Objects().Deactivate("kitchen-light");
    auto &player = const_cast<Player &>(level.GetPlayer());
    for (const char *id : {"stove", "kitchen-table", "dishwasher", "microwave", "kitchen-cabinet", "kitchen-counter"}) {
        const auto target = level.Objects().Get(id)->CollisionBounds();
        const auto takeoff = player.Bounds();
        const bool crouchJump = takeoff.y + takeoff.height - target.y > 34;
        bool landed = false;
        for (int frame = 0; frame < static_cast<int>(1.2f / dt) && !level.IsDying(); ++frame) {
            const auto body = player.Bounds();
            // Step off the wall cabinet's left edge to drop onto the low exit counter.
            const float aim = std::string_view(id) == "kitchen-counter" ? target.x + 2 : target.x + target.width / 2;
            const float difference = aim - (body.x + body.width / 2);
            level.Update(dt, {.move = std::abs(difference) < 2 ? 0.0f : difference > 0 ? 1.0f : -1.0f,
                             .jump = frame == 0, .duck = frame == 0 && crouchJump}, config);
            const auto feet = player.Bounds();
            if (frame > 1 && player.Grounded() && test::Near(feet.y + feet.height, target.y, 0.5f) &&
                feet.x + feet.width > target.x && feet.x < target.x + target.width) {
                landed = true;
                player.Stop();
                break;
            }
        }
        if (!landed) throw std::runtime_error(std::string("Kitchen jump could not reach ") + id +
            " at " + std::to_string(player.Position().x) + ", " + std::to_string(player.Position().y) +
            " (" + player.LastDamageSource() + ")");
    }
    for (int frame = 0; frame < static_cast<int>(1 / dt) && level.Checkpoint() == CP::Kitchen; ++frame)
        level.Update(dt, {.move = -1}, config);
    Check(level.Checkpoint() == CP::LivingRoom && !level.IsDying(), "The kitchen route did not reach the living-room checkpoint");
}

void TestMicrowave(float dt)
{
    const auto config = HouseConfig();
    Level0 level;
    level.Reset(config);
    level.ResumeAt(CP::Kitchen);
    level.Update(dt, {.interact = true}, config);
    Check(level.Objects().IsActive("microwave"), "E activated a distant microwave");
    auto &player = const_cast<Player &>(level.GetPlayer());
    const auto dishwasher = level.Objects().Get("dishwasher")->CollisionBounds();
    player.Reset({dishwasher.x, dishwasher.y - player.StandingBounds().height});
    level.Update(dt, {}, config);
    level.Update(dt, {.interact = true}, config);
    Check(level.Objects().IsActive("microwave") && !level.IsDying(), "E reached the microwave from a nearby appliance");
    const auto microwave = level.Objects().Get("microwave")->CollisionBounds();
    // Being close in midair must not offer an interaction.
    player.Reset({microwave.x, microwave.y - 38});
    level.Update(dt, {.interact = true}, config);
    Check(level.Objects().IsActive("microwave"), "An airborne player used the microwave");
    player.Reset({microwave.x + 2, microwave.y - 32});
    level.Update(0, {}, config);
    Check(level.Objects().IsActive("microwave"), "Standing on the microwave exploded it without E");
    level.TakeSoundRequests();
    level.Update(dt, {.interact = true}, config);
    Check(!level.Objects().IsActive("microwave") && level.IsDying() &&
          player.LastDamageSource() == "microwave-explosion" &&
          DeathEffect::FromSource(player.LastDamageSource()) == DeathKind::Fire,
          "Microwave interaction did not cause an explosion death");
    auto sounds = level.TakeSoundRequests();
    Check(std::any_of(sounds.begin(), sounds.end(), [](const auto &sound) { return sound.id == "light_break"; }),
          "The microwave explosion was silent");
    const auto line = level.CurrentDialogueId();
    level.Update(dt, {.interact = true}, config);
    Check(level.CurrentDialogueId() == line, "A broken microwave repeated its interaction");
    level.Update(2.01f, {}, config);
    Check(level.Objects().IsActive("microwave"), "A kitchen retry did not restore the microwave");
    // The left side of its supporting cupboard lets the player stand directly beside it.
    const auto cupboard = level.Objects().Get("kitchen-island")->CollisionBounds();
    player.Reset({microwave.x - 16, cupboard.y - 32});
    level.Update(0, {}, config);
    level.Update(dt, {.interact = true}, config);
    Check(level.IsDying() && player.LastDamageSource() == "microwave-explosion", "Standing directly beside the microwave could not activate it");
}

void TestFragileFurniture(float dt)
{
    const auto config = HouseConfig();
    for (const char *id : {"bath-shelf", "vent-step", "chair-front", "kitchen-table", "kitchen-island",
                           "kitchen-cabinet", "kitchen-counter", "kitchen-sink"}) {
        Level0 level;
        level.Reset(config);
        const bool bathroom = std::string_view(id) == "bath-shelf" || std::string_view(id) == "vent-step";
        level.ResumeAt(bathroom ? CP::Bathroom : CP::Kitchen);
        // Isolate each support's lifetime from neighbouring furniture and the ceiling trap.
        for (const char *other : {"microwave", "bath-shelf", "vent-step", "shower", "shower-trip", "chair-front", "kitchen-table",
                                  "kitchen-island", "kitchen-cabinet", "kitchen-counter", "kitchen-sink", "dishwasher",
                                  "bait-kitchen-light", "kitchen-light"})
            if (std::string_view(other) != id) level.Objects().Deactivate(other);
        auto *object = level.Objects().Get(id);
        const auto surface = object->CollisionBounds();
        auto &player = const_cast<Player &>(level.GetPlayer());
        const auto stand = [&] {
            player.Reset({surface.x + (surface.width - player.StandingBounds().width) / 2,
                          surface.y - player.StandingBounds().height});
        };
        stand();
        Wait(level, config, 0.75f, dt);
        Check(object->IsActive() && object->State() == "rattle", "Furniture did not warn before breaking");
        player.Reset(bathroom ? Vector2{408, 160} : Vector2{800, 343});
        Wait(level, config, 0.25f, dt);
        Check(object->IsActive() && object->State() == "idle", "Unloaded furniture kept shaking or broke");
        stand();
        Wait(level, config, 0.75f, dt);
        Check(!object->IsActive(), "Accumulated standing time did not remove furniture support");
        Wait(level, config, 0.65f, dt);
        Check(level.IsDying() && level.GetPlayer().LastDamageSource().starts_with("water"),
              "Collapsed furniture continued supporting the player above water");
        level.Update(2.01f, {}, config);
        Check(object->IsActive() && object->State() == "idle", "A checkpoint retry did not restore fragile furniture");
    }
}

void TestShower(float dt)
{
    auto config = HouseConfig();
    config.charactersPerSecond = 40;
    // Packaged movement values: the existing route uses the 1.5x crouch jump.
    config.jumpSpeed = 620;
    config.crouchJumpMultiplier = 1.5f;
    Level0 level;
    level.Reset(config);
    level.ResumeAt(CP::Bathroom);
    auto &player = const_cast<Player &>(level.GetPlayer());
    player.Reset({503, 137});
    for (int frame = 0; frame < static_cast<int>(0.25f / dt) && !level.IsDying(); ++frame)
        level.Update(dt, {.move = 1}, config);
    Check(level.IsDying() && player.LastDamageSource() == "shower-trip" &&
          DeathEffect::FromSource(player.LastDamageSource()) == DeathKind::Trip,
          "Touching the shower did not cause a trip death");
    Check(level.Dialogue().Text() == "I forgot comp sci students were allergic to showers." &&
          !level.Dialogue().IsComplete(), "Shower death dialogue skipped the typewriter");
    const auto sounds = level.TakeSoundRequests();
    Check(std::any_of(sounds.begin(), sounds.end(), [](const auto &sound) { return sound.id == "death_trip"; }),
          "Shower death did not use the trip sound");
    level.Update(2.01f, {}, config);
    Check(!level.IsDying() && level.Checkpoint() == CP::Bathroom,
          "The shower death did not return the player to the bathroom checkpoint");
    const auto shelf = level.Objects().Get("bath-shelf")->CollisionBounds();
    player.Reset({492, 139}); // feet on the sink; the shower remains in its original position
    level.Update(dt, {}, config);
    level.Update(dt, {.jump = true, .duck = true}, config);
    bool landed = false;
    for (int frame = 0; frame < static_cast<int>(1 / dt) && !level.IsDying(); ++frame) {
        const auto body = player.Bounds();
        level.Update(dt, {.move = body.x < 564 ? 1.0f : 0.0f}, config);
        const auto feet = player.Bounds();
        if (player.Grounded() && test::Near(feet.y + feet.height, shelf.y, 0.5f)) { landed = true; break; }
    }
    Check(landed && !level.IsDying(), "The original bathroom crouch jump could not clear the lethal shower");
    level.ResumeAt(CP::Bathroom);
    player.Reset({528, 105});
    for (int frame = 0; frame < static_cast<int>(0.15f / dt) && !level.IsDying(); ++frame)
        level.Update(dt, {}, config);
    Check(level.IsDying() && player.LastDamageSource() == "shower-trip", "Landing on the shower did not trip the player");
    level.Update(2.01f, {}, config);
    config.invincible = true;
    player.Reset({503, 137});
    level.Update(0.1f, {.move = 1}, config);
    Check(!level.IsDying(), "The shower trap ignored invincibility");
}

void TestKitchenLight(float dt)
{
    const auto config = HouseConfig();
    Level0 level;
    level.Reset(config);
    level.ResumeAt(CP::Kitchen);
    auto &player = const_cast<Player &>(level.GetPlayer());
    const auto fridge = level.Objects().Get("fridge")->CollisionBounds();
    player.Reset({fridge.x, fridge.y - 32});
    level.Update(dt, {}, config);
    Wait(level, config, 0.7f, dt);
    Check(!level.Objects().IsActive("kitchen-light"), "The kitchen light still triggered on the fridge landing");
    const auto table = level.Objects().Get("kitchen-table")->CollisionBounds();
    const auto light = level.Objects().Get("kitchen-fixture")->Bounds();
    Check(light.x + light.width > table.x && light.x < table.x + table.width,
          "The kitchen light was not moved above the dining table");
    player.Reset({table.x + 8, table.y - 32});
    level.Update(dt, {}, config);
    Check(level.Objects().Get("kitchen-fixture")->State() == "rattle", "Approaching the table did not bait the relocated light");
    // Walk from the baited table onto the chair before the light falls.
    auto *chair = level.Objects().Get("chair-front");
    const auto seat = chair->CollisionBounds();
    bool reachedChair = false;
    for (int frame = 0; frame < static_cast<int>(0.6f / dt) && !level.IsDying(); ++frame) {
        const auto body = player.Bounds();
        level.Update(dt, {.move = body.x < seat.x ? 1.0f : 0.0f}, config);
        const auto feet = player.Bounds();
        if (player.Grounded() && test::Near(feet.y + feet.height, seat.y, 0.5f) && feet.x >= seat.x) {
            reachedChair = true;
            break;
        }
    }
    Check(reachedChair && !level.IsDying(), "The player could not dodge the falling light onto the remaining chair");
    Wait(level, config, 0.7f, dt);
    Check(!level.IsDying() && !level.Objects().IsActive("kitchen-light") &&
          !level.Objects().IsActive("kitchen-fixture") && level.Objects().Get("kitchen-light")->Position().y > 380 && chair->IsActive(),
          "The remaining chair did not provide a safe spot while the light fell onto the table");
    Wait(level, config, 0.9f, dt);
    Check(!chair->IsActive() && level.IsDying() && player.LastDamageSource() == "water-kitchen",
          "The chair used to dodge the light stopped breaking under sustained load");
}

void TestLivingRoomCheckpoint(float dt)
{
    const auto config = HouseConfig();
    Level0 level;
    level.Reset(config);
    level.ResumeAt(CP::Kitchen);
    auto &player = const_cast<Player &>(level.GetPlayer());
    // Clear the actual doorway, but stay short of the old x=552 threshold.
    player.Reset({555, 384});
    level.Update(dt, {}, config);
    Check(level.Checkpoint() == CP::LivingRoom && !level.IsDying(), "Fully entering the living room did not save its checkpoint");
    level.Objects().Spawn({.id = "test-living-hazard", .collision = CollisionType::Hazard,
                           .position = {540, 380}, .size = {32, 36}});
    level.Update(dt, {}, config);
    Check(level.IsDying(), "Living-room checkpoint fixture did not die");
    level.Update(2.01f, {}, config);
    Check(level.Checkpoint() == CP::LivingRoom && test::Near(player.Position().x, 552),
          "A living-room death returned the player to the vent");
    level.Objects().Remove("test-living-hazard");

    level.ResumeAt(CP::Kitchen);
    player.Reset({568, 353}); // still overlaps the doorway; must not save yet
    level.Update(0, {}, config);
    Check(level.Checkpoint() == CP::Kitchen, "A partial doorway overlap saved the living-room checkpoint");
    // Reproduce death in the same physics frame that crosses into the room.
    player.Reset({557, 384});
    level.Objects().Spawn({.id = "test-living-hazard", .collision = CollisionType::Hazard,
                           .position = {539, 380}, .size = {16, 36}});
    level.Update(0.1f, {.move = -1}, config);
    Check(level.IsDying() && level.Checkpoint() == CP::LivingRoom,
          "A fatal first frame inside the living room lost the checkpoint");
}

void TestGarageCheckpoint(float dt)
{
    const auto config = HouseConfig();
    Level0 level;
    level.Reset(config);
    level.ResumeAt(CP::LivingRoom);
    auto &player = const_cast<Player &>(level.GetPlayer());
    player.Reset({271, 384}); // inside the garage, before the old x=280 threshold
    level.Update(dt, {}, config);
    Check(level.Checkpoint() == CP::Garage && !level.IsDying(), "Fully entering the garage did not save its checkpoint");
    level.Objects().Spawn({.id = "test-garage-hazard", .collision = CollisionType::Hazard,
                           .position = {269, 384}, .size = {16, 32}});
    level.Update(dt, {}, config);
    Check(level.IsDying(), "Garage checkpoint fixture did not die");
    level.Update(2.01f, {}, config);
    Check(level.Checkpoint() == CP::Garage && test::Near(player.Position().x, 270),
          "A garage death returned the player to the living room");
    level.Objects().Remove("test-garage-hazard");

    level.ResumeAt(CP::LivingRoom);
    player.Reset({273, 384}); // right edge still crosses the garage doorway
    level.Update(0, {}, config);
    Check(level.Checkpoint() == CP::LivingRoom, "A partial garage doorway overlap saved its checkpoint");
    level.Objects().Spawn({.id = "test-garage-hazard", .collision = CollisionType::Hazard,
                           .position = {253, 380}, .size = {16, 36}});
    level.Update(0.1f, {.move = -1}, config);
    Check(level.IsDying() && level.Checkpoint() == CP::Garage,
          "A fatal first frame inside the garage lost the checkpoint");

    auto save = config;
    save.gameStarted = true;
    save.tutorialCheckpoint = CP::LivingRoom;
    Game game(save);
    game.Update(0, test::ClickAction(game, ActionKind::ContinueGame));
    auto *house = dynamic_cast<Level0 *>(const_cast<Level *>(game.ActiveLevel()));
    Check(house != nullptr, "Garage checkpoint save fixture did not load the house");
    const_cast<Player &>(house->GetPlayer()).Reset({271, 384});
    game.Update(dt, {});
    Check(save.tutorialCheckpoint == CP::Garage, "Entering the garage did not update the saved checkpoint");
    Game continued(save);
    continued.Update(0, test::ClickAction(continued, ActionKind::ContinueGame));
    const auto *resumed = dynamic_cast<const Level0 *>(continued.ActiveLevel());
    Check(resumed && resumed->Checkpoint() == CP::Garage && test::Near(resumed->GetPlayer().Position().x, 270),
          "Continue did not restore the saved garage checkpoint");
}

void TestKitchenBacktracking(float dt)
{
    const auto config = HouseConfig();
    for (const auto point : {CP::Kitchen, CP::LivingRoom}) {
        Level0 level;
        level.Reset(config);
        level.ResumeAt(point);
        auto &player = const_cast<Player &>(level.GetPlayer());
        const auto place = [&](float x) {
            if (point == CP::Kitchen) player.ResetCrouched({x, 48}, 16);
            else player.Reset({x, 297});
        };
        place(point == CP::Kitchen ? 736 : 632);
        Wait(level, config, 0.5f, dt);
        Check(!level.IsDying(), "Kitchen backtracking still punished the newly allowed space");
        place(720);
        level.Update(0, {}, config);
        Check(!level.IsDying(), "Standing exactly on the kitchen retreat boundary triggered the Entity");
        place(point == CP::Kitchen ? 704 : 721);
        level.Update(0, {}, config);
        if (point == CP::Kitchen) {
            Check(!level.IsDying() && !level.Objects().IsActive("vent-anvil"),
                  "Retreating inside the vent triggered a punishment");
            player.Reset({620, 64});
            level.Update(0, {}, config);
            Check(!level.IsDying() && level.Objects().IsActive("vent-anvil"),
                  "Leaving the vent did not launch the punishment anvil");
        } else {
            Check(level.IsDying() && player.LastDamageSource() == "entity-backtrack",
                  "Crossing the living-room retreat boundary did not trigger the Entity");
        }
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
            const auto beforeHint = level.CurrentDialogueId();
            StandAtDoor(level, config, id);
            Check(level.CurrentDialogueId() != beforeHint, "Approaching a locked door did not give a hint");
            const auto hint = level.CurrentDialogueId();
            level.Update(0, {.interact = true}, config);
            Check(level.CurrentDialogueId() == hint, "Standing at a locked door repeated the hint");
            Check(!level.IsDying() && !level.IsComplete() &&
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
            const auto beforeKey = level.CurrentDialogueId();
            player.SetPosition({96, 368});
            level.Update(0, {}, config);
            Check(level.CurrentDialogueId() != beforeKey && level.Dialogue().Text().find("E") != std::string::npos,
                  "Collecting the key did not give the interaction hint");
            const auto sounds = level.TakeSoundRequests();
            Check(!level.Objects().IsActive("key-pocket") &&
                  std::any_of(sounds.begin(), sounds.end(), [](const auto &sound) { return sound.id == "key_get"; }),
                  "The door fixture did not collect the key");
            const auto exit = level.Objects().Get("exit-garage")->Bounds();
            player.SetPosition({exit.x + (exit.width - player.Bounds().width) / 2, 416 - player.Bounds().height});
            level.Update(0, {}, config);
            level.Update(dt, {.interact = true}, config);
            Check(level.Objects().Get("side-door")->State() == "open" && !level.IsComplete(),
                  "The first E press must unlock the door without leaving");
            Check(level.Dialogue().Text().find("Press E again") != std::string::npos,
                  "Opening the correct door did not remind the player to press E again");
            const auto doorSounds = level.TakeSoundRequests();
            Check(std::count_if(doorSounds.begin(), doorSounds.end(), [](const auto &sound) { return sound.id == "door_open"; }) == 1,
                  "Opening the Level 0 exit did not play exactly one door sound");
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
            const auto doorSounds = level.TakeSoundRequests();
            Check(std::count_if(doorSounds.begin(), doorSounds.end(), [&](const auto &sound) {
                      return sound.id == (garage ? "door_open_garage" : "door_open");
                  }) == 1, "Opening a Level 0 bait door did not play its door sound exactly once");
            Check(level.Objects().IsActive(garage ? "garage-door-gas" : "side-gas") &&
                  !level.Objects().IsActive(garage ? "side-gas" : "garage-door-gas") &&
                  test::Near(level.GetPlayer().Position().x, position.x) &&
                  test::Near(level.GetPlayer().Position().y, position.y),
                  "Wrong door teleported the player or revealed gas at the other door");
            level.Update(2.01f, {}, config);
            StandAtDoor(level, config, id);
            level.Update(0, {.interact = true}, config);
            Check(!level.IsDying() && level.Objects().Get(id)->State() != "open",
                  "A respawn retained the old key");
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
    for (const int fps : {30, 60, 144}) {
        const float dt = 1.0f / fps;
        TestKitchenDrop(dt);
        TestMicrowave(dt);
        TestFragileFurniture(dt);
        TestShower(dt);
        TestLivingRoomCheckpoint(dt);
        TestKitchenLight(dt);
        TestGarageCheckpoint(dt);
        TestKitchenBacktracking(dt);
    }
}
}
