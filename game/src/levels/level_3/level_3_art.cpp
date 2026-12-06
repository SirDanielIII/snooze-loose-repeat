#include "levels/level_3/level_3_art.h"

#include <algorithm>
#include <cmath>

namespace rage::level3art {
    namespace {
        constexpr Color wallLight{246, 202, 159, 255}; // #f6ca9f cream
        constexpr Color wallDark{246, 202, 159, 255};  // #f6ca9f, same as wallLight: a flat, calm wall
        constexpr Color panel{230, 156, 105, 255};     // #e69c69, one step darker than the wall
        constexpr Color trim{191, 111, 74, 255};       // #bf6f4a soft wood
        constexpr Color metal{150, 160, 178, 255};
        constexpr Color metalDark{98, 106, 124, 255};
        constexpr Color paper{236, 230, 214, 255};

        // Locker colors
        constexpr Color lockerBlue{70, 112, 150, 255};
        constexpr Color lockerLight{116, 147, 176, 255};
        constexpr Color lockerDark{45, 72, 97, 255};
        constexpr Color lockerNumber{162, 183, 202, 255};

        // Text uses the game's font (Silkscreen), like the rest of the game.
        void Text(const Resources &r, const char *text, float x, float y, float size, Color colour) {
            r.DrawText(text, {x, y}, size, 1, colour);
        }

        void TextCentred(const Resources &r, const char *text, float centreX, float y, float size, Color colour) {
            Text(r, text, centreX - r.MeasureText(text, size).x / 2.0f, y, size, colour);
        }

        // Writes text centred in a box, shrinking it until it fits (same idea as Level 1's signs).
        void TextInBox(const Resources &r, const char *text, Rectangle box, float size, Color colour) {
            float width = r.MeasureText(text, size).x;
            while (width > box.width && size > 4) {
                size -= 0.5f;
                width = r.MeasureText(text, size).x;
            }
            Text(r, text, box.x + (box.width - width) / 2, box.y + (box.height - size) / 2, size, colour);
        }

        void Window(const Resources &r, float x, float y, bool redMoon) {
            // Window sprite at 2x (frame 2 for the special window), covering the frame and sill.
            if (const auto *window = r.Assets().Find("school_window", "")) {
                r.Assets().Draw(*window, redMoon ? 1 : 0, {x - 8, y - 4}, Facing::None, {}, 2.0f);
                return;
            }
            const float w = 70, h = 90;
            DrawRectangleRec({x - 4, y - 4, w + 8, h + 8}, trim);
            DrawRectangleRec({x, y, w, h}, {18, 22, 48, 255});
            // A few stars, at the same spots in every window.
            const Color star{210, 210, 240, 255};
            DrawRectangleRec({x + 12, y + 14, 2, 2}, star);
            DrawRectangleRec({x + 50, y + 20, 2, 2}, star);
            DrawRectangleRec({x + 26, y + 58, 2, 2}, star);
            DrawRectangleRec({x + 58, y + 72, 2, 2}, star);
            DrawRectangleRec({x + 8, y + 80, 2, 2}, star);
            if (redMoon) DrawCircle(static_cast<int>(x + 48), static_cast<int>(y + 26), 12, {214, 86, 92, 255});
            DrawRectangleRec({x + w / 2 - 2, y, 4, h}, trim);
            DrawRectangleRec({x, y + h / 2 - 2, w, 4}, trim);
            DrawRectangleRec({x - 8, y + h + 4, w + 16, 6}, trim);
        }
        //First set of lockers
        void Lockers(const Resources &r, float x, int count) {
            const float w = 28, h = 130, top = 650 - h;
            for (int i = 0; i < count; ++i) {
                const float lx = x + i * w;
                DrawRectangleRec({lx, top, w - 2, h}, lockerBlue);
                DrawRectangleRec({lx, top, w - 2, 3}, lockerLight);
                for (int v = 0; v < 4; ++v)
                    DrawRectangleRec({lx + 6, top + 12 + v * 6, w - 14, 2}, lockerDark);
                DrawRectangleRec({lx + w - 9, top + 60, 3, 14}, metal);
                TextInBox(r, TextFormat("%d", 102 + i), {lx + 3, top + 38, w - 8, 10}, 8, lockerNumber);
            }
        }

