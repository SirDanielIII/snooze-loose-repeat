#include "engine/assets/animator.h"
#include "engine/assets/game_data.h"
#include "engine/assets/render_queue.h"
#include "engine/resources/resources.h"
#include "test_support.h"

#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace rage
{
namespace
{
using test::Check;
using test::TestDirectory;

const AnimationData& RequireAnimation(const GameData& data, const char* id)
{
    if (const auto* animation = data.Find(id)) return *animation;
    throw std::runtime_error(std::string("Missing animation: ") + id);
}

bool HasProblem(const GameData& data, const std::string& fragment)
{
    for (const auto& problem : data.Problems())
        if (problem.find(fragment) != std::string::npos) return true;
    return false;
}

const char* sampleCsv =
    "\xEF\xBB\xBF" "Animation ID,Asset ID,File Name,Frame Width (px),Frame Height (px),Frames,Frames per Row,bottom-centre,Loops,Pivot,Faces,Layer,Notes\r\n"
    "player_idle,player_character,player_idle.png,48,80,4,,8,Yes,bottom-centre,right,Middle,\"Breathing, slowly\"\r\n"
    "player_walk,player_character,player_walk.png,48,80,6,,12,Yes,Bottom-Centre,Right,middle,\r\n"
    "player_jump,player_character,player_jump.png,48,80,3,,10,No,bottom-centre,right,Middle,\"Two\nlines\"\r\n"
    "door_exit,door_exit,door_exit.png,16,32,1,,,,bottom-centre,,Background,\r\n"
    "tiles_street,tiles_street,tiles_street.png,16,16,8,4,,,top-left,,Background,\r\n"
    "coin_spin,coin,,12,12,6,,10,Yes,centre,,Foreground,no art yet\r\n"
    "trigger_exit,trigger,none,64,64,1,,,,top-left,,Middle,\r\n"
    ",,,,,,,,,,,,\r\n";

void TestImport()
{
    GameData data;
    data.Parse(sampleCsv, "sample");
    Check(data.Size() == 7, "Game Data did not import every valid row");
    Check(data.Problems().size() == 1 && HasProblem(data, "column H"), "Renamed FPS column was not read by position");

    const auto* walk = data.Find("player_walk");
    Check(walk && walk->assetId == "player_character" && walk->fileName == "player_walk.png", "Animation lookup failed");
    Check(walk->frameWidth == 48 && walk->frameHeight == 80 && walk->frames == 6 && walk->fps == 12, "Animation numbers were not parsed");
    Check(walk->loops && walk->pivot == Pivot::BottomCentre && walk->faces == Facing::Right && walk->layer == Layer::Middle,
          "Animation options were not parsed");
    Check(data.Find("player_character", "walk") == walk, "Asset ID + state lookup failed");
    Check(data.Find("player_character", "run") == nullptr && data.Find("nobody", "walk") == nullptr, "Unknown state should be absent");
    Check(RequireAnimation(data, "player_idle").notes == "Breathing, slowly", "Quoted CSV cell with a comma failed");
    const auto& jump = RequireAnimation(data, "player_jump");
    Check(jump.notes == "Two\nlines" && !jump.loops, "Quoted newline or Loops=No failed");
    const auto player = data.ForAsset("player_character");
    Check(player.size() == 3 && player[0]->animationId == "player_idle" && player[2]->animationId == "player_jump",
          "Animations were not grouped by Asset ID in sheet order");

    const auto* door = data.Find("door_exit", "");
    Check(door && door->frames == 1 && door->fps == 0 && !door->loops && !door->IsAnimated(), "Static asset defaults failed");
    Check(door->layer == Layer::Background && door->faces == Facing::None, "Static asset options failed");

    const auto& coin = RequireAnimation(data, "coin_spin");
    Check(coin.fileName.empty() && !coin.invisible && coin.pivot == Pivot::Centre && coin.layer == Layer::Foreground,
          "Placeholder row without a file failed");
    Check(RequireAnimation(data, "trigger_exit").invisible, "File Name 'none' should mark an invisible object");
}

void TestValidation()
{
    GameData data;
    const bool clean = data.Parse(
        "Animation ID,Asset ID,File Name,Frame Width (px),Frame Height (px),Frames,Frames per Row,FPS,Loops,Pivot,Faces,Layer,Notes\n"
        "good_one,good,good.png,10,10,1,,,,top-left,,UI,\n"
        "fast_thing,thing,a.png,10,10,4,,fast,Yes,centre,,Middle,\n"
        "zero_frames,thing,b.png,10,10,0,,5,maybe,diagonal,up,Sky,\n"
        "bad_size,thing,c.png,abc,10,1,,,,top-left,,Middle,\n"
        "good_one,good,dup.png,10,10,1,,,,top-left,,UI,\n"
        ",thing,d.png,10,10,1,,,,top-left,,Middle,\n"
        "Bad-Name,thing,e.png,10,10,1,,,,top-left,,Middle,\n",
        "invalid");
    Check(!clean, "Invalid rows were not reported");
    Check(data.Size() == 4, "Valid rows were not kept beside invalid ones");
    const auto& good = RequireAnimation(data, "good_one");
    Check(good.fileName == "good.png" && good.layer == Layer::Ui, "Duplicate replaced the first row");
    Check(!data.Find("bad_size"), "Row with an invalid frame size was imported");
    const auto& fast = RequireAnimation(data, "fast_thing");
    Check(fast.fps == 0 && !fast.IsAnimated() && FrameAt(fast, 3) == 0, "Invalid FPS should show the first frame");
    const auto& zero = RequireAnimation(data, "zero_frames");
    Check(zero.frames == 1 && zero.pivot == Pivot::BottomCentre && zero.faces == Facing::None && zero.layer == Layer::Middle,
          "Invalid values did not fall back to defaults");
    Check(data.Find("Bad-Name") && HasProblem(data, "lowercase"), "Naming convention warning missing");
    for (const char* fragment : {"FPS", "Frames", "Loops", "Pivot", "Faces", "Layer", "duplicate", "Animation ID is blank", "Frame Width"})
        Check(HasProblem(data, fragment), "An invalid value was not reported");

    GameData missingColumn;
    Check(!missingColumn.Parse("Animation ID,Asset ID,Frames\nx,y,1\n") && missingColumn.Size() == 0,
          "Missing required columns should import nothing");
    GameData missingFile;
    Check(!missingFile.LoadFile("definitely/not/here/game_data.csv") && missingFile.Size() == 0 &&
          !missingFile.Problems().empty(), "Missing CSV should be reported, not thrown");
    GameData empty;
    Check(!empty.Parse("") && empty.Size() == 0, "Empty CSV should be reported");
}

void TestFramesAndPlayback()
{
    GameData data;
    data.Parse(sampleCsv, "sample");
    const auto& walk = RequireAnimation(data, "player_walk");
    const auto source = FrameSource(walk, 4);
    Check(source.x == 192 && source.y == 0 && source.width == 48 && source.height == 80, "Strip frame rectangle failed");
    const auto& tiles = RequireAnimation(data, "tiles_street");
    Check(tiles.Columns() == 4 && tiles.Rows() == 2, "Grid size failed");
    const auto tile = FrameSource(tiles, 5);
    Check(tile.x == 16 && tile.y == 16, "Grid frame rectangle failed");
    Check(FrameSource(tiles, 99).x == 48 && FrameSource(tiles, 99).y == 16, "Out-of-range frame was not clamped");

    Check(FrameAt(walk, 0) == 0 && FrameAt(walk, 0.25) == 3 && FrameAt(walk, 0.5) == 0 && FrameAt(walk, 0.55) == 0,
          "Looping playback timing failed");
    const auto& jump = RequireAnimation(data, "player_jump");
    Check(FrameAt(jump, 0.15) == 1 && !IsFinished(jump, 0.15), "One-shot playback timing failed");
    Check(FrameAt(jump, 10) == 2 && IsFinished(jump, 10), "One-shot animation did not hold its last frame");
    Check(FrameAt(RequireAnimation(data, "door_exit"), 5) == 0 && FrameAt(walk, -1) == 0 && FrameAt(walk, NAN) == 0, "Static/invalid time failed");

    Animator animator;
    animator.SetState("walk");
    animator.Update(0.2f);
    animator.SetState("walk");
    Check(std::abs(animator.Seconds() - 0.2) < 1e-6, "Re-selecting the current state restarted it");
    animator.Update(-1);
    animator.Update(NAN);
    Check(std::abs(animator.Seconds() - 0.2) < 1e-6, "Invalid frame time advanced the animation");
    animator.SetState("jump");
    Check(animator.Seconds() == 0 && animator.State() == "jump", "Changing state did not restart playback");

    float x = 0;
    float y = 0;
    PivotOffset(Pivot::BottomCentre, 48, 80, x, y);
    Check(x == 24 && y == 80, "Bottom-centre pivot failed");
    PivotOffset(Pivot::TopLeft, 48, 80, x, y);
    Check(x == 0 && y == 0, "Top-left pivot failed");
    PivotOffset(Pivot::Centre, 48, 80, x, y);
    Check(x == 24 && y == 40, "Centre pivot failed");
    AnimationData sprite;
    sprite.frameWidth = 16;
    sprite.frameHeight = 32;
    sprite.pivot = Pivot::BottomCentre;
    const Rectangle drawn = AssetManager::Bounds(sprite, {100, 650});
    Check(drawn.width == 16 * pixelScale && drawn.height == 32 * pixelScale, "Pixel scale was not applied");
    Check(drawn.x + drawn.width / 2 == 100 && drawn.y + drawn.height == 650, "Scaled sprite moved off its pivot");
    Check(FitScale(16, 32, 30, 44, 2) == 1, "Best fit should round down to whole screen pixels");
    Check(FitScale(16, 32, 64, 128, 2) == 4, "Best fit should fill an exact multiple");
    Check(FitScale(16, 32, 4, 4, 2) == 0.5f, "Best fit must keep at least one screen pixel per art pixel");
    Check(FitScale(32, 16, 30, 44, 2) == 0.5f, "Best fit must use the tighter side (wide art in a tall box)");

    // Physical viewport mapping must preserve the logical coordinates and offsets.
    const Rectangle destination = CanvasDestination(2560, 1600);
    const Vector2 mapped = Vector2Transform({800, 450}, ViewportMatrix(destination));
    Check(test::Near(mapped.x, 1280) && test::Near(mapped.y, 800), "Native viewport mapping failed");
    const Camera2D camera{{800, 330}, {100, 200}, 0, 2};
    const Vector2 focus = Vector2Transform(camera.target, CameraModelview(camera, ViewportMatrix(destination)));
    const Vector2 expected = Vector2Transform(camera.offset, ViewportMatrix(destination));
    Check(test::Near(focus.x, expected.x) && test::Near(focus.y, expected.y), "Native camera composition failed");
    for (const float scale : {1.0f, 1.25f, 1.75f, 2.4f}) {
        const Matrix modelview = CameraModelview({{800, 357}, {2345.123f, 1412.321f}, 0, 2},
            ViewportMatrix({0, 0, canvasWidth * scale, canvasHeight * scale}));
        const Vector2 point{2360.25f, 1450.75f};
        const auto actual = Vector2Transform(SnapToScreenPixels(point, modelview), modelview);
        const auto ideal = Vector2Transform(point, modelview);
        Check(test::Near(actual.x, std::round(actual.x), 0.002f) && test::Near(actual.y, std::round(actual.y), 0.002f)
              && std::abs(actual.x - ideal.x) <= 0.502f && std::abs(actual.y - ideal.y) <= 0.502f,
              "Sprite alignment snapped to canvas pixels instead of physical display pixels");
    }
    Check(ShouldFlip(Facing::Right, Facing::Left) && !ShouldFlip(Facing::Right, Facing::Right) &&
          !ShouldFlip(Facing::None, Facing::Left), "Facing flip rule failed");

    std::vector<int> order;
    RenderQueue queue;
    queue.Submit(Layer::Ui, [&] { order.push_back(4); });
    queue.Submit(Layer::Foreground, [&] { order.push_back(3); });
    queue.Submit(Layer::Middle, [&] { order.push_back(2); });
    queue.Submit(Layer::Background, [&] { order.push_back(1); });
    queue.Submit(Layer::Middle, [&] { order.push_back(22); });
    queue.Flush();
    Check(order == std::vector<int>{1, 2, 22, 3, 4} && queue.Size() == 0, "Layer order failed");
    order.clear();
    queue.Submit(Layer::Foreground, [&] { order.push_back(3); });
    queue.Submit(Layer::Background, [&] { order.push_back(1); });
    queue.Flush();
    Check(order == std::vector<int>{1, 3} && queue.Size() == 0, "Reused queue replayed an old job or changed layer order");
}

}

void TestGameData()
{
    TestImport();
    TestValidation();
    TestFramesAndPlayback();
    std::cout << "PASS: Game Data import/validation, lookups, frame math, playback, pivots, flipping and layers\n";
}

void TestAssetLoading()
{
    TestDirectory fixture;
    std::filesystem::create_directories((fixture.path / gameDataPath).parent_path());
    std::filesystem::create_directories(fixture.path / staticArtFolder);
    std::filesystem::create_directories(fixture.path / animatedArtFolder);
    {
        std::ofstream csv(fixture.path / gameDataPath, std::ios::binary);
        csv << "Animation ID,Asset ID,File Name,Frame Width (px),Frame Height (px),Frames,Frames per Row,FPS,Loops,Pivot,Faces,Layer,Notes\r\n"
               "hero_walk,hero,hero.png,8,8,4,2,10,Yes,bottom-centre,right,Middle,\r\n"
               "hero_idle,hero,hero.png,8,8,1,,,,bottom-centre,right,Middle,shares the walk sheet\r\n"
               "sign,sign,sign.png,8,8,1,,,,top-left,,Background,\r\n"
               "ghost_float,ghost,ghost.png,8,8,2,,4,Yes,centre,,Foreground,art not made yet\r\n"
               "trigger_zone,trigger,none,8,8,1,,,,top-left,,Middle,\r\n";
    }
    Image hero = GenImageColor(16, 16, WHITE);
    Image sign = GenImageColor(8, 8, WHITE);
    const bool exported = ExportImage(hero, (fixture.path / animatedArtFolder / "hero.png").string().c_str()) &&
                          ExportImage(sign, (fixture.path / staticArtFolder / "sign.png").string().c_str());
    UnloadImage(hero);
    UnloadImage(sign);
    Check(exported, "Could not create Game Data PNG fixtures");

    Resources deferred(fixture.path, true);
    Check(!deferred.Ready() && deferred.Assets().Data().Size() == 5 &&
          deferred.Assets().RowsLoaded() == 1, "Deferred startup eagerly loaded all resources");
    for (int i = 0; i < 100 && !deferred.Ready(); ++i) deferred.LoadNext();
    Check(deferred.Ready() && deferred.Assets().TextureCount() == 2,
          "Deferred startup did not load the same textures as eager startup");

    Resources resources(fixture.path);
    const auto& assets = resources.Assets();
    Check(assets.Data().Size() == 5 && assets.Data().Problems().empty(), "Fixture Game Data did not load cleanly");
    Check(assets.TextureCount() == 2, "A shared PNG was loaded more than once");
    const auto* walk = assets.Find("hero", "walk");
    const auto* idle = assets.Find("hero_idle");
    const auto* signData = assets.Find("sign");
    const auto* ghost = assets.Find("ghost_float");
    const auto* trigger = assets.Find("trigger_zone");
    Check(walk && idle && signData && ghost && trigger, "Fixture animations are missing");
    Check(assets.HasTexture(*walk) && assets.HasTexture(*idle) && assets.HasTexture(*signData) && !assets.HasTexture(*ghost),
          "Texture availability is wrong");

    std::cout << "PASS: incremental texture loading, shared PNGs and missing assets\n";
}
}
