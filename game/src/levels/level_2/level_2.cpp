#include "levels/level_2/level_2.h"

#include <cmath>
#include <utility>

namespace rage {
    namespace {
        constexpr float introBanterDelay = 10.0f;
    }

    const LevelDefinition &Level2Definition() {
        static const LevelDefinition definition{
            .id = LevelId::Level2,
            .title = "Level 2",
            .intro = {
                .text = "Damn, the stairs are under construction. Guess we'll have to climb.\nHold W against a wall, and watch your stamina.",
                .speaker = "The Entity",
                .speedMultiplier = 1.0f,
                .startDelay = 0.0f,
                .fontSize = 24.0f,
                .effects = {.holdSeconds = 4.0f}
            },
            .accent = {177, 143, 210, 255},
            .backdrop = ArtId::Level2,
            .world = {0, -120, 1000, 1570},
            .spawn = {180, 1406},

            .objects = {
                // STREET LEVEL
                {.id = "floor", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {0, 1450}, .size = {1000, 50}, .assetId = "floor"},

                // LAMPPOST 1
                {.id = "lamppost-1", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {120, 950}, .size = {46, 500}, .assetId = "lamppost_1"},

                // STREET AWNINGS
                {.id = "awning-1", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {220, 1300}, .size = {120, 20}, .assetId = "awning_1"},

                {.id = "awning-2", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {380, 1190}, .size = {110, 20}, .assetId = "awning_2"},

                {.id = "awning-3", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {220, 1080}, .size = {100, 20}, .assetId = "awning_3"},

                // WINDOW LEDGES
                {.id = "window-ledge-1", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {400, 1030}, .size = {90, 20}, .assetId = "window_ledge_1"},

                {.id = "window-ledge-2", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {530, 920}, .size = {90, 20}, .assetId = "window_ledge_2"},

                // FIRE ESCAPE
                {.id = "fire-escape-1", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {680, 940}, .size = {150, 20}, .assetId = "fire_escape_1"},

                {.id = "fire-escape-2", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {680, 800}, .size = {150, 20}, .assetId = "fire_escape_2"},

                {.id = "fire-escape-3", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {680, 660}, .size = {150, 20}, .assetId = "fire_escape_3"},

                // CONNECTING WINDOW LEDGES
                {.id = "window-ledge-3", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {490, 810}, .size = {100, 20}, .assetId = "window_ledge_3"},

                {.id = "window-ledge-4", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {480, 670}, .size = {100, 20}, .assetId = "window_ledge_4"},

                // AIR CONDITIONING UNITS
                {.id = "ac-unit-1", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {850, 870}, .size = {90, 30}, .assetId = "ac_unit_1"},

                {.id = "ac-unit-2", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {850, 560}, .size = {90, 30}, .assetId = "ac_unit_2"},

                // LAMPPOST 2
                {.id = "lamppost-2", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {900, 350}, .size = {40, 1100}, .assetId = "lamppost_2"},

                // UPPER LEDGES
                {.id = "upper-ledge-1", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {730, 520}, .size = {100, 20}, .assetId = "upper_ledge_1"},

                {.id = "upper-ledge-2", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {590, 420}, .size = {100, 20}, .assetId = "upper_ledge_2"},

                {.id = "upper-ledge-3", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {740, 320}, .size = {100, 20}, .assetId = "upper_ledge_3"},

                // ROOFTOP CLIMB
                {.id = "roof-ledge-1", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {560, 240}, .size = {100, 20}, .assetId = "roof_ledge_1"},

                {.id = "roof-ledge-2", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {700, 150}, .size = {100, 20}, .assetId = "roof_ledge_2"},

                // Keep the original rooftop art, but leave a real opening in its collision surface.
                {.id = "rooftop", .type = ObjectType::Static, .collision = CollisionType::None,
                 .position = {350, 70}, .size = {200, 30}, .assetId = "rooftop"},
                {.id = "rooftop-left", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {350, 70}, .size = {55, 30}},
                {.id = "rooftop-right", .type = ObjectType::Static, .collision = CollisionType::Solid,
                 .position = {465, 70}, .size = {85, 30}},
                {.id = "exit-level2", .type = ObjectType::Trigger, .collision = CollisionType::Trigger,
                 .position = {405, 72}, .size = {60, 28}, .triggerOnce = true},
            },
            // Asset IDs for the objects above: level_2_sprites.cpp.
            .sprites = Level2Sprites(),
        };

        return definition;
    }

