#include "ui/hud/gameplay_hud.h"

#include "engine/resources/resources.h"
#include "player/player.h"
#include "levels/progression.h"
#include "ui/text/text.h"
#include "ui/theme.h"

#include <algorithm>
#include <cmath>

namespace rage {
    void DrawLivesHeart(Vector2 position, Color color)
    {
        const int x = static_cast<int>(std::round(position.x));
        const int y = static_cast<int>(std::round(position.y));
        DrawRectangle(x + 4, y, 8, 4, color);
        DrawRectangle(x + 20, y, 8, 4, color);
        DrawRectangle(x, y + 4, 32, 8, color);
        DrawRectangle(x + 4, y + 12, 24, 4, color);
        DrawRectangle(x + 8, y + 16, 16, 4, color);
        DrawRectangle(x + 12, y + 20, 8, 4, color);
    }

    void DrawLivesInfinity(Vector2 position, Color color) {
        // Two joined loops on the same pixel grid as the heart.
        static constexpr const char *rows[] = {
            "01110001110",
            "10001010001",
            "10000100001",
            "10001010001",
            "01110001110"
        };
        const int x = static_cast<int>(std::round(position.x));
        const int y = static_cast<int>(std::round(position.y));
        for (int row = 0; row < 5; ++row)
            for (int col = 0; col < 11; ++col)
                if (rows[row][col] == '1') DrawRectangle(x + col * 3, y + row * 3, 3, 3, color);
    }

    void DrawHudPanel(Rectangle bounds, Color border, Color fill)
    {
        const int x = static_cast<int>(std::round(bounds.x));
        const int y = static_cast<int>(std::round(bounds.y));
        const int w = static_cast<int>(std::round(bounds.width));
        const int h = static_cast<int>(std::round(bounds.height));
        DrawRectangle(x + 8, y + 8, w - 8, h, theme::background);
        DrawRectangle(x + 4, y + h, w - 8, 4, theme::background);
        DrawRectangle(x + 4, y, w - 8, h, border);
        DrawRectangle(x, y + 4, w, h - 8, border);
        DrawRectangle(x + 4, y + 4, w - 8, h - 8, fill);
    }

    void DrawPlayerCard(const Resources &resources, const Player &player, const GameConfig &config, bool recoveringStamina,
                        bool infiniteLives)
    {
        DrawHudPanel({24, 24, 324, 140}, theme::border, theme::paper);
        constexpr Color queensBlue{0, 36, 86, 255}; // #002456
        constexpr Color queensRed{201, 0, 44, 255}; // #c9002c
        DrawRectangle(28, 28, 316, 28, queensBlue);
        resources.DrawText("STUDENT ID", {40, 32}, 20, 1, theme::paper, FontRole::Heading);
        // A tiny punched slot and a photo make this read as a campus ID.
        DrawRectangle(304, 36, 24, 8, queensRed);
        DrawRectangle(40, 68, 60, 80, theme::border);
        DrawRectangle(44, 72, 52, 72, theme::panel);
        const auto &assets = resources.Assets();
        const auto *portrait = assets.Find("student_portrait", "");
        if (portrait && assets.HasTexture(*portrait)) {
            assets.DrawFitted(*portrait, 0, {44, 76, 52, 64});
        } else {
            // A 4-pixel-grid student portrait until character art is supplied.
            DrawRectangle(56, 84, 28, 32, theme::gold);
            DrawRectangle(52, 80, 32, 12, theme::background);
            DrawRectangle(56, 96, 8, 4, theme::background);
            DrawRectangle(72, 96, 8, 4, theme::background);
            DrawRectangle(56, 100, 8, 4, theme::danger);
            DrawRectangle(72, 100, 8, 4, theme::danger);
            DrawRectangle(52, 116, 36, 24, queensBlue);
            DrawRectangle(64, 116, 8, 12, theme::paper);
        }

        DrawLivesHeart({112, 72}, player.IsDead() ? theme::border : theme::danger);
        const int lives = LivesRemaining(config);
        if (infiniteLives) {
            DrawLivesInfinity({156, 76}, theme::background);
            DrawTextFit(resources, "Lives", {197, 72, 135, 24}, 24, theme::background);
        } else {
            DrawTextFit(resources, TextFormat("%d %s", lives, lives == 1 ? "Life" : "Lives"),
                        {156, 72, 176, 24}, 24, theme::background);
        }
        resources.DrawText("STAMINA", {116, 108}, 16, 1, theme::border);

        const float stamina = std::clamp(player.StaminaPercent(), 0.0f, 1.0f);
        const Color fill = recoveringStamina || player.LowStamina(config) ? theme::danger
            : stamina < 0.6f ? theme::gold : Color{116, 174, 151, 255};
        DrawRectangle(112, 128, 220, 20, theme::border);
        // Partial cells track the real value; each filled step is two canvas pixels.
        for (int i = 0; i < 10; ++i) {
            const int x = 116 + i * 21;
            DrawRectangle(x, 132, 18, 12, theme::panel);
            const float fraction = std::clamp(stamina * 10 - i, 0.0f, 1.0f);
            const int width = static_cast<int>(std::ceil(fraction * 9)) * 2;
            if (width > 0) DrawRectangle(x, 132, width, 12, fill);
        }
    }
}
