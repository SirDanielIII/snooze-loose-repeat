#include "levels/level_0/level_0.h"
#include "ui/hud/gameplay_hud.h"
#include "ui/theme.h"
#include "rlgl.h"
#include "engine/graphics/placeholder_art.h"

#include <algorithm>
#include <cmath>
#include <optional>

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

        // Floor liquids (house_water, house_gas). Frames: 0 = end piece, 1-3 = liquid, 4 and up =
        // electricity. Tiles sit on a grid through `gridX`, so strips sharing a grid join without a
        // seam. The liquid is see-through and swaps frames `rate` times a second; sparks are solid.
        struct WaterStrip {
            float from, to, gridX;
            bool leftEnd, live;
            bool rightEnd = false;
            float rate = 2.5f;
        };

        unsigned Hash(int a, int b)
        {
            unsigned h = static_cast<unsigned>(a) * 73856093u ^ static_cast<unsigned>(b) * 19349663u;
            h ^= h >> 13;
            return h * 0x5bd1e995u;
        }

        void DrawGasVapor(Rectangle bounds, float time, bool floorGas)
        {
            const float height = std::max(24.0f, bounds.height);
            for (int i = 0; i < 42; ++i) {
                const float age = std::fmod(time * 0.45f + (Hash(i, 3) % 1000) / 1000.0f, 1.0f);
                const float x = bounds.x + (Hash(i, 9) % 1000) / 1000.0f * bounds.width;
                const float y = bounds.y + bounds.height - age * height;
                const float size = 2 + (Hash(i, 13) % 4);
                if (floorGas && ((x + size > 64 && x < 136) || (x + size > 152 && x < 224)
                                 || (x + size > 232 && x < 264))) continue;
                const Color color = Fade(Color{164, 193, 100, 255}, (1 - age) * 0.55f);
                DrawRectangleRec({std::round(x + std::sin(time * 1.5f + i) * 2), std::round(y), size, size}, color);
            }
        }

        void DrawWater(const AssetManager &assets, const AnimationData &water, WaterStrip s, float floorY, float time)
        {
            const float tw = static_cast<float>(water.frameWidth), th = static_cast<float>(water.frameHeight);
            const float top = floorY - th;
            for (float x = s.gridX + std::floor((s.from - s.gridX) / tw) * tw; x < s.to; x += tw) {
                const int tile = static_cast<int>(std::lround((x - s.gridX) / tw));
                const float left = std::max(x, s.from), right = std::min(x + tw, s.to);
                const Rectangle part{left - x, 0, right - left, th}, target{left, top, right - left, th};
                // Each tile swaps to another water frame now and then, out of step with its neighbours.
                const int tick = static_cast<int>(time * s.rate + (Hash(tile, 7) % 100) / 100.0f);
                const bool endPiece = (s.leftEnd && x <= s.from) || (s.rightEnd && x + tw >= s.to);
                const int frame = endPiece ? 0 : 1 + static_cast<int>(Hash(tile, tick) % 3);
                assets.DrawFrameSlice(water, frame, part, target, Fade(WHITE, 0.6f));
                if (!s.live || endPiece) continue; // no sparks on the end piece
                // Sparks: about half the tiles crackle, flickering fast.
                const int flicker = static_cast<int>(time * 9);
                const int sparks = std::max(1, water.frames - 4);
                if (Hash(tile, flicker) % 2 == 0)
                    assets.DrawFrameSlice(water, 4 + static_cast<int>(Hash(tile + 31, flicker) % sparks), part, target);
            }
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
            {"laundry-*", "laundry"}, {"laundry-red", "bedroom_storage"}, {"bed", "student_bed"}, {"fireplace", "fireplace_monster"}, {"entity", "the_entity"},
            {"toilet", "toilet"}, {"sink", "bath_sink"}, {"shower", "shower"}, {"bath-shelf", "bath_shelf"}, {"vent-step", "towels"},
            {"trim-floor-*", "trim_floor"}, {"trim-ceiling-*", "trim_ceiling"}, {"trim-wall-*", "trim_wall"}, {"trim-corner-*", "trim_corner"},
            {"trim-ceiling-vent-*", "vent_ceiling"},
            {"trim-ceiling-bedroom-ceiling", "popcorn_ceiling"}, {"trim-ceiling-hall-ceiling", "popcorn_ceiling"},
            {"trim-ceiling-living-ceiling", "popcorn_ceiling"}, {"trim-ceiling-door-wall-bedroom", "popcorn_ceiling"},
            {"trim-ceiling-house-roof", "smooth_ceiling"}, {"trim-ceiling-kitchen-ceiling", "smooth_ceiling"},
            {"trim-ceiling-garage-ceiling", "smooth_ceiling"},
            {"trim-ceiling-exit-ceiling", "dark_stone_ceiling"},
            // Doorway tops: each half matches the ceiling of the room it faces.
            {"trim-ceiling-door-wall-bathroom-hall", "popcorn_ceiling"}, {"trim-ceiling-door-wall-bathroom-bath", "smooth_ceiling"},
            {"trim-ceiling-door-wall-kitchen-living", "popcorn_ceiling"}, {"trim-ceiling-door-wall-kitchen-kitchen", "smooth_ceiling"},
            {"trim-ceiling-garage-wall-garage", "smooth_ceiling"}, {"trim-ceiling-garage-wall-living", "popcorn_ceiling"},
            {"trim-ceiling-exit-door-frame-exit", "dark_stone_ceiling"}, {"trim-ceiling-exit-door-frame-garage", "smooth_ceiling"}, {"trim-wall-vent-*", "vent_wall"},
            // Wall edges per room: trim-wall-<room>-<left|right>-N. Left walls draw the tile mirrored.
            {"trim-wall-bedroom-*", "bedroom_wall"}, {"trim-wall-hall-*", "hallway_wall"}, {"trim-wall-bathroom-*", "bathroom_wall"},
            {"trim-wall-kitchen-*", "kitchen_wall"}, {"trim-wall-living-*", "living_room_wall"}, {"trim-wall-garage-*", "garage_wall"},
            {"trim-wall-exit-*", "garage_hallway_wall"},
            // Corners use the floor or ceiling they finish off.
            {"trim-corner-1", "dark_stone_ceiling"}, {"trim-corner-2", "trim_floor_exit"}, {"trim-corner-5", "popcorn_ceiling"},
            {"trim-corner-6", "trim_floor_bedroom"}, {"trim-corner-12", "smooth_ceiling"}, {"trim-corner-15", "trim_floor_bathroom"},
            {"trim-corner-16", "vent_ceiling"}, {"trim-corner-17", "vent_ceiling"}, {"trim-corner-18", "trim_floor_kitchen"},
            {"kitchen-counter", "counter"}, {"kitchen-table", "table"},
            {"chair-front", "kitchen_chair_front"},
            {"kitchen-island", "island"}, {"microwave", "microwave"},
            {"kitchen-sink", "kitchen_sink"}, {"stove", "stove"}, {"fridge", "fridge"}, {"toaster", "toaster"}, {"vent-anvil", "anvil"},
            {"hall-light", "ceiling_light"}, {"kitchen-light", "ceiling_light"}, {"key-light", "ceiling_light"},
            {"hall-fixture", "ceiling_light"}, {"kitchen-fixture", "ceiling_light"}, {"key-fixture", "ceiling_light"},
            {"dishwasher", "dishwasher"}, {"kitchen-cabinet", "kitchen_cabinet"},
            {"car-left", "parked_car"}, {"side-door", "house_door"}, {"doors-trap", "house_door"}, {"garage-door", "garage_door"}, {"fireball-*", "fireball"}, {"car-hole", "car_hole"}, {"workbench", "workbench"}, {"gas-line", "gas_pipe"}, {"car-return-step", "return_box"}, {"car-right", "parked_car_back"}
        };
    }

    // This level uses native-size furniture and 1.5x cars. Fitting the full frame
    // preserves transparent padding; hitboxes are authored against its pixels.
    void Level0::SubmitSprites(RenderQueue &queue, const Resources &resources) const
    {
        const auto &assets = resources.Assets();
        for (const auto &object : Objects().Objects()) {
            // Fire pillars are drawn even while off: safe embers, a quick charge-up, then the deadly flame.
            if (object->Id().rfind("fire-pillar-", 0) == 0) {
                if (const auto *flame = assets.Find("fire_pillar", "")) {
                    const auto &id = object->Id();
                    const float start = id == "fire-pillar-a" ? 0.5f : id == "fire-pillar-b" ? 1.25f : 2.0f;
                    const float lead = start - fireClock; // seconds until it lights
                    int frame = 0;
                    if (object->IsActive()) frame = 4;
                    else if (lead > 0 && lead <= 0.4f)
                        frame = lead > 0.15f ? 1 : lead > 0.075f ? 2 : 3;
                    const auto b = object->Bounds();
                    queue.SubmitFitted(assets, *flame, frame, {b.x + b.width / 2 - 16, b.y, 32, 80}, Facing::None, Camera().zoom);
                    continue;
                }
            }
            // Detached furniture keeps its existing art while its collider is disabled.
            const auto furniture = std::find_if(fragileFurniture.begin(), fragileFurniture.end(), [&](const auto &entry) {
                return entry.id == std::string_view(object->Id());
            });
            const bool falling = furniture != fragileFurniture.end() && furniture->falling;
            const bool active = object->IsActive();
            if ((!active && !falling) || !object->IsVisible()) continue;
            if (object->Id() == "gas" || object->Id() == "side-gas" || object->Id() == "garage-door-gas") {
                queue.Submit(Layer::Foreground, [bounds = object->Bounds(), time = ElapsedSeconds(), floorGas = object->Id() == "gas"] {
                    DrawGasVapor(bounds, time, floorGas);
                });
            }
            // Water: the hall leak runs into the bathroom water; both share one tile grid.
            if (const auto *water = assets.Find("house_water", "")) {
                const auto &id = object->Id();
                std::optional<WaterStrip> strip;
                if (id == "hall-leak") strip = WaterStrip{336, 440, 336, true, false};
                else if (id == "water-bath") strip = WaterStrip{440, 648, 336, false, true};
                else if (id == "water-kitchen") strip = WaterStrip{576, 868, 576, true, true}; // stops at the kitchen wall
                if (strip) {
                    const float floorY = object->Bounds().y + object->Bounds().height;
                    queue.Submit(water->layer, [this, &assets, water, s = *strip, floorY] { DrawWater(assets, *water, s, floorY, ElapsedSeconds()); });
                    continue;
                }
            }
            // Garage gas: end piece on the right, slow random swaps. The grid ends at the right edge.
            if (object->Id() == "gas")
                if (const auto *gas = assets.Find("house_gas", "")) {
                    const auto b = object->Bounds();
                    const WaterStrip s{b.x, b.x + b.width, b.x + b.width, false, false, true, 0.8f};
                    queue.Submit(gas->layer, [this, &assets, gas, s, floorY = b.y + b.height] { DrawWater(assets, *gas, s, floorY, ElapsedSeconds()); });
                    continue;
                }
            // The bed art already shows the sleeper.
            if (object->Id() == "sleeper" && assets.Find("student_bed", "")) continue;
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
            // Room floors: trim-floor-kitchen uses trim_floor_kitchen if it exists, else trim_floor.
            if (object->Id().rfind("trim-floor-", 0) == 0)
                if (const auto *room = assets.Find("trim_floor_" + object->Id().substr(11), "")) animation = room;
            if (!animation) animation = assets.Find(object->AssetId(), "");
            auto bounds = object->Bounds();
            if (falling) bounds.y += furniture->drop;
            // Furniture only rattles under load; detached pieces keep a steady falling pose.
            if (!falling && object->State() == "rattle") bounds.x += static_cast<int>(ElapsedSeconds() * 20) % 2;
            if (animation && object->Id().rfind("trim-", 0) == 0) {
                // Trim sprites are small tiles repeated left to right (top to bottom on walls) at
                // full size; the last copy is cut off on its right (bottom) side. Thin edges show
                // the part of the tile that faces the room.
                const float fw = static_cast<float>(animation->frameWidth), fh = static_cast<float>(animation->frameHeight);
                const bool across = bounds.width >= bounds.height;
                const bool faceDown = object->Id().rfind("trim-ceiling-", 0) == 0;
                const auto slice = [&queue, &assets, animation](Rectangle part, Rectangle target) {
                    queue.Submit(animation->layer, [&assets, animation, part, target] { assets.DrawFrameSlice(*animation, 0, part, target); });
                };
                if (across && fw > 0) {
                    const float thick = std::min(fh, bounds.height);
                    for (float at = 0; at < bounds.width; at += fw) {
                        const float w = std::min(fw, bounds.width - at);
                        slice({0, faceDown ? fh - thick : 0, w, thick}, {bounds.x + at, bounds.y, w, thick});
                    }
                } else if (fh > 0) {
                    const float thick = std::min(fw, bounds.width);
                    for (float at = 0; at < bounds.height; at += fh) {
                        const float h = std::min(fh, bounds.height - at);
                        // Wall tiles are drawn for a wall on a room's right side; left walls mirror them.
                        const bool mirror = object->Id().find("-left-") != std::string::npos;
                        slice({0, 0, mirror ? -thick : thick, h}, {bounds.x, bounds.y + at, thick, h});
                    }
                }
            } else if (animation) {
                // Bed: eyes closed, eyes open from halfway through the wake-up presses, then empty once up.
                int frame = 0;
                // Doors: closed; once opened, the real exit shows sky and the fake one shows black.
                if (object->State() == "open") {
                    if (object->Id() == "side-door") frame = 2;
                    else if (object->Id() == "doors-trap") frame = 3;
                    else if (object->Id() == "garage-door") frame = 1;
                }
                // Gas pipe: intact until it bursts, then cycles its three leaking frames.
                if (object->Id() == "gas-line" && object->State() == "burst")
                    frame = 1 + static_cast<int>(ElapsedSeconds() * 10) % 3;
                // Fireplace monster breathes slowly.
                if (object->Id() == "fireplace") frame = static_cast<int>(ElapsedSeconds() / 1.2f) % 2;
                if (object->Id() == "bed") {
                    if (phase == Phase::Alarm && presses >= wakePresses / 2) frame = 1;
                    else if (phase != Phase::Sleeping && phase != Phase::Alarm) frame = 2;
                }
                queue.SubmitFitted(assets, *animation, frame, bounds, Facing::None, Camera().zoom);
            }
            else if (falling) queue.Submit(Layer::Middle, [bounds] { Slats(bounds, wood); });
            else object->SubmitSprites(queue, assets);
        }
        queue.Submit(Layer::Foreground, [this] { furnitureDebris.Draw(); });
        if (microwaveBlastAge >= 0 && microwaveBlastAge < 0.7f) {
            const auto b = Objects().Get("microwave")->Bounds();
            queue.Submit(Layer::Foreground, [b, age = microwaveBlastAge] {
                const Vector2 center{b.x + b.width / 2, b.y + b.height / 2};
                const float fade = 1 - age / 0.7f;
                for (int i = 0; i < 16; ++i) {
                    const float angle = i * 2 * PI / 16;
                    const float radius = 4 + age * (35 + i % 3 * 20);
                    const float size = std::max(1.0f, (6 - age * 6) * (i % 2 + 1));
                    DrawRectangleRec({std::round(center.x + std::cos(angle) * radius - size / 2),
                                      std::round(center.y + std::sin(angle) * radius - age * 16 - size / 2), size, size},
                                     Fade(age < 0.18f ? (i % 2 == 0 ? brass : ember) : porcelain, fade));
                }
                if (age < 0.12f) DrawRectangleRec({b.x - 4, b.y - 4, b.width + 8, b.height + 8}, Fade(RAYWHITE, 1 - age / 0.12f));
            });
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
        // Edge colours until the trim tiles are drawn.
        for (const auto &o : Objects().Objects()) {
            const auto &id = o->Id();
            if (id.rfind("trim-", 0) != 0) continue;
            const Color colour = id.rfind("trim-floor-", 0) == 0 ? Color{138, 72, 54, 255}     // #8a4836
                               : id.rfind("trim-ceiling-", 0) == 0 ? Color{199, 207, 221, 255} // #c7cfdd
                               : Color{101, 115, 146, 255};                                     // #657392
            SetStandIn(id, [colour](Rectangle b) { DrawRectangleRec(b, colour); });
        }
        SetStandIn("toaster", [](Rectangle b) {
            Block(b, porcelain);
            DrawRectangleRec({b.x + 2, b.y + 2, b.width - 4, 2}, ink);
        });
        for (const char *id : {"water-bath", "water-kitchen", "hall-leak"})
            SetStandIn(id, [this, live = std::string_view(id) != "hall-leak"](Rectangle b) { Liquid(b, {70, 162, 199, 255}, ElapsedSeconds(), live); });
        for (const char *id : {"gas", "side-gas", "garage-door-gas"})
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

    void Level0::DrawWorld(const Resources &resources) const
    {
        const auto room = [](Rectangle b, Color wall) {
            DrawRectangleRec(b, wall);
            DrawRectangleRec({b.x, b.y + b.height - 3, b.width, 3}, Fade(ink, 0.5f));
            for (float x = b.x + 16; x < b.x + b.width; x += 32)
                DrawRectangleRec({x, b.y, 1, b.height - 3}, Fade(ink, 0.15f));
        };
        // Each background ends in the middle of its doorways, where the wall colours change.
        room({16, 48, 208, 144}, {42, 47, 78, 255});    // #2a2f4e, under the slate blue walls
        room({224, 80, 176, 112}, {138, 72, 54, 255});  // #8a4836, under the clay walls
        room({400, 32, 248, 160}, {0, 57, 109, 255});   // #00396d, under the blue walls
        room({576, 224, 320, 192}, {30, 111, 80, 255});  // #1e6f50, under the green walls
        room({292, 224, 284, 192}, {93, 44, 40, 255});  // #5d2c28 dark red; not used anywhere in the fire pillars or fireballs
        room({-108, 224, 400, 192}, {61, 61, 61, 255}); // #3d3d3d, under the grey walls
        room({-224, 328, 116, 88}, {39, 39, 39, 255});   // #272727, under the dark grey walls
        DrawRectangleRec({648, 32, 184, 48}, {39, 39, 39, 255}); // #272727, vent
        DrawRectangleRec({832, 56, 36, 216}, {39, 39, 39, 255}); // #272727, vent drop shaft down to the kitchen ceiling
        // Windows (the school window sprite at 1x, 43x52), on clear wall in three rooms.
        if (const auto *window = resources.Assets().Find("school_window", ""))
            for (const Vector2 at : {Vector2{80, 100}, Vector2{452, 80}, Vector2{812, 286}}) // bedroom, bathroom, kitchen
                resources.Assets().Draw(*window, 0, at, Facing::None, {}, 1.0f);
        // A second, closed garage door behind the right car (image only, no object).
        if (const auto *door = resources.Assets().Find("garage_door", ""))
            resources.Assets().Draw(*door, 0, {188, 416}, Facing::None, {}, 1.0f);
        for (const auto &o : Objects().Objects()) {
            const auto &id = o->Id();
            // Structure is solid #131313; its room-facing edges are separate trim objects.
            for (const char *solid : {"house-roof", "vent-roof", "upstairs-floor", "downstairs-floor", "bedroom-left-wall",
                                      "vent-floor", "door-wall-bedroom", "door-wall-bathroom", "hall-ceiling", "kitchen-ceiling",
                                      "living-ceiling", "door-wall-kitchen", "kitchen-right-wall",
                                      "garage-wall", "bedroom-ceiling",
                                      "garage-ceiling", "exit-ceiling", "exit-door-frame", "exit-left-wall"})
                if (id == solid) DrawRectangleRec(o->Bounds(), {19, 19, 19, 255});
        }
        DrawRectangleRec({495, 176, 2, 16}, {133, 133, 133, 255}); // #858585
        // Suspended fittings hang from the actual upper floor, without a separate ceiling strip.
        for (const char *id : {"kitchen-fixture", "key-fixture"}) {
            if (!Objects().IsActive(id)) continue;
            const auto b = Objects().Get(id)->Bounds();
            const float ceiling = std::string_view(id) == "kitchen-fixture" ? 272.0f : 312.0f;
            DrawLineEx({b.x + b.width / 2, ceiling}, {b.x + b.width / 2, b.y}, 1, porcelain);
        }
        const auto pilot = [&](const char *id, float start) {
            const auto b = Objects().Get(id)->Bounds();
            DrawRectangleRec({b.x - 2, 412, b.width + 4, 4},
                fireClock >= start - 0.4f && fireClock < start ? brass : ink);
        };
        pilot("fire-pillar-a", 0.5f); pilot("fire-pillar-b", 1.25f); pilot("fire-pillar-c", 2.0f);
        // A visible cable ties the toaster to the electrified flood.
        const auto toaster = Objects().Get("toaster")->Bounds();
        DrawLineEx({toaster.x + toaster.width, toaster.y + 3}, {toaster.x + toaster.width + 4, 396}, 1, brass);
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
        } else if (MicrowaveInReach()) {
            const Rectangle panel{1192, 24, 384, 60};
            DrawHudPanel(panel, brass, ink);
            r.DrawCenteredText("E  Use microwave", panel, 24, 1, RAYWHITE, FontRole::Heading);
        } else if (checkpoint == TutorialCheckpoint::Garage && !IsDying()) {
            const bool toast = !Notification().empty();
            if (toast) {
                DrawHudPanel({1192, 24, 384, 60}, brass, ink);
                r.DrawCenteredText(Notification(), {1192, 24, 384, 60}, 24, 1, RAYWHITE, FontRole::Heading);
            }
            const char *action = nullptr;
            if ((FocusedDoor() == Door::GarageTrap || FocusedDoor() == Door::TrapDoor)) action = hasKey ? "E  Open door" : "E  Door";
            else if (FocusedDoor() == Door::SideExit) action = exitQueued ? "Leaving..." : garageUnlocked ? "E  Exit" : hasKey ? "E  Unlock door" : "E  Door";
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