    Level2::Level2() : Level(Level2Definition()), birds{
        Bird(PatrolFlight{{250, 1200}, 150, 200, 520, 1.5f}),
        Bird(PatrolFlight{{650, 1080}, 170, 500, 850, 2.0f, false}),
        Bird(PatrolFlight{{400, 1000}, 160, 250, 650, 2.5f}),
        Bird(PatrolFlight{{500, 900}, 180, 350, 750, 2.5f}),
        Bird(PatrolFlight{{750, 760}, 190, 600, 900, 2.0f, false}),
        Bird(PatrolFlight{{300, 620}, 200, 200, 550, 2.5f}),
        Bird(PatrolFlight{{800, 580}, 210, 650, 950, 3.0f, false}),
        Bird(PatrolFlight{{700, 480}, 210, 550, 900, 3.0f, false}),
        Bird(PatrolFlight{{450, 350}, 220, 350, 750, 2.5f}),
        Bird(PatrolFlight{{650, 180}, 240, 500, 900, 3.5f, false})
    } {
        for (auto &event : CreateEvents()) {
            Events().RegisterEvent(std::move(event));
        }
    }

    void Level2::OnReset() {
        for (auto& bird : birds) bird.Reset();
        banterSeconds = introBanterDelay;
        remainingBanter.clear();
        lastBanter.clear();
    }

    void Level2::OnPlayerDeath() {
        const auto& source = GetPlayer().LastDamageSource();
        if (StaminaDeath()) { SayStaminaDeathDialogue(); return; }
        const auto line = source == "punishment-anvil" ? RandomDialogue({
            "That was a rather heavy bird dropping.",
            "The geese have called in an air strike.",
            "You cannot just waddle around forever.",
            "I warned you about the overhead luggage.",
            "That goose delivery was a little too punctual.",
            "Even the sky is telling you to keep moving."
        }) : RandomDialogue({
            "Well, that flight did not go as planned.",
            "Goose eggs for that attempt.",
            "Looks like your wings need work.",
            "Geese make this look easy. You make it look impossible.",
            "You have been downgraded to carry-on luggage."
        });
        Say({.text = line}, DialoguePolicy::Interrupt);
    }

    void Level2::OnRespawn() {
        Level::OnRespawn();
        Say(Definition().intro, DialoguePolicy::Interrupt);
        banterSeconds = introBanterDelay;
    }

    void Level2::UpdateBanter(float dt) {
        if (IsDying() || IsComplete()) return;
        banterSeconds -= dt;
        if (banterSeconds > 0.0f || !CanSay()) return;

        static const std::vector<std::string> banter = {
            "Well, this is a wild goose chase.",
            "I would give you directions, but I am just winging it.",
            "What the honk is going on up here?",
            "This route is not exactly the flight of least resistance.",
            "You are really ruffling some feathers today.",
            "Goose luck getting to the top.",
            "I hope you are not getting cold webbed feet.",
            "You have got to be flocking kidding me.",
            "They do not give a flying flock about your degree.",
            "I heard attendance is mandatory. Except for migratory students.",
            "Look at you, climbing the pecking order.",
            "Birds of a feather knock students off ledges together.",
            "You have a degree in falling with flying colours.",
            "Try to keep your head in the clouds and your feet on the ledge.",
            "That bird has a better career trajectory than you.",
            "A little bird told me you are going to fail.",
            "I would say break a leg, but you seem to have that covered.",
            "Can you believe these guys work for poultry wages?",
            "This is getting egg-stremely embarrassing.",
            "I have an egg-cellent plan. Do not fall.",
            "Omelette you figure this one out.",
            "Your GPA is looking a little scrambled.",
            "I think you are cracking under pressure.",
            "The early bird gets the worm. The late student gets an anvil.",
            "You are not even remotely im-peck-able.",
            "That jump was a real beak performance.",
            "No need to get in a flap.",
            "I am having a honking good time.",
            "Honk if you are failing this semester.",
            "These guys put the honk in honk and roll.",
            "The local air traffic controller has resigned.",
            "Is that a helicopter hat? Those birds have actual propellers!",
            "Heli-cop-ter? More like heli-cop-bird.",
            "They really took winging it to a whole new altitude.",
            "Imagine needing a helicopter hat when you already have wings.",
            "Those hats must be compensating for something.",
            "That goose has a pilot licence. What have you got?",
            "Canada Goose: the only campus security that comes with a propeller.",
            "Is that Canada Goose or Canada Air Force?",
            "Those are Canada geese. Sorry, they are not sorry.",
            "Canada Goose jackets are expensive. The real thing charges by the collision.",
            "They are not Canadian geese. They are Canadian airspace violations.",
            "We have reached the honk zone. There is no going back.",
            "Please fasten your seatbelt. We are expecting severe birdulence.",
            "Your flight has been delayed due to insufficient jumping skills.",
            "This is your captain speaking. Please stop falling.",
            "You are cleared for takeoff. Landing is your problem.",
            "You need a wingman. Preferably one who is not trying to push you off.",
            "If you cannot beat them, join their migration.",
            "I guess you could call this higher education.",
            "At least the geese have a sense of direction.",
            "These birds are really taking their extracurriculars to new heights.",
            "You are one missed jump away from becoming ground poultry.",
            "This level is giving me altitude sickness. And I can fly.",
            "The goose is loose. Several, actually.",
            "You look like you could use a little moral sup-poultry.",
        };
        if (remainingBanter.empty()) remainingBanter = banter;
        int index = GetRandomValue(0, static_cast<int>(remainingBanter.size()) - 1);
        // Avoid a repeat across the boundary between two full cycles.
        if (remainingBanter.size() > 1 && remainingBanter[index] == lastBanter)
            index = (index + 1) % static_cast<int>(remainingBanter.size());
        lastBanter = remainingBanter[index];
        remainingBanter.erase(remainingBanter.begin() + index);
        Say({.text = lastBanter, .effects = {.holdSeconds = 2.0f}});
        banterSeconds = GetRandomValue(8, 12);
    }

