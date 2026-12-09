#include "levels/level_3/level_3.h"

#include <utility>
#include <vector>
#include <algorithm>
#include <cmath>
#include "engine/graphics/placeholder_art.h"
#include "levels/level_3/level_3_art.h"

namespace rage {
    namespace {
        constexpr float roofOpeningLeft = 60.0f, roofOpeningRight = 190.0f;
    }
    const LevelDefinition &Level3Definition() {
        static const LevelDefinition definition{
            .id = LevelId::Level3,
            .title = "Level 3",
            .intro = {
                .text = "Oh. You actually made it to school.\nWell, there's still time to turn around.",
                .speaker = "The Entity",
                .speedMultiplier = 1.0f,
                .startDelay = 0.0f,
                .fontSize = 24.0f,
            },
            .accent = {211, 133, 136, 255},
            .backdrop = ArtId::Level3,
            .world = {0, 0, 4600, 700},
            .spawn = {100, 606},
            .objects = {
                {.id = "floor", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {0, 650}, .size = {4600, 50}, .assetId = "platform"},
                // Hallway ceiling, up to the vent. Its underside (y 260) clears a standing jump from the
                // highest desk; anvils fall through it. Drawn in DrawHallCeiling.
                {.id = "hall-ceiling-left", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {0, 0}, .size = {roofOpeningLeft, 260}},
                {.id = "hall-ceiling", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {roofOpeningRight, 0}, .size = {3400 - roofOpeningRight, 260}},
                // Phase 1
                 {.id = "spikes-1", .type = ObjectType::Hazard, .collision = CollisionType::Hazard, .position = {338, 580}, .size = {1134, 70}}, // thumbtacks, drawn before anvils
                {.id = "table-1", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {250, 610}, .size = {80, 40}, .assetId = "table"},
                {.id = "book-1", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {370, 560}, .size = {30, 14}, .velocity = {0, 500}, .range = {0, 300}, .falls = true, .assetId = "book"},
                {.id = "chair-1", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {460, 500}, .size = {40, 30}, .assetId = "chair"},
                {.id = "chair-2", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {590, 470}, .size = {40, 30}, .assetId = "chair"},
                {.id = "table-2", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {720, 500}, .size = {80, 40}, .assetId = "table"},
                {.id = "table-3", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {900, 540}, .size = {80, 40}, .assetId = "table"},
                {.id = "book-2", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {1060, 560}, .size = {30, 14}, .velocity = {0, 500}, .range = {0, 300}, .falls = true, .assetId = "book"},
                {.id = "chair-3", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {1160, 520}, .size = {40, 30}, .assetId = "chair"},
                {.id = "book-3", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {1270, 500}, .size = {30, 14}, .velocity = {0, 500}, .range = {0, 300}, .falls = true, .assetId = "book"},
                {.id = "book-4", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {1370, 540}, .size = {30, 14}, .velocity = {0, 500}, .range = {0, 300}, .falls = true, .assetId = "book"},
                {.id = "pillar-1", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {1500, 350}, .size = {75, 150}, .assetId = "pillar"},

                // Phase 2

                {.id = "checkpoint-1", .type = ObjectType::Trigger, .collision = CollisionType::Trigger, .position = {1515, 606}, .size = {40, 44}},
                {.id = "spikes-2", .type = ObjectType::Hazard, .collision = CollisionType::Hazard, .position = {1708, 580}, .size = {1684, 70}}, // thumbtacks; ends at the lecture hall wall
                {.id = "book-5", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {1655, 560}, .size = {30, 14}, .velocity = {0, 500}, .range = {0, 300}, .falls = true, .assetId = "book"},
                {.id = "drop-1", .type = ObjectType::Hazard, .collision = CollisionType::Hazard, .position = {0, -40}, .size = {40, 40}, .velocity = {0, 380}, .range = {0, 650}, .falls = true, .assetId = "anvil", .active = false},
                {.id = "drop-2", .type = ObjectType::Hazard, .collision = CollisionType::Hazard, .position = {0, -40}, .size = {40, 40}, .velocity = {0, 380}, .range = {0, 650}, .falls = true, .assetId = "anvil", .active = false},
                {.id = "drop-3", .type = ObjectType::Hazard, .collision = CollisionType::Hazard, .position = {0, -40}, .size = {40, 40}, .velocity = {0, 380}, .range = {0, 650}, .falls = true, .assetId = "anvil", .active = false},
                {.id = "drop-4", .type = ObjectType::Hazard, .collision = CollisionType::Hazard, .position = {0, -40}, .size = {40, 40}, .velocity = {0, 380}, .range = {0, 650}, .falls = true, .assetId = "anvil", .active = false},
                {.id = "bird-1", .type = ObjectType::Static, .collision = CollisionType::None, .position = {1935, 580}, .size = {38, 22}, .active = false},
                {.id = "bird-2", .type = ObjectType::Static, .collision = CollisionType::None, .position = {1933, 389}, .size = {38, 22}, .active = false},
                {.id = "bird-3", .type = ObjectType::Static, .collision = CollisionType::None, .position = {2115, 440}, .size = {38, 22}, .active = false},
                {.id = "chair-4", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {1580, 475}, .size = {40, 30}, .assetId = "chair"}, // next to the pillar
                {.id = "table-4", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {1680, 410}, .size = {80, 40}, .assetId = "table"},
                {.id = "book-6", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {1845, 445}, .size = {30, 14}, .velocity = {0, 500}, .range = {0, 300}, .falls = true, .assetId = "book"},
                {.id = "book-7", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {1945, 515}, .size = {30, 14}, .velocity = {0, 500}, .range = {0, 300}, .falls = true, .assetId = "book"},
                {.id = "book-8", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {2040, 445}, .size = {30, 14}, .velocity = {0, 500}, .range = {0, 300}, .falls = true, .assetId = "book"},
                {.id = "table-5", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {2090, 505}, .size = {80, 40}, .assetId = "table"},
                {.id = "book-9", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {2240, 460}, .size = {30, 14}, .velocity = {0, 500}, .range = {0, 300}, .falls = true, .assetId = "book"},
                {.id = "book-10", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {2390, 440}, .size = {30, 14}, .velocity = {0, 500}, .range = {0, 300}, .falls = true, .assetId = "book"},
                {.id = "table-6", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {2520, 500}, .size = {80, 40}, .assetId = "table"},
                {.id = "book-11", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {2670, 540}, .size = {30, 14}, .velocity = {0, 500}, .range = {0, 300}, .falls = true, .assetId = "book"},
                {.id = "chair-6", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {2760, 480}, .size = {40, 30}, .assetId = "chair"},
                {.id = "book-12", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {2860, 430}, .size = {30, 14}, .velocity = {0, 500}, .range = {0, 300}, .falls = true, .assetId = "book"},
                {.id = "book-13", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {2990, 440}, .size = {30, 14}, .velocity = {0, 500}, .range = {0, 300}, .falls = true, .assetId = "book"},
                {.id = "chair-7", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {3110, 470}, .size = {40, 30}, .assetId = "chair"},
                {.id = "book-14", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {3230, 450}, .size = {30, 14}, .velocity = {0, 500}, .range = {0, 300}, .falls = true, .assetId = "book"},
                {.id = "chair-8", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {3340, 420}, .size = {40, 30}, .assetId = "chair"}, // jump into the vent from here

                // The vent through the lecture hall wall (no assetId = invisible, the art is drawn in level_3_art.cpp)
                {.id = "hall-wall", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {3400, 380}, .size = {400, 270}},
                {.id = "vent-roof", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {3400, 0}, .size = {400, 300}}, // solid above the vent, like Level 0's vent block
                // Classroom ceiling, level with the vent roof so you come out of the vent under it.
                {.id = "room-ceiling", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {3800, 0}, .size = {800, 300}},
                {.id = "vent-low", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {3560, 300}, .size = {100, 40}}, // crouch to get under

                // Inside the lecture hall
                {.id = "exit-lecture-hall", .type = ObjectType::Trigger, .collision = CollisionType::Trigger, .position = {4440, 530}, .size = {70, 120}, .active = false},

                {.id = "fall-1", .type = ObjectType::Hazard, .collision = CollisionType::Hazard, .position = {0, 0}, .size = {40, 40}, .velocity = {0, 700}, .range = {0, 610}, .falls = true, .assetId = "anvil", .active = false},
                {.id = "fall-2", .type = ObjectType::Hazard, .collision = CollisionType::Hazard, .position = {0, 0}, .size = {40, 40}, .velocity = {0, 700}, .range = {0, 610}, .falls = true, .assetId = "anvil", .active = false},
                {.id = "fall-3", .type = ObjectType::Hazard, .collision = CollisionType::Hazard, .position = {0, 0}, .size = {40, 40}, .velocity = {0, 700}, .range = {0, 610}, .falls = true, .assetId = "anvil", .active = false},
            },
            .sprites = Level3Sprites(),
            .cameraZoom = 2,
        };
        return definition;
    }

