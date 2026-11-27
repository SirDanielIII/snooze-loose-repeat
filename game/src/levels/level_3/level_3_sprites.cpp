// Level 3's sprites: which Game Data Asset ID each thing in Level 3 is drawn with.
//
// To give a thing a sprite, add a row to the Game Data sheet with the Asset ID on its line
// (or change it here), export the CSV and build. "book-*" means every thing whose name
// starts with "book-"; a later line wins. The size is the thing's box in world pixels:
// draw the PNG at about half of it. To add a new thing, add it to Level 3's .objects
// (level_3.cpp), then give it a line here.
// Until a sprite exists, the floor and textbook tower use Level 3's own drawings
// (Level3::SetUpStandIns); everything else shows a grey placeholder box.
// The chair backs (chair-1-back, chair-2-back) are invisible hitboxes, so they have no line.
#include "levels/level_3/level_3.h"

namespace rage {
    std::vector<SpriteAssignment> Level3Sprites() {
        return {
            {"floor", "platform"},  // 3200 x 50
            {"spikes-1", "spikes"}, // 1150 x 75, thumbtack floor
            {"chair-1", "chair"},   // 40 x 60, backrest on the right
            {"chair-2", "chair"},
            {"table-*", "table"},   // 80 x 40
            {"book-*", "book"},     // 10 x 14 (falling books)
            {"pillar-*", "pillar"}, // 75 x 150, textbook tower
            {"fall-*", "anvil"},    // 40 x 40, falling anvils
        };
    }
}
