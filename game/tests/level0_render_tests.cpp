#include "test_support.h"
#include "test_suites.h"
#include "levels/level_0/level_0.h"

namespace rage {
void TestLevel0KitchenRendering(Resources &resources, const std::filesystem::path &captures)
{
    GameConfig config;
    config.charactersPerSecond = 0;
    Level0 level;
    level.Reset(config);
    level.ResumeAt(TutorialCheckpoint::Kitchen);
    level.Objects().Deactivate("bait-kitchen-light");
    auto &player = const_cast<Player &>(level.GetPlayer());
    const test::TestRenderTarget target;
    const auto capture = [&](const char *name) {
        BeginTextureMode(target.target);
        ClearBackground(BLACK);
        level.DrawScene(resources, config);
        level.DrawUi(resources, config);
        EndTextureMode();
        Image result = LoadImageFromTexture(target.target.texture);
        ImageFlipVertical(&result);
        test::SaveCapture(result, captures, name);
        return result;
    };
    const auto microwave = level.Objects().Get("microwave")->CollisionBounds();
    player.Reset({microwave.x + 2, microwave.y - 32});
    level.Update(0, {}, config);
    Image prompt = capture("kitchen_microwave_prompt");
    level.Update(1.0f / 60, {.interact = true}, config);
    level.Update(0.06f, {}, config);
    Image explosion = capture("kitchen_microwave_explosion");
    // The interaction prompt must disappear from its HUD panel after use.
    int changed = 0;
    for (int y = 24; y < 84; ++y)
        for (int x = 1192; x < 1576; ++x) {
            const Color before = GetImageColor(prompt, x, y), after = GetImageColor(explosion, x, y);
            if (before.r != after.r || before.g != after.g || before.b != after.b) ++changed;
        }
    UnloadImage(prompt);
    UnloadImage(explosion);
    test::Check(changed > 500 && !level.Objects().IsActive("microwave") && level.IsDying(),
                "Using the microwave did not kill the player and clear its rendered interaction prompt");

    level.Update(2.01f, {}, config);
    level.Objects().Deactivate("bait-kitchen-light");
    const auto table = level.Objects().Get("kitchen-table")->CollisionBounds();
    player.Reset({table.x + 8, table.y - 32});
    for (int frame = 0; frame < 46; ++frame) level.Update(1.0f / 60, {}, config);
    UnloadImage(capture("kitchen_table_warning"));
    const auto fridge = level.Objects().Get("fridge")->CollisionBounds();
    player.Reset({fridge.x, fridge.y - 32});
    level.Update(1.0f / 60, {}, config);
    test::Check(level.Objects().Get("kitchen-table")->State() == "idle", "The table kept shaking after the player stepped off");
    UnloadImage(capture("kitchen_table_unloaded"));
    player.Reset({table.x + 8, table.y - 32});
    for (int frame = 0; frame < 45; ++frame) level.Update(1.0f / 60, {}, config);
    test::Check(!level.Objects().IsActive("kitchen-table"), "Furniture render fixture did not collapse");
    UnloadImage(capture("kitchen_table_falling"));

    level.ResumeAt(TutorialCheckpoint::Kitchen);
    player.Reset({table.x + 8, table.y - 32});
    level.Update(0, {}, config);
    const auto seat = level.Objects().Get("chair-front")->CollisionBounds();
    while (level.ElapsedSeconds() < 0.82f && !level.IsDying())
        level.Update(1.0f / 60, {.move = player.Bounds().x < seat.x ? 1.0f : 0.0f}, config);
    test::Check(!level.IsDying() && player.Grounded() && level.Objects().IsActive("chair-front"),
                "The remaining chair did not provide a safe place to dodge the light");
    UnloadImage(capture("kitchen_chair_light_dodge"));

    level.ResumeAt(TutorialCheckpoint::Bathroom);
    player.Reset({503, 137});
    level.Update(0.1f, {.move = 1}, config);
    level.Update(0.25f, {}, config);
    UnloadImage(capture("bathroom_shower_trip"));
    level.Update(2.01f, {}, config);
    UnloadImage(capture("bathroom_crouch_jump_hint"));
}
}
