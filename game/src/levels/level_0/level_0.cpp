#include "levels/level_0/level_0.h"

#include <cmath>
#include <algorithm>

namespace rage {
    namespace {
        using CP = TutorialCheckpoint;
        constexpr float kitchenRetreatX = 720.0f;
        constexpr float ventAnvilFallSpeed = 1600.0f;

        bool OnScreen(Rectangle bounds, const Camera2D &camera)
        {
            const float width = worldViewport.width / camera.zoom, height = worldViewport.height / camera.zoom;
            return CheckCollisionRecs(bounds, {camera.target.x - width / 2, camera.target.y - height / 2, width, height});
        }

        GameObjectDefinition Trigger(const char *id, Rectangle b, bool active = true)
        {
            return {.id = id, .type = ObjectType::Trigger, .collision = CollisionType::Trigger,
                    .position = {b.x, b.y}, .size = {b.width, b.height}, .active = active};
        }

        GameObjectDefinition Hazard(const char *id, Rectangle b, bool active = true)
        {
            return {.id = id, .type = ObjectType::Hazard, .collision = CollisionType::Hazard,
                    .position = {b.x, b.y}, .size = {b.width, b.height}, .active = active};
        }

        // Art stays at its frame size; only the opaque supporting surface collides.
        GameObjectDefinition Fixture(const char *id, Rectangle art, Rectangle collision)
        {
            auto object = SolidPlatform(id, art, "");
            object.collisionOffset = {collision.x, collision.y};
            object.collisionSize = {collision.width, collision.height};
            return object;
        }

        GameObjectDefinition Falling(const char *id, Rectangle b, float distance)
        {
            auto object = Hazard(id, b, false);
            object.falls = true;
            object.velocity.y = 480;
            object.range.y = distance;
            object.collideWithEnvironment = true;
            return object;
        }

        GameObjectDefinition Fireball(const char *id)
        {
            auto object = Hazard(id, {354, 396, 12, 12}, false); // the monster's mouth
            object.collisionOffset = {3, 3};
            object.collisionSize = {6, 6};
            object.velocity = {132, 0};
            return object;
        }

        Vector2 SafeSpawn(CP point)
        {
            switch (point) {
                case CP::Refreshed: return {80, 160};
                case CP::Bathroom: return {408, 160};
                case CP::Kitchen: return {808, 48};
                case CP::LivingRoom: return {552, 384};
                case CP::Garage: return {270, 384}; // floor between the workbench and the doorway wall
                // The hidden player anchors the opening camera at the awake position.
                default: return {80, 160};
            }
        }
    }