    namespace {
        constexpr float entityWidth = 100.0f;
        constexpr float entityHeight = 130.0f;
        constexpr Vector2 entityStart = {640.0f, 480.0f};
        constexpr Vector2 entityPillarSpot = {1745.0f, 470.0f};
        constexpr Vector2 entityDoorSpot = {3300.0f, 470.0f};
        constexpr Vector2 entityRoomSpot = {4250.0f, 500.0f};
        constexpr float hallX = 3400.0f;
        constexpr float entityLeaveTime = 4.0f;
        constexpr float entitySpeed = 450.0f;
        constexpr int bookCount = 14;
        constexpr float bookFallDelay = 0.8f;
        constexpr float phase1End = 1500.0f;
        constexpr float fallInterval = 1.1;
        constexpr float fallWarning = 0.8f;
        constexpr float anvilGroundHold = 0.20f;
        constexpr float anvilGroundFade = 0.35f;
        constexpr float fallObjectSize = 40.0f;
        constexpr int fallPoolSize = 3;
        constexpr float firstFallX = 430.0f;
        constexpr float lastFallX = 1450.0f;
        std::string FallId(int i) { return "fall-" + std::to_string(i + 1); }
        constexpr float phase2Start = 1580.0f;
        constexpr float phase2End = 3360.0f;
        constexpr float idleSeconds = 3.0f;
        constexpr float idleRange = 40.0f;
        constexpr int dropPoolSize = 4;
        constexpr float dropTurnAbove = 180.0f;
        constexpr float dropMaxSwerve = 80.0f;
        constexpr float dropSideSpeed = 300.0f;
        std::string DropId(int i) { return "drop-" + std::to_string(i + 1); }

