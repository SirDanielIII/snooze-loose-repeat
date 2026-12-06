// Which Game Data Asset ID each Level 3 object is drawn with (sizes are in world pixels).
#include "levels/level_3/level_3.h"

namespace rage {
    std::vector<SpriteAssignment> Level3Sprites() {
        return {
            {"floor", "platform"},  // 4600 x 50
            {"spikes-1", "spikes"}, // 1150 x 75, thumbtack floor
            {"chair-*", "chair"},   // 40 x 30, just the seat
            {"table-*", "desk"},    // 80 x 40; own ID so it doesn't share Level 0's kitchen table
            {"book-*", "book"},     // 30 x 14 (falling books); each book below picks its own cover
            {"book-1", "book_pages_2"},
            {"book-2", "book_spine_5"},
            {"book-3", "book_spine_3"},
            {"book-4", "book_pages_5"},
            {"book-5", "book_spine_2"},
            {"book-6", "book_spine_4"},
            {"book-7", "book_pages_3"},
            {"book-8", "book_spine_3"},
            {"book-9", "book_spine_1"},
            {"book-10", "book_pages_1"},
            {"book-11", "book_spine_5"},
            {"book-12", "book_spine_1"},
            {"book-13", "book_spine_2"},
            {"book-14", "book_pages_4"},
            {"pillar-*", "pillar"}, // 75 x 150, textbook tower
            {"fall-*", "anvil"},    // 40 x 40, falling anvils
            // Phase 2
            {"spikes-2", "spikes"}, // 1700 x 75
            {"drop-*", "anvil"},    // 40 x 40, anvils that change direction mid-air
        };
    }
}