    const LevelDefinition &Level0Definition()
    {
        static const LevelDefinition definition{
            .id = LevelId::Level0, .title = "Tutorial",
            .intro = {.text = ""},
            .accent = {108, 181, 170, 255}, .backdrop = ArtId::Level0,
            .world = {-240, -96, 1136, 544}, .spawn = SafeSpawn(CP::Bed),
            .objects = {
                // This one stepped floor is also the downstairs roof.
                // Both roof sections share their outer top; the vent has a lower underside.
                SolidPlatform("house-roof", {-240, -96, 920, 136}, ""),
                SolidPlatform("vent-roof", {680, -96, 216, 152}, ""),
                SolidPlatform("upstairs-floor", {-240, 192, 888, 32}, ""),
                SolidPlatform("bedroom-left-wall", {0, 80, 16, 112}, ""),
                SolidPlatform("bedroom-ceiling", {0, 40, 220, 40}, ""), // lowers the bedroom ceiling to y 80
                Fixture("bed", {16, 160, 48, 32}, {0, 22, 44, 10}), // against the left wall; hitbox is the empty mattress
                ArtObject("sleeper", {42, 162, 32, 16}, ""),
                Fixture("laundry-blue", {136, 176, 16, 16}, {0, 7, 16, 9}),
                Fixture("laundry-red", {188, 160, 32, 32}, {0, 7, 25, 25}), // storage shelf; hitbox is the shelf itself
                ArtObject("entity", {0, 0, 32, 48}, ""),
                // Walls above the doorways; the 48px gap below fits the 32px player.
                SolidPlatform("door-wall-bedroom", {220, 40, 8, 104}, ""),
                SolidPlatform("door-wall-bathroom", {396, 40, 8, 104}, ""),
                Trigger("bait-hall-light", {288, 80, 24, 112}),
                // Hall ceiling, flush with the top of the light.
                SolidPlatform("hall-ceiling", {224, 40, 176, 64}, ""),
                ArtObject("hall-fixture", {288, 104, 24, 6}, ""),
                Falling("hall-light", {288, 104, 24, 6}, 82),
                ArtObject("hall-leak", {336, 186, 104, 6}, ""), // reaches the bath water at x 440
                Trigger("enter-bathroom", {400, 80, 24, 112}),
                // Slightly surrounds the opaque shower so touching any side trips the player.
                Hazard("shower-trip", {519.5f, 138.5f, 33, 54}),
                Hazard("water-bath", {440, 186, 208, 6}),
                Fixture("toilet", {448, 160, 16, 32}, {0, 5, 15, 27}),
                Fixture("sink", {480, 160, 32, 32}, {7, 11, 19, 21}), // standing on the floor (y 192)
                Fixture("shower", {520, 128, 32, 64}, {0, 11, 32, 53}),
                Fixture("bath-shelf", {560, 100, 32, 16}, {0, 12, 32, 4}),
                Fixture("vent-step", {604, 96, 32, 32}, {0, 0, 32, 4}),
                SolidPlatform("vent-floor", {648, 80, 184, 144}, ""),
                Trigger("enter-kitchen", {800, 32, 32, 48}),
                // Drop through the ceiling from above the camera onto the upstairs floor.
                {.id = "vent-anvil", .type = ObjectType::Hazard, .collision = CollisionType::Hazard,
                 .position = {610, -80}, .size = {36, 16}, .velocity = {0, ventAnvilFallSpeed}, .range = {0, 256},
                 .falls = true, .active = false},
                SolidPlatform("downstairs-floor", {-240, 416, 1136, 32}, ""),
                Hazard("water-kitchen", {576, 410, 320, 6}),
                // A notch below the vent gives room to steer left during the fall.
                SolidPlatform("kitchen-ceiling", {576, 224, 224, 48}, ""),
                SolidPlatform("living-ceiling", {296, 224, 280, 48}, ""),
                // Doorway between the kitchen and living room; 64px gap clears the counter.
                SolidPlatform("door-wall-kitchen", {572, 224, 8, 128}, ""),
                // The shaft opens left below the vent; steer onto the offset fridge before the flood.
                SolidPlatform("kitchen-right-wall", {868, 56, 28, 360}, ""),
                // Garage/living room wall with a doorway at the floor (y 368-416).
                SolidPlatform("garage-wall", {288, 224, 8, 144}, ""),
                // Garage ceiling sits just above the garage door. The exit hallway to its left
                // matches the upstairs hall (88px tall), with a door frame between them.
                SolidPlatform("garage-ceiling", {-104, 224, 392, 88}, ""),
                SolidPlatform("exit-ceiling", {-224, 224, 120, 104}, ""),
                SolidPlatform("exit-door-frame", {-112, 224, 8, 144}, ""),
                SolidPlatform("exit-left-wall", {-240, 224, 16, 192}, ""),
                // Coloured edges of walls, floors and ceilings where they face a room (10px).
                // The rest of each structure piece is filled #131313 in DrawWorld.
                ArtObject("trim-ceiling-house-roof", {396, 30, 252, 10}, ""),
                // Vent edges (metal). "left"/"right" is which side of the room the wall is on;
                // left walls draw the wall tile mirrored.
                ArtObject("trim-ceiling-vent-1", {648, 30, 32, 10}, ""),
                ArtObject("trim-ceiling-vent-2", {680, 46, 188, 10}, ""),
                // Floor edges are split per room (split in the middle of each doorway) so each
                // room can have its own floor tile: trim_floor_<room>, falling back to trim_floor.
                ArtObject("trim-floor-bedroom", {16, 192, 208, 10}, ""),
                ArtObject("trim-floor-hall", {224, 192, 176, 10}, ""),
                ArtObject("trim-floor-bathroom", {400, 192, 248, 10}, ""),
                ArtObject("trim-ceiling-door-wall-bedroom", {220, 134, 8, 10}, ""),
                ArtObject("trim-ceiling-door-wall-bathroom-hall", {396, 134, 4, 10}, ""),
                ArtObject("trim-ceiling-door-wall-bathroom-bath", {400, 134, 4, 10}, ""),
                ArtObject("trim-ceiling-hall-ceiling", {228, 94, 168, 10}, ""),
                ArtObject("trim-floor-vent", {648, 80, 184, 10}, ""),
                ArtObject("trim-floor-exit", {-224, 416, 116, 10}, ""),
                ArtObject("trim-floor-garage", {-108, 416, 400, 10}, ""),
                ArtObject("trim-floor-living", {292, 416, 284, 10}, ""),
                ArtObject("trim-floor-kitchen", {576, 416, 292, 10}, ""),
                ArtObject("trim-ceiling-kitchen-ceiling", {576, 262, 224, 10}, ""),
                ArtObject("trim-ceiling-living-ceiling", {288, 262, 288, 10}, ""),
                ArtObject("trim-ceiling-door-wall-kitchen-living", {572, 342, 4, 10}, ""),
                ArtObject("trim-ceiling-door-wall-kitchen-kitchen", {576, 342, 4, 10}, ""),
                ArtObject("trim-ceiling-garage-wall-garage", {288, 358, 4, 10}, ""),
                ArtObject("trim-ceiling-garage-wall-living", {292, 358, 4, 10}, ""),
                ArtObject("trim-ceiling-garage-ceiling", {-112, 302, 400, 10}, ""),
                ArtObject("trim-ceiling-exit-ceiling", {-224, 318, 112, 10}, ""),
                ArtObject("trim-ceiling-exit-door-frame-exit", {-112, 358, 4, 10}, ""),
                ArtObject("trim-ceiling-exit-door-frame-garage", {-108, 358, 4, 10}, ""),
                ArtObject("trim-ceiling-bedroom-ceiling", {16, 70, 212, 10}, ""),
                ArtObject("trim-wall-vent-right-1", {680, 40, 10, 16}, ""),
                ArtObject("trim-wall-bedroom-left-1", {6, 80, 10, 112}, ""),
                ArtObject("trim-wall-bedroom-right-1", {220, 80, 8, 24}, ""), // full width beside the hall ceiling
                ArtObject("trim-wall-bedroom-right-2", {220, 104, 4, 40}, ""),
                ArtObject("trim-wall-hall-left-1", {224, 104, 4, 40}, ""),
                ArtObject("trim-wall-hall-right-1", {396, 104, 4, 40}, ""),
                ArtObject("trim-wall-bathroom-left-1", {400, 104, 4, 40}, ""),
                ArtObject("trim-wall-bathroom-left-2", {396, 40, 8, 64}, ""), // full width beside the hall ceiling
                ArtObject("trim-wall-bathroom-right-1", {648, 90, 10, 102}, ""),
                ArtObject("trim-wall-vent-left-1", {822, 80, 10, 144}, ""),
                ArtObject("trim-ceiling-vent-drop", {800, 214, 32, 10}, ""),
                ArtObject("trim-wall-vent-left-2", {790, 224, 10, 48}, ""),
                ArtObject("trim-wall-living-right-1", {572, 272, 4, 80}, ""),
                ArtObject("trim-wall-kitchen-left-1", {576, 272, 4, 80}, ""),
                // The shaft wall is vent metal down to the kitchen ceiling, kitchen wall below it.
                ArtObject("trim-wall-vent-right-2", {868, 56, 10, 216}, ""),
                ArtObject("trim-wall-kitchen-right-1", {868, 272, 10, 144}, ""),
                ArtObject("trim-wall-garage-right-1", {288, 312, 4, 56}, ""),
                ArtObject("trim-wall-living-left-1", {292, 312, 4, 56}, ""),
                ArtObject("trim-wall-living-left-2", {288, 272, 8, 40}, ""), // full width beside the garage ceiling
                ArtObject("trim-wall-exit-right-1", {-112, 328, 4, 40}, ""),
                ArtObject("trim-wall-garage-left-2", {-108, 328, 4, 40}, ""),
                ArtObject("trim-wall-garage-left-3", {-112, 312, 8, 16}, ""), // full width beside the exit ceiling
                ArtObject("trim-wall-exit-left-1", {-234, 328, 10, 88}, ""),
                ArtObject("trim-corner-1", {-234, 318, 10, 10}, ""),
                ArtObject("trim-corner-2", {-234, 416, 10, 10}, ""),
                ArtObject("trim-corner-5", {6, 70, 10, 10}, ""),
                ArtObject("trim-corner-6", {6, 192, 10, 10}, ""),
                ArtObject("trim-corner-12", {400, 30, 4, 10}, ""),
                ArtObject("trim-corner-15", {648, 192, 10, 10}, ""),
                ArtObject("trim-corner-16", {680, 30, 10, 10}, ""),
                ArtObject("trim-corner-17", {868, 46, 10, 10}, ""),
                ArtObject("trim-corner-18", {868, 416, 10, 10}, ""),
                // Staggered landings, right to left. The fridge leaves open water under the shaft.
                Fixture("fridge", {792, 368, 32, 48}, {4, 7, 24, 41}),
                Fixture("stove", {752, 352, 32, 32}, {5, 5, 22, 27}),
                // The chair sits clear of the light's right edge, close enough to dodge onto.
                Fixture("chair-front", {740, 384, 16, 32}, {0, 19, 16, 13}),
                Fixture("kitchen-table", {700, 400, 32, 16}, {0, 0, 32, 16}),
                Fixture("dishwasher", {672, 346, 32, 32}, {4, 10, 24, 22}),
                // The microwave rests on a cupboard, leaving a landing after it explodes.
                Fixture("microwave", {632, 324, 32, 16}, {6, 5, 20, 11}),
                Fixture("kitchen-island", {624, 340, 32, 32}, {5, 11, 23, 21}),
                Fixture("kitchen-cabinet", {600, 322, 16, 32}, {2, 10, 12, 22}),
                // Low route under the cupboards.
                Fixture("kitchen-sink", {640, 384, 48, 32}, {5, 11, 39, 21}), // standing on the floor (y 416)
                Fixture("kitchen-counter", {584, 374, 32, 32}, {5, 11, 23, 21}),
                ArtObject("toaster", {844, 406, 12, 10}, ""), // the failed vent landing is electrified
                Trigger("bait-kitchen-light", {708, 352, 32, 64}),
                ArtObject("kitchen-fixture", {712, 272, 24, 6}, ""),
                Falling("kitchen-light", {712, 272, 24, 6}, 138),
                Trigger("enter-living", {552, 352, 24, 64}),
                // The chimney is background scenery. The burning hearth blocks the floor route.
                // 48x48 fireplace monster, just left of the last fire pillar. Its brick body is
                // solid; jump on top (29px up) to get past while it spits fireballs.
                Fixture("fireplace", {320, 368, 48, 48}, {2, 1, 44, 47}), // up to the chimney top
                Hazard("hearth-embers", {322, 376, 44, 40}, false), // unused now; kept for its stand-in
                Hazard("fire-pillar-a", {508, 336, 12, 80}, false),
                Hazard("fire-pillar-b", {448, 336, 12, 80}, false),
                Hazard("fire-pillar-c", {392, 336, 12, 80}, false),
                Fireball("fireball-0"), Fireball("fireball-1"), Fireball("fireball-2"), Fireball("fireball-3"),
                Trigger("enter-garage", {280, 368, 8, 48}),
                ArtObject("gas-line", {240, 312, 48, 16}, ""), // pipe along the garage ceiling, ending at the wall
                Hazard("gas", {64, 410, 204, 6}),
                Hazard("leaking-gas", {268, 318, 14, 10}),
                Fixture("workbench", {232, 384, 32, 32}, {0, 8, 32, 24}), // tool board sits above; hitbox unchanged
                Fixture("car-right", {152, 368, 72, 48}, {6, 0, 60, 48}), // car seen from the back; flat roof
                ArtObject("car-left", {64, 368, 72, 48}, ""),
                SolidPlatform("car-roof-left", {72, 371, 20, 31}, ""),
                SolidPlatform("car-roof-middle", {92, 371, 24, 31}, ""),
                SolidPlatform("car-roof-right", {116, 371, 12, 31}, ""),
                SolidPlatform("car-chassis", {72, 402, 56, 14}, ""),
                SolidPlatform("car-return-step", {40, 392, 24, 24}, ""),
                ArtObject("car-hole", {92, 371, 24, 32}, ""), // 16x21 art at the cars' 1.5x; drawn in front of the player
                ArtObject("key-fixture", {92, 312, 24, 6}, ""),
                Falling("key-light", {92, 312, 24, 6}, 53),
                Trigger("key-pocket", {96, 392, 16, 10}, false),
                ArtObject("garage-door", {-72, 320, 80, 96}, ""),
                ArtObject("doors-trap", {-100, 368, 24, 48}, ""),
                Hazard("side-gas", {-100, 368, 24, 48}, false),
                Hazard("garage-door-gas", {-72, 368, 80, 48}, false),
                ArtObject("side-door", {-216, 368, 24, 48}, ""),
                Trigger("exit-garage", {-228, 368, 48, 48}, false),
            },
            .ceilingBoundary = false,
            .sprites = Level0Sprites(), .cameraZoom = 4, .playerSpriteScale = 1
        };
        return definition;
    }

