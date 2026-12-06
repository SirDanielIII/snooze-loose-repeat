#include "levels/level_3/level_3.h"

#include <utility>
#include <vector>
#include <algorithm>
#include <cmath>
#include "engine/graphics/placeholder_art.h"
#include "levels/level_3/level_3_art.h"

namespace rage {
    const LevelDefinition &Level3Definition() {
        static const LevelDefinition definition{
            .id = LevelId::Level3,
            .title = "Level 3",
            .description = "Face the Entity outside the lecture hall.",
            .plannedContent = "Final encounter ideas: shifting floors, floating furniture, paper airplanes and wall climbs.",
            .intro = {
                .text = "Oh. You're... still here. Huh.\nThat's fine. That's totally fine.",
                .speaker = "The Entity",
                .speedMultiplier = 1.0f,
                .startDelay = 0.0f,
                .fontSize = 24.0f,
                .allowSkip = true,
                .allowReplay = true
            },
            .accent = {211, 133, 136, 255},
            .backdrop = ArtId::Level3,
            .world = {0, 0, 4600, 700},
            .spawn = {100, 606},
            .objects = {
                {.id = "floor", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {0, 650}, .size = {4600, 50}, .assetId = "platform"},
                // Phase 1
                 {.id = "spikes-1", .type = ObjectType::Hazard, .collision = CollisionType::Hazard, .position = {330, 640}, .size = {1150, 75}, .assetId = "spikes"},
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
                {.id = "spikes-2", .type = ObjectType::Hazard, .collision = CollisionType::Hazard, .position = {1700, 640}, .size = {1700, 75}, .assetId = "spikes"}, // ends at the lecture hall wall
                {.id = "book-5", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {1655, 560}, .size = {30, 14}, .velocity = {0, 500}, .range = {0, 300}, .falls = true, .assetId = "book"},
                {.id = "drop-1", .type = ObjectType::Hazard, .collision = CollisionType::Hazard, .position = {0, -40}, .size = {40, 40}, .velocity = {0, 380}, .range = {0, 690}, .falls = true, .assetId = "anvil", .active = false},
                {.id = "drop-2", .type = ObjectType::Hazard, .collision = CollisionType::Hazard, .position = {0, -40}, .size = {40, 40}, .velocity = {0, 380}, .range = {0, 690}, .falls = true, .assetId = "anvil", .active = false},
                {.id = "drop-3", .type = ObjectType::Hazard, .collision = CollisionType::Hazard, .position = {0, -40}, .size = {40, 40}, .velocity = {0, 380}, .range = {0, 690}, .falls = true, .assetId = "anvil", .active = false},
                {.id = "drop-4", .type = ObjectType::Hazard, .collision = CollisionType::Hazard, .position = {0, -40}, .size = {40, 40}, .velocity = {0, 380}, .range = {0, 690}, .falls = true, .assetId = "anvil", .active = false},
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
                {.id = "vent-roof", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {3400, 290}, .size = {400, 10}},
                {.id = "vent-low", .type = ObjectType::Static, .collision = CollisionType::Solid, .position = {3560, 300}, .size = {100, 40}}, // crouch to get under

                // Inside the lecture hall
                {.id = "exit-lecture-hall", .type = ObjectType::Trigger, .collision = CollisionType::Trigger, .position = {4440, 530}, .size = {70, 120}, .active = false},

                {.id = "fall-1", .type = ObjectType::Hazard, .collision = CollisionType::Hazard, .position = {0, 0}, .size = {40, 40}, .velocity = {0, 700}, .range = {0, 610}, .falls = true, .assetId = "anvil", .active = false},
                {.id = "fall-2", .type = ObjectType::Hazard, .collision = CollisionType::Hazard, .position = {0, 0}, .size = {40, 40}, .velocity = {0, 700}, .range = {0, 610}, .falls = true, .assetId = "anvil", .active = false},
                {.id = "fall-3", .type = ObjectType::Hazard, .collision = CollisionType::Hazard, .position = {0, 0}, .size = {40, 40}, .velocity = {0, 700}, .range = {0, 610}, .falls = true, .assetId = "anvil", .active = false},
            },
            .sprites = Level3Sprites(),
            .cameraZoom = 1.5f,
        };
        return definition;
    }

