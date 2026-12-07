#include "test_support.h"
#include "test_suites.h"
#include "ui/dialogue/dialogue.h"
#include "ui/menus/menus.h"
#include "ui/theme.h"
#include "engine/graphics/placeholder_art.h"
#include <fstream>
#include <iostream>

namespace rage {
namespace {
using test::Check;
using test::ClickAction;
using test::Near;
using test::TestDirectory;
void TestNativeFonts(Resources& resources)
{
    for (const auto role : {FontRole::Regular, FontRole::Heading, FontRole::Typewriter})
        if (!resources.HasCustomFont(role)) return; // Missing optional assets are tested separately.
    constexpr std::string_view sample = "PIXEL FONT 123\nDialogue should wrap consistently.";
    constexpr std::string_view paragraph = "A long dialogue sentence should keep exactly the same words on every line at every window size.";
    const auto baseline = resources.MeasureText(sample, 32, 1, FontRole::Regular);
    const auto referenceLines = WrapText(paragraph, 450, [&](std::string_view line) {
        return resources.MeasureText(line, 26, 1, FontRole::Typewriter).x;
    });
    for (const int width : {640, 960, 1280, 1600, 1920, 2560, 3840}) {
        const int height = width * 9 / 16;
        const float scale = static_cast<float>(width) / canvasWidth;
        RenderTexture2D target = LoadRenderTexture(width, height);
        Check(target.id != 0, "Could not create native font test target");
        resources.BeginFrame();
        resources.SetViewport({0, 0, static_cast<float>(width), static_cast<float>(height)});
        const auto measured = resources.MeasureText(sample, 32, 1, FontRole::Regular);
        Check(Near(measured.x, baseline.x, 0.001f) && Near(measured.y, baseline.y, 0.001f),
              "Logical text measurement depends on framebuffer size");
        const auto lines = WrapText(paragraph, 450, [&](std::string_view line) {
            return resources.MeasureText(line, 26, 1, FontRole::Typewriter).x;
        });
        Check(lines.size() == referenceLines.size(), "Dialogue line count changed on resize");
        for (std::size_t i = 0; i < lines.size(); ++i)
            Check(lines[i].begin == referenceLines[i].begin && lines[i].end == referenceLines[i].end,
                  "Dialogue wrapping changed on resize");
        BeginTextureMode(target);
        ClearBackground(BLACK);
        {
            const ScopedModelview viewport(ViewportMatrix({0, 0, static_cast<float>(width), static_cast<float>(height)}));
            for (const auto role : {FontRole::Regular, FontRole::Heading, FontRole::Typewriter}) {
                const auto y = 50.0f + 80.0f * static_cast<int>(role);
                const auto dimensions = resources.MeasureText("PIXEL FONT 123", 32, 1, role);
                Check(dimensions.x > 0 && dimensions.y > 0, "Native font measurement failed");
                resources.DrawText("PIXEL FONT 123", {50.3f, y + 0.6f}, 32, 1, WHITE, role);
            }
            const auto builds = resources.FontBuildCount();
            resources.DrawText("CACHE REUSE", {50, 330}, 32, 1, WHITE, FontRole::Regular);
            Check(resources.FontBuildCount() == builds, "Repeated draw rebuilt a cached font atlas");
            // Clipping must also use physical coordinates after the UI transform.
            resources.BeginClip({50, 430, 80, 28});
            DrawRectangle(0, 400, 300, 100, RED);
            EndScissorMode();
            // A world label under a camera zoom must use a separate native-size atlas.
            Camera2D camera{}; camera.zoom = 2; camera.offset = {0, 520};
            {
                const ScopedModelview world(CameraModelview(camera, rlGetMatrixModelview()));
                resources.DrawText("WORLD", {25, 10}, 32, 1, WHITE);
                const auto count = resources.FontBuildCount();
                resources.DrawText("WORLD", {25, 50}, 32, 1, WHITE);
                Check(resources.FontBuildCount() == count, "World label rebuilt the atlas");
            }
        }
        EndTextureMode();
        Image image = LoadImageFromTexture(target.texture);
        ImageFlipVertical(&image);
        for (int role = 0; role < 3; ++role) {
            int solid = 0;
            for (int y = static_cast<int>((40 + role * 80) * scale);
                 y < static_cast<int>((105 + role * 80) * scale); ++y)
                for (int x = 0; x < static_cast<int>(900 * scale); ++x) {
                    const Color color = GetImageColor(image, x, y);
                    Check(color.r == 0 || color.r == 255, "Native bitmap glyph has filtered edge pixels");
                    if (color.r == 255) ++solid;
                }
            Check(solid > 20, "Native font did not produce visible glyphs");
        }
        Check(ColorIsEqual(GetImageColor(image, static_cast<int>(75 * scale), static_cast<int>(445 * scale)), RED) &&
              ColorIsEqual(GetImageColor(image, static_cast<int>(40 * scale), static_cast<int>(445 * scale)), BLACK),
              "Native UI clip did not match the physical destination");
        int worldPixels = 0;
        for (int y = static_cast<int>(520 * scale); y < static_cast<int>(700 * scale); ++y)
            for (int x = 0; x < static_cast<int>(500 * scale); ++x) {
                const auto color = GetImageColor(image, x, y);
                Check(color.r == 0 || color.r == 255, "World glyph has filtered edges");
                if (color.r == 255) ++worldPixels;
            }
        Check(worldPixels > 20, "World font did not render");
        UnloadImage(image);
        UnloadRenderTexture(target);
        resources.BeginFrame();
    }
    std::cout << "PASS: all three bitmap font roles, native pixel edges and atlas reuse at multiple resolutions\n";
}

void TestMenuRendering(Resources& resources)
{
    if (resources.HasCustomFont(FontRole::Typewriter)) {
        constexpr std::array<Rectangle, 4> boxes{{{100,100,30,34}, {180,100,67,34}, {300,100,58,34}, {420,100,49,34}}};
        constexpr std::array<std::string_view, 4> labels{{"A", "ENTER", "DOWN", "F11"}};
        for (const int width : {640, 960, 1366, 1600, 1920, 2560, 3840}) {
            const int height = width * 9 / 16;
            const Rectangle dest = CanvasDestination(width, height);
            const float scale = dest.width / canvasWidth;
            const test::TestRenderTarget target(width, height);
            resources.BeginFrame();
            resources.SetViewport(dest);
            BeginTextureMode(target.target);
            ClearBackground(BLACK);
            {
                const ScopedModelview viewport(ViewportMatrix(dest));
                for (std::size_t k = 0; k < boxes.size(); ++k)
                    resources.DrawCenteredText(labels[k], boxes[k], 20, 1, WHITE, FontRole::Typewriter);
            }
            EndTextureMode();
            Image image = LoadImageFromTexture(target.target.texture);
            ImageFlipVertical(&image);
            for (const auto box : boxes) {
                const float cx = dest.x + (box.x + box.width / 2) * scale;
                const float cy = dest.y + (box.y + box.height / 2) * scale;
                int left = width, right = -1, top = height, bottom = -1;
                for (int y = static_cast<int>(dest.y + (box.y-5)*scale); y < dest.y + (box.y+box.height+5)*scale; ++y)
                    for (int x = static_cast<int>(dest.x + (box.x-5)*scale); x < dest.x + (box.x+box.width+5)*scale; ++x) {
                        const auto pixel = GetImageColor(image, x, y);
                        Check(pixel.r == 0 || pixel.r == 255, "Centered key glyph has filtered edges");
                        if (pixel.r != 255) continue;
                        left = std::min(left,x); right = std::max(right,x);
                        top = std::min(top,y); bottom = std::max(bottom,y);
                    }
                Check(right >= left && bottom >= top, "Centered key glyph was not drawn");
                Check(std::abs((left+right+1)*0.5f-cx) <= 2 && std::abs((top+bottom+1)*0.5f-cy) <= 2,
                      "Visible key glyph is not centered in its logical bounds");
            }
            UnloadImage(image);
        }
    }
    TestDirectory fixture;
    const auto render = [&](Resources& res, std::string_view menu, bool mainUi = false) {
        const test::TestRenderTarget target;
        res.BeginFrame();
        res.SetViewport({0,0,canvasWidth,canvasHeight});
        BeginTextureMode(target.target);
        ClearBackground(RED);
        if (mainUi) {
            GameConfig config;
            config.showFps = false;
            Game game(config);
            game.DrawFrame(res, {0,0,canvasWidth,canvasHeight});
        } else art::MenuBackdrop(res, menu);
        EndTextureMode();
        Image image = LoadImageFromTexture(target.target.texture);
        ImageFlipVertical(&image);
        return image;
    };
    {
        Resources missing(fixture.path);
        for (const auto menu : {"menu_main", "menu_settings", "menu_level_select", "menu_pause"}) {
            Image image = render(missing,menu);
            for (const auto point : {Vector2{5,5}, Vector2{800,450}, Vector2{1350,160}, Vector2{1590,890}})
                Check(ColorIsEqual(GetImageColor(image,point.x,point.y),theme::background), "Default menu backdrop is not solid");
            UnloadImage(image);
        }
        Image main = render(missing,"menu_main",true);
        for (int y = 0; y < canvasHeight; y += 7) for (int x = 680; x < canvasWidth; x += 7)
            Check(ColorIsEqual(GetImageColor(main,x,y),theme::background), "Main menu right side is not clear for artwork");
        UnloadImage(main);
    }
    const auto csvPath = fixture.path / gameDataPath;
    std::filesystem::create_directories(csvPath.parent_path());
    {
        std::ofstream csv(csvPath);
        csv << "Animation ID,Asset ID,File Name,Frame Width (px),Frame Height (px),Frames,Frames per Row,FPS,Loops,Pivot,Faces,Layer,Notes\n";
        csv << "menu_main_idle,menu_main,test_menu/custom_main.png,3840,2160,1,,,,centre,,UI,\n";
    }
    const auto path = fixture.path / "art/test_menu/custom_main.png";
    std::filesystem::create_directories(path.parent_path());
    const Color marker{25,112,173,255};
    Image art = GenImageColor(3840,2160,marker);
    const bool exported = ExportImage(art,path.string().c_str());
    UnloadImage(art);
    Check(exported,"Could not export main-menu background fixture");
    {
        Resources withArt(fixture.path);
        Image main = render(withArt,"menu_main",true);
        Check(ColorIsEqual(GetImageColor(main,1200,450),marker) && ColorIsEqual(GetImageColor(main,20,20),marker),
              "Optional main-menu artwork does not cover the canvas");
        Check(!ColorIsEqual(GetImageColor(main,100,450),marker), "Main-menu buttons are behind the artwork");
        UnloadImage(main);
    }
    const auto renderMenu = [](Resources &res, bool paused, int selected, const GameConfig &config = GameConfig{}) {
        const test::TestRenderTarget target;
        res.BeginFrame();
        res.SetViewport({0, 0, canvasWidth, canvasHeight});
        BeginTextureMode(target.target);
        ClearBackground(RED);
        if (paused) {
            auto level = MakeLevel0();
            level->Reset(config);
            DrawPauseMenu(res, *level, config);
        } else DrawLevelSelect(res, selected, config);
        EndTextureMode();
        Image result = LoadImageFromTexture(target.target.texture);
        ImageFlipVertical(&result);
        return result;
    };
    {
        Resources missing(fixture.path);
        Image pause = renderMenu(missing, true, 0);
        Check(ColorIsEqual(GetImageColor(pause, 1300, 352), theme::mint) &&
              ColorIsEqual(GetImageColor(pause, 100, 855), theme::background),
              "Pause menu must show the student card without a footer");
        GameConfig replay;
        replay.highestPlayedLevel = 1;
        replay.highestUnlockedLevel = 1;
        Image infinite = renderMenu(missing, true, 0, replay);
        // The infinity symbol starts at (1100,444) on a six-pixel grid.
        constexpr const char *infinity[] = {"01110001110", "10001010001", "10000100001", "10001010001", "01110001110"};
        bool differs = false;
        for (int y = 0; y < 5; ++y) for (int x = 0; x < 11; ++x) {
            const auto pixel = GetImageColor(infinite, 1102 + x * 6, 446 + y * 6);
            Check(ColorIsEqual(pixel, infinity[y][x] == '1' ? theme::background : theme::paper),
                  "Pause student card did not render infinity for an earlier level");
            differs |= !ColorIsEqual(pixel, GetImageColor(pause, 1102 + x * 6, 446 + y * 6));
        }
        Check(differs, "Pause card ignored finite versus infinite lives");
        UnloadImage(infinite);
        UnloadImage(pause);
        Image select = renderMenu(missing, false, 0);
        Check(ColorIsEqual(GetImageColor(select, 1100, 550), theme::background) &&
              ColorIsEqual(GetImageColor(select, 850, 550), theme::panel) &&
              ColorIsEqual(GetImageColor(select, 100, 855), theme::background),
              "Level select preview placeholder or footer is incorrect");
        UnloadImage(select);
    }
    const auto exportSlot = [&](std::string_view id, int width, int height, Color color) {
        const std::string file = "test_menu/" + std::string(id) + ".png";
        std::ofstream csv(csvPath, std::ios::app);
        csv << id << "_idle," << id << ',' << file << ',' << width << ',' << height
            << ",1,,,,centre,,UI,\n";
        const auto slot = fixture.path / "art" / file;
        std::filesystem::create_directories(slot.parent_path());
        Image image = GenImageColor(width, height, color);
        const bool ok = ExportImage(image, slot.string().c_str());
        UnloadImage(image);
        Check(ok, "Could not export optional menu-art fixture");
    };
    const std::array<std::string_view, 4> previewIds{"menu_preview_level_0", "menu_preview_level_1",
                                         "menu_preview_level_2", "menu_preview_level_3"};
    const std::array<Color, 4> previewColors{GREEN, BLUE, ORANGE, PURPLE};
    for (std::size_t i = 0; i < previewIds.size(); ++i)
        exportSlot(previewIds[i], 1920, 1080, previewColors[i]);
    exportSlot("menu_pause_sprite", 1920, 1440, marker);
    {
        Resources withArt(fixture.path);
        for (int i = 0; i < static_cast<int>(previewIds.size()); ++i) {
            Image select = renderMenu(withArt, false, i);
            Check(ColorIsEqual(GetImageColor(select, 1100, 550), previewColors[i]),
                  "Selected level did not display its corresponding preview");
            Check(ColorIsEqual(GetImageColor(select, 870, 405), previewColors[i]) &&
                  ColorIsEqual(GetImageColor(select, 1440, 720), previewColors[i]) &&
                  ColorIsEqual(GetImageColor(select, 850, 550), theme::panel),
                  "High-resolution CSV preview did not fit its slot");
            UnloadImage(select);
        }
        Image back = renderMenu(withArt, false, static_cast<int>(previewIds.size()));
        Check(ColorIsEqual(GetImageColor(back, 1100, 550), theme::panel), "Back displayed an unrelated level preview");
        UnloadImage(back);
        Image pause = renderMenu(withArt, true, 0);
        Check(ColorIsEqual(GetImageColor(pause, 1300, 352), theme::mint) &&
              ColorIsEqual(GetImageColor(pause, 750, 450), theme::background),
              "Student card is missing or extends into the buttons");
        Check(ColorIsEqual(GetImageColor(pause, 825, 230), theme::background) &&
              ColorIsEqual(GetImageColor(pause, 1505, 450), theme::background),
              "Obsolete pause illustration still renders");
        UnloadImage(pause);
    }
    {
        GameConfig config;
        config.showFps = false;
        Game game(config);
        game.Update(0, ClickAction(game, ActionKind::StartLevel, 0));
        if (game.Screen() == ScreenId::ModeSelect)
            game.Update(0, ClickAction(game, ActionKind::ChooseMode, static_cast<int>(GameMode::Regular)));
        game.Update(0, {.pause = true});
        std::vector<Rectangle> pauseButtons;
        for (const auto &item : game.Navigation().Items())
            if (const auto *button = std::get_if<Button>(&item)) pauseButtons.push_back(button->bounds);
        for (const auto action : {ActionKind::RestartLevel, ActionKind::MainMenu}) {
            game.Update(0, ClickAction(game, action));
            const test::TestRenderTarget target;
            BeginTextureMode(target.target);
            ClearBackground(RED);
            game.DrawFrame(resources, {0, 0, canvasWidth, canvasHeight});
            EndTextureMode();
            Image image = LoadImageFromTexture(target.target.texture);
            ImageFlipVertical(&image);
            for (const auto bounds : pauseButtons) {
                const int y = static_cast<int>(bounds.y + bounds.height / 2);
                Check(!ColorIsEqual(GetImageColor(image, 100, y), GetImageColor(image, 40, y)),
                      "Pause buttons disappeared underneath the confirmation");
            }
            UnloadImage(image);
            game.Update(0, {.back = true});
        }
    }
    std::cout << "PASS: centered native key glyphs, menu art and pause buttons behind confirmations\n";
}

void TestNativeScale(Resources& resources, const Game& game, GameConfig& config)
{
    const bool showFps = config.showFps;
    config.showFps = false;
    auto render = [&](int width, int height) {
        const test::TestRenderTarget target(width, height);
        BeginTextureMode(target.target);
        ClearBackground(BLACK);
        game.DrawFrame(resources, CanvasDestination(width, height));
        EndTextureMode();
        Image result = LoadImageFromTexture(target.target.texture);
        ImageFlipVertical(&result);
        return result;
    };
    const Image reference = render(canvasWidth, canvasHeight);
    const auto same = [](Color a, Color b) {
        return std::abs(a.r - b.r) <= 2 && std::abs(a.g - b.g) <= 2 && std::abs(a.b - b.b) <= 2;
    };
    for (const auto size : {Vector2{640,360}, Vector2{960,600}, Vector2{1280,720}, Vector2{1366,768},
                             Vector2{1920,1080}, Vector2{1920,1200}, Vector2{2560,1080}, Vector2{2560,1440},
                             Vector2{3840,2160}, Vector2{900,1600}}) {
        const int width = static_cast<int>(size.x), height = static_cast<int>(size.y);
        const Rectangle dest = CanvasDestination(width, height);
        const Image image = render(width, height);
        if (dest.y >= 1) Check(ColorIsEqual(GetImageColor(image, width/2, 0), BLACK) &&
            ColorIsEqual(GetImageColor(image, width/2, height-1), BLACK), "Native rendering broke vertical letterbox");
        if (dest.x >= 1) Check(ColorIsEqual(GetImageColor(image, 0, height/2), BLACK) &&
            ColorIsEqual(GetImageColor(image, width-1, height/2), BLACK), "Native rendering broke horizontal letterbox");
        int total = 0, matching = 0;
        for (int y = 8; y < canvasHeight-8; y += 13) for (int x = 8; x < canvasWidth-8; x += 13) {
            const Color expected = GetImageColor(reference, x, y);
            bool interior = true;
            for (int dy : {-3, 0, 3}) for (int dx : {-3, 0, 3})
                interior &= same(expected, GetImageColor(reference, x+dx, y+dy));
            if (!interior) continue;
            const int px = static_cast<int>(dest.x + (x+0.5f)*dest.width/canvasWidth);
            const int py = static_cast<int>(dest.y + (y+0.5f)*dest.height/canvasHeight);
            ++total;
            if (same(expected, GetImageColor(image, px, py))) ++matching;
        }
        if (!(total > 100 && matching >= total * 0.96f)) {
            std::cerr << "Scale " << width << "x" << height << ": " << matching << "/" << total << " interior samples match\n";
            Check(false, "Native frame geometry changed with framebuffer size");
        }
        UnloadImage(image);
    }
    UnloadImage(reference);
    config.showFps = showFps;
    std::cout << "PASS: native frame geometry and letterboxing across ten framebuffer sizes\n";
}
void TestNativePresentation(Resources& resources, const Game& game, Rectangle destination)
{
    // Compare the native framebuffer to a test-only logical reference render,
    // sampling solid regions independently of differences in glyph rasterization.
    Image screen = LoadImageFromScreen();
    const test::TestRenderTarget reference;
    BeginTextureMode(reference.target);
    ClearBackground(BLACK);
    game.DrawFrame(resources, {0, 0, canvasWidth, canvasHeight});
    EndTextureMode();
    Image canvas = LoadImageFromTexture(reference.target.texture);
    ImageFlipVertical(&canvas);
    const auto dpi = WindowPixelScale();
    Check(canvas.width == canvasWidth && canvas.height == canvasHeight,
          "Logical reference target dimensions changed");
    // Sample solid regions of the real menu, away from filtered text and shape edges.
    for (const auto point : {Vector2{20, 20}, Vector2{700, 700}, Vector2{730, 730}, Vector2{1500, 800}})
    {
        const Color expected = GetImageColor(canvas, static_cast<int>(point.x), static_cast<int>(point.y));
        const Color actual = GetImageColor(screen,
            static_cast<int>((destination.x + point.x * destination.width / canvasWidth) * dpi.x),
            static_cast<int>((destination.y + point.y * destination.height / canvasHeight) * dpi.y));
        Check(std::abs(expected.r - actual.r) <= 2 && std::abs(expected.g - actual.g) <= 2 &&
              std::abs(expected.b - actual.b) <= 2, "Native frame is misplaced or discolored");
    }
    if (destination.x * dpi.x >= 1)
        Check(ColorIsEqual(GetImageColor(screen, 0, screen.height / 2), BLACK), "Side letterbox is not black");
    if (destination.y * dpi.y >= 1)
        Check(ColorIsEqual(GetImageColor(screen, screen.width / 2, 0), BLACK), "Top letterbox is not black");
    UnloadImage(canvas);
    UnloadImage(screen);
}
}
void TestPresentation(Resources &resources) {
    TestNativeFonts(resources);
    TestMenuRendering(resources);
    GameConfig config;
    Game game(config);
    TestNativeScale(resources, game, config);
}

void TestWindowPresentation(Resources &resources, const Game &game, Rectangle destination) {
    TestNativePresentation(resources, game, destination);
}
}