    Level0::Level0() : Level(Level0Definition())
    {
        InstallStandIns();
        RegisterEvents();
    }

    GameConfig Level0::PlayerTuning(const GameConfig &config) const
    {
        auto tuned = config;
        tuned.standingWidth = 16;
        tuned.standingHeight = 32;
        tuned.collisionOffsetX = tuned.collisionOffsetY = 0;
        tuned.moveSpeed *= 0.5f;
        tuned.startSpeed *= 0.5f;
        tuned.jumpSpeed *= 0.6f * std::sqrt(0.5f);
        tuned.jumpStaminaCost *= 0.5f;
        tuned.crouchJumpStaminaCost *= 0.5f;
        tuned.gravity *= 0.5f;
        tuned.groundAcceleration *= 0.5f;
        tuned.counterStrafeAcceleration *= 0.5f;
        tuned.groundFriction *= 0.5f;
        return tuned;
    }

    std::string_view Level0::AmbientSound() const { return phase == Phase::Alarm ? "morning_alarm" : ""; }
    std::string Level0::MusicTrack() const { return checkpoint == CP::Bed ? "" : Level::MusicTrack(); }
    Rectangle Level0::CameraRegion() const
    {
        auto region = Definition().world;
        region.y -= cameraLift;
        const auto body = GetPlayer().Bounds();
        if (body.y + body.height <= 224 && checkpoint != CP::Garage && checkpoint != CP::LivingRoom) {
            region.x = 0;
            region.width = 896;
        } else if (exitRevealProgress < 1) {
            const float right = region.x + region.width;
            region.x = std::lerp(-104.0f, region.x, exitRevealProgress);
            region.width = right - region.x;
        }
        return region;
    }
    Vector2 Level0::CameraFocus() const
    {
        const auto focus = Level::CameraFocus();
        return {focus.x, focus.y - cameraLift};
    }
    void Level0::Tell(const std::string &text) { Say({.text = text}, DialoguePolicy::Interrupt); }
    void Level0::ResumeAt(CP point) { restartAt = point; Restart(); }