        // Clock
        void Clock(const Resources &r, float cx, float cy, float time) {
            // Clock face sprite at 2x when it exists; the hands are always drawn here.
            if (const auto *face = r.Assets().Find("clock_face", "")) {
                r.Assets().Draw(*face, 0, {cx, cy}, Facing::None, {}, 2.0f);
            } else {
                DrawCircle(static_cast<int>(cx), static_cast<int>(cy), 20, trim);
                DrawCircle(static_cast<int>(cx), static_cast<int>(cy), 17, paper);
                for (int i = 0; i < 12; ++i) {
                    const float a = i * PI / 6;
                    DrawLineEx({cx + std::cos(a) * 13, cy + std::sin(a) * 13},
                               {cx + std::cos(a) * 16, cy + std::sin(a) * 16}, 1, DARKGRAY);
                }
            }
            const float minute = time * 2.0f - PI / 2;
            const float hour = time * 0.17f - PI / 2 + 4.4f;
            DrawLineEx({cx, cy}, {cx + std::cos(hour) * 8, cy + std::sin(hour) * 8}, 2, BLACK);
            DrawLineEx({cx, cy}, {cx + std::cos(minute) * 13, cy + std::sin(minute) * 13}, 1.5f, {196, 36, 48, 255}); // #c42430
        }

        // Lights
        void CeilingLight(const Resources &r, float x) {
            DrawLineEx({x + 10, 260}, {x + 10, 362}, 2, metalDark); // rods hang from the ceiling at y 260
            DrawLineEx({x + 60, 260}, {x + 60, 362}, 2, metalDark);
            if (const auto *light = r.Assets().Find("school_light", "")) {
                r.Assets().Draw(*light, 0, {x - 1, 362}, Facing::None, {}, 2.0f); // 72x18, under the rods
            } else {
                DrawRectangleRec({x, 362, 70, 6}, metalDark);
                DrawRectangleRec({x + 3, 368, 64, 3}, {240, 244, 255, 255});
            }
        }

        void WetFloorSign(const Resources &r, float x) {
            const float bottom = 650;
            // Sprite at 2x, standing on the floor; the drawing below is the stand-in.
            if (const auto *sign = r.Assets().Find("wet_floor_sign", "")) {
                r.Assets().Draw(*sign, 0, {x + 15, bottom}, Facing::None, {}, 2.0f);
                return;
            }
            DrawTriangle({x + 15, bottom - 46}, {x, bottom}, {x + 30, bottom}, {244, 204, 58, 255});
            DrawTriangle({x + 15, bottom - 38}, {x + 6, bottom - 6}, {x + 24, bottom - 6}, {40, 36, 30, 255});
            Text(r, "!", x + 13, bottom - 30, 14, {244, 204, 58, 255});
        }
    }

    void Hallway(const Resources &resources, float hallX, float time) {
        // The wall fades from lighter to darker
        DrawRectangleGradientH(0, 0, static_cast<int>(hallX), 650, wallLight, wallDark);
        DrawRectangleRec({0, 562, hallX, 88}, panel);
        DrawRectangleRec({0, 558, hallX, 4}, trim);

        Clock(resources, 120, 430, time);
        // Locker sprite at 2x, standing on the floor where the drawn lockers were.
        if (const auto *lockers = resources.Assets().Find("lockers", ""))
            resources.Assets().Draw(*lockers, 0, {62, 650}, Facing::None, {}, 2.0f);
        else Lockers(resources, 20, 3);
        WetFloorSign(resources, 170);
        // Placed in gaps between the furniture and the textbook tower.
        Window(resources, 370, 395, false);
        Window(resources, 1000, 395, false);
        Window(resources, 1340, 395, false);
        Window(resources, 1960, 395, false);
        Window(resources, 2600, 395, true);

        for (float x = 60; x < hallX; x += 340) CeilingLight(resources, x);
    }

