#include "engine/graphics/pixel_debris.h"
#include <algorithm>
#include <cmath>

namespace rage {
    void PixelDebris::Burst(Rectangle b, Color color, float floorY)
    {
        for (int i = 0; i < 22; ++i) {
            const float size = static_cast<float>(1 + i % 2);
            pieces.push_back({{b.x + b.width * (i + 0.5f) / 22, b.y + b.height - size},
                              {static_cast<float>((i * 37) % 101 - 50), -static_cast<float>(40 + i * 19 % 70)},
                              size, floorY, 0, i % 3 == 0 ? Color{226, 219, 178, 255} : color});
        }
    }

    void PixelDebris::Update(float dt)
    {
        float remaining = dt;
        while (remaining > 0) {
            const float step = std::min(remaining, 1.0f / 120);
            for (auto &p : pieces) {
                p.age += step;
                p.velocity.y += 800 * step;
                p.position.x += p.velocity.x * step;
                p.position.y += p.velocity.y * step;
                if (p.position.y + p.size >= p.floorY) {
                    p.position.y = p.floorY - p.size;
                    p.velocity.y = p.velocity.y > 60 ? -p.velocity.y * 0.24f : 0;
                    p.velocity.x *= 0.7f;
                }
            }
            remaining -= step;
        }
        std::erase_if(pieces, [](const Piece &p) { return p.age >= 0.45f; });
    }

    void PixelDebris::Draw() const
    {
        for (const auto &p : pieces)
            DrawRectangleRec({std::round(p.position.x), std::round(p.position.y), p.size, p.size},
                             Fade(p.color, std::max(0.0f, 1 - p.age / 0.45f)));
    }
}