    void Level0::SetCheckpoint(CP point)
    {
        checkpoint = point;
        SetRespawnPoint(SafeSpawn(point));
        switch (point) {
            case CP::Bathroom:
                if (showerHintUnlocked)
                    Say({.text = "Hold S, Down or Shift, then press Space, W or Up to crouch jump over the shower and onto the shelf.",
                         .speedMultiplier = 0}, DialoguePolicy::Interrupt);
                else Tell("Hmmmm... I think you should try getting to the vent up there.");
                break;
            case CP::Kitchen: Tell("Making progress... Let's get through the kitchen!"); break;
            case CP::LivingRoom:
                Tell("I think there's something wrong with your furniture.");
                break;
            case CP::Garage:
                Tell("Seems like a bunch of gas leaks. We need to find a way out of here.");
                break;
            default: break;
        }
    }

    bool Level0::DebugJumpToCheckpoint(int number) {
        if (number < 1 || number > 6) return false;
        ResumeAt(static_cast<CP>(number - 1));
        return true;
    }

    void Level0::OnReset()
    {
        phase = Phase::Sleeping;
        exitRoomRevealed = false;
        exitRevealProgress = 0;
        presses = 0;
        fireClock = 0;
        fireballCooldown = 1.0f;
        lastFireballAt = -1;
        fireballInBurst = 0;
        fireballVolley = 0;
        Objects().Get("gas-line")->SetState("burst");
        hallLightDropsAt = kitchenLightDropsAt = 0;
        for (auto &furniture : fragileFurniture) furniture = {.id = furniture.id};
        furnitureDebris.Clear();
        microwaveBlastAge = -1;
        deathQuip.reset();
        hasKey = garageUnlocked = exitQueued = stoodOnCar = lightDropped = roofBroken = false;
        lockedDoorHints.fill(false);
        bedroomCrouchHint = false;
        ventTrapDropped = false;
        enteredVent = restartAt == CP::Kitchen;
        phaseStart = entityUntil = 0;
        wakePrompt.Reset();
        notification.clear();
        notificationUntil = doorOpenedAt = 0;
        Objects().Get("car-hole")->SetActive(false);
        Objects().Get("entity")->SetActive(false);
        SetCheckpoint(restartAt);
        restartAt = CP::Bed;
        if (checkpoint == CP::Bed) MutablePlayer().EmptyStamina();
        if (checkpoint != CP::Bed) {
            phase = Phase::Exploring;
            DeactivateObject("sleeper");
            MutablePlayer().Reset(RespawnPoint());
            if (checkpoint == CP::Kitchen) MutablePlayer().ResetCrouched(RespawnPoint(), 16);
        }
    }

