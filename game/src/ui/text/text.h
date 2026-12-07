#pragma once
#include "engine/resources/resources.h"
#include <string_view>

namespace rage {
    // Center the game title with the same LOSE accent as the main menu.
    void DrawGameTitle(const Resources &resources, Rectangle bounds, float size);
    // Menu text stays inside its layout when the selected font changes.
    void DrawTextFit(const Resources &resources, std::string_view text, Rectangle bounds, float size, Color color, FontRole role = FontRole::Regular);

    // Small world signs: fit below the UI font minimum and center the visible glyphs.
    void DrawSignText(const Resources &resources, std::string_view text, Rectangle bounds, float size, Color color,
                      FontRole role = FontRole::Regular);

    void DrawParagraph(const Resources &resources, std::string_view text, Rectangle bounds, float size, Color color, FontRole role = FontRole::Regular);
}
