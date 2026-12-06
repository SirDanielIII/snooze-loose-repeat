#include "levels/level_0/level_0.h"
#include "ui/hud/gameplay_hud.h"
#include "ui/theme.h"
#include "rlgl.h"
#include "engine/graphics/placeholder_art.h"

#include <cmath>

namespace rage {
    namespace {
        constexpr Color ink{22, 26, 36, 255}, wood{112, 69, 59, 255}, mint{120, 193, 178, 255},
                        brass{238, 190, 101, 255}, porcelain{191, 210, 211, 255}, ember{243, 108, 68, 255};

        void Block(Rectangle b, Color fill)
        {
            DrawRectangleRec(b, fill);
            DrawRectangleLinesEx(b, 1, ink);
            DrawRectangleRec({b.x + 1, b.y + 1, b.width - 2, 1}, Fade(WHITE, 0.25f));
        }

        void Slats(Rectangle b, Color fill)
        {
            Block(b, fill);
            for (float y = b.y + 5; y < b.y + b.height - 2; y += 6)
                DrawRectangleRec({b.x + 1, y, b.width - 2, 1}, Fade(ink, 0.6f));
        }

        void Liquid(Rectangle b, Color fill, float clock, bool live = false)
        {
            DrawRectangleRec(b, Fade(fill, 0.8f));
            const int offset = static_cast<int>(clock * 8) % 12;
            for (float x = b.x + offset; x + 8 < b.x + b.width; x += 16) {
                DrawRectangleRec({x, b.y + 1, 5, 1}, porcelain);
                DrawRectangleRec({x + 4, b.y + 2, 4, 1}, porcelain);
                if (live) {
                    DrawLineEx({x + 6, b.y + 1}, {x + 9, b.y - 2}, 1, brass);
                    DrawLineEx({x + 9, b.y - 2}, {x + 11, b.y + 2}, 1, brass);
                    DrawLineEx({x + 11, b.y + 2}, {x + 14, b.y}, 1, brass);
                }
            }
        }
    }

    std::vector<SpriteAssignment> Level0Sprites()
    {
        return {
            {"laundry-*", "laundry"}, {"entity", "the_entity"},
            {"toilet", "toilet"}, {"sink", "bath_sink"},
            {"kitchen-counter", "counter"}, {"kitchen-table", "table"}, {"chair", "kitchen_chair"},
            {"chair-front", "kitchen_chair_front"},
            {"kitchen-island", "island"}, {"microwave", "microwave"},
            {"kitchen-sink", "kitchen_sink"}, {"stove", "stove"},
            {"dishwasher", "dishwasher"}, {"kitchen-cabinet", "kitchen_cabinet"},
            {"car-left", "parked_car"}, {"car-right", "parked_car"}
        };
    }

    // This level uses native-size furniture and 1.5x cars. Fitting the full frame
    // preserves transparent padding; hitboxes are authored against its pixels.
    void Level0::SubmitSprites(RenderQueue &queue, const Resources &resources) const
    {
        const auto &assets = resources.Assets();
        for (const auto &object : Objects().Objects()) {
            if (!object->IsActive() || !object->IsVisible()) continue;
            if (object->Id() == "sleeper") {
                if (const auto *player = assets.Find(playerAssetId, "idle")) {
                    const auto b = object->Bounds();
                    queue.Submit(Layer::Middle, [&assets, player, b] {
                        rlPushMatrix();
                        rlTranslatef(b.x + b.width, b.y + b.height / 2 + 1, 0);
                        rlRotatef(-90, 0, 0, 1);
                        assets.Draw(*player, 0, {0, 0}, Facing::Right, {}, 1);
                        rlPopMatrix();
                    });
                    continue;
                }
            }
            const auto *animation = assets.Find(object->AssetId(), object->State());
            if (!animation) animation = assets.Find(object->AssetId(), "");
            if (animation) queue.SubmitFitted(assets, *animation, 0, object->Bounds(), Facing::None, Camera().zoom);
            else object->SubmitSprites(queue, assets);
        }
    }