    void Level0::Fail(const char *source, const std::string &quip) { deathQuip = quip; Die(source); }
    void Level0::OnPlayerDeath()
    {
        // Fatal physics can precede OnUpdate: save a room the player has fully entered.
        UpdateRoomCheckpoints();
        if (deathQuip) { Tell(*deathQuip); deathQuip.reset(); return; }
        const auto &source = GetPlayer().LastDamageSource();
        if (source == "shower-trip") {
            showerHintUnlocked = true;
            Tell("I forgot comp sci students were allergic to showers.");
            return;
        }
        if (source == "microwave-explosion") {
            Tell(RandomDialogue({
                "I think you need a new microwave.",
                "Pretty sure that was the wrong cooking setting.",
                "Well, at least breakfast is ready."
            }));
            return;
        }
        if (source.starts_with("entity-") || source == "bedroom-trip") { Tell(""); return; }
        if (GetPlayer().Exhausted()) { Tell(RandomStaminaDeathDialogue()); return; }
        const bool hitByLight = source == "hall-light" || source == "kitchen-light" || source == "key-light";
        if (hitByLight || source == "vent-anvil") {
            std::vector<std::string> options{
                "HEADS UP- oh, too late.",
                "Maybe you should try dodging next time.",
                "Just don't get hit in the head bruh.",
                "Man, you suck at this.",
                "Maybe try moving your head out of the way?"
            };
            if (hitByLight) options.push_back("That was a very expensive light bulb.");
            Tell(RandomDialogue(options));
        }
        else if (source.starts_with("water")) {
            Tell(RandomDialogue({
                "Swimming in electric water typically doesn't bode well.",
                "Water and electricity. What a great combination.",
                "You look fully charged now."
            }));
        }
        else if (source.starts_with("fire")) {
            std::vector<std::string> options{
                "You're cooked.",
                "Roasted!",
                "The fireplace is supposed to warm the room, not you."
            };
            if (source.starts_with("fireball-"))
                options.push_back("Nice reflexes. The fireball really had to work for that one.");
            Tell(RandomDialogue(options));
        }
        else if (source == "gas") {
            Tell(RandomDialogue({
                "Fun Fact: Humans breathe oxygen.",
                "Maybe don't inhale the mystery gas?",
                "Ah yes, the forbidden air."
            }));
        }
        else {
            Tell(RandomDialogue({
                "GG...",
                "Embarrassing.",
                "Aw hell nah.",
                "I was expecting a little more from you.",
                "Did you do that on purpose?"
            }));
        }
    }

    void Level0::OnTrigger(GameObject &object)
    {
        if (phase != Phase::Exploring) return;
        const auto &id = object.Id();
        if (id == "enter-bathroom" && checkpoint == CP::Refreshed) SetCheckpoint(CP::Bathroom);
        else if (id == "enter-kitchen" && checkpoint == CP::Bathroom) SetCheckpoint(CP::Kitchen);
        else if (id == "key-pocket" && roofBroken && !hasKey) {
            hasKey = true;
            DeactivateObject("key-pocket");
            RequestSound("key_get");
            Notify("Key get!");
            Tell(RandomDialogue({
                "You found the key! Now find a door and press E.",
                "A key! Surely ONE of those doors leads outside. Press E to try."
            }));
        }
    }

