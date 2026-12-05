#include "player/death_effect.h"

#include "engine/assets/animator.h"
#include "engine/resources/resources.h"
#include "levels/level.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>

namespace rage {
    DeathKind DeathEffect::FromSource(std::string_view source)
    {
        if (source == "bedroom-trip" || source == "backtrack") return DeathKind::Trip;
        if (source.find("anvil") != source.npos || source.find("crush") != source.npos ||
            source.find("light") != source.npos || source.find("pipe") != source.npos) return DeathKind::Crush;
        if (source.find("gas") != source.npos || source == "side-room" || source == "garage-timeout") return DeathKind::Gas;
        if (source.find("traffic") != source.npos || source.find("car") != source.npos ||
            source.starts_with("pig-") || source.starts_with("star-")) return DeathKind::Impact;
        if (source.find("wire") != source.npos || source.starts_with("water")) return DeathKind::Electric;
        if (source.starts_with("fire") || source == "hearth-coals") return DeathKind::Fire;
        return DeathKind::Fall;
    }

    void DeathEffect::Start(Rectangle bounds, DeathKind cause, Vector2 impulse, float dropDistance)
    {
        body = bounds;
        kind = cause;
        launch = impulse;
        slamDistance = kind == DeathKind::Crush ? std::max(0.0f, dropDistance) : 0;
        slamSeconds = std::min(0.7f, slamDistance / std::max(1600.0f, impulse.y));
        age = 0;
        active = true;
    }

    void DeathEffect::Update(float dt)
    {
        age = std::min(2.0f, age + dt);
    }

    float DeathEffect::DropOffset() const
    {
        return slamSeconds > 0 ? slamDistance * std::min(age / slamSeconds, 1.0f) : 0;
    }

    void DeathEffect::Draw(const Resources &r, const Animator &animator, Facing facing) const
    {
        const auto pixel = [](float n) { return std::round(n / 2) * 2; };
        const Vector2 feet{body.x + body.width / 2, body.y + body.height + DropOffset()};
        if (kind == DeathKind::Crush && !Slamming()) {
            const float burst = std::min(age - slamSeconds, 0.45f);
            for (int i = 0; i < 38; ++i) {
                const float spread = static_cast<float>((i * 19) % 47 - 23);
                const float x = feet.x + spread * (0.6f + burst * 5);
                const float y = feet.y - std::max(0.0f, (18 + i % 7 * 5) * burst * 3 - 260 * burst * burst);
                const float size = static_cast<float>(2 + i % 3 * 2);
                DrawRectangleRec({pixel(x), pixel(y - size), size, size},
                                 i % 3 == 0 ? Color{122, 15, 36, 255} : Color{215, 32, 48, 255});
            }
            for (int i = -4; i <= 4; ++i)
                DrawRectangleRec({pixel(feet.x + i * 8), pixel(feet.y - 4), 8, i % 2 == 0 ? 4.0f : 2.0f},
                                 {153, 19, 39, 255});
            return;
        }

        Vector2 offset{};
        float rotation = 0;
        Color tint = WHITE;
        const float direction = launch.x < 0 ? -1.0f : 1.0f;
        switch (kind) {
            case DeathKind::Crush: break;
            case DeathKind::Trip: {
                const float t = std::min(age / 0.38f, 1.0f);
                rotation = direction * 90 * t * t;
                offset = {direction * 18 * t, -body.width * 0.5f * t};
                break;
            }
            case DeathKind::Impact:
                offset = {launch.x * age, launch.y * age + 330 * age * age};
                rotation = direction * 580 * age;
                break;
            case DeathKind::Gas:
                offset.y = -14 * age;
                rotation = direction * 22 * std::min(age, 1.0f);
                tint = Fade(Color{160, 199, 115, 255}, std::max(0.0f, 1 - age / 1.7f));
                break;
            case DeathKind::Electric:
                offset.x = static_cast<int>(age * 36) % 2 == 0 ? -3.0f : 3.0f;
                rotation = direction * 90 * std::clamp((age - 0.65f) / 0.3f, 0.0f, 1.0f);
                offset.y = -body.width * 0.5f * std::min(age, 1.0f);
                tint = static_cast<int>(age * 24) % 2 == 0 ? Color{255, 239, 122, 255} : Color{69, 53, 86, 255};
                break;
            case DeathKind::Fire:
                offset = {direction * 45 * age, -125 * age + 180 * age * age};
                rotation = direction * 180 * std::min(age, 0.5f);
                tint = Fade(Color{89, 52, 48, 255}, std::max(0.0f, 1 - age / 2));
                for (int i = 0; i < 12; ++i)
                    DrawRectangleRec({pixel(feet.x + (i * 13 % 29 - 14)), pixel(feet.y - age * (20 + i * 7)), 4, 4},
                                     Fade(i % 2 == 0 ? ORANGE : GOLD, 1 - age / 2));
                break;
            default:
                offset = {direction * 28 * age, -100 * age + 240 * age * age};
                rotation = direction * 160 * age;
                break;
        }
        rlPushMatrix();
        const Vector2 origin{body.x + body.width / 2, body.y + body.height};
        rlTranslatef(pixel(feet.x + offset.x), pixel(feet.y + offset.y), 0);
        rlRotatef(rotation, 0, 0, 1);
        rlTranslatef(-origin.x, -origin.y, 0);
        const auto &assets = r.Assets();
        const auto *animation = assets.Find(playerAssetId, animator.State());
        if (!animation) animation = assets.Find(playerAssetId, "idle");
        if (!animation) animation = assets.Find(playerAssetId, "");
        if (animation) {
            assets.Draw(*animation, animator.Frame(*animation), origin, facing,
                        [tint](Rectangle b, bool) { DrawRectangleRec(b, tint); }, pixelScale, tint);
        } else DrawRectangleRec(body, tint);
        rlPopMatrix();
    }
}
