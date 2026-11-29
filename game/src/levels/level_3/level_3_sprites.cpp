// Which Game Data Asset ID each Level 3 object is drawn with (sizes are in world pixels).
#include "levels/level_3/level_3.h"

namespace rage {
    std::vector<SpriteAssignment> Level3Sprites() {
        return {
            {"floor", "platform"},  // 3800 x 50
            {"spikes-1", "spikes"}, // 1150 x 75, thumbtack floor
            {"chair-*", "chair"},   // 40 x 30, just the seat
            {"table-*", "table"},   // 80 x 40
            {"book-*", "book"},     // 30 x 14 (falling books)
            {"pillar-*", "pillar"}, // 75 x 150, textbook tower
            {"fall-*", "anvil"},    // 40 x 40, falling anvils
            // Phase 2
            {"spikes-2", "spikes"}, // 1660 x 75
            {"drop-*", "anvil"},    // 40 x 40, anvils that change direction mid-air
        };
    }
}