        constexpr int birdCount = 3;
        constexpr float birdStartAhead = 650.0f;
        const std::vector<Vector2> birdPaths[birdCount] = {
            // bird-1: up from the bottom left, along the ceiling, loop at the top right
            {{1935, 580}, {1869, 553}, {1957, 491}, {2032, 440}, {2101, 389}, {2389, 391}, {2635, 375},
             {2676, 346}, {2717, 397}, {2654, 399}, {2651, 361}},
            // bird-2: from the left, dives down through the middle, then a small square near the floor
            {{1933, 389}, {1904, 392}, {1909, 406}, {2101, 402}, {2327, 562}, {2474, 573},
             {2506, 563}, {2552, 565}, {2552, 604}, {2506, 601}, {2506, 563}},
            // bird-3: a zig-zag, straight across the middle, then a square by table-6
            {{2115, 440}, {2087, 452}, {2149, 469}, {2115, 452}, {2519, 454},
             {2512, 434}, {2565, 440}, {2565, 471}, {2531, 469}, {2529, 454}},
        };
        constexpr int birdWakeBook[birdCount] = {6, 7, 7};
        std::string BirdId(int i) { return "bird-" + std::to_string(i + 1); }
    }

    Level3::Level3() : Level(Level3Definition()), birds{
        Bird(PathFlight{birdPaths[0]}),
        Bird(PathFlight{birdPaths[1]}),
        Bird(PathFlight{birdPaths[2]})
    } {
        for (auto &event : CreateEvents()) {
            Events().RegisterEvent(std::move(event));
        }
        SetUpStandIns();
    }

    void Level3::OnReset() {
        anvilRestSeconds.clear();
        entityPosition = entityStart;
        entityTarget = entityPillarSpot;
        bookTimers.fill(0.0f);
        ResetFallingObjects();
        secondsSinceBookFell = 999.0f;
        lastBookDropUnderPlayerAt = -1000.0f;
        quietSeconds = 0.0f;
        entityVisible = true;
        entityAlpha = 1.0f;
        entityFading = false;
        seatOpen = false;
        roofEntry = false;
        walkingToSeat = false;
        ending = false;
        endingTime = 0.0f;
        farewellSaid = false;
        creditsTime = -1.0f;
        anvilHasSwerved = false;
        ResetDroppingAnvils();
        ResetBirds();
        birdHasPushed = false;
        secondsSinceBirdPush = 999.0f;
    }