    void Level0::UpdateEnvironment(float dt)
    {
        furnitureDebris.Update(dt);
        if (microwaveBlastAge >= 0) microwaveBlastAge += dt;
        UpdateFragileFurniture(dt);
        fireClock = std::fmod(fireClock + dt, 3.6f);
        const auto burn = [&](const char *id, float start) {
            auto *fire = Objects().Get(id);
            const bool burning = fireClock >= start && fireClock < start + 1.1f;
            if (burning && !fire->IsActive() && OnScreen(fire->Bounds(), Camera())) RequestSound("fire");
            fire->SetActive(burning);
        };
        burn("fire-pillar-a", 0.5f);
        burn("fire-pillar-b", 1.25f);
        burn("fire-pillar-c", 2.0f);
        UpdateFireplace(dt);
    }

    void Level0::UpdateFragileFurniture(float dt)
    {
        const auto body = GetPlayer().Bounds();
        for (auto &furniture : fragileFurniture) {
            auto *object = Objects().Get(furniture.id);
            const float floor = object->Bounds().y < 224 ? 192.0f : 416.0f;
            if (furniture.falling) {
                furniture.drop += furniture.speed * dt + 400 * dt * dt;
                furniture.speed += 800 * dt;
                auto bounds = object->Bounds();
                bounds.y += furniture.drop;
                if (bounds.y + bounds.height >= floor) {
                    bounds.y = floor - bounds.height;
                    furnitureDebris.Burst(bounds, {112, 69, 59, 255}, floor);
                    furniture.falling = false;
                }
                continue;
            }
            if (!object->IsActive()) continue;
            const auto surface = object->CollisionBounds();
            const bool loaded = !IsDying() && phase == Phase::Exploring && GetPlayer().Grounded() &&
                std::abs(body.y + body.height - surface.y) <= 0.5f &&
                body.x + body.width > surface.x && body.x < surface.x + surface.width;
            if (!loaded) {
                object->SetState("idle");
                continue;
            }
            furniture.loadSeconds += dt;
            if (furniture.loadSeconds >= furnitureWarningSeconds) object->SetState("rattle");
            if (furniture.loadSeconds < furnitureBreakSeconds) continue;
            // Remove support immediately; the detached sprite continues falling without carrying the player.
            DeactivateObject(furniture.id);
            object->SetState("idle");
            furniture.falling = true;
            furniture.speed = 40;
            furnitureDebris.Burst(object->CollisionBounds(), {112, 69, 59, 255}, floor);
            RequestSound("light_break");
        }
    }

    bool Level0::MicrowaveInReach() const
    {
        const auto *microwave = Objects().Get("microwave");
        if (phase != Phase::Exploring || IsDying() || !microwave->IsActive() || !GetPlayer().Grounded()) return false;
        const auto b = microwave->CollisionBounds();
        const auto body = GetPlayer().Bounds();
        const bool onTop = std::abs(body.y + body.height - b.y) <= 0.5f &&
            body.x + body.width > b.x && body.x < b.x + b.width;
        const float gap = std::max(b.x - (body.x + body.width), body.x - (b.x + b.width));
        const bool alongside = gap >= -0.5f && gap <= 2 && body.y < b.y + b.height && body.y + body.height > b.y;
        return onTop || alongside;
    }

    void Level0::ExplodeMicrowave()
    {
        microwaveBlastAge = 0;
        ShatterObject("microwave", {191, 210, 211, 255}, 416);
        RequestSound("fireball");
        RequestSound("light_break");
        if (IsInvincible()) Tell("I think you need a new microwave.");
        else Die("microwave-explosion");
    }

    void Level0::UpdateRoomCheckpoints()
    {
        if (phase != Phase::Exploring) return;
        const auto body = GetPlayer().Bounds();
        const float right = body.x + body.width;
        const float feet = body.y + body.height;
        const float livingDoorway = Objects().Get("door-wall-kitchen")->Bounds().x;
        const float garageDoorway = Objects().Get("garage-wall")->Bounds().x;
        if (checkpoint == CP::Kitchen && right <= livingDoorway + 0.01f &&
            body.x >= 296 && body.y >= 272 && feet <= 416.01f)
            SetCheckpoint(CP::LivingRoom);
        else if (checkpoint == CP::LivingRoom && right <= garageDoorway + 0.01f &&
                 body.x >= -104 && body.y >= 312 && feet <= 416.01f)
            SetCheckpoint(CP::Garage);
    }

