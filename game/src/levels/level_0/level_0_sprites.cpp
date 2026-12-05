#include "levels/level_0/level_0.h"
#include "ui/hud/gameplay_hud.h"
#include "engine/graphics/placeholder_art.h"
#include "ui/theme.h"

#include <cmath>

namespace rage {
    namespace {
        constexpr Color ink{31, 30, 46, 255}, wood{153, 98, 72, 255}, mint{120, 193, 178, 255},
                        brass{238, 190, 101, 255}, porcelain{191, 210, 211, 255}, ember{243, 108, 68, 255};

        void Block(Rectangle b, Color fill)
        {
            DrawRectangleRec(b, fill);
            DrawRectangleLinesEx(b, 2, ink);
            DrawRectangleRec({b.x + 2, b.y + 2, b.width - 4, 2}, Fade(WHITE, 0.35f));
        }

        void Slats(Rectangle b, Color fill)
        {
            Block(b, fill);
            for (float y = b.y + 9; y < b.y + b.height - 3; y += 12)
                DrawRectangleRec({b.x + 3, y, b.width - 6, 2}, Fade(ink, 0.48f));
        }

        void Liquid(Rectangle b, Color fill)
        {
            DrawRectangleRec(b, fill);
            for (float x = b.x + 2; x + 13 < b.x + b.width; x += 26) {
                DrawLineV({x, b.y + 6}, {x + 7, b.y + 2}, RAYWHITE);
                DrawLineV({x + 7, b.y + 2}, {x + 13, b.y + 5}, RAYWHITE);
            }
        }
    }

    std::vector<SpriteAssignment> Level0Sprites()
    {
        return {
            {"upstairs-floor","house_floor"}, {"downstairs-floor","house_floor"},
            {"bed","student_bed"}, {"sleeper","student_sleeping"}, {"laundry-*","laundry"},
            {"hall-light","ceiling_light"}, {"hall-leak","puddle"}, {"water-*","live_water"},
            {"toilet","toilet"}, {"sink","bath_sink"}, {"shelf","bath_shelf"},
            {"shower","shower"}, {"bath-shelf","bath_shelf"},
            {"vent-floor","vent_duct"}, {"vent-roof*","vent_ceiling"}, {"kitchen-counter","counter"},
            {"vent-anvil","anvil"},
            {"kitchen-table","table"}, {"chair","kitchen_chair"}, {"kitchen-island","island"},
            {"kitchen-light","ceiling_light"}, {"toaster","toaster"}, {"fireplace","fireplace_monster"},
            {"fridge","fridge"}, {"stove","stove"}, {"dishwasher","dishwasher"}, {"microwave","microwave"},
            {"kitchen-shelf","kitchen_shelf"}, {"fireplace-shelf","fireplace_shelf"}, {"hearth-stool","stool"},
            {"hearth-coals","hot_coals"},
            {"fire-pillar-*","fire_pillar"}, {"fire-breath","fire_breath"}, {"gas","garage_gas"},
            {"gas-line","gas_line"},
            {"workbench","workbench"}, {"car-blue","parked_car"}, {"car-green","parked_car"},
            {"key-light","ceiling_light"}, {"key-pocket","garage_key"}, {"garage-door","garage_shutter"},
            {"doors-trap","house_door"}, {"side-door","house_door"}, {"side-room-ceiling","house_wall"}
        };
    }

