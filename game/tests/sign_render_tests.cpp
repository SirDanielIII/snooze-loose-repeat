#include "test_support.h"
#include "ui/text/text.h"

#include <algorithm>
#include <iostream>
#include <utility>

namespace rage {
    void TestSignRendering(Resources &resources, const std::filesystem::path &captures) {
        using namespace test;
        TestRenderTarget target;
        resources.BeginFrame();
        resources.SetViewport({0, 0, canvasWidth, canvasHeight});
        for (const Rectangle bounds : {Rectangle{80, 80, 82, 44}, Rectangle{80, 80, 100, 44},
                                       Rectangle{80, 80, 112, 22}, Rectangle{80, 80, 160, 17}}) {
            BeginTextureMode(target.target);
            ClearBackground(BLACK);
            DrawSignText(resources, "HOLD S: DUCK", bounds, 13, WHITE);
            EndTextureMode();
            auto image = LoadImageFromTexture(target.target.texture);
            ImageFlipVertical(&image);
            int left = image.width, top = image.height, right = -1, bottom = -1;
            for (int y = 0; y < image.height; ++y) {
                for (int x = 0; x < image.width; ++x) {
                    if (GetImageColor(image, x, y).r < 32) continue;
                    left = std::min(left, x);
                    right = std::max(right, x);
                    top = std::min(top, y);
                    bottom = std::max(bottom, y);
                }
            }
            UnloadImage(image);
            Check(right >= left && bottom >= top, "Sign lettering did not render");
            Check(std::abs((left + right + 1) / 2.0f - (bounds.x + bounds.width / 2)) <= 1 &&
                  std::abs((top + bottom + 1) / 2.0f - (bounds.y + bounds.height / 2)) <= 1,
                  "Sign lettering was not centered by its visible pixels");
            Check(left >= bounds.x && right < bounds.x + bounds.width && top >= bounds.y && bottom < bounds.y + bounds.height,
                  "Small sign lettering escaped its face");
        }

        if (!captures.empty()) {
            std::filesystem::create_directories(captures);
            GameConfig config;
            for (const auto &scene : {std::pair{LevelId::Level1, Vector2{535, 1367}},
                                      std::pair{LevelId::Level1, Vector2{4801, 657}},
                                      std::pair{LevelId::Level3, Vector2{3535, 482}},
                                      std::pair{LevelId::Level3, Vector2{4130, 367}}}) {
                auto level = CreateLevel(scene.first, config);
                auto &camera = const_cast<Camera2D &>(level->Camera());
                camera.target = scene.second;
                camera.zoom = 4;
                BeginTextureMode(target.target);
                ClearBackground(BLACK);
                level->DrawScene(resources, config);
                EndTextureMode();
                auto image = LoadImageFromTexture(target.target.texture);
                ImageFlipVertical(&image);
                const auto name = "sign_" + std::to_string(static_cast<int>(scene.first)) + "_" + std::to_string(static_cast<int>(scene.second.x)) + ".png";
                Check(ExportImage(image, (captures / name).string().c_str()), "Sign capture failed");
                UnloadImage(image);
            }
        }
        std::cout << "PASS: small sign text fits and centers its visible glyphs on both axes\n";
    }
}