    void Level0::UpdateFireplace(float dt)
    {
        // Let the fireball reach a visible solid fixture instead of despawning at the doorway.
        // If furniture has collapsed, it can keep travelling to the next fixture or the kitchen wall.
        static constexpr std::array impactTargets{"kitchen-counter", "kitchen-sink", "kitchen-table",
            "chair-front", "fridge", "kitchen-right-wall"};
        for (const char *id : fireballIds) {
            auto *ball = Objects().Get(id);
            if (!ball->IsActive()) continue;
            const auto bounds = ball->Bounds();
            const float previousLeft = bounds.x - ball->Velocity().x * dt;
            float impactX = 1e9f;
            for (const char *targetId : impactTargets) {
                const auto *target = Objects().Get(targetId);
                if (!target->IsActive()) continue;
                const auto solid = target->CollisionBounds();
                if (bounds.y + bounds.height <= solid.y || bounds.y >= solid.y + solid.height) continue;
                if (previousLeft < solid.x + solid.width && bounds.x + bounds.width >= solid.x)
                    impactX = std::min(impactX, solid.x);
            }
            if (impactX < 1e9f) {
                ball->SetPosition({impactX - bounds.width, bounds.y});
                ShatterObject(id, {238, 104, 52, 255}, 416);
            }
        }
        // Fixed, uneven gaps between volleys; the third and fifth volleys are triples.
        static constexpr std::array gaps{2.2f, 3.7f, 2.6f, 4.1f, 3.1f};
        fireballCooldown -= dt;
        while (fireballCooldown <= 0) {
            if (fireballInBurst == 0) {
                fireballInBurst = fireballVolley % 5 == 2 || fireballVolley % 5 == 4 ? 3 : 1;
                ++fireballVolley;
            }
            for (const char *id : fireballIds) {
                auto *ball = Objects().Get(id);
                if (ball->IsActive()) continue;
                ball->SetPosition({354, 396});
                ball->SetVelocity({132, 0});
                ActivateObject(id);
                if (OnScreen(ball->Bounds(), Camera())) RequestSound("fireball");
                break;
            }
            lastFireballAt = ElapsedSeconds();
            --fireballInBurst;
            fireballCooldown += fireballInBurst > 0 ? 0.18f : gaps[(fireballVolley - 1) % gaps.size()];
        }
        const bool spitting = lastFireballAt >= 0 && ElapsedSeconds() - lastFireballAt < 0.12f;
        const bool charging = fireballCooldown <= 0.75f;
        Objects().Get("fireplace")->SetState(spitting ? "spitting" : charging ? "warning" : "idle");
    }

    Level0::Door Level0::FocusedDoor() const
    {
        if (checkpoint != CP::Garage || !GetPlayer().Grounded() || IsDying()) return Door::None;
        const auto body = GetPlayer().Bounds();
        if (std::abs(body.y + body.height - 416) > 2) return Door::None;
        const float feetX = body.x + body.width / 2;
        const auto exit = Objects().Get("exit-garage")->Bounds();
        if (feetX >= exit.x && feetX <= exit.x + exit.width) return Door::SideExit;
        if (feetX >= -64 && feetX <= 0) return Door::GarageTrap;
        if (feetX >= -104 && feetX <= -72) return Door::TrapDoor;
        return Door::None;
    }

    InputFrame Level0::PlayerControls(const InputFrame &input) const
    {
        return SimulatePlayer() ? input : InputFrame{};
    }

    void Level0::Notify(const char *text)
    {
        notification = text;
        notificationUntil = ElapsedSeconds() + 2.8f;
    }

    void Level0::UpdateGarage(const InputFrame &input)
    {
        const auto body = GetPlayer().Bounds();
        if (GetPlayer().Grounded() && body.x + body.width > 72 && body.x < 128 &&
            std::abs(body.y + body.height - 371) < 0.5f) stoodOnCar = true;
        // Drops once you are past the left car, however you crossed it (landing on the roof is not required).
        if (!lightDropped && body.x + body.width < 64) {
            lightDropped = true;
            DeactivateObject("key-fixture");
            ActivateObject("key-light");
            StartObjectFall("key-light");
        }
        const Door door = FocusedDoor();
        if (door != Door::None && !hasKey) {
            exitQueued = false;
            auto &hintShown = lockedDoorHints[static_cast<std::size_t>(door)];
            if (!hintShown) {
                hintShown = true;
                Tell(RandomDialogue({
                    "Locked. Maybe there is a key somewhere in the garage?",
                    "You know doors usually need keys, right? Look around.",
                    "No key, no exit. Try looking around the car."
                }));
            }
            return;
        }
        switch (door) {
            case Door::GarageTrap:
            case Door::TrapDoor:
                exitQueued = false;
                if (input.interact) {
                    RequestSound(door == Door::GarageTrap ? "door_open_garage" : "door_open");
                    Objects().Get(door == Door::GarageTrap ? "garage-door" : "doors-trap")->SetState("open");
                    ActivateObject(door == Door::GarageTrap ? "garage-door-gas" : "side-gas");
                    Fail("side-room", RandomDialogue({
                        "Congrats, you unlocked premium air poisoning.",
                        "Lovely air quality though.",
                        "You found the exit! Just not the one you wanted."
                    }));
                }
                break;
            case Door::SideExit:
                // A second E press can queue departure while the door opens.
                // Moving away cancels it, without requiring a precisely timed press.
                if (garageUnlocked && input.interact) exitQueued = true;
                else if (!garageUnlocked && input.interact) {
                    garageUnlocked = true;
                    doorOpenedAt = ElapsedSeconds();
                    ActivateObject("exit-garage");
                    Objects().Get("side-door")->SetState("open");
                    notification.clear();
                    Tell(RandomDialogue({
                        "Finally, the right door! Press E again to leave.",
                        "An actual exit! Press E again and get out of here."
                    }));
                }
                if (exitQueued && ElapsedSeconds() - doorOpenedAt >= garageOpeningSeconds)
                    Level::OnTrigger(*Objects().Get("exit-garage"));
                break;
            case Door::None: exitQueued = false; break;
        }
    }