    void Level0::InstallStandIns()
    {
        for (const auto &o : Objects().Objects()) {
            if (!o->AssetId().empty()) SetStandIn(o->Id(), [](Rectangle b) { Block(b, wood); });
        }
        SetStandIn("bed", [](Rectangle b) {
            Block(b, wood);
            Block({b.x, b.y, b.width, 10}, porcelain);
            Block({b.x - 4, b.y - 23, 8, b.height + 23}, wood);
        });
        SetStandIn("sleeper", [](Rectangle b) {
            Block({b.x, b.y + 2, 22, 17}, brass);
            Block({b.x + 20, b.y, b.width - 20, b.height}, mint);
        });
        SetStandIn("vent-anvil", art::Anvil);
        SetStandIn("toilet", [](Rectangle b) {
            Block({b.x, b.y, b.width, 12}, porcelain);
            Block({b.x + 14, b.y + 12, b.width - 28, 14}, porcelain);
            Block({b.x + 28, b.y + 26, b.width - 56, b.height - 26}, porcelain);
        });
        SetStandIn("sink", [](Rectangle b) {
            Block(b, porcelain);
            DrawRectangleRec({b.x + 7, b.y - 12, 5, 12}, mint);
            DrawRectangleRec({b.x + 7, b.y - 12, 15, 4}, mint);
        });
        SetStandIn("toaster", [](Rectangle b) {
            Block(b, porcelain);
            DrawRectangleRec({b.x + 6, b.y + 4, b.width - 12, 3}, ink);
        });
        SetStandIn("shower", [](Rectangle b) {
            Block(b, porcelain);
            DrawRectangleRec({b.x + 6, b.y + 10, b.width - 12, b.height - 18}, {72, 116, 131, 255});
            DrawRectangleRec({b.x + 8, b.y + 10, 4, b.height - 18}, mint);
            DrawRectangleRec({b.x + 8, b.y + 12, 24, 4}, porcelain);
        });
        for (const char *id : {"fridge", "dishwasher", "stove", "microwave"})
            SetStandIn(id, [id = std::string(id)](Rectangle b) {
                Block(b, porcelain);
                if (id == "fridge") {
                    DrawRectangleRec({b.x + 3, b.y + 48, b.width - 6, 3}, ink);
                    DrawRectangleRec({b.x + 12, b.y + 64, 4, 24}, ink);
                } else if (id == "stove") {
                    Block({b.x + 8, b.y + 18, b.width - 16, b.height - 26}, ink);
                    for (float x : {b.x + 20, b.x + b.width - 28}) Block({x, b.y + 3, 12, 6}, ember);
                } else {
                    Block({b.x + 8, b.y + 12, b.width - 16, b.height - 20}, {58, 76, 89, 255});
                    DrawRectangleRec({b.x + b.width - 16, b.y + 18, 3, 12}, brass);
                }
            });
        SetStandIn("fireplace-shelf", [this](Rectangle b) {
            Block(b, wood);
            const int cracks = static_cast<int>(shelfSeconds / 0.2f);
            for (int i = 0; i < cracks; ++i) {
                const float x = b.x + 24 + i * 28;
                DrawLineEx({x, b.y}, {x + 5, b.y + 8}, 2, ink);
                DrawLineEx({x + 5, b.y + 8}, {x + 2, b.y + b.height}, 2, ink);
            }
        });
        SetStandIn("hearth-coals", [](Rectangle b) {
            Block(b, ink);
            for (float x = b.x + 4; x < b.x + b.width - 8; x += 16)
                Block({x, b.y + 4, 10, 10}, ember);
        });
        SetStandIn("chair", [](Rectangle b) {
            Block({b.x, b.y, b.width, 10}, wood);
            for (float x : {b.x + 4, b.x + b.width - 12})
                Block({x, b.y + 10, 8, b.height - 10}, wood);
        });
        for (const char *id : {"vent-floor", "vent-roof", "vent-roof-high"})
            SetStandIn(id, [](Rectangle b) { Slats(b, {96, 117, 130, 255}); });
        for (const char *id : {"car-green", "car-blue"})
            SetStandIn(id, [](Rectangle b) { Block(b, {74, 130, 155, 255}); });
        SetStandIn("laundry-blue", [](Rectangle b) { Slats(b, mint); });
        SetStandIn("laundry-red", [](Rectangle b) { Slats(b, {184, 104, 135, 255}); });
        for (const char *id : {"water-bath", "water-kitchen", "hall-leak"})
            SetStandIn(id, [](Rectangle b) { Liquid(b, {70, 162, 199, 255}); });
        for (const char *id : {"hall-light", "kitchen-light", "key-light"})
            SetStandIn(id, [](Rectangle b) { Block(b, brass); DrawRectangleRec({b.x + 5, b.y + b.height - 4, b.width - 10, 4}, RAYWHITE); });
        SetStandIn("gas", [](Rectangle b) { Liquid(b, {149, 169, 85, 255}); });
        SetStandIn("gas-line", [this](Rectangle b) {
            Block({b.x, b.y, b.width, 8}, porcelain);
            Block({b.x + b.width - 8, b.y, 8, 16}, porcelain);
            if (Objects().IsActive("gas")) {
                DrawLineEx({b.x + 38, b.y + 17}, {b.x + 32, b.y + 28}, 2, mint);
                DrawLineEx({b.x + 40, b.y + 17}, {b.x + 43, b.y + 26}, 2, mint);
            }
        });
        SetStandIn("fireplace", [](Rectangle b) {
            Slats(b, wood);
            Block({b.x + 9, b.y + 34, b.width - 18, b.height - 36}, ink);
            DrawCircleV({b.x + 28, b.y + 53}, 6, ember);
            DrawCircleV({b.x + 57, b.y + 53}, 6, ember);
        });
        for (const char *id : {"fire-pillar-a", "fire-pillar-b", "fire-pillar-c", "fire-breath"})
            SetStandIn(id, [](Rectangle b) { Block(b, ember); DrawRectangleRec({b.x + 4, b.y + 6, b.width - 8, b.height - 8}, brass); });
        SetStandIn("garage-door", [](Rectangle b) { Slats(b, mint); });
        SetStandIn("doors-trap", [](Rectangle b) {
            Block(b, wood);
            DrawRectangleRec({b.x + b.width / 2, b.y + 3, 3, b.height - 6}, ink);
            DrawRectangleRec({b.x + b.width / 2 - 8, b.y + 54, 4, 4}, brass);
        });
        SetStandIn("side-door", [this](Rectangle b) {
            Block(b, Objects().IsActive("exit-garage") ? ink : wood);
            DrawRectangleRec({b.x + b.width - 12, b.y + 55, 4, 4}, brass);
        });
        SetStandIn("key-pocket", [](Rectangle b) {
            const float y = b.y + b.height - 10;
            DrawRing({b.x + 11, y}, 4, 7, 0, 360, 16, brass);
            DrawRectangleRec({b.x + 16, y - 2, 19, 4}, brass);
            DrawRectangleRec({b.x + 29, y + 1, 5, 5}, brass);
        });
    }