    void Level0::InstallStandIns()
    {
        SetStandIn("bed", [](Rectangle b) {
            Block(b, wood);
            Block({b.x + 2, b.y, b.width - 4, 7}, mint);
            Block({b.x, b.y - 10, 3, b.height + 10}, wood);
            Block({b.x + 4, b.y - 3, 10, 5}, porcelain);
        });
        SetStandIn("sleeper", [](Rectangle b) {
            Block({b.x, b.y, 7, 7}, brass);
            Block({b.x + 7, b.y + 1, b.width - 7, 7}, mint);
        });
        SetStandIn("shower", [](Rectangle b) {
            Block(b, porcelain);
            DrawRectangleRec({b.x + 2, b.y + 3, b.width - 4, b.height - 7}, {67, 104, 120, 255});
            DrawRectangleRec({b.x + 5, b.y + 6, 2, b.height - 12}, mint);
            DrawRectangleRec({b.x + 5, b.y + 6, 15, 2}, porcelain);
            DrawRectangleRec({b.x + 17, b.y + 8, 6, 3}, porcelain);
        });
        for (const char *id : {"bath-shelf", "vent-step", "workbench", "car-return-step"})
            SetStandIn(id, [](Rectangle b) { Slats(b, wood); });
        for (const char *id : {"hall-light", "kitchen-light", "hall-fixture", "kitchen-fixture", "key-fixture", "key-light"})
            SetStandIn(id, [this, id](Rectangle b) {
                if (Objects().Get(id)->State() == "rattle") b.x += static_cast<int>(ElapsedSeconds() * 20) % 2;
                Block(b, brass);
                DrawRectangleRec({b.x + 2, b.y + 3, b.width - 4, 2}, RAYWHITE);
            });
        SetStandIn("vent-anvil", [](Rectangle b) {
            // The shared placeholder was authored at 124x44; scale its coordinates too.
            rlPushMatrix();
            rlTranslatef(b.x, b.y, 0);
            rlScalef(b.width / 124, b.height / 44, 1);
            art::Anvil({0, 0, 124, 44});
            rlPopMatrix();
        });
        SetStandIn("toaster", [](Rectangle b) {
            Block(b, porcelain);
            DrawRectangleRec({b.x + 2, b.y + 2, b.width - 4, 2}, ink);
        });
        for (const char *id : {"water-bath", "water-kitchen", "hall-leak"})
            SetStandIn(id, [this, live = std::string_view(id) != "hall-leak"](Rectangle b) { Liquid(b, {70, 162, 199, 255}, ElapsedSeconds(), live); });
        for (const char *id : {"gas", "side-gas"})
            SetStandIn(id, [this](Rectangle b) { Liquid(b, {149, 169, 85, 255}, ElapsedSeconds()); });
        SetStandIn("gas-line", [this](Rectangle b) {
            Block({b.x, b.y, b.width, 4}, porcelain);
            Block({b.x + b.width - 4, b.y, 4, 12}, porcelain);
            if (Objects().IsActive("gas")) {
                DrawRectangleRec({b.x + b.width - 5, b.y + 6, 6, 3}, ink);
                for (int i = 0; i < 3; ++i)
                    DrawRectangleRec({b.x + b.width - 6 - i * 3, b.y + 14 + i * 5, 2, 3}, mint);
            }
        });
        SetStandIn("fireplace", [this](Rectangle b) {
            const auto &state = Objects().Get("fireplace")->State();
            const bool charging = state == "warning", spitting = state == "spitting", spent = state == "spent";
            const int pulse = static_cast<int>(ElapsedSeconds() * 12) % 3;
            const Color stone{61, 55, 68, 255}, ash{121, 108, 112, 255};
            // Crooked chimney, iron horns and the mantel belong to the wall behind the ledge.
            Block({b.x + 24, b.y, 56, 64}, stone);
            for (int row = 0; row < 7; ++row) {
                const float y = b.y + 4 + row * 8;
                DrawRectangleRec({b.x + 26, y, 52, 1}, ink);
                for (float x = b.x + 28 + (row % 2) * 8; x < b.x + 76; x += 16)
                    DrawRectangleRec({x, y + 1, 1, 7}, ash);
            }
            Block({b.x + 12, b.y + 32, 8, 32}, ink);
            Block({b.x + 84, b.y + 24, 8, 40}, ink);
            Block({b.x + 8, b.y + 64, 72, 8}, ash);
            // The lower stone body and open furnace match the authored hearth collision.
            const auto hearth = Objects().Get("fireplace")->CollisionBounds();
            Block(hearth, stone);
            Block({hearth.x + 8, hearth.y - 8, hearth.width - 16, 12}, stone);
            const Color glow = spent ? Color{103, 72, 65, 255} : charging ? brass : ember;
            for (float x : {hearth.x + 14, hearth.x + 42}) {
                DrawRectangleRec({x - 2, b.y + 74, 18, 4}, ink);
                DrawRectangleRec({x, b.y + 78, 12, 4}, glow);
                DrawRectangleRec({x + 8, b.y + 78, 2, 4}, ink);
            }
            const float mouthTop = b.y + (spitting ? 88 : 92);
            DrawRectangleRec({b.x + 20, mouthTop, 48, b.y + 122 - mouthTop}, ink);
            DrawRectangleRec({b.x + 68, b.y + 102, 12, 16}, ink); // Open right cheek: the fireball outlet.
            for (int tooth = 0; tooth < 5; ++tooth) {
                DrawRectangleRec({b.x + 22 + tooth * 8, mouthTop, 4, 6}, porcelain);
                DrawRectangleRec({b.x + 26 + tooth * 8, b.y + 116, 4, 6}, ash);
            }
            for (int flame = 0; flame < 3; ++flame) {
                const float x = b.x + 24 + flame * 12;
                const float height = spent ? 3 : 8 + (pulse + flame) % 3 * 4;
                DrawRectangleRec({x, b.y + 116 - height, 10, height}, ember);
                DrawRectangleRec({x + 2, b.y + 118 - height, 6, height - 2}, spent ? wood : brass);
            }
            if (charging || spitting) {
                DrawRectangleRec({b.x + 70, b.y + 104, 10, 10}, ember);
                DrawRectangleRec({b.x + 72, b.y + 106, 6, 6}, brass);
                if (spitting || pulse == 2) DrawRectangleRec({b.x + 74, b.y + 108, 4, 2}, RAYWHITE);
            }
            DrawRectangleRec({b.x + 10, b.y + 126, 68, 2}, ash);
        });
        for (const char *id : fireballIds) SetStandIn(id, [](Rectangle b) {
            // A bright, compact core with a stepped tail; the tail is forgiving on contact.
            DrawRectangleRec({b.x, b.y + 4, 12, 4}, ember);
            DrawRectangleRec({b.x + 2, b.y + 2, 8, 8}, ember);
            DrawRectangleRec({b.x + 4, b.y, 4, 12}, ember);
            DrawRectangleRec({b.x + 4, b.y + 3, 6, 6}, brass);
            DrawRectangleRec({b.x + 6, b.y + 4, 3, 3}, RAYWHITE);
        });
        SetStandIn("hearth-embers", [this](Rectangle b) {
            for (int i = 0; i < 9; ++i) {
                const float height = 1 + (i + static_cast<int>(ElapsedSeconds() * 8)) % 3;
                DrawRectangleRec({b.x + i * 8, b.y, 4, height}, ember);
            }
        });
        for (const char *id : {"fire-pillar-a", "fire-pillar-b", "fire-pillar-c"})
            SetStandIn(id, [this](Rectangle b) {
                DrawRectangleRec(b, ember);
                DrawRectangleRec({b.x + 2, b.y + 4, b.width - 4, b.height - 4}, brass);
                const int flicker = static_cast<int>(ElapsedSeconds() * 12) % 3;
                for (float y = b.y + flicker; y < b.y + b.height; y += 8)
                    DrawRectangleRec({b.x + 3, y, b.width - 6, 3}, {255, 236, 174, 255});
            });
        SetStandIn("car-hole", [](Rectangle b) {
            DrawRectangleRec(b, ink);
            DrawRectangleRec({b.x - 2, b.y, 2, 4}, porcelain);
            DrawRectangleRec({b.x + b.width, b.y, 2, 4}, porcelain);
        });
        SetStandIn("key-pocket", [](Rectangle b) {
            DrawRectangleLinesEx({b.x + 1, b.y + 2, 5, 5}, 2, brass);
            DrawRectangleRec({b.x + 5, b.y + 4, 9, 2}, brass);
            DrawRectangleRec({b.x + 11, b.y + 5, 2, 3}, brass);
        });
        SetStandIn("fireplace-shelf", [this](Rectangle b) {
            if (shelfLoad >= 1.2f) b.y += static_cast<int>(ElapsedSeconds() * 18) % 2;
            Block(b, wood);
            DrawRectangleRec({b.x + 2, b.y, b.width - 4, 1}, brass);
            for (float x : {b.x + 8, b.x + b.width - 12}) {
                DrawRectangleRec({x, b.y + b.height, 3, 7}, ink);
                DrawLineEx({x, b.y + b.height + 7}, {x + 6, b.y + b.height}, 1, porcelain);
            }
            const int cracks = static_cast<int>(shelfLoad / 0.25f);
            for (int i = 0; i < cracks; ++i) {
                const float x = b.x + 12 + i * 11;
                DrawLineEx({x, b.y}, {x + 3, b.y + 3}, 1, ink);
                DrawLineEx({x + 3, b.y + 3}, {x + 1, b.y + b.height}, 1, ink);
            }
        });
        SetStandIn("falling-shelf", [this](Rectangle b) {
            rlPushMatrix();
            rlTranslatef(b.x + b.width / 2, b.y + b.height / 2, 0);
            rlRotatef(std::min(18.0f, (ElapsedSeconds() - shelfFellAt) * 45), 0, 0, 1);
            Block({-b.width / 2, -b.height / 2, b.width, b.height}, wood);
            rlPopMatrix();
        });
        SetStandIn("garage-door", [](Rectangle b) { Slats(b, {88, 111, 125, 255}); });
        SetStandIn("doors-trap", [](Rectangle b) {
            Block(b, wood);
            DrawRectangleRec({b.x + b.width - 5, b.y + 26, 2, 2}, brass);
        });
        SetStandIn("side-door", [this](Rectangle b) {
            Block(b, wood);
            const float progress = garageUnlocked ? std::clamp((ElapsedSeconds() - doorOpenedAt) / garageOpeningSeconds, 0.0f, 1.0f) : 0;
            DrawRectangleRec({b.x + 2, b.y + 2, (b.width - 4) * progress, b.height - 2}, ink);
            DrawRectangleRec({b.x + b.width - 5, b.y + 26, 2, 2}, brass);
        });
    }