    void Level3::OnPlayerDeath() {
        const auto& source = GetPlayer().LastDamageSource();
        std::string line;
        if (StaminaDeath()) { SayStaminaDeathDialogue(); return; }
        if (source == "punishment-anvil") {
            line = RandomDialogue({
                "Did you think I was going to let you stand there?",
                "You snooze, you lose. Literally.",
                "That is NOT a designated resting area.",
                "Taking a study break before you even get to class? Bold.",
                "Bonk! Back to class with you.",
                "Attendance is mandatory. Standing still is not."
            });
        } else if (source.starts_with("drop-")) {
            line = RandomDialogue({
                "HAHAHAHA! Did you see your FACE?!",
                "AHAHA! Oh, that one's going in my highlight reel.",
                "Bonk! Hehehe... BONK!",
                "I told you not to stand still!",
                "That anvil has better aim than you have attendance.",
                "You can dodge your assignments, but not that, apparently.",
                "You watched it fall all the way down, huh?"
            });
        } else if (source.starts_with("fall-")) {
            line = RandomDialogue({
                "Is that... an anvil? In a school? Weird.",
                "That is one way to drop a course.",
                "You really felt the weight of your education there.",
                "I guess that lecture was a little too heavy.",
                "You know, your bed does not have any falling anvils.",
                "That was a rather hands-on lesson in gravity."
            });
        } else if (source.starts_with("spikes-") && secondsSinceBirdPush < 2.0f) {
            line = RandomDialogue({
                "HAHA! Pecked right off! Good bird. Very good bird.\nHe gets an extra crumb tonight.",
                "Bird: one. University student: zero.",
                "My birds are doing better in school than you.",
                "I paid that bird in breadcrumbs. Worth every crumb.",
                "A bird just dropped you onto a thousand thumbtacks. Impressive.",
                "Outsmarted by something that eats crumbs off the floor."
            });
        } else if (source.starts_with("spikes-") && ElapsedSeconds() - lastBookDropUnderPlayerAt < 2.0f) {
            line = RandomDialogue({
                "And that concludes today's lesson on falling books.",
                "See? Books can't hold you up.",
                "You really fell for that textbook trap, huh?",
                "That book was overdue anyway.",
                "That was a cliffhanger. Without the hanging part.",
                "You trusted the textbook more than you should have."
            });
        } else if (source.starts_with("spikes-")) {
            line = RandomDialogue({
                "Those are THUMBTACKS, not floor decorations.",
                "At least you got the point.",
                "You could have just pinned a note to the board, you know.",
                "Your performance is not exactly on point, is it?",
                "Ouch. That looked like it hurt.\nYour bed doesn't hurt. Just saying.",
                "The floor is lava. Well, worse than lava. Thumbtacks.",
                "You really pinned the blame on yourself there."
            });
        } else if (source.starts_with("book-")) {
            line = RandomDialogue({
                "Death by textbook. A university classic.",
                "I told you books cannot hold you up!",
                "Maybe you should have read the instructions.",
                "Well, that chapter is closed.",
                "And you thought buying textbooks was painful.",
                "That textbook had a very strong opening chapter."
            });
        } else if (GetPlayer().LastCollision().crushed) {
            line = RandomDialogue({
                "I know university is stressful, but this is a bit much.",
                "Look at you, squeezed into the curriculum.",
                "Crushed by academic pressure. Literally.",
                "Maybe take a lighter course load next semester.",
                "There goes your personal space."
            });
        } else {
            line = RandomDialogue({
                "Ouch. That looked like it hurt.\nYour bed doesn't hurt. Just saying.",
                "You could still go home, you know.",
                "I am starting to think you like doing this.",
                "Class dismissed. For you, anyway.",
                "It is not too late to go back to sleep.",
                "I hope you are not taking this course for a grade."
            });
        }
        Say({.text = line, .effects = {.holdSeconds = 1.5f}},
            DialoguePolicy::Interrupt);
    }

    void Level3::EnterFromRoof() {
        roofEntry = true;
        MutablePlayer().Stop();
        MutablePlayer().SetPosition({Definition().spawn.x, 0.0f});
    }

    bool Level3::DebugJumpToCheckpoint(int number) {
        if (number == 1) return Level::DebugJumpToCheckpoint(number);
        if (number != 2) return false;
        Restart();
        SetRespawnPoint(Objects().Get("checkpoint-1")->Position());
        RestartCheckpoint();
        return true;
    }

    void Level3::OnRespawn() {
        roofEntry = false;
        anvilRestSeconds.clear();
        if (ending) {
            Restart();
            return;
        }
        ResetBooks();
        lastBookDropUnderPlayerAt = -1000.0f;
        secondsSinceBookFell = 999.0f;
        ResetFallingObjects();
        ResetDroppingAnvils();
        ResetBirds();
        secondsSinceBirdPush = 999.0f;
        Level::OnRespawn();
    }

    // Runs every frame.
    void Level3::OnUpdate(float dt, const InputFrame &input) {
        if (roofEntry && GetPlayer().Grounded()) roofEntry = false;
        quietSeconds = CanSay() ? quietSeconds + dt : 0.0f;
        secondsSinceBookFell += dt;
        secondsSinceBirdPush += dt;
        UpdateAnvilFades(dt);
        const auto body = GetPlayer().Bounds();
        const auto pillar = Objects().Get("pillar-1")->Bounds();
        if (GetPlayer().Grounded() && std::abs(body.y + body.height - pillar.y) < 2
            && body.x < pillar.x + pillar.width && body.x + body.width > pillar.x)
            DropPunishmentAnvil("I don't think you're supposed to be there.");
        UpdateBooks(dt);
        UpdateFallingObjects(dt);
        UpdateDroppingAnvils(dt);
        UpdateBirds(dt);
        if (entityFading && !seatOpen && CanSay()) {
            seatOpen = true;
            ActivateObject("exit-lecture-hall", false);
        }
        UpdateEnding(dt, input);
        if (entityFading) {
            entityAlpha -= dt;
            if (entityAlpha <= 0.0f) entityVisible = false;
        }
        if (ElapsedSeconds() < entityLeaveTime) return;
        const float dx = entityTarget.x - entityPosition.x;
        const float dy = entityTarget.y - entityPosition.y;
        const float distance = std::hypot(dx, dy);
        const float step = entitySpeed * dt;
        if (distance <= step) {
            entityPosition = entityTarget;
        } else {
            entityPosition.x += dx / distance * step;
            entityPosition.y += dy / distance * step;
        }
    }