    Level3::Level3() : Level(Level3Definition()) {
        for (auto &event : CreateEvents()) {
            Events().RegisterEvent(std::move(event));
        }
        SetUpStandIns();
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
        constexpr float fallObjectSize = 40.0f;
        constexpr float fallDuration = 610.0f / 700.0f;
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
        constexpr int birdMinSpeed = 170;
        constexpr int birdMaxSpeed = 230;
        constexpr int birdWobble = 15;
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

    void Level3::OnReset() {
        entityPosition = entityStart;
        entityTarget = entityPillarSpot;
        bookTimers.fill(0.0f);
        ResetFallingObjects();
        deaths = 0;
        secondsSinceBookFell = 999.0f;
        secondsSinceDeath = 999.0f;
        quietSeconds = 0.0f;
        entityVisible = true;
        anvilHasSwerved = false;
        ResetDroppingAnvils();
        ResetBirds();
        birdHasPushed = false;
        birdKilledYou = false;
        secondsSinceBirdPush = 999.0f;
    }

    // Runs every frame.
    void Level3::OnUpdate(float dt, const InputFrame &) {
        quietSeconds = CanSay() ? quietSeconds + dt : 0.0f;
        secondsSinceBookFell += dt;
        secondsSinceDeath += dt;
        secondsSinceBirdPush += dt;
        UpdateBooks(dt);
        UpdateFallingObjects(dt);
        UpdateDroppingAnvils(dt);
        UpdateBirds(dt);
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
    void Level3::DrawWorld(const Resources &resources) const {

        level3art::Hallway(resources, hallX, ElapsedSeconds());
        level3art::LectureHall(resources, hallX);
        level3art::Vent(hallX);
        level3art::LectureRoom(resources, hallX + 400, Definition().world.width);
        if (!entityVisible) return;
        const float bob = std::sin(ElapsedSeconds() * 2.0f) * 8.0f;
        float panic = 0.0f;
        const float playerX = GetPlayer().Position().x;
        if (playerX > phase1End) panic = (playerX - phase1End) / (entityDoorSpot.x - phase1End);
        if (panic > 1.0f) panic = 1.0f;
        const float shake = std::sin(ElapsedSeconds() * 40.0f) * 6.0f * panic;
        art::Entity(resources, {entityPosition.x + shake, entityPosition.y + bob, entityWidth, entityHeight});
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
            if (bookTimers[i] > 0.0f) {
                bookTimers[i] += dt;
                if (bookTimers[i] >= bookFallDelay) {
                    StartObjectFall(id);
                    secondsSinceBookFell = 0.0f;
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
        for (int i = 0; i < fallPoolSize; ++i) {
            if (fallAge[i] < 0.0f) continue;
            fallAge[i] += dt;
            if (fallAge[i] >= fallDuration + 0.15f) {
                if (GameObject *object = Objects().Get(FallId(i))) object->SetActive(false);
                fallAge[i] = -1.0f;
            }
        }
        if (GetPlayer().Position().x >= phase1End) return;
        fallTimer += dt;
        if (fallTimer < fallInterval) return;
        fallTimer -= fallInterval;
        const int slot = fallIndex % fallPoolSize;
        if (GameObject *object = Objects().Get(FallId(slot))) {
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
            fallAge[slot] = 0.0f;
        }
        ++fallIndex;
    }

    void Level3::ResetFallingObjects() {
        fallTimer = 0.0f;
        fallIndex = 0;
        fallAge.fill(-1.0f);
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
            if (position.y >= 640) anvil->SetActive(false);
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

            if (!birdFlying[i] && bookTimers[birdWakeBook[i] - 1] > 0.0f) {
                birdFlying[i] = true;
                birdPosition[i] = {playerX + birdStartAhead, birdPaths[i][0].y};
                AimBird(i, 0);
                ActivateObject(BirdId(i));
            }
            if (!birdFlying[i]) continue;

            const Vector2 target = birdTarget[i];
            const float dx = target.x - birdPosition[i].x;
            const float dy = target.y - birdPosition[i].y;
            const float distance = std::hypot(dx, dy);
            const float step = birdSpeedNow[i] * dt;
            if (dx != 0.0f) birdFacingRight[i] = dx > 0.0f;
            if (distance <= step) {
                birdPosition[i] = target;
                AimBird(i, (birdNextPoint[i] + 1) % static_cast<int>(birdPaths[i].size()));
            } else {
                birdPosition[i].x += dx / distance * step;
                birdPosition[i].y += dy / distance * step;
            }


            const Rectangle box = {birdPosition[i].x - 19, birdPosition[i].y - 11, 38, 22};
            PlaceObject(BirdId(i), box);


            if (ScriptContact(BirdId(i) + "-hit", box, CollisionType::Trigger, true, true)) {
                RequestSound("goose_honk");
                const float direction = playerX < birdPosition[i].x ? -1.0f : 1.0f;
                MutablePlayer().ApplyKnockback({direction * 320.0f, -180.0f});
                birdHasPushed = true;
                secondsSinceBirdPush = 0.0f;
            }
        }
    }

    // Draws the birds (bird sprite if it exists, otherwise the bird drawing).
    void Level3::SubmitSprites(RenderQueue &queue, const Resources &resources) const {
        Level::SubmitSprites(queue, resources);

        const AnimationData *animation = resources.Assets().Find("bird", "fly");
        const float seconds = ElapsedSeconds();
        for (int i = 0; i < birdCount; ++i) {
            if (!birdFlying[i]) continue;
            const Rectangle box = {birdPosition[i].x - 19, birdPosition[i].y - 11, 38, 22};
            const bool facingRight = birdFacingRight[i];
            const auto birdDrawing = [seconds, facingRight](Rectangle target, bool) {
                art::Bird(target, facingRight, seconds);
            };
            if (!animation) {
                queue.Submit(Layer::Middle, [box, birdDrawing] { birdDrawing(box, false); });
                continue;
            }
            const int frame = animation->IsAnimated() ? static_cast<int>(seconds * animation->fps) % animation->frames : 0;
            const Vector2 middle = {box.x + box.width / 2, box.y + box.height / 2};
            queue.Submit(resources.Assets(), *animation, frame, middle, facingRight ? Facing::Right : Facing::Left, birdDrawing);
        }
    }

    bool Level3::BirdOnScreen(int i) const {
        if (!birdFlying[i]) return false;
        const float playerX = GetPlayer().Bounds().x + GetPlayer().Bounds().width / 2;
        return std::abs(birdPosition[i].x - playerX) < 350.0f;
    }


    // Picks the bird's next point, a little off at random.
    void Level3::AimBird(int i, int point) {
        birdNextPoint[i] = point;
        birdTarget[i] = {birdPaths[i][point].x + GetRandomValue(-birdWobble, birdWobble),
                         birdPaths[i][point].y + GetRandomValue(-birdWobble, birdWobble)};
        birdSpeedNow[i] = static_cast<float>(GetRandomValue(birdMinSpeed, birdMaxSpeed));
    }

    void Level3::ResetBirds() {
        for (int i = 0; i < birdCount; ++i) {
            birdFlying[i] = false;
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

    // Standing on the floor inside the lecture hall.
    bool Level3::InLectureRoom() const {
        return GetPlayer().Position().x >= hallX + 410 && GetPlayer().Grounded();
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
