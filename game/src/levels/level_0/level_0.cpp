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

        GameObjectDefinition Falling(const char *id, Rectangle b, float speed, float distance, bool active = true)
        {
            auto object = Hazard(id, b, active);
            object.falls = true;
            object.velocity.y = speed;
            object.range.y = distance;
            object.collideWithEnvironment = true;
            return object;
        }

        Vector2 SafeSpawn(CP point)
        {
            switch (point) {
                case CP::Refreshed: return {190, 636};
                case CP::Bathroom: return {990, 636};
                case CP::Kitchen: return {2980, 1046};
                case CP::LivingRoom: return {1520, 1126};
                case CP::Garage: return {870, 1126};
                default: return Level0Definition().spawn;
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
            .world = {-1000, 0, 4100, 1250}, .spawn = {100, 606},
            .objects = {
                SolidPlatform("upstairs-floor", {0, 680, 2930, 40}),
                SolidPlatform("bedroom-left-wall", {-20, 0, 20, 680}),
                SolidPlatform("bed", {48, 650, 124, 30}),
                ArtObject("sleeper", {66, 631, 84, 19}, ""),
                SolidPlatform("laundry-blue", {330, 646, 60, 34}),
                SolidPlatform("laundry-red", {465, 628, 70, 52}),
                Trigger("enter-hall", {578, 0, 20, 680}),
                Trigger("bait-hall-light", {680, 0, 60, 680}),
                Falling("hall-light", {710, 0, 72, 18}, 2200, 662, false),
                ArtObject("hall-leak", {807, 673, 166, 7}, ""),
                Trigger("enter-bathroom", {980, 0, 30, 680}),
                Hazard("water-bath", {1080, 664, 855, 16}),
                SolidPlatform("toilet", {1130, 632, 95, 48}),
                SolidPlatform("sink", {1284, 589, 110, 26}),
                SolidPlatform("shower", {1440, 555, 110, 125}),
                SolidPlatform("bath-shelf", {1610, 505, 105, 16}),
                SolidPlatform("shelf", {1770, 555, 165, 16}),
                SolidPlatform("vent-floor", {1935, 428, 995, 252}),
                SolidPlatform("vent-roof", {2100, 0, 300, 400}),
                SolidPlatform("vent-roof-high", {2400, 0, 700, 360}),
                Falling("vent-anvil", {1850, 0, 124, 44}, 2400, 2000, false),
                SolidPlatform("kitchen-counter", {2922, 1090, 178, 80}),
                Trigger("enter-kitchen", {2930, 990, 170, 100}),
                SolidPlatform("downstairs-floor", {-1000, 1170, 4100, 80}),
                Hazard("water-kitchen", {1570, 1155, 1360, 15}),
                ArtObject("toaster", {2660, 1143, 35, 21}, ""),
                SolidPlatform("kitchen-table", {2742, 1092, 118, 18}),
                SolidPlatform("chair", {2596, 1118, 80, 52}),
                SolidPlatform("kitchen-island", {2410, 1088, 124, 82}),
                SolidPlatform("microwave", {2244, 1040, 86, 50}),
                SolidPlatform("fridge", {2048, 988, 114, 182}),
                SolidPlatform("kitchen-shelf", {1900, 1030, 90, 16}),
                SolidPlatform("stove", {1750, 1102, 96, 68}),
                SolidPlatform("dishwasher", {1610, 1088, 110, 82}),
                Trigger("bait-kitchen-light", {2722, 720, 38, 450}),
                Falling("kitchen-light", {2636, 0, 78, 14}, 2400, 2000, false),
                Trigger("enter-living", {1510, 780, 50, 390}),
                ArtObject("fireplace", {990, 1050, 86, 120}, ""),
                Hazard("fire-pillar-a", {1430, 950, 42, 220}, false),
                Hazard("fire-pillar-b", {1302, 950, 42, 220}, false),
                Hazard("fire-pillar-c", {1174, 950, 42, 220}, false),
                Hazard("fire-breath", {990, 1118, 130, 52}, false),
                SolidPlatform("hearth-stool", {1128, 1114, 38, 56}),
                SolidPlatform("fireplace-shelf", {960, 1035, 150, 16}),
                Hazard("hearth-coals", {955, 1150, 175, 20}),
                Trigger("enter-garage", {885, 780, 40, 390}),
                ArtObject("gas-line", {796, 1118, 42, 30}, ""),
                Hazard("gas", {410, 1150, 422, 20}, false),
                SolidPlatform("workbench", {722, 1118, 79, 52}),
                SolidPlatform("car-blue", {535, 1078, 128, 92}),
                SolidPlatform("car-green", {420, 1096, 92, 74}),
                ArtObject("garage-door", {0, 1066, 112, 104}, ""),
                ArtObject("doors-trap", {280, 1066, 100, 104}, ""),
                Falling("key-light", {170, 0, 58, 16}, 2400, 2000, false),
                Trigger("key-pocket", {166, 1134, 72, 36}, false),
                SolidPlatform("side-room-ceiling", {-1000, 720, 650, 290}),
                ArtObject("side-door", {-850, 1066, 76, 104}, ""),
                Trigger("exit-garage", {-850, 1066, 76, 104}, false),
            },
            .sprites = Level0Sprites()
        };
        return definition;
    }

    Level0::Level0() : Level(Level0Definition())
    {
        InstallStandIns();
        RegisterEvents();
    }

    std::string_view Level0::AmbientSound() const
    {
        return phase == Phase::Alarm ? "morning_alarm" : "";
    }

    bool Level0::ShowPlayer() const
    {
        return phase != Phase::Sleeping && phase != Phase::Alarm;
    }

    Vector2 Level0::CameraFocus() const
    {
        if (checkpoint != CP::Bed) return Level::CameraFocus();
        const auto body = GetPlayer().VisualStandingBounds();
        const auto bedside = SafeSpawn(CP::Refreshed);
        return {bedside.x + body.width / 2, bedside.y + body.height / 2};
    }

    void Level0::Tell(const char *text)
    {
        Say({.text = text}, DialoguePolicy::Interrupt);
    }

    void Level0::ResumeAt(CP point)
    {
        restartAt = point;
        Restart();
    }

    void Level0::SetCheckpoint(CP point)
    {
        checkpoint = point;
        SetRespawnPoint(SafeSpawn(point));
        switch (point) {
            case CP::Bathroom: Tell("Use the fixtures. S + Space for the vent. Stay crouched in there."); break;
            case CP::Kitchen: Tell("Left. Use the appliances. Water's fine btw."); break;
            case CP::LivingRoom: Tell("Use the shelf. Just don't camp on it."); break;
            case CP::Garage:
                ActivateObject("gas");
                Objects().Get("gas-line")->SetState("burst");
                garageDeadline = ElapsedSeconds() + garageSeconds;
                Tell("Gas leak. Left. Try one of those doors.");
                break;
            default: break;
        }
    }

    void Level0::OnReset()
    {
        phase = Phase::Sleeping;
        phaseStart = 0;
        presses = 0;
        briefing = 0;
        fireClock = 0;
        breathClock = 0;
        hallLightDropsAt = kitchenLightDropsAt = 0;
        shelfSeconds = 0;
        deathQuip = nullptr;
        hallEntered = hasKey = false;
        enteredVent = ventTrapDropped = false;
        wakePrompt.Reset();
        garageDeadline = 0;
        SetCheckpoint(restartAt);
        restartAt = CP::Bed;
        if (checkpoint == CP::Bed) {
            MutablePlayer().EmptyStamina();
        } else {
            phase = Phase::Exploring;
            DeactivateObject("sleeper");
            MutablePlayer().Reset(RespawnPoint());
        }
    }

    void Level0::Fail(const char *source, const char *quip)
    {
        deathQuip = quip;
        Die(source);
    }

    void Level0::OnPlayerDeath()
    {
        if (deathQuip) {
            Tell(deathQuip);
            deathQuip = nullptr;
            return;
        }
        const auto &source = GetPlayer().LastDamageSource();
        if (source.find("anvil") != source.npos) Tell("Should've kept going.");
        else if (source == "hall-light" || source == "kitchen-light") Tell("Heads up. Too late.");
        else if (source.starts_with("water")) Tell("Yeah that was live.");
        else if (source.starts_with("fire")) Tell("You're cooked.");
        else Tell("gg.");
    }

    void Level0::OnTrigger(GameObject &object)
    {
        if (phase != Phase::Exploring) return;
        const auto &id = object.Id();
        if (id == "enter-hall" && !hallEntered && checkpoint == CP::Refreshed) {
            hallEntered = true;
            Tell("Wait under that light. I'll be right back.");
        } else if (id == "enter-bathroom" && checkpoint == CP::Refreshed) SetCheckpoint(CP::Bathroom);
        else if (id == "enter-kitchen" && checkpoint == CP::Bathroom) SetCheckpoint(CP::Kitchen);
        else if (id == "enter-living" && checkpoint == CP::Kitchen) SetCheckpoint(CP::LivingRoom);
        else if (id == "enter-garage" && checkpoint == CP::LivingRoom) SetCheckpoint(CP::Garage);
        else if (id == "key-pocket" && !hasKey) {
            hasKey = true;
            DeactivateObject("key-pocket");
        }
        // The shutter requires both E and a fresh W press. Mere overlap never ends the level.
    }

    void Level0::UpdateFire(float dt)
    {
        fireClock = std::fmod(fireClock + dt, 2.7f);
        const auto burn = [&](const char *id, float start, float end) {
            Objects().Get(id)->SetActive(fireClock >= start && fireClock < end);
        };
        burn("fire-pillar-a", 0.3f, 1.7f);
        burn("fire-pillar-b", 0.8f, 2.2f);
        burn("fire-pillar-c", 1.3f, 2.65f);
        // The last pillar has a full-body-width waiting pocket before the breath.
        // This clock starts on approach so the first breath always has its warning.
        const bool close = GetPlayer().Bounds().x < 1160;
        breathClock = close ? std::fmod(breathClock + dt, 1.8f) : 0;
        Objects().Get("fire-breath")->SetActive(close && breathClock >= 0.3f && breathClock < 0.85f);
        const auto *shelf = Objects().Get("fireplace-shelf");
        const auto feet = GetPlayer().Bounds();
        const auto plank = shelf->Bounds();
        const bool standing = !IsDying() && shelf->IsActive() && GetPlayer().Grounded() &&
            std::abs(feet.y + feet.height - plank.y) < 0.1f &&
            feet.x + feet.width > plank.x && feet.x < plank.x + plank.width;
        shelfSeconds = standing ? shelfSeconds + dt : 0;
        Objects().Get("fireplace-shelf")->SetState(standing ? "cracking" : "idle");
        if (shelfSeconds >= 0.9f) ShatterObject("fireplace-shelf", {153, 98, 72, 255}, 1170);
    }

    void Level0::UpdateEnvironment(float dt)
    {
        if (checkpoint == CP::LivingRoom) UpdateFire(dt);
    }

    void Level0::DropFromAbove(const char *id, float x)
    {
        const auto *object = Objects().Get(id);
        const float top = Camera().target.y - worldViewport.height / (2 * Camera().zoom);
        PlaceObject(id, {x, top - object->Size().y - 24, object->Size().x, object->Size().y});
        ActivateObject(id);
        StartObjectFall(id);
    }

    void Level0::UpdateGarage(const InputFrame &input)
    {
        if (ElapsedSeconds() >= garageDeadline) {
            Fail("garage-timeout", "Took too long.");
            return;
        }
        const auto body = GetPlayer().Bounds();
        if (input.interact && (CheckCollisionRecs(body, Objects().Get("garage-door")->Bounds()) ||
                               CheckCollisionRecs(body, Objects().Get("doors-trap")->Bounds()))) {
            Fail("side-room", "You actually tried it.");
        } else if (CheckCollisionRecs(body, Objects().Get("exit-garage")->Bounds())) {
            if (Objects().IsActive("exit-garage") && input.up) Level::OnTrigger(*Objects().Get("exit-garage"));
            else if (input.interact && hasKey) {
                ActivateObject("exit-garage");
                Objects().Get("side-door")->SetState("open");
            }
        }
    }

    void Level0::OnUpdate(float dt, const InputFrame &input)
    {
        const float age = ElapsedSeconds() - phaseStart;
        switch (phase) {
            case Phase::Sleeping:
                if (age >= 0.8f) {
                    phase = Phase::Alarm;
                    wakePrompt.Reset();
                }
                return;
            case Phase::Alarm:
                wakePrompt.Update(dt);
                if (input.interact && ++presses == wakePresses) {
                    phase = Phase::Briefing;
                    DeactivateObject("sleeper");
                    MutablePlayer().Reset(SafeSpawn(CP::Refreshed));
                    MutablePlayer().EmptyStamina();
                    briefing = Say({.text = "You're late. A/D to move. Space to jump. S to crouch. I'm in your head btw. Now MOVE. Bro, get up. GO."}, DialoguePolicy::Interrupt);
                }
                return;
            case Phase::Briefing: return; // The typewriter's completion event starts the trap.
            case Phase::Unsteady:
                MutablePlayer().SetStaminaPercent(age / 10.0f);
                if (age >= 10.0f) {
                    phase = Phase::Exploring;
                    SetCheckpoint(CP::Refreshed);
                    MutablePlayer().Reset(RespawnPoint());
                } else if (input.move != 0 || input.jump || input.duck) {
                    Fail("bedroom-trip", "Bro can't even walk.");
                }
                return;
            case Phase::Exploring: break;
        }
        const auto x = GetPlayer().Position().x;
        if (checkpoint == CP::Bathroom && x >= 1965 && GetPlayer().Bounds().y < 430)
            enteredVent = true;
        if (enteredVent && !ventTrapDropped && checkpoint == CP::Bathroom && x < 1945) {
            ventTrapDropped = true;
            DropFromAbove("vent-anvil", x - 46);
        }
        if ((hallEntered && checkpoint == CP::Refreshed && x < 525) ||
            (checkpoint == CP::Bathroom && x < 930) ||
            (checkpoint == CP::LivingRoom && x > 1590) ||
            (checkpoint == CP::Garage && x > 960)) {
            Fail("backtrack", "Wrong way, genius.");
            return;
        }
        UpdateEnvironment(dt);
        if (checkpoint == CP::Garage) UpdateGarage(input);
    }

    std::unique_ptr<Level> MakeLevel0() { return std::make_unique<Level0>(); }
}