    // Background and the Entity.
    // Thumbtack floors: a row of tacks in rainbow order along each spike strip.
    static void DrawThumbtacks(const Resources &resources) {
        const auto *tack = resources.Assets().Find("thumbtack", "");
        if (!tack) return;
        for (const auto &[from, to] : {std::pair{330.0f, 1480.0f}, std::pair{1700.0f, 3400.0f}}) {
            int colour = 0;
            for (float x = from + 2; x + 32 <= to; x += 36)
                resources.Assets().Draw(*tack, colour++ % 7, {x + 16, 650}, Facing::None, {}, 2.0f);
        }
    }

    void Level3::DrawWorldFront(const Resources &resources) const {
        DrawSleepingZs(resources);
    }

    // Floor: solid #131313 with the floor tile repeated along its top at 2x, the last copy cut off.
    void DrawFloorTiles(const Resources &resources) {
        const auto *tile = resources.Assets().Find("l3_floor_tile", "");
        if (!tile) return;
        const Rectangle floor{0, 650, 4600, 50};
        DrawRectangleRec(floor, {19, 19, 19, 255});
        const float w = tile->frameWidth * 2.0f, h = tile->frameHeight * 2.0f;
        for (float x = floor.x; x < floor.x + floor.width; x += w) {
            const float cut = std::min(w, floor.x + floor.width - x);
            resources.Assets().DrawFrameSlice(*tile, 0, {0, 0, cut / 2, static_cast<float>(tile->frameHeight)}, {x, floor.y, cut, h});
        }
    }

    // Hallway ceiling (the solid hall-ceiling object): #131313 with the popcorn ceiling tile
    // along its underside at 2x.
    void DrawHallCeiling(const Resources &resources, float endX) {
        const auto *tile = resources.Assets().Find("popcorn_ceiling", "");
        if (!tile) return;
        const float h = tile->frameHeight * 2.0f, w = tile->frameWidth * 2.0f, bottom = 260;
        const auto segment = [&](float left, float right) {
            DrawRectangleRec({left, -400, right - left, bottom + 400}, {19, 19, 19, 255});
            for (float x = left; x < right; x += w) {
                const float cut = std::min(w, right - x);
                resources.Assets().DrawFrameSlice(*tile, 0, {0, 0, cut / 2, static_cast<float>(tile->frameHeight)}, {x, bottom - h, cut, h});
            }
        };
        segment(0, roofOpeningLeft);
        segment(roofOpeningRight, endX);
    }

    // Repeats a Level 0 edge tile at 2x across `area`. Horizontal tiles show their top rows
    // (or bottom rows with fromBottom); vertical tiles can be mirrored for left-hand walls.
    void TileEdge(const Resources &r, const char *assetId, Rectangle area, bool vertical, bool fromBottom = false, bool mirror = false) {
        const auto *t = r.Assets().Find(assetId, "");
        if (!t) return;
        const float fw = static_cast<float>(t->frameWidth), fh = static_cast<float>(t->frameHeight);
        if (!vertical) {
            const float th = std::min(fh, area.height / 2), sy = fromBottom ? fh - th : 0;
            for (float x = area.x; x < area.x + area.width; x += fw * 2) {
                const float cut = std::min(fw * 2, area.x + area.width - x);
                r.Assets().DrawFrameSlice(*t, 0, {0, sy, cut / 2, th}, {x, area.y, cut, th * 2});
            }
        } else {
            const float tw = std::min(fw, area.width / 2);
            for (float y = area.y; y < area.y + area.height; y += fh * 2) {
                const float cut = std::min(fh * 2, area.y + area.height - y);
                r.Assets().DrawFrameSlice(*t, 0, {0, 0, mirror ? -tw : tw, cut / 2}, {area.x, y, tw * 2, cut});
            }
        }
    }

    // The vent, styled like Level 0's: dark #272727 inside, #131313 structure, and the metal
    // ceiling, floor and wall tiles on every edge that faces the inside of the vent.
    void DrawMetalVent(const Resources &r, float hallX) {
        if (!r.Assets().Find("vent_ceiling", "")) return;
        const Color inside{39, 39, 39, 255}, solid{19, 19, 19, 255};
        DrawRectangleRec({hallX, 300, 400, 80}, inside);
        DrawRectangleRec({hallX, 0, 400, 300}, solid);                        // vent-roof, up to the top
        TileEdge(r, "vent_ceiling", {hallX, 280, 400, 20}, false, true);       // its underside
        TileEdge(r, "vent_wall", {hallX, 260, 20, 40}, true);                  // the step down from the hall ceiling
        TileEdge(r, "trim_floor_vent", {hallX, 380, 400, 20}, false);          // top of the hall wall
        const Rectangle low{hallX + 160, 300, 100, 40};                        // vent-low, crouch under it
        DrawRectangleRec(low, solid);
        TileEdge(r, "vent_wall", {low.x, low.y, 20, low.height}, true);        // faces the left part
        TileEdge(r, "vent_wall", {low.x + low.width - 20, low.y, 20, low.height}, true, false, true);
        TileEdge(r, "vent_ceiling", {low.x, low.y + low.height - 20, low.width, 20}, false, true);
    }