    // Painted block wall: the block sprite at 2x in staggered rows, built up from the floor.
    // Partial blocks at the edges and the top are cut, not squashed.
    static bool PaintedBlockWall(const Resources &resources, Rectangle wall) {
        const auto *block = resources.Assets().Find("painted_brick", "");
        if (!block) return false;
        const float w = block->frameWidth * 2.0f, h = block->frameHeight * 2.0f;
        const float right = wall.x + wall.width, floor = wall.y + wall.height;
        for (int row = 0; floor - row * h > wall.y; ++row) {
            const float y = floor - (row + 1) * h;
            const float top = std::max(y, wall.y);
            for (float x = wall.x - (row % 2) * w / 2; x < right; x += w) {
                const float left = std::max(x, wall.x), end = std::min(x + w, right);
                resources.Assets().DrawFrameSlice(*block, 0, {(left - x) / 2, (top - y) / 2, (end - left) / 2, (y + h - top) / 2},
                                                  {left, top, end - left, y + h - top});
            }
        }
        return true;
    }

    void LectureHall(const Resources &resources, float hallX) {
        if (!PaintedBlockWall(resources, {hallX, 300, 400, 350})) {
            // Brick front of the lecture hall (stand-in)
            DrawRectangleRec({hallX, 300, 400, 350}, {96, 54, 58, 255});
            for (int row = 0; row < 18; ++row) {
                const float y = 300 + row * 20.0f;
                DrawLineEx({hallX, y}, {hallX + 400, y}, 1, {70, 38, 44, 255});
                for (float bx = hallX + (row % 2) * 20.0f; bx < hallX + 400; bx += 40)
                    DrawLineEx({bx, y}, {bx, y + 20}, 1, {70, 38, 44, 255});
            }
        }
        DrawRectangleRec({hallX, 296, 400, 8}, trim);


        const float doorX = hallX + 80, doorW = 110;
        // Locked door (house_door frame 2, taped shut) at 2x, under the sign.
        if (const auto *door = resources.Assets().Find("house_door", ""))
            resources.Assets().Draw(*door, 1, {doorX + doorW / 2, 650}, Facing::None, {}, 2.0f);
        // Door sign: sprite at 2x (160x40), text written by the game.
        Color signText = RAYWHITE;
        if (const auto *sign = resources.Assets().Find("classroom_sign", "")) {
            resources.Assets().Draw(*sign, 0, {doorX - 25, 462}, Facing::None, {}, 2.0f);
            signText = {66, 76, 110, 255}; // the sign's dark blue, on its light face
        } else DrawRectangleRounded({doorX - 25, 462, doorW + 50, 40}, 0.2f, 4, {30, 38, 56, 255});
        TextCentred(resources, "CLASSROOM 101", doorX + doorW / 2, 468, 12, signText);
        TextCentred(resources, "IN SESSION", doorX + doorW / 2, 485, 10, {196, 36, 48, 255});
    }

    // The vent through the top of the lecture hall wall.
    void Vent(float hallX) {
        DrawRectangleRec({hallX, 300, 400, 80}, {22, 22, 30, 255});       // dark inside
        DrawRectangleRec({hallX + 160, 300, 100, 40}, metalDark);         // low part you crouch under
        DrawRectangleRec({hallX + 160, 336, 100, 4}, metal);
        DrawRectangleRec({hallX, 300, 400, 4}, metal);                    // top edge
        DrawRectangleRec({hallX, 376, 400, 4}, metal);                    // bottom edge
        for (float x = hallX + 40; x < hallX + 400; x += 80) {
            DrawCircle(static_cast<int>(x), 302, 1.5f, metalDark);       // rivets
            DrawCircle(static_cast<int>(x), 378, 1.5f, metalDark);
        }
    }