    void Level2::OnUpdate(float dt, const InputFrame &) {
        if (!std::isfinite(dt) || dt <= 0.0f) return;
        const Rectangle playerBounds = GetPlayer().Bounds();
        const auto leftPost = Objects().Get("lamppost-1")->Bounds();
        const auto rightPost = Objects().Get("lamppost-2")->Bounds();
        const bool leftPocket = playerBounds.x + playerBounds.width <= leftPost.x && playerBounds.y > leftPost.y;
        const bool rightPocket = playerBounds.x >= rightPost.x + rightPost.width && playerBounds.y > rightPost.y;
        if (GetPlayer().Grounded() && (leftPocket || rightPocket))
            DropPunishmentAnvil();
        for (auto& bird : birds) {
            bird.Update(dt, ElapsedSeconds(), playerBounds);
            HitByBird(bird, "patrol-bird-" + std::to_string(&bird - birds.data()));
        }
        UpdateBanter(dt);
    }

    void Level2::SubmitSprites(RenderQueue& queue, const Resources& resources) const {
        // Put the ladder beneath the left end of the first awning, with its rails
        // touching the platform and street. Draw it before the platform sprites.
        // Each art pixel is a 2x2 world-unit rectangle; no texture or collision object.
        const auto* platform = Objects().Get("awning-1");
        const auto* floor = Objects().Get("floor");
        if (platform && floor) {
            const Rectangle top = platform->Bounds();
            const Rectangle ground = floor->Bounds();
            const Vector2 origin{top.x + 8, top.y};
            const int rows = static_cast<int>((ground.y - top.y) / 2.0f);
            if (rows >= 8) queue.Submit(Layer::Middle, [origin, rows] {
                // Muted warm greys keep the ladder legible without harsh black
                // outlines or bright silver highlights against the building.
                constexpr Color outline{104, 96, 99, 255};
                constexpr Color highlight{183, 174, 166, 255};
                constexpr Color metal{155, 146, 142, 255};
                constexpr Color shadow{130, 121, 121, 255};
                constexpr Color bracket{118, 106, 107, 255};
                const auto pixelRect = [origin](int x, int y, int w, int h, Color color) {
                    DrawRectangleRec({origin.x + 2.0f * x, origin.y + 2.0f * y,
                                      2.0f * w, 2.0f * h}, color);
                };
                for (int x : {1, 14}) {
                    pixelRect(x, 0, 4, rows, outline);
                    pixelRect(x + 1, 1, 1, rows - 2, highlight);
                    pixelRect(x + 2, 1, 1, rows - 2, shadow);
                }
                for (int y = 4; y <= rows - 8; y += 7) {
                    pixelRect(5, y, 9, 4, outline);
                    pixelRect(5, y + 1, 9, 1, highlight);
                    pixelRect(5, y + 2, 9, 1, metal);
                }
                for (int y : {3, rows / 2, rows - 5}) {
                    for (int x : {0, 13}) {
                        pixelRect(x, y, 6, 3, bracket);
                        pixelRect(x + 2, y + 1, 1, 1, highlight);
                    }
                }
            });
        }
        Level::SubmitSprites(queue, resources);
        for (const auto& bird : birds) bird.SubmitSprites(queue, resources.Assets(), Camera().zoom);
    }

    void Level2::OnTrigger(GameObject &object) {
        if (object.Id() == "exit-level2") CompleteLevel();
        else Level::OnTrigger(object);
    }

    void Level2::DrawWorldFront(const Resources &) const {
        // Dark opening in the roof sprite, matching the gap in the collision surface.
        DrawRectangleRec({405, 70, 60, 30}, {19, 19, 19, 255});
    }

    std::unique_ptr<Level> MakeLevel2() {
        return std::make_unique<Level2>();
    }

}
