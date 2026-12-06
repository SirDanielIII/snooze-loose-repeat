// Level 2's sprites: which Game Data Asset ID each thing in Level 2 is drawn with.
//
// To give a thing a sprite, add a row to the Game Data sheet with the Asset ID on its line
// (or change it here, for example {"lamppost-*", "lamppost"}), export the CSV and build.
// "awning-*" means every thing whose name starts with "awning-"; a later line wins. The
// size is the thing's box in world pixels: draw the PNG at about half of it. To add a new
// thing, add it to Level 2's .objects (level_2.cpp), then give it a line here.
// The birds are drawn by objects/bird.cpp with Asset ID "bird".
#include "levels/level_2/level_2.h"

namespace rage {
    std::vector<SpriteAssignment> Level2Sprites() {
        return {
            {"floor", "floor"}, // 1000 x 50
            {"lamppost-1", "lamppost_1"},
            {"lamppost-2", "lamppost_2"},// 45 x 500, 40 x 1100
            {"awning-1", "awning_1"}, // 100/110/120 x 20
            {"awning-2", "awning_2"}, // 100/110/120 x 20
            {"awning-3", "awning_3"}, // 100/110/120 x 20
            {"window-ledge-1", "window_ledge_1"}, // 90/100 x 20
            {"window-ledge-2", "window_ledge_2"}, // 90/100 x 20
            {"window-ledge-3", "window_ledge_3"}, // 90/100 x 20
            {"window-ledge-4", "window_ledge_4"}, // 90/100 x 20
            {"fire-escape-1", "fire_escape_1"},
            {"fire-escape-2", "fire_escape_2"},
            {"fire-escape-3", "fire_escape_3"},// 150 x 20
            {"ac-unit-1", "ac_unit_1"},
            {"ac-unit-2", "ac_unit_2"},// 90 x 30
            {"upper-ledge-1", "upper_ledge_1"},
            {"upper-ledge-2", "upper_ledge_2"},
            {"upper-ledge-3", "upper_ledge_3"},// 100 x 20
            {"roof-ledge-1", "roof_ledge_1"},
            {"roof-ledge-2", "roof_ledge_2"},// 100 x 20
            {"rooftop", "rooftop"}, // 200 x 30
        };
    }
}