    // Inside the lecture hall, where you drop out of the vent.
    void LectureRoom(const Resources &resources, float roomX, float worldWidth) {
        const float width = worldWidth - roomX;
        // Same style as the hallway wall, one step darker: flat wall, panel along the bottom.
        DrawRectangleRec({roomX, 296, width, 354}, {230, 156, 105, 255});  // #e69c69
        DrawRectangleRec({roomX, 562, width, 88}, {191, 111, 74, 255});    // #bf6f4a panel
        DrawRectangleRec({roomX, 558, width, 4}, {138, 72, 54, 255});      // #8a4836 panel edge
        DrawRectangleRec({roomX, 296, width, 8}, trim);

        // Chalkboard, high enough that its message is above the view until the ending pans up.
        // Sprite "chalkboard" (150x55, top-left pivot) replaces the box; the message stays in code.
        const Rectangle board{roomX + 180, 312, 300, 110};
        if (const auto *sprite = resources.Assets().Find("chalkboard", ""))
            resources.Assets().Draw(*sprite, 0, {board.x, board.y}, Facing::None, {}, 2.0f);
        else {
            DrawRectangleRec(board, {44, 70, 56, 255});
            DrawRectangleLinesEx(board, 4, {120, 90, 60, 255});
        }
        TextCentred(resources, "CLASS CANCELLED", board.x + 150, 326, 18, paper);
        TextCentred(resources, "TODAY.", board.x + 150, 352, 18, paper);
        TextCentred(resources, "- prof", board.x + 220, 380, 10, paper);

        // Empty desks (chair on the left, desk on the right), then yours with its chair where you stop.
        const float seatCentre = roomX + 675; // the player stops here in the ending
        const auto *desk = resources.Assets().Find("class_desk", "");
        const auto drawDesk = [&](float left, int frame) {
            if (desk) resources.Assets().Draw(*desk, frame, {left, 602}, Facing::None, {}, 2.0f);
            else {
                DrawRectangleRec({left + 4, 600, 60, 10}, {96, 70, 52, 255});
                DrawRectangleRec({left + 10, 610, 6, 40}, {70, 50, 40, 255});
                DrawRectangleRec({left + 52, 610, 6, 40}, {70, 50, 40, 255});
            }
        };
        for (float x = roomX + 30; x + 64 <= seatCentre - 13; x += 90) drawDesk(x, 0);
        drawDesk(seatCentre - 13, 1); // your chair (blue, 26 px wide at 2x) is centred on the stop point
        if (!desk) DrawRectangleRec({seatCentre - 35, 582, 70, 14}, {211, 133, 136, 255});
    }

    void Floor(Rectangle b) {

        DrawRectangleRec(b, {104, 98, 124, 255});
        for (float x = b.x; x < b.x + b.width; x += 48) {
            if (static_cast<int>(x / 48) % 2 == 0)
                DrawRectangleRec({x, b.y, 48, b.height}, {112, 106, 134, 255});
            DrawLineEx({x, b.y}, {x, b.y + b.height}, 1, {84, 78, 104, 255});
        }
        DrawRectangleRec({b.x, b.y, b.width, 3}, {160, 154, 184, 255});
    }

    void TextbookTower(Rectangle b) {

        const float heights[] = {20, 16, 22, 18, 14, 20, 18, 22};
        const float insets[] = {0, 4, 2, 6, 1, 3, 5, 0};
        const Color colours[] = {{70, 120, 190, 255}, {190, 70, 80, 255}, {80, 150, 100, 255},
                                 {214, 160, 60, 255}, {130, 90, 170, 255}, {60, 140, 150, 255}};

        float bottom = b.y + b.height;
        for (int i = 0; i < 8; ++i) {
            const float h = heights[i];
            if (bottom - h < b.y) break;
            const Rectangle book{b.x + insets[i], bottom - h, b.width - insets[i] * 2, h};
            DrawRectangleRec(book, colours[i % 6]);
            DrawRectangleRec({book.x, book.y, book.width, 2}, {255, 255, 255, 80});  // shine on top
            DrawRectangleRec({book.x + 6, book.y + 3, 3, h - 5}, {0, 0, 0, 80});     // dark spine line
            bottom -= h;
        }
    }

    void PlaceholderBox(Rectangle b) {
        DrawRectangleRec(b, {60, 59, 76, 255});
        DrawRectangleRec({b.x, b.y, b.width, 4}, {211, 133, 136, 255});
    }
}
