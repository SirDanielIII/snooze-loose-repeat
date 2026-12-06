#include "levels/level_3/level_3_art.h"

#include <cmath>

namespace rage::level3art {
    namespace {
        constexpr Color wallLight{54, 52, 80, 255};
        constexpr Color wallDark{30, 25, 44, 255};
        constexpr Color panel{64, 58, 90, 255};
        constexpr Color trim{100, 92, 130, 255};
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

        void Sign(const Resources &res, Rectangle r, Color colour, const char *text) {
            DrawLineEx({r.x + 10, r.y - 22}, {r.x + 10, r.y}, 2, metalDark);
            DrawLineEx({r.x + r.width - 10, r.y - 22}, {r.x + r.width - 10, r.y}, 2, metalDark);
            DrawRectangleRounded(r, 0.2f, 4, colour);
            TextInBox(res, text, {r.x + 6, r.y, r.width - 12, r.height}, 12, RAYWHITE);
        }

        void Window(float x, float y, bool redMoon) {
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
        void Clock(float cx, float cy, float time) {
            DrawCircle(static_cast<int>(cx), static_cast<int>(cy), 20, trim);
            DrawCircle(static_cast<int>(cx), static_cast<int>(cy), 17, paper);
            for (int i = 0; i < 12; ++i) {
                const float a = i * PI / 6;
                DrawLineEx({cx + std::cos(a) * 13, cy + std::sin(a) * 13},
                           {cx + std::cos(a) * 16, cy + std::sin(a) * 16}, 1, DARKGRAY);
            }
            const float minute = time * 2.0f - PI / 2;
            const float hour = time * 0.17f - PI / 2 + 4.4f;
            DrawLineEx({cx, cy}, {cx + std::cos(hour) * 8, cy + std::sin(hour) * 8}, 2, BLACK);
            DrawLineEx({cx, cy}, {cx + std::cos(minute) * 13, cy + std::sin(minute) * 13}, 1.5f, {190, 50, 60, 255});
        }

        void NoticeBoard(const Resources &r, float x, float y) {
            DrawRectangleRec({x - 4, y - 4, 158, 78}, {110, 74, 48, 255});
            DrawRectangleRec({x, y, 150, 70}, {176, 132, 88, 255});
            struct Note { float dx, dy, w, h; Color colour; const char *line1; const char *line2; };
            const Note notes[] = {
                {3, 5, 46, 30, paper, "LOST:", "SLEEP"},
                {52, 5, 46, 30, {250, 226, 120, 255}, "QUIZ", "TODAY"},
                {101, 5, 46, 30, {170, 220, 240, 255}, "HELP", ""},
                {6, 40, 68, 27, {246, 180, 190, 255}, "OFFICE HRS", "NEVER"},
                {80, 40, 64, 27, paper, "CISC 320", "BE THERE"},
            };
            for (const auto &n : notes) {
                DrawRectangleRec({x + n.dx, y + n.dy, n.w, n.h}, n.colour);
                DrawCircle(static_cast<int>(x + n.dx + n.w / 2), static_cast<int>(y + n.dy + 2), 2, RED);
                TextInBox(r, n.line1, {x + n.dx + 2, y + n.dy + 5, n.w - 4, 10}, 9, DARKGRAY);
                TextInBox(r, n.line2, {x + n.dx + 2, y + n.dy + 15, n.w - 4, 10}, 9, DARKGRAY);
            }
        }

        // Lights
        void CeilingLight(float x) {
            DrawLineEx({x + 10, 340}, {x + 10, 362}, 2, metalDark);
            DrawLineEx({x + 60, 340}, {x + 60, 362}, 2, metalDark);
            DrawRectangleRec({x, 362, 70, 6}, metalDark);
            DrawRectangleRec({x + 3, 368, 64, 3}, {240, 244, 255, 255});
            DrawTriangle({x + 35, 371}, {x - 50, 650}, {x + 120, 650}, {255, 244, 210, 14});
        }

        void WetFloorSign(const Resources &r, float x) {
            const float bottom = 650;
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
        DrawRectangleRec({0, 330, hallX, 10}, trim);

        Clock(120, 430, time);
        Lockers(resources, 20, 3);
        WetFloorSign(resources, 170);
        Sign(resources, {270, 392, 130, 26}, {57, 110, 142, 255}, "LECTURE HALL >");
        Sign(resources, {560, 378, 160, 26}, {176, 66, 70, 255}, "NO RUNNING IN HALLS");
        NoticeBoard(resources, 880, 410);
        Window(1100, 395, false);
        Window(1320, 395, false);
        Window(1960, 395, false);
        Sign(resources, {2390, 392, 170, 26}, {57, 110, 142, 255}, "CISC 320 - 8:30 AM >");
        Window(2600, 395, true);

        for (float x = 60; x < hallX; x += 340) CeilingLight(x);
    }

    void LectureHall(const Resources &resources, float hallX) {
        // Brick front of the lecture hall
        DrawRectangleRec({hallX, 300, 400, 350}, {96, 54, 58, 255});
        for (int row = 0; row < 18; ++row) {
            const float y = 300 + row * 20.0f;
            DrawLineEx({hallX, y}, {hallX + 400, y}, 1, {70, 38, 44, 255});
            for (float bx = hallX + (row % 2) * 20.0f; bx < hallX + 400; bx += 40)
                DrawLineEx({bx, y}, {bx, y + 20}, 1, {70, 38, 44, 255});
        }
        DrawRectangleRec({hallX, 296, 400, 8}, trim);


        const float doorX = hallX + 80, doorW = 110;
        DrawRectangleRounded({doorX - 25, 462, doorW + 50, 40}, 0.2f, 4, {30, 38, 56, 255});
        TextCentred(resources, "LECTURE HALL 101", doorX + doorW / 2, 468, 12, RAYWHITE);
        TextCentred(resources, "IN SESSION", doorX + doorW / 2, 485, 10, {235, 120, 120, 255});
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
        // The grate fell off and is hanging from the opening.
        DrawLineEx({hallX + 2, 304}, {hallX - 14, 372}, 4, metalDark);
        for (float t = 0.2f; t < 1.0f; t += 0.2f)
            DrawLineEx({hallX + 2 - 16 * t - 8, 304 + 68 * t}, {hallX + 2 - 16 * t + 8, 304 + 68 * t}, 2, metal);
    }

    // Inside the lecture hall, where you drop out of the vent.
    void LectureRoom(const Resources &resources, float roomX, float worldWidth) {
        const float width = worldWidth - roomX;
        DrawRectangleGradientV(static_cast<int>(roomX), 296, static_cast<int>(width), 354, {58, 50, 44, 255}, {38, 32, 30, 255});
        DrawRectangleRec({roomX, 296, width, 8}, trim);

        // Chalkboard
        DrawRectangleRec({roomX + 200, 380, 300, 110}, {44, 70, 56, 255});
        DrawRectangleLinesEx({roomX + 200, 380, 300, 110}, 4, {120, 90, 60, 255});
        TextCentred(resources, "CISC 320", roomX + 350, 400, 18, paper);
        TextCentred(resources, "MIDTERM REVIEW", roomX + 350, 428, 12, paper);
        TextCentred(resources, "8:30 AM", roomX + 350, 452, 12, {235, 120, 120, 255});

        // Rows of seats
        for (float x = roomX + 60; x < worldWidth - 60; x += 90) {
            DrawRectangleRec({x, 600, 60, 10}, {96, 70, 52, 255});
            DrawRectangleRec({x + 6, 610, 6, 40}, {70, 50, 40, 255});
            DrawRectangleRec({x + 48, 610, 6, 40}, {70, 50, 40, 255});
        }
        // Your seat (the exit)
        DrawRectangleRec({roomX + 640, 590, 70, 20}, {211, 133, 136, 255});
        TextCentred(resources, "YOUR SEAT", roomX + 675, 566, 10, paper);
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