    // Classroom ceiling (the solid room-ceiling object): #131313 with the popcorn tile underneath.
    void DrawRoomCeiling(const Resources &r, float roomX, float worldWidth) {
        if (!r.Assets().Find("popcorn_ceiling", "")) return;
        DrawRectangleRec({roomX, 0, worldWidth - roomX, 300}, {19, 19, 19, 255});
        TileEdge(r, "popcorn_ceiling", {roomX, 280, worldWidth - roomX, 20}, false, true);
    }

    void Level3::DrawWorld(const Resources &resources) const {

        level3art::Hallway(resources, hallX, ElapsedSeconds());
        DrawHallCeiling(resources, hallX); // stops where the vent starts
        level3art::LectureHall(resources, hallX);
        level3art::Vent(hallX);
        DrawMetalVent(resources, hallX); // covers the old vent drawing; the ladder stays
        level3art::LectureRoom(resources, hallX + 400, Definition().world.width);
        DrawRoomCeiling(resources, hallX + 400, Definition().world.width);
        DrawFloorTiles(resources);
        if (!entityVisible) return;
        const float bob = std::sin(ElapsedSeconds() * 2.0f) * 8.0f;
        float panic = 0.0f;
        const float playerX = GetPlayer().Position().x;
        if (playerX > phase1End) panic = (playerX - phase1End) / (entityDoorSpot.x - phase1End);
        if (panic > 1.0f) panic = 1.0f;
        const float shake = std::sin(ElapsedSeconds() * 40.0f) * 6.0f * panic;
        const Rectangle entity{entityPosition.x + shake, entityPosition.y + bob, entityWidth, entityHeight};
        // Placeholder: the Level 0 Entity sprite at 2x, standing on the bottom of its box.
        if (const auto *sprite = resources.Assets().Find("the_entity", ""))
            resources.Assets().Draw(*sprite, 0, {entity.x + entity.width / 2, entity.y + entity.height}, Facing::None, {}, 2.0f,
                                    Fade(WHITE, std::max(entityAlpha, 0.0f)));
        else art::Entity(resources, entity);
    }


    // How far a book wiggles while it is about to fall.
    float Level3::BookShake(const std::string &id) const {
        for (int i = 0; i < bookCount; ++i) {
            if (id != "book-" + std::to_string(i + 1)) continue;
            if (bookTimers[i] <= 0.0f || bookTimers[i] >= bookFallDelay) return 0.0f;
            return std::sin(ElapsedSeconds() * 70.0f) * 2.0f;
        }
        return 0.0f;
    }

    // Drawings used until Hunter's sprites exist.
    void Level3::SetUpStandIns() {
        SetStandIn("floor", [](Rectangle bounds) { level3art::Floor(bounds); });
        SetStandIn("pillar-1", [](Rectangle bounds) { level3art::TextbookTower(bounds); });
        for (int i = 0; i < bookCount; ++i) {
            const std::string id = "book-" + std::to_string(i + 1);
            SetStandIn(id, [this, id](Rectangle bounds) {
                bounds.x += BookShake(id);
                level3art::PlaceholderBox(bounds);
            });
        }
    }

    // Books fall 0.8 s after you land on them.
    void Level3::UpdateBooks(float dt) {
        const Rectangle body = GetPlayer().Bounds();
        for (int i = 0; i < bookCount; ++i) {
            const std::string id = "book-" + std::to_string(i + 1);
            GameObject *book = Objects().Get(id);
            if (!book) continue;
            const Rectangle top = book->CollisionBounds();
            const bool standing = GetPlayer().Grounded()
                                  && std::abs((body.y + body.height) - top.y) < 2.0f
                                  && body.x + body.width > top.x
                                  && body.x < top.x + top.width;

            if (standing && bookTimers[i] == 0.0f) bookTimers[i] = 0.0001f;
            if (bookTimers[i] > 0.0f && bookTimers[i] < bookFallDelay) {
                bookTimers[i] += dt;
                if (bookTimers[i] >= bookFallDelay) {
                    if (StartObjectFall(id)) RequestSound("book_break");
                    secondsSinceBookFell = 0.0f;
                    if (standing) lastBookDropUnderPlayerAt = ElapsedSeconds();
                }
            }
        }
    }