    void Level0::DrawWorld(const Resources &r) const
    {
        const auto room = [&](Rectangle b, Color wall, const char *label) {
            DrawRectangleRec(b, wall);
            DrawRectangleRec({b.x, b.y + b.height - 3, b.width, 3}, Fade(ink, 0.5f));
            for (float x = b.x + 16; x < b.x + b.width; x += 32)
                DrawRectangleRec({x, b.y, 1, b.height - 3}, Fade(ink, 0.15f));
            if (*label) r.DrawText(label, {b.x + 8, b.y + 8}, 6, 0.5f, porcelain, FontRole::Heading);
        };
        room({16, 48, 208, 144}, {64, 53, 79, 255}, "BEDROOM");
        room({224, 80, 176, 112}, {59, 66, 77, 255}, "HALLWAY");
        room({400, 32, 248, 160}, {41, 74, 85, 255}, "BATHROOM");
        room({576, 224, 320, 192}, {53, 76, 73, 255}, "KITCHEN  <");
        room({272, 224, 304, 192}, {77, 49, 61, 255}, "LIVING ROOM  <");
        room({-128, 224, 400, 192}, {52, 57, 73, 255}, "GARAGE  <");
        room({-256, 224, 128, 192}, {34, 39, 49, 255}, "");
        DrawRectangleRec({648, 32, 184, 48}, {33, 43, 52, 255});
        for (const auto &o : Objects().Objects()) {
            const auto &id = o->Id();
            if (id == "upstairs-floor" || id == "downstairs-floor") Slats(o->Bounds(), wood);
            else if (id == "bedroom-left-wall" || id == "vent-floor" || id == "house-roof" || id == "vent-roof")
                Block(o->Bounds(), {55, 65, 78, 255});
        }
        r.DrawText("GARAGE", {-80, 308}, 5, 0.5f, porcelain);
        if (FocusedDoor() != Door::None) {
            const bool realExit = FocusedDoor() == Door::SideExit;
            const float x = realExit ? -226.0f : FocusedDoor() == Door::GarageTrap ? -64.0f : -118.0f;
            r.DrawText(realExit && garageUnlocked ? "W" : "E", {x, 358}, 5, 0.5f, brass);
        }
        DrawRectangleRec({495, 176, 2, 16}, {111, 133, 144, 255});
        // Suspended fittings hang from the actual upper floor, without a separate ceiling strip.
        for (const char *id : {"kitchen-fixture", "key-fixture"}) {
            if (!Objects().IsActive(id)) continue;
            const auto b = Objects().Get(id)->Bounds();
            DrawLineEx({b.x + b.width / 2, 224}, {b.x + b.width / 2, b.y}, 1, porcelain);
        }
        const auto pilot = [&](const char *id, float start) {
            const auto b = Objects().Get(id)->Bounds();
            DrawRectangleRec({b.x - 2, 412, b.width + 4, 4},
                checkpoint == TutorialCheckpoint::LivingRoom && fireClock >= start - 0.4f && fireClock < start ? brass : ink);
        };
        pilot("fire-pillar-a", 0.5f); pilot("fire-pillar-b", 1.25f); pilot("fire-pillar-c", 2.0f);
        // A visible cable ties the toaster to the electrified flood.
        DrawLineEx({840, 405}, {846, 408}, 1, brass);
        DrawLineEx({846, 408}, {850, 402}, 1, brass);
    }

