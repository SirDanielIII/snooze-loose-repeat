#pragma once
#include "raylib.h"
#include <vector>

namespace rage {
    class PixelDebris {
    public:
        void Burst(Rectangle source, Color color, float floorY);
        void Update(float dt);
        void Draw() const;
        void Clear() { pieces.clear(); }
        bool Empty() const { return pieces.empty(); }
    private:
        struct Piece {
            Vector2 position;
            Vector2 velocity;
            float size;
            float floorY;
            float age;
            Color color;
        };
        std::vector<Piece> pieces;
    };
}
