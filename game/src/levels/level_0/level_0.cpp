#include "levels/level_0/level_0.h"

#include <cmath>

namespace rage {
    namespace {
        using CP = TutorialCheckpoint;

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
            auto object = Hazard(id, {352, 394, 12, 12}, false);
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
                case CP::Garage: return {256, 384};
                default: return {48, 146};
            }
        }
    }

    const LevelDefinition &Level0Definition()
    {
        static const LevelDefinition definition{
            .id = LevelId::Level0, .title = "Level 0",
            .description = "Get out of the house and make it to class.",
            .plannedContent = "The Entity's morning routine",
            .intro = {.text = "", .allowReplay = false},
            .accent = {108, 181, 170, 255}, .backdrop = ArtId::Level0,
            .world = {-384, -96, 1280, 544}, .spawn = SafeSpawn(CP::Bed),
            .objects = {
                // This one stepped floor is also the downstairs roof.
                // Both roof sections share their outer top; the vent has a lower underside.
                SolidPlatform("house-roof", {-384, -96, 1064, 136}, ""),
                SolidPlatform("vent-roof", {680, -96, 216, 152}, ""),
                SolidPlatform("upstairs-floor", {-384, 192, 1032, 32}, ""),
                SolidPlatform("bedroom-left-wall", {0, 80, 16, 112}, ""),
                SolidPlatform("bed", {32, 178, 48, 14}, ""),
                ArtObject("sleeper", {42, 162, 32, 16}, ""),
                Fixture("laundry-blue", {136, 176, 16, 16}, {0, 7, 16, 9}),
                Fixture("laundry-red", {188, 160, 32, 32}, {0, 14, 32, 18}),
                ArtObject("entity", {0, 0, 32, 48}, ""),
                Trigger("enter-hall", {224, 80, 16, 112}),
                Trigger("bait-hall-light", {288, 80, 24, 112}),
                ArtObject("hall-fixture", {288, 104, 24, 6}, ""),
                Falling("hall-light", {288, 104, 24, 6}, 82),
                ArtObject("hall-leak", {336, 186, 96, 6}, ""),
                Trigger("enter-bathroom", {400, 80, 24, 112}),
                Hazard("water-bath", {440, 186, 208, 6}),
                Fixture("toilet", {448, 160, 16, 32}, {0, 5, 15, 27}),
                Fixture("sink", {480, 144, 32, 32}, {7, 11, 19, 21}),
                SolidPlatform("shower", {520, 128, 32, 64}, ""),
                SolidPlatform("bath-shelf", {560, 112, 32, 4}, ""),
                SolidPlatform("vent-step", {604, 96, 32, 4}, ""),
                SolidPlatform("vent-floor", {648, 80, 184, 144}, ""),
                Trigger("enter-kitchen", {800, 32, 32, 48}),
                Falling("vent-anvil", {632, 40, 32, 12}, 140),
                SolidPlatform("downstairs-floor", {-384, 416, 1280, 32}, ""),
                Hazard("water-kitchen", {576, 410, 320, 6}),
                Fixture("kitchen-counter", {848, 384, 32, 32}, {5, 11, 23, 21}),
                ArtObject("toaster", {834, 403, 12, 10}, ""),
                Fixture("kitchen-table", {800, 400, 32, 16}, {0, 0, 32, 16}),
                ArtObject("chair-front", {804, 384, 16, 32}, ""),
                Fixture("chair", {768, 384, 16, 32}, {0, 19, 16, 13}),
                Fixture("kitchen-island", {720, 384, 32, 32}, {5, 11, 23, 21}),
                Fixture("microwave", {720, 379, 32, 16}, {6, 5, 20, 11}),
                Fixture("kitchen-sink", {656, 384, 48, 32}, {5, 11, 39, 21}),
                Fixture("stove", {608, 384, 32, 32}, {5, 5, 22, 27}),
                Fixture("kitchen-cabinet", {640, 384, 16, 32}, {2, 10, 12, 22}),
                Fixture("dishwasher", {576, 384, 32, 32}, {4, 10, 24, 22}),
                Trigger("bait-kitchen-light", {800, 336, 32, 64}),
                ArtObject("kitchen-fixture", {792, 280, 24, 6}, ""),
                Falling("kitchen-light", {792, 280, 24, 6}, 130),
                Trigger("enter-living", {552, 352, 24, 64}),
                // The chimney is background scenery. The burning hearth blocks the floor route.
                Fixture("fireplace", {272, 288, 112, 128}, {8, 80, 72, 48}),
                Hazard("hearth-embers", {280, 360, 72, 56}, false),
                Hazard("fire-pillar-a", {508, 336, 12, 80}, false),
                Hazard("fire-pillar-b", {448, 336, 12, 80}, false),
                Hazard("fire-pillar-c", {392, 336, 12, 80}, false),
                Fireball("fireball-0"), Fireball("fireball-1"), Fireball("fireball-2"), Fireball("fireball-3"),
                // 64px above the floor: a standing jump cannot reach this, a crouch jump can.
                {.id = "fireplace-shelf", .collision = CollisionType::OneWay,
                 .position = {272, 352}, .size = {112, 5}},
                {.id = "falling-shelf", .type = ObjectType::Moving, .collision = CollisionType::None,
                 .position = {272, 352}, .size = {112, 5}, .velocity = {0, 150}, .range = {0, 59},
                 .falls = true, .active = false},
                Trigger("enter-garage", {256, 352, 16, 64}),
                ArtObject("gas-line", {224, 264, 40, 12}, ""),
                Hazard("gas", {40, 410, 204, 6}, false),
                SolidPlatform("workbench", {208, 392, 48, 24}, ""),
                Fixture("car-right", {128, 368, 72, 48}, {7.5f, 3, 57, 45}),
                ArtObject("car-left", {40, 368, 72, 48}, ""),
                SolidPlatform("car-roof-left", {48, 371, 20, 31}, ""),
                SolidPlatform("car-roof-middle", {68, 371, 24, 31}, ""),
                SolidPlatform("car-roof-right", {92, 371, 12, 31}, ""),
                SolidPlatform("car-chassis", {48, 402, 56, 14}, ""),
                SolidPlatform("car-return-step", {16, 392, 24, 24}, ""),
                ArtObject("car-hole", {68, 371, 24, 31}, ""),
                ArtObject("key-fixture", {68, 280, 24, 6}, ""),
                Falling("key-light", {68, 280, 24, 6}, 85),
                Trigger("key-pocket", {72, 392, 16, 10}, false),
                ArtObject("garage-door", {-96, 320, 80, 96}, ""),
                ArtObject("doors-trap", {-124, 368, 24, 48}, ""),
                Hazard("side-gas", {-160, 368, 64, 48}, false),
                ArtObject("side-door", {-360, 368, 24, 48}, ""),
                Trigger("exit-garage", {-376, 368, 48, 48}, false),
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
        const auto body = GetPlayer().Bounds();
        if (body.y + body.height <= 224 && checkpoint != CP::Garage && checkpoint != CP::LivingRoom) {
            region.x = 0;
            region.width = 896;
        }
        return region;
    }
    void Level0::Tell(const char *text) { Say({.text = text}, DialoguePolicy::Interrupt); }
    void Level0::ResumeAt(CP point) { restartAt = point; Restart(); }

    void Level0::SetCheckpoint(CP point)
    {
        checkpoint = point;
        SetRespawnPoint(SafeSpawn(point));
        switch (point) {
            case CP::Bathroom: Tell("The water's live. Up the fixtures, into the vent."); break;
            case CP::Kitchen: Tell("Checkpoint. Down into the kitchen. Watch above you."); break;
            case CP::LivingRoom:
                ActivateObject("hearth-embers");
                Tell("Watch the grates. Crouch + jump onto the shelf to clear its fireballs. Keep moving once you're up.");
                break;
            case CP::Garage:
                for (const char *id : {"fire-pillar-a", "fire-pillar-b", "fire-pillar-c", "hearth-embers"}) DeactivateObject(id);
                for (const char *id : fireballIds) DeactivateObject(id);
                Objects().Get("fireplace")->SetState("spent");
                ActivateObject("gas");
                Objects().Get("gas-line")->SetState("burst");
                Tell("Pipe burst. Gas on the floor. The far door looks promising.");
                break;
            default: break;
        }
    }

    void Level0::OnReset()
    {
        phase = Phase::Sleeping;
        presses = 0;
        fireClock = fireballCooldown = backtrackSeconds = 0;
        lastFireballAt = -1;
        fireballInBurst = 0;
        monsterAwake = false;
        hallLightDropsAt = kitchenLightDropsAt = 0;
        deathQuip = nullptr;
        hasKey = garageUnlocked = exitQueued = stoodOnCar = lightDropped = roofBroken = false;
        hallEntered = ventTrapDropped = false;
        enteredVent = restartAt == CP::Kitchen;
        phaseStart = entityUntil = 0;
        wakePrompt.Reset();
        notification.clear();
        notificationUntil = doorOpenedAt = shelfLoad = 0;
        shelfFellAt = -1;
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

    void Level0::Fail(const char *source, const char *quip) { deathQuip = quip; Die(source); }
    void Level0::OnPlayerDeath()
    {
        for (const char *id : fireballIds) DeactivateObject(id);
        if (deathQuip) { Tell(deathQuip); deathQuip = nullptr; return; }
        const auto &source = GetPlayer().LastDamageSource();
        if (source.starts_with("entity-") || source == "bedroom-trip") { Tell(""); return; }
        if (source == "hall-light" || source == "kitchen-light" || source == "key-light" || source == "vent-anvil") Tell("Heads up. Too late.");
        else if (source.starts_with("water")) Tell("Yeah that was live.");
        else if (source.starts_with("fire")) Tell("You're cooked.");
        else if (source == "gas") Tell("The floor is gas. Literally.");
        else Tell("gg.");
    }

    void Level0::OnTrigger(GameObject &object)
    {
        if (phase != Phase::Exploring) return;
        const auto &id = object.Id();
        if (id == "enter-hall" && checkpoint == CP::Refreshed) { hallEntered = true; Tell("Bathroom's leaking. Mind the ceiling."); }
        else if (id == "enter-bathroom" && checkpoint == CP::Refreshed) SetCheckpoint(CP::Bathroom);
        else if (id == "enter-kitchen" && checkpoint == CP::Bathroom) SetCheckpoint(CP::Kitchen);
        else if (id == "enter-living" && checkpoint == CP::Kitchen) SetCheckpoint(CP::LivingRoom);
        else if (id == "enter-garage" && checkpoint == CP::LivingRoom) SetCheckpoint(CP::Garage);
        else if (id == "key-pocket" && roofBroken && !hasKey) {
            hasKey = true;
            DeactivateObject("key-pocket");
            RequestSound("key_get");
            Notify("Key get");
        }
    }

    void Level0::UpdateEnvironment(float dt)
    {
        if (checkpoint != CP::LivingRoom) return;
        fireClock = std::fmod(fireClock + dt, 3.6f);
        const auto burn = [&](const char *id, float start) {
            auto *fire = Objects().Get(id);
            const bool burning = fireClock >= start && fireClock < start + 1.1f;
            if (burning && !fire->IsActive()) RequestSound("fire");
            fire->SetActive(burning);
        };
        burn("fire-pillar-a", 0.5f);
        burn("fire-pillar-b", 1.25f);
        burn("fire-pillar-c", 2.0f);
        UpdateShelf(dt);
        UpdateFireplace(dt);
    }

    void Level0::UpdateFireplace(float dt)
    {
        for (const char *id : fireballIds)
            if (Objects().IsActive(id) && Objects().Get(id)->Position().x > 568) DeactivateObject(id);
        if (IsDying()) return;
        if (!monsterAwake) {
            if (GetPlayer().Bounds().x >= 388) return;
            monsterAwake = true;
            fireballCooldown = 0.7f;
        }
        fireballCooldown -= dt;
        while (fireballCooldown <= 0) {
            for (const char *id : fireballIds) {
                auto *ball = Objects().Get(id);
                if (ball->IsActive()) continue;
                ball->SetPosition({352, 394});
                ball->SetVelocity({132, 0});
                ActivateObject(id);
                RequestSound("fireball");
                break;
            }
            lastFireballAt = ElapsedSeconds();
            fireballInBurst = (fireballInBurst + 1) % 3;
            fireballCooldown += fireballInBurst == 0 ? 1.8f : 0.28f;
        }
        const bool spitting = lastFireballAt >= 0 && ElapsedSeconds() - lastFireballAt < 0.12f;
        const bool charging = fireballInBurst != 0 || fireballCooldown <= 0.75f;
        Objects().Get("fireplace")->SetState(spitting ? "spitting" : charging ? "warning" : "idle");
    }

    void Level0::UpdateShelf(float dt)
    {
        auto *shelf = Objects().Get("fireplace-shelf");
        const auto body = GetPlayer().Bounds();
        const auto plank = shelf->Bounds();
        const bool supported = !IsDying() && shelf->IsActive() && GetPlayer().Grounded() &&
            std::abs(body.y + body.height - plank.y) < 0.5f &&
            body.x < plank.x + plank.width && body.x + body.width > plank.x;
        // Load is cumulative: little hops don't magically repair a cracked board.
        if (supported) shelfLoad += dt;
        shelf->SetState(shelfLoad >= 1.2f ? "cracking" : "idle");
        if (shelfLoad >= shelfLifetime && shelf->IsActive()) {
            shelfFellAt = ElapsedSeconds();
            DeactivateObject("fireplace-shelf");
            ActivateObject("falling-shelf");
            StartObjectFall("falling-shelf");
        }
    }

    Level0::Door Level0::FocusedDoor() const
    {
        if (checkpoint != CP::Garage || !GetPlayer().Grounded() || IsDying()) return Door::None;
        const auto body = GetPlayer().Bounds();
        if (std::abs(body.y + body.height - 416) > 2) return Door::None;
        const float feetX = body.x + body.width / 2;
        const auto exit = Objects().Get("exit-garage")->Bounds();
        if (feetX >= exit.x && feetX <= exit.x + exit.width) return Door::SideExit;
        if (feetX >= -88 && feetX <= -24) return Door::GarageTrap;
        if (feetX >= -128 && feetX <= -96) return Door::TrapDoor;
        return Door::None;
    }

    InputFrame Level0::PlayerControls(const InputFrame &input) const
    {
        if (phase != Phase::Exploring) return {};
        auto controls = input;
        // W uses the real side exit. Elsewhere its jump binding stays intact.
        if (FocusedDoor() == Door::SideExit && (input.up || input.climb)) controls.jump = false;
        return controls;
    }

    void Level0::Notify(const char *text)
    {
        notification = text;
        notificationUntil = ElapsedSeconds() + 2.8f;
    }

    void Level0::UpdateGarage(const InputFrame &input)
    {
        const auto body = GetPlayer().Bounds();
        if (GetPlayer().Grounded() && body.x + body.width > 48 && body.x < 104 &&
            std::abs(body.y + body.height - 371) < 0.5f) stoodOnCar = true;
        if (stoodOnCar && !lightDropped && body.x + body.width < 40) {
            lightDropped = true;
            DeactivateObject("key-fixture");
            ActivateObject("key-light");
            StartObjectFall("key-light");
        }
        const Door door = FocusedDoor();
        if (door != Door::None && !hasKey) {
            exitQueued = false;
            if (input.interact) Notify("Locked");
            return;
        }
        switch (door) {
            case Door::GarageTrap:
            case Door::TrapDoor:
                exitQueued = false;
                if (input.interact) {
                    RequestSound(door == Door::GarageTrap ? "door_open_garage" : "door_open");
                    Objects().Get(door == Door::GarageTrap ? "garage-door" : "doors-trap")->SetState("open");
                    ActivateObject("side-gas");
                    MutablePlayer().SetPosition({-144, 384});
                    Fail("side-room", "Gas. More gas.");
                }
                break;
            case Door::SideExit:
                // A quick W press while the door opens is remembered. Moving
                // away cancels it; the player never has to press W at a precise frame.
                if (garageUnlocked && input.up) exitQueued = true;
                else if (!garageUnlocked && input.interact) {
                    garageUnlocked = true;
                    doorOpenedAt = ElapsedSeconds();
                    ActivateObject("exit-garage");
                    Objects().Get("side-door")->SetState("open");
                    notification.clear();
                }
                if (exitQueued && ElapsedSeconds() - doorOpenedAt >= garageOpeningSeconds)
                    Level::OnTrigger(*Objects().Get("exit-garage"));
                break;
            case Door::None: exitQueued = false; break;
        }
    }

    void Level0::StartEntityScare()
    {
        phase = Phase::Jumpscare;
        phaseStart = ElapsedSeconds();
        entityUntil = phaseStart + entityScareSeconds;
        Tell("");
    }

    void Level0::OnDeathUpdate(float dt)
    {
        UpdateEnvironment(dt);
    }

    void Level0::OnUpdate(float dt, const InputFrame &input)
    {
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
                Tell("A/D to move. Space to jump. S to crouch.");
            }
            return;
        }
        if (phase == Phase::Jumpscare) {
            if (ElapsedSeconds() - phaseStart >= entityKillDelay) Die("entity-backtrack");
            return;
        }
        if (phase == Phase::Recovering) {
            const float age = ElapsedSeconds() - phaseStart;
            MutablePlayer().SetStaminaPercent(age / 10);
            if (age >= 10) {
                phase = Phase::Exploring;
                SetCheckpoint(CP::Refreshed);
                MutablePlayer().Reset(RespawnPoint());
            } else if (input.move != 0 || input.jump || input.duck || input.climb) Die("bedroom-trip");
            return;
        }
        const auto body = GetPlayer().Bounds();
        if (body.x >= 680 && body.y + body.height <= 81) enteredVent = true;
        if (enteredVent && !ventTrapDropped && body.x < 648 && body.y + body.height <= 112) {
            ventTrapDropped = true;
            ActivateObject("vent-anvil");
            StartObjectFall("vent-anvil");
        }
        // Repositioning and returning through the previous room are safe. Only a
        // sustained retreat deep into an earlier section calls the Entity.
        const bool farBack = (checkpoint == CP::Refreshed && hallEntered && body.x < 96) ||
            (checkpoint == CP::Bathroom && body.x < 176) ||
            (checkpoint == CP::LivingRoom && body.x > 816) ||
            (checkpoint == CP::Garage && body.x > 624);
        backtrackSeconds = farBack ? backtrackSeconds + dt : 0;
        if (backtrackSeconds >= backtrackGrace) {
            StartEntityScare();
            return;
        }
        UpdateEnvironment(dt);
        if (checkpoint == CP::Garage) UpdateGarage(input);
    }

    std::unique_ptr<Level> MakeLevel0() { return std::make_unique<Level0>(); }
}