    void Level3::ResetBooks() {
        bookTimers.fill(0.0f);
        for (int i = 0; i < bookCount; ++i) {
            if (GameObject *book = Objects().Get("book-" + std::to_string(i + 1))) book->Reset();
        }
    }

    // Phase 1 anvils.
    void Level3::UpdateFallingObjects(float dt) {
        if (GetPlayer().Position().x >= phase1End) return;
        fallTimer += dt;
        if (fallTimer < fallInterval) return;
        fallTimer -= fallInterval;
        const int slot = fallIndex % fallPoolSize;
        if (GameObject *object = Objects().Get(FallId(slot))) {
            if (object->IsActive()) return;
            anvilRestSeconds.erase(object->Id());
            object->Reset();
            // The first anvil always falls in the same spot, the rest fall
            // in a random spot near you that isn't above a table, chair, book or the pillar.
            float x = firstFallX;
            if (fallIndex > 0) {
                for (int tries = 0; tries < 20; ++tries) {
                    x = GetPlayer().Position().x + GetRandomValue(-60, 220);
                    x = std::clamp(x, firstFallX, lastFallX);
                    if (!AboveObject(x)) break;
                }
                if (AboveObject(x)) return; // no clear spot this time, skip this anvil
            }
            object->SetPosition({x - fallObjectSize / 2, object->Position().y});
            object->SetActive(true);
            StartObjectFall(FallId(slot));
        }
        ++fallIndex;
    }

    void Level3::ResetFallingObjects() {
        fallTimer = 0.0f;
        fallIndex = 0;
        for (int i = 0; i < fallPoolSize; ++i) {
            if (GameObject *object = Objects().Get(FallId(i))) object->Reset();
        }
    }
    // Phase 2 anvils: if you stay in one spot for 3 seconds, one drops on you
    // and turns toward you mid-air.
    void Level3::UpdateDroppingAnvils(float dt) {
        const Rectangle player = GetPlayer().Bounds();
        const float playerX = player.x + player.width / 2;
        const float playerTop = player.y;

        // Moving far enough away from the spot restarts the idle timer.
        if (std::abs(playerX - idleSpot.x) > idleRange || std::abs(playerTop - idleSpot.y) > idleRange) {
            idleSpot = {playerX, playerTop};
            idleTimer = 0.0f;
        }

        if (PlayerBetween(phase2Start, phase2End)) {
            idleTimer += dt;
            if (idleTimer >= idleSeconds) {
                idleTimer = 0.0f;
                const int slot = dropNext;
                dropNext = (dropNext + 1) % dropPoolSize;
                if (GameObject *anvil = Objects().Get(DropId(slot))) {
                    anvilRestSeconds.erase(anvil->Id());
                    anvil->Reset();
                    anvil->SetPosition({playerX - 20, playerTop - 420});
                    anvil->SetActive(true);
                    StartObjectFall(DropId(slot));
                    dropTurned[slot] = false;
                }
            }
        }

        for (int i = 0; i < dropPoolSize; ++i) {
            GameObject *anvil = Objects().Get(DropId(i));
            if (!anvil || !anvil->IsActive()) continue;
            if (anvil->State() == "land") continue;
            Vector2 position = anvil->Position();
            const float centre = position.x + 20;

            if (!dropTurned[i] && position.y >= playerTop - dropTurnAbove) {
                dropTurned[i] = true;
                dropTargetX[i] = std::clamp(playerX, centre - dropMaxSwerve, centre + dropMaxSwerve);
                anvilHasSwerved = true;
            }
            if (dropTurned[i]) {
                float step = dropSideSpeed * dt;
                if (std::abs(dropTargetX[i] - centre) < step) step = std::abs(dropTargetX[i] - centre);
                position.x += dropTargetX[i] > centre ? step : -step;
                anvil->SetPosition(position);
            }
        }
    }

    void Level3::UpdateAnvilFades(float dt) {
        for (const auto& object : Objects().Objects()) {
            if (object->AssetId() != "anvil") continue;
            if (!object->IsActive() || object->State() != "land") {
                anvilRestSeconds.erase(object->Id());
                continue;
            }
            auto& rest = anvilRestSeconds[object->Id()];
            rest += dt;
            object->SetOpacity(std::clamp(1.0f - (rest - anvilGroundHold) / anvilGroundFade, 0.0f, 1.0f));
            if (rest >= anvilGroundHold + anvilGroundFade) object->SetActive(false);
        }
    }

    void Level3::ResetDroppingAnvils() {
        idleTimer = 0.0f;
        idleSpot = {0, 0};
        dropNext = 0;
        dropTurned.fill(false);
        for (int i = 0; i < dropPoolSize; ++i) {
            if (GameObject *anvil = Objects().Get(DropId(i))) {
                anvil->Reset();
                anvil->SetActive(false);
            }
        }
    }

