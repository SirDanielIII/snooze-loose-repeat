#include "test_support.h"
#include "engine/collision/collision_system.h"
#include "engine/resources/resources.h"
#include <iostream>
#include "player/death_effect.h"
#include "engine/assets/animator.h"
#include "levels/level_0/level_0.h"

namespace rage {
void TestCollisionDebugRendering()
{
    Resources resources(FindResourceDirectory());
    CollisionSystem scene;
    scene.SetColliders({{.id = "shelf", .bounds = {100, 100, 32, 20}}});
    const test::TestRenderTarget target;
    Rectangle baseline{};
    for (float zoom : {2.0f, 4.0f}) {
        resources.BeginFrame();
        Camera2D camera{.offset = {800, 330}, .target = {100, 100}, .zoom = zoom};
        BeginTextureMode(target.target);
        ClearBackground(BLACK);
        scene.DrawDebug(resources, camera, worldViewport);
        EndTextureMode();
        Image image = LoadImageFromTexture(target.target.texture);
        ImageFlipVertical(&image);
        int left = 1600, right = 0, top = 900, bottom = 0, pixels = 0;
        // Only the label is above y=330; the collider outline starts below it.
        for (int y = 300; y < 330; ++y) for (int x = 790; x < 980; ++x) {
            const auto pixel = GetImageColor(image, x, y);
            if (pixel.g > 180 && pixel.r < 80 && pixel.b < 80) {
                left = std::min(left, x); right = std::max(right, x);
                top = std::min(top, y); bottom = std::max(bottom, y); ++pixels;
            }
        }
        UnloadImage(image);
        test::Check(pixels > 12 && bottom - top <= 14, "Hitbox label is missing or exceeds a readable canvas font size");
        const Rectangle glyphs{float(left), float(top), float(right - left), float(bottom - top)};
        if (zoom == 2) baseline = glyphs;
        else test::Check(glyphs.x == baseline.x && glyphs.y == baseline.y &&
                         glyphs.width == baseline.width && glyphs.height == baseline.height,
                         "Hitbox label still scales with the world camera");
    }
    std::cout << "PASS: hitbox labels retain their canvas size at 2x and 4x camera zoom\n";
}
void TestDeathParticleRendering()
{
    Resources resources(FindResourceDirectory());
    const test::TestRenderTarget target;
    DeathEffect effect;
    Animator animator;
    const auto renderPixels = [&] {
        resources.BeginFrame();
        BeginTextureMode(target.target);
        ClearBackground(BLACK);
        effect.Draw(resources, animator, Facing::Right, 1);
        EndTextureMode();
        Image image = LoadImageFromTexture(target.target.texture);
        ImageFlipVertical(&image);
        int colored = 0;
        for (int y = 350; y < 460; ++y) for (int x = 350; x < 470; ++x) {
            const auto pixel = GetImageColor(image, x, y);
            if (pixel.r > 10 || pixel.g > 10 || pixel.b > 10) ++colored;
        }
        UnloadImage(image);
        return colored;
    };
    effect.Start({400, 400, 16, 32}, DeathKind::Crush, {});
    effect.Update(0.04f);
    test::Check(renderPixels() > 0, "Small blood particles were not rendered");
    effect.Update(0.46f);
    test::Check(renderPixels() == 0 && effect.Active(), "Blood remains visible during the death pause");
    effect.Start({400, 400, 16, 32}, DeathKind::Vanish, {});
    test::Check(renderPixels() == 0, "Entity kill did not erase the player immediately");
    std::cout << "PASS: blood fades before the death pause ends and Entity kills render no corpse\n";
}

void TestLevel0ScareRendering()
{
    Resources resources(FindResourceDirectory());
    GameConfig config;
    config.charactersPerSecond = 0;
    Level0 level;
    level.Reset(config);
    const test::TestRenderTarget target;
    const auto render = [&] {
        resources.BeginFrame();
        BeginTextureMode(target.target);
        ClearBackground(MAGENTA);
        level.DrawUi(resources, config);
        EndTextureMode();
        Image result = LoadImageFromTexture(target.target.texture);
        ImageFlipVertical(&result);
        return result;
    };
    level.Update(0.81f, {}, config);
    for (int i = 0; i < 8; ++i) level.Update(0, {.interact = true}, config);
    level.Update(5, {}, config);
    Image recovery = render();
    const auto emptyHud = GetImageColor(recovery, 1240, 48);
    UnloadImage(recovery);
    test::Check(emptyHud.r == MAGENTA.r && emptyHud.b == MAGENTA.b &&
                test::Near(level.GetPlayer().StaminaPercent(), 0.5f), "Recovery shows a warning panel instead of only filling stamina");
    level.ResumeAt(TutorialCheckpoint::Bathroom);
    const_cast<Player &>(level.GetPlayer()).SetPosition({160, 128});
    level.Update(2.01f, {}, config);
    Image scare = render();
    for (const Vector2 corner : {Vector2{0, 0}, {1599, 0}, {0, 899}, {1599, 899}}) {
        const auto pixel = GetImageColor(scare, static_cast<int>(corner.x), static_cast<int>(corner.y));
        test::Check(pixel.r < 40 && pixel.g < 40 && pixel.b < 40, "Entity scare leaves part of the screen or HUD uncovered");
    }
    int highlights = 0;
    for (int y = 0; y < scare.height; y += 4) for (int x = 0; x < scare.width; x += 4) {
        const auto p = GetImageColor(scare, x, y);
        if (p.r > 130 && p.g > 130 && p.b > 130) ++highlights;
    }
    UnloadImage(scare);
    test::Check(highlights > 100, "Screen scare is missing the enlarged Entity sprite");
    level.Update(0.25f, {}, config);
    test::Check(level.IsDying() && level.Dialogue().VisibleText().empty(), "Scare did not silently kill after showing the sprite");
    level.Update(0.2f, {}, config);
    Image gone = render();
    const auto pixel = GetImageColor(gone, 0, 0);
    UnloadImage(gone);
    test::Check(pixel.r == MAGENTA.r && pixel.b == MAGENTA.b, "Scare overlay remained after the Entity disappeared");
    std::cout << "PASS: full-screen Entity crop covers the HUD before a silent vanish, then clears\n";
}

void TestLevel0AnvilRendering()
{
    Resources resources(FindResourceDirectory());
    GameConfig config;
    Level0 level;
    level.Reset(config);
    for (const auto &object : level.Objects().Objects()) {
        if (object->AssetId().empty()) continue;
        const auto *sprite = resources.Assets().Find(object->AssetId(), "");
        test::Check(sprite && resources.Assets().HasTexture(*sprite), "A supplied house sprite is rendering as a placeholder");
    }
    const auto *player = resources.Assets().Find(playerAssetId, "idle");
    test::Check(player && resources.Assets().HasTexture(*player), "The supplied player sprite did not load");
    level.ResumeAt(TutorialCheckpoint::Kitchen);
    const_cast<Player &>(level.GetPlayer()).SetPosition({647, 64});
    level.Update(0, {}, config);
    test::Check(level.Objects().IsActive("vent-anvil"), "Anvil rendering fixture did not arm on retreat");
    const test::TestRenderTarget target;
    resources.BeginFrame();
    BeginTextureMode(target.target);
    ClearBackground(BLACK);
    level.DrawScene(resources, config);
    EndTextureMode();
    Image image = LoadImageFromTexture(target.target.texture);
    ImageFlipVertical(&image);
    const auto b = level.Objects().Get("vent-anvil")->CollisionBounds();
    const auto top = GetWorldToScreen2D({b.x, b.y}, level.Camera());
    const auto bottom = GetWorldToScreen2D({b.x + b.width, b.y + b.height}, level.Camera());
    int steel = 0;
    for (int y = 0; y < image.height; ++y) for (int x = 0; x < image.width; ++x) {
        const auto p = GetImageColor(image, x, y);
        if (p.r != 62 || p.g != 73 || p.b != 92) continue;
        ++steel;
        test::Check(x >= top.x - 1 && x <= bottom.x + 1 && y >= top.y - 1 && y <= bottom.y + 1,
                    "Anvil artwork extends outside its collision bounds");
    }
    UnloadImage(image);
    test::Check(steel > 300, "Scaled anvil is missing from its collision bounds");
    std::cout << "PASS: vent anvil artwork stays inside its actual hitbox\n";
}

}