    void Level0::DrawWorld(const Resources &r) const
    {
        const auto room = [&](Rectangle b, Color wall, const char *label, Vector2 sign) {
            if (!r.HasArt(Definition().backdrop)) {
                DrawRectangleRec(b, wall);
                DrawRectangleRec({b.x, b.y, 6, b.height}, Fade(ink, 0.65f));
            }
            r.DrawText(label, sign, 15, 1, porcelain, FontRole::Heading);
        };
        room({0, 0, 578, 680}, {68, 61, 84, 255}, "BEDROOM", {212, 552});
        room({578, 0, 402, 680}, {68, 74, 78, 255}, "HALL", {754, 584});
        room({980, 0, 1950, 680}, {49, 83, 91, 255}, "BATHROOM", {1000, 563});
        room({1570, 720, 1530, 450}, {63, 86, 82, 255}, "KITCHEN   < ", {2870, 989});
        room({925, 720, 645, 450}, {89, 61, 63, 255}, "LIVING ROOM   < ", {1350, 1028});
        room({-350, 720, 1275, 450}, {63, 66, 82, 255}, "GARAGE   < ", {779, 1036});
        room({-1000, 1010, 650, 160}, {43, 46, 62, 255}, "", {-1000, 1010});
        r.DrawText("VENT  >", {1870, 395}, 14, 1, brass);
        r.DrawText("S + SPACE", {1800, 518}, 13, 1, porcelain);
        r.DrawText("GARAGE", {10, 1044}, 14, 1, brass);
        r.DrawText("DOORS", {291, 1044}, 14, 1, brass);
        r.DrawText("EXIT", {-835, 1044}, 14, 1, brass);
        const auto pilot = [&](const char *id, float ignition) {
            auto b = Objects().Get(id)->Bounds();
            DrawRectangleRec({b.x, 1166, b.width, 4}, fireClock >= ignition - 0.3f && fireClock < ignition ? brass : ink);
        };
        pilot("fire-pillar-a", 0.3f);
        pilot("fire-pillar-b", 0.8f);
        pilot("fire-pillar-c", 1.3f);
        if (GetPlayer().Bounds().x < 1160 && breathClock < 0.3f)
            DrawRectangleRec({1006, 1112, 54, 6}, brass);
    }

    void Level0::DrawHud(const Resources &r) const
    {
        if (phase == Phase::Alarm) {
            const Rectangle panel = wakePrompt.Bounds();
            const Color accent = wakePrompt.Flashing() ? theme::paper : theme::gold;
            DrawHudPanel(panel, accent, wakePrompt.Flashing() ? theme::danger : theme::panel);
            const float fontSize = std::round(std::lerp(68.0f, 36.0f, wakePrompt.Progress()) / 4) * 4;
            r.DrawCenteredText("WAKE UP", {panel.x, panel.y + 10, panel.width, 24}, 20, 1, accent, FontRole::Heading);
            r.DrawCenteredText("MASH E", {panel.x, panel.y + 34, panel.width, panel.height - 56},
                               fontSize, 1, theme::paper, FontRole::Heading);
            const float cellWidth = (panel.width - 40) / wakePresses;
            for (int i = 0; i < wakePresses; ++i)
                DrawRectangleRec({panel.x + 20 + i * cellWidth, panel.y + panel.height - 16, cellWidth - 4, 6},
                                 i < presses ? accent : theme::border);
            return;
        }
        const char *label = nullptr;
        if (checkpoint == TutorialCheckpoint::Garage) {
            const int seconds = static_cast<int>(std::ceil(std::max(0.0f, garageDeadline - ElapsedSeconds())));
            const auto body = GetPlayer().Bounds();
            const char *action = hasKey ? "KEY IN HAND" : "GAS LEAK";
            if (CheckCollisionRecs(body, Objects().Get("garage-door")->Bounds()) ||
                CheckCollisionRecs(body, Objects().Get("doors-trap")->Bounds())) action = "E  OPEN";
            if (CheckCollisionRecs(body, Objects().Get("exit-garage")->Bounds()))
                action = Objects().IsActive("exit-garage") ? "W  LEAVE" : hasKey ? "E  UNLOCK" : "LOCKED";
            label = TextFormat("%s    %02ds", action, seconds);
        }
        if (label) {
            DrawHudPanel({1160, 24, 416, 60}, brass, ink);
            r.DrawCenteredText(label, {1160, 24, 416, 60}, 26, 1, RAYWHITE, FontRole::Heading);
        }
    }
}