    void Level0::DrawHud(const Resources &r) const
    {
        if (phase == Phase::Alarm) {
            const Rectangle panel = wakePrompt.Bounds();
            const Color accent = wakePrompt.Flashing() ? theme::paper : theme::gold;
            DrawHudPanel(panel, accent, wakePrompt.Flashing() ? theme::danger : theme::panel);
            const float fontSize = std::round(std::lerp(68.0f, 36.0f, wakePrompt.Progress()) / 4) * 4;
            r.DrawCenteredText("WAKE UP", {panel.x, panel.y + 10, panel.width, 24}, 20, 1, accent, FontRole::Heading);
            r.DrawCenteredText("MASH E", {panel.x, panel.y + 34, panel.width, panel.height - 56}, fontSize, 1, theme::paper, FontRole::Heading);
            const float cellWidth = (panel.width - 40) / wakePresses;
            for (int i = 0; i < wakePresses; ++i)
                DrawRectangleRec({panel.x + 20 + i * cellWidth, panel.y + panel.height - 16, cellWidth - 4, 6}, i < presses ? accent : theme::border);
        } else if (checkpoint == TutorialCheckpoint::Garage && !IsDying()) {
            const bool toast = !Notification().empty();
            if (toast) {
                DrawHudPanel({1192, 24, 384, 60}, brass, ink);
                r.DrawCenteredText(Notification(), {1192, 24, 384, 60}, 24, 1, RAYWHITE, FontRole::Heading);
            }
            const char *action = nullptr;
            if ((FocusedDoor() == Door::GarageTrap || FocusedDoor() == Door::TrapDoor)) action = "E  Open door";
            else if (FocusedDoor() == Door::SideExit) action = exitQueued ? "Leaving..." : garageUnlocked ? "W  Exit" : hasKey ? "E  Unlock door" : "E  Door";
            if (action) {
                const Rectangle panel{1192, toast ? 96.0f : 24.0f, 384, 60};
                DrawHudPanel(panel, brass, ink);
                r.DrawCenteredText(action, panel, 24, 1, RAYWHITE, FontRole::Heading);
            }
        }
    }

    void Level0::DrawOverlay(const Resources &r) const
    {
        if (phase != Phase::Jumpscare || ElapsedSeconds() >= entityUntil) return;
        // Screen space: a close, tilted crop of its head and shoulder covers the HUD as well.
        DrawRectangleRec({0, 0, canvasWidth, canvasHeight}, {9, 7, 14, 255});
        const auto &assets = r.Assets();
        if (const auto *entity = assets.Find("the_entity", "")) {
            const float scale = canvasHeight / 9;
            rlPushMatrix();
            rlTranslatef(canvasWidth * 0.6f, canvasHeight * 0.52f, 0);
            rlRotatef(-16, 0, 0, 1);
            assets.Draw(*entity, 0, {0, 38 * scale}, Facing::None, {}, scale);
            rlPopMatrix();
        }
    }
}