    // Birds wake up on their book, then follow their path.
    void Level3::UpdateBirds(float dt) {
        const Rectangle player = GetPlayer().Bounds();
        const float playerX = player.x + player.width / 2;
        for (int i = 0; i < birdCount; ++i) {

            auto &bird = birds[i];
            if (!bird.IsActive() && bookTimers[birdWakeBook[i] - 1] > 0.0f) {
                bird.Wake({playerX + birdStartAhead, birdPaths[i][0].y});
                ActivateObject(BirdId(i));
            }
            if (!bird.IsActive()) continue;
            bird.Update(dt, ElapsedSeconds(), player);
            PlaceObject(BirdId(i), bird.Bounds());
            if (HitByBird(bird, BirdId(i) + "-hit")) {
                birdHasPushed = true;
                secondsSinceBirdPush = 0.0f;
            }
        }
    }

    // Draws the birds (bird sprite if it exists, otherwise the bird drawing).
    void Level3::SubmitSprites(RenderQueue &queue, const Resources &resources) const {
        const auto submit = [&](const GameObject &object) {
            object.SubmitSprites(queue, resources.Assets(), [&resources, accent = Definition().accent](Rectangle bounds, bool) {
                art::Platform(resources, bounds, accent);
            });
        };
        for (const auto &object : Objects().Objects())
            if (object->AssetId() != "anvil" && !object->Id().starts_with("book-") && object->Id() != "pillar-1") submit(*object);
        for (const auto &bird : birds) bird.SubmitSprites(queue, resources.Assets(), Camera().zoom);

        // Keep thumbtacks in front of the scenery, but behind books, anvils and player.
        queue.Submit(Layer::Middle, [&resources] { DrawThumbtacks(resources); });
        for (const auto &object : Objects().Objects())
            if (object->Id().starts_with("book-") || object->Id() == "pillar-1") submit(*object);
        for (const auto &object : Objects().Objects())
            if (object->AssetId() == "anvil") submit(*object);
    }

    bool Level3::BirdOnScreen(int i) const {
        if (!birds[i].IsActive()) return false;
        const float playerX = GetPlayer().Bounds().x + GetPlayer().Bounds().width / 2;
        return std::abs(birds[i].Bounds().x + birds[i].Bounds().width / 2 - playerX) < 350.0f;
    }

    void Level3::ResetBirds() {
        for (int i = 0; i < birdCount; ++i) {
            birds[i].Reset();
            if (GameObject *bird = Objects().Get(BirdId(i))) {
                bird->Reset();
                bird->SetActive(false);
            }
        }
    }

    bool Level3::AnvilWarningShowing() const {
        return GetPlayer().Position().x < phase1End && fallTimer >= fallInterval - fallWarning;
    }

    void Level3::SendEntityToDoor() {
        entityTarget = entityDoorSpot;
    }

    void Level3::SendEntityToRoom() {
        entityTarget = entityRoomSpot;
    }

    bool Level3::InParkour() const {
        return GetPlayer().Position().x < 1480.0f;
    }

    // True if an anvil falling at x would land on one of the Phase 1 objects.
    bool Level3::AboveObject(float x) const {
        const char *ids[] = {"table-1", "table-2", "table-3", "chair-1", "chair-2", "chair-3",
                             "book-1", "book-2", "book-3", "book-4", "pillar-1"};
        for (const char *id : ids) {
            const GameObject *object = Objects().Get(id);
            if (!object) continue;
            const Rectangle b = object->CollisionBounds();
            if (x + fallObjectSize / 2 > b.x - 5 && x - fallObjectSize / 2 < b.x + b.width + 5) return true;
        }
        return false;
    }

    // Inside the vent through the lecture hall wall.
    bool Level3::InVent() const {
        const Vector2 position = GetPlayer().Position();
        return position.x >= hallX - 5 && position.x < hallX + 400 && position.y < 380.0f;
    }

    // Anywhere inside the classroom, even while airborne.
    bool Level3::InLectureRoom() const {
        return GetPlayer().Position().x >= hallX + 400;
    }

    bool Level3::PlayerBetween(float left, float right) const {
        const float x = GetPlayer().Position().x;
        return x >= left && x < right;
    }

    bool Level3::StandingOnChair() const {
        if (!GetPlayer().Grounded()) return false;
        const Rectangle body = GetPlayer().Bounds();
        for (const char *id : {"chair-1", "chair-2", "chair-3"}) {
            const GameObject *chair = Objects().Get(id);
            if (!chair) continue;
            const Rectangle seat = chair->CollisionBounds();
            if (std::abs(body.y + body.height - seat.y) < 2.0f && body.x + body.width > seat.x
                && body.x < seat.x + seat.width) return true;
        }
        return false;
    }

    std::unique_ptr<Level> MakeLevel3() { return std::make_unique<Level3>(); }
}