    void Level0::StartEntityScare()
    {
        if (IsInvincible()) return;
        phase = Phase::Jumpscare;
        phaseStart = ElapsedSeconds();
        entityUntil = phaseStart + entityScareSeconds;
        Tell("");
        Die("entity-backtrack");
    }

    void Level0::OnDeathUpdate(float dt)
    {
        UpdateEnvironment(dt);
    }

    void Level0::OnUpdate(float dt, const InputFrame &input)
    {
        UpdateEnvironment(dt);
        if (phase == Phase::Sleeping) {
            if (ElapsedSeconds() >= 0.8f) { phase = Phase::Alarm; wakePrompt.Reset(); }
            return;
        }
        if (phase == Phase::Alarm) {
            wakePrompt.Update(dt);
            if (input.interact && ++presses >= wakePresses) {
                phase = Phase::Recovering;
                phaseStart = ElapsedSeconds();
                DeactivateObject("sleeper");
                MutablePlayer().Reset(SafeSpawn(CP::Refreshed));
                MutablePlayer().EmptyStamina();
                Tell(RandomDialogue({
                    "Wake up! You're late for school! \nWalk with A/D or Left/Right; jump with W, Up or Space.",
                    "Wakey wakey, it's time for school! Use A/D or the arrow keys to move. Jump with W, Up or Space.",
                    "Rise and shine! A/D or Left/Right to walk, W, Up or Space to jump. You're late!"
                }));
            }
            return;
        }
        if (phase == Phase::Jumpscare) {
            return;
        }
        if (phase == Phase::Recovering) {
            const float age = ElapsedSeconds() - phaseStart;
            MutablePlayer().SetStaminaPercent(age / 10);
            if (age >= 10) {
                phase = Phase::Exploring;
                SetCheckpoint(CP::Refreshed);
                MutablePlayer().Reset(RespawnPoint());
            } else if (input.move != 0 || input.jump || input.duck || input.climb) {
                Die("bedroom-trip");
                Tell(RandomDialogue({
                    "I don't think that was the right button.",
                    "Dude, it's not that hard.",
                    "How are you struggling to walk?",
                    "At this point, you may as well just keep standing there.",
                    "JUST PRESS YOUR MOVEMENT BUTTONS TO GO!",
                    "Hello? WASD?",
                }));
            }
            return;
        }
        const auto body = GetPlayer().Bounds();
        if (checkpoint == CP::Refreshed && !bedroomCrouchHint && body.x + body.width >= 136) {
            bedroomCrouchHint = true;
            Tell(RandomDialogue({
                "Bit of a tight squeeze ahead. Hold S, Down or Shift to crouch.",
                "Try crouching under that doorway. Hold S, Down or Shift."
            }));
        }
        if (body.x + body.width / 2 <= -96 && std::abs(body.y + body.height - 416) < 3)
            exitRoomRevealed = true;
        if (exitRoomRevealed) exitRevealProgress = std::min(1.0f, exitRevealProgress + dt / 0.35f);
        if (body.x >= 680 && body.y + body.height <= 81) enteredVent = true;
        const bool ventCheckpoint = checkpoint == CP::Bathroom || checkpoint == CP::Kitchen;
        auto* ventAnvil = Objects().Get("vent-anvil");
        if (ventCheckpoint && enteredVent && !ventTrapDropped && !IsInvincible() &&
            body.x < 648 && body.y + body.height <= 192.01f) {
            ventTrapDropped = true;
            ActivateObject("vent-anvil");
            StartObjectFall("vent-anvil");
        }
        // Follow the player while falling, like the shared punishment anvil.
        // Never freeze movement or force a death merely for retreating inside the vent.
        if (ventTrapDropped && ventAnvil->IsActive() && ventAnvil->State() == "fall")
            ventAnvil->SetPosition({body.x + body.width / 2 - ventAnvil->Size().x / 2,
                                    ventAnvil->Position().y});
        if (GetPlayer().IsDead()) return;

        UpdateRoomCheckpoints();

        // Upstairs retreats are not punished by the Entity; the vent has its own anvil.
        // Allow a deeper retreat into the kitchen from the living-room checkpoint.
        const bool farBack = (checkpoint == CP::LivingRoom && body.x > kitchenRetreatX) ||
            (checkpoint == CP::Garage && body.x > 440);
        if (farBack) {
            StartEntityScare();
            return;
        }
        if (checkpoint == CP::Garage) UpdateGarage(input);
        if (input.interact && MicrowaveInReach()) ExplodeMicrowave();
    }

    std::unique_ptr<Level> MakeLevel0() { return std::make_unique<Level0>(); }
}
