#include "test_support.h"
#include "test_suites.h"
#include "ui/dialogue/dialogue.h"
#include "ui/menus/menus.h"
#include "ui/theme.h"
#include <iostream>

namespace rage {
namespace {
using test::Check;
using test::ClickAction;
using test::Near;
using test::TestDirectory;
using test::ClickSlider;

void TestMenuAccents()
{
    const auto levels = LevelSelectItems();
    for (std::size_t i = 0; i < LevelCatalog().size(); ++i)
        Check(ColorIsEqual(std::get<Button>(levels[i]).highlight, LevelCatalog()[i].accent), "Level focus must match its preview accent");
    const auto main = MainMenuItems();
    Check(ColorIsEqual(std::get<Button>(main.front()).highlight, theme::menuPlay), "Start focus accent changed");
    Check(ColorIsEqual(std::get<Button>(main.back()).highlight, theme::danger), "Quit focus accent changed");
    const auto settings = SettingsMenuItems(GameConfig{});
    for (const auto &item : settings) {
        if (const auto *slider = std::get_if<SliderItem>(&item))
            Check(ColorIsEqual(slider->highlight, slider->action == ActionKind::SetTargetFps ? theme::menuDisplay : theme::menuAudio), "Slider accent must match its panel");
        else if (const auto *button = std::get_if<Button>(&item); button && button->style == ButtonStyle::Checkbox)
            Check(ColorIsEqual(button->highlight, button->fill), "Checkbox accent must match its panel");
    }
}

void TestSliders()
{
    const auto destination = CanvasDestination(960, 720);
    Check(Near(destination.y, 90) && Near(destination.width, 960) && Near(destination.height, 540), "Letterbox sizing failed");
    const auto mapped = CanvasCoordinates({480, 360}, destination);
    Check(Near(mapped.x, 800) && Near(mapped.y, 450), "Mouse-to-canvas mapping failed");
    // Verify aspect fit and inverse input mapping, including fractional and wide/tall outputs.
    for (const auto size : {Vector2{640, 360}, Vector2{1366, 768}, Vector2{1920, 1200}, Vector2{2560, 1080}, Vector2{900, 1600}, Vector2{3840, 2160}}) {
        const auto rect = CanvasDestination(size.x, size.y);
        Check(Near(rect.width / canvasWidth, rect.height / canvasHeight, 0.0001f), "Viewport is not uniform");
        const auto matrix = ViewportMatrix(rect);
        const Vector2 point{123.4f, 567.8f};
        const auto physical = Vector2Transform(point, matrix);
        const auto restored = CanvasCoordinates(physical, rect);
        Check(Near(restored.x, point.x) && Near(restored.y, point.y), "Viewport/input transform mismatch");
        Camera2D camera{}; camera.zoom = 2; camera.target = {100, 200}; camera.offset = {800, 330};
        const auto composed = Vector2Transform(point, CameraModelview(camera, matrix));
        const auto expected = Vector2Transform(GetWorldToScreen2D(point, camera), matrix);
        Check(Near(composed.x, expected.x) && Near(composed.y, expected.y), "Camera changed with framebuffer scale");
    }
    Slider slider({100, 100, 400, 60}, 0, 1, 0.01f, 0.5f);
    InputFrame click;
    click.click = true;
    click.mouseDown = true;
    click.mouse = {slider.PositionFromValue(0.25f), 130};
    Check(slider.Update(click, true) && Near(slider.Value(), 0.25f) && slider.IsDragging(), "Slider track click failed");
    InputFrame drag;
    drag.mouseDown = true;
    drag.mouse = {900, 300};
    Check(slider.Update(drag, true) && Near(slider.Value(), 1), "Slider outside-track drag/clamp failed");
    slider.Update({}, true);
    Check(!slider.IsDragging(), "Slider release did not clear pointer capture");
    InputFrame keyboard;
    keyboard.decrease = true;
    Check(slider.Update(keyboard, true) && Near(slider.Value(), 0.99f, 0.001f), "Slider keyboard step failed");
    Check(!slider.Update(keyboard, false), "Unfocused slider responded to keyboard");
    keyboard = {};
    keyboard.minimum = true;
    slider.Update(keyboard, true);
    Check(slider.Value() == 0, "Slider minimum shortcut failed");
    keyboard = {};
    keyboard.maximum = true;
    slider.Update(keyboard, true);
    Check(slider.Value() == 1, "Slider maximum shortcut failed");
    Slider text({0, 0, 400, 60}, 0, 240, 5, 40);
    text.SetValue(37);
    Check(text.Value() == 37, "Slider changed a valid programmatic configuration value");
    Check(Near(text.ValueFromPosition(text.PositionFromValue(120)), 120), "Generic slider range mapping failed");
    GameConfig config;
    Game game(config);
    game.Update(0, ClickAction(game, ActionKind::OpenSettings));
    game.Update(0, ClickSlider(game, ActionKind::SetVolume, 0.3f));
    Check(Near(config.masterVolume, 0.3f, 0.001f), "Volume slider did not update config");
    drag.mouse = {1500, 585};
    game.Update(0, drag);
    Check(config.masterVolume > 0.9f, "Slider capture was lost when settings changed");
    game.Update(0, {});
    game.Update(0, ClickSlider(game, ActionKind::SetTargetFps, 0.5f));
    Check(config.targetFps == 195, "FPS slider did not apply its range");
    drag.mouse = {2000, 100};
    game.Update(0, drag);
    Check(config.targetFps == maxTargetFps, "FPS slider lost drag capture outside its bounds");
    game.Update(0, {});
    InputFrame minimum;
    minimum.minimum = true;
    game.Update(0, minimum);
    Check(config.targetFps == minTargetFps, "FPS slider keyboard minimum failed");
    InputFrame increase;
    increase.increase = true;
    game.Update(0, increase);
    Check(config.targetFps == minTargetFps + 1, "FPS slider keyboard step failed");
    game.Update(0, ClickAction(game, ActionKind::ToggleUnlimitedFps));
    Check(config.unlimitedFps && config.EffectiveTargetFps() == 0, "Unlimited did not remove the frame cap");
    game.Update(0, ClickSlider(game, ActionKind::SetTargetFps, 1));
    game.Update(0, {});
    Check(config.targetFps == maxTargetFps && config.EffectiveTargetFps() == 0, "Unlimited failed to retain a changed cap");
    game.Update(0, ClickAction(game, ActionKind::ToggleUnlimitedFps));
    Check(config.EffectiveTargetFps() == maxTargetFps, "Disabling Unlimited failed to restore the cap");
#if !defined(PLATFORM_WEB)
    Check(!config.fullscreen, "Fullscreen should default to off");
    game.TakeSettingsDirty();
    game.Update(0, ClickAction(game, ActionKind::ToggleFullscreen));
    Check(config.fullscreen && game.TakeSettingsDirty(), "Fullscreen checkbox failed");
    const auto selected = game.Navigation().Selected();
    InputFrame shortcut;
    shortcut.confirm = true; // A shortcut wins over menu confirmation.
    shortcut.completeDialogue = true;
    shortcut.toggleFullscreen = true;
    game.Update(0, shortcut);
    Check(!config.fullscreen && game.TakeSettingsDirty() && game.Screen() == ScreenId::Settings &&
          game.Navigation().Selected() == selected, "Fullscreen shortcut did not preserve the settings screen/focus");
    const auto &checkbox = std::get<Button>(game.Navigation().Items()[selected]);
    Check(checkbox.action.kind == ActionKind::ToggleFullscreen && !checkbox.checked, "Fullscreen checkbox became stale");
    Check(FullscreenShortcut(true, false, false) && FullscreenShortcut(false, true, true) &&
          FullscreenShortcut(true, true, true) && !FullscreenShortcut(false, true, false) &&
          !FullscreenShortcut(false, false, true), "Fullscreen shortcut detection failed");
#endif
    std::cout << "PASS: reusable sliders, track clicks, captured/clamped dragging, keyboard limits, settings and frame-rate choices\n";
}

void TestDialogue()
{
    Typewriter writer;
    Check(writer.IsComplete(), "Empty dialogue should be complete");
    writer.SetSpeed(8);
    writer.Replace("First\r\nSecond\n\nLast\n");
    writer.Update(0.5f);
    Check(writer.VisibleText() == "Firs", "Typewriter rate is incorrect");
    Typewriter partitioned;
    partitioned.SetSpeed(8);
    partitioned.Replace(writer.Text());
    for (int i = 0; i < 4; ++i) partitioned.Update(0.125f);
    Check(partitioned.VisibleText() == writer.VisibleText(), "Reveal depends on frame partition");
    writer.Complete();
    Check(writer.VisibleText() == "First\nSecond\n\nLast\n", "Multiline/CRLF reveal failed");
    writer.Reset();
    Check(writer.VisibleText().empty(), "Reset retained previous characters");
    writer.Update(0.125f);
    writer.Replace("New");
    Check(writer.VisibleText().empty(), "Replacement retained old state");
    writer.Update(-1);
    Check(writer.VisibleText().empty(), "Negative time advanced text");
    writer.SetSpeed(0);
    Check(writer.VisibleText() == "New", "Zero speed should reveal instantly");
    writer.Replace("");
    Check(writer.IsComplete(), "Empty replacement is not complete");
    writer.SetSpeed(8);
    writer.Replace("A\xC3\xA9" "B");
    writer.Update(0.25f);
    Check(writer.VisibleBytes() == 3, "UTF-8 character was split");
    Typewriter fading;
    fading.SetSpeed(0);
    fading.Replace("Goodbye");
    fading.SetEffects({.fadeSeconds = 1});
    fading.Update(1);
    Check(fading.Opacity() == 0, "Dialogue did not fade out");
    fading.Replace("Hello again");
    fading.SetEffects({});
    Check(fading.Opacity() == 0 && !fading.HoldComplete(), "Replacement popped in or released before fading in");
    fading.Update(0.175f);
    Check(test::Near(fading.Opacity(), 0.5f), "Replacement did not fade in gradually");
    fading.Update(0.18f);
    Check(fading.Opacity() == 1 && fading.HoldComplete(), "Replacement did not reach full opacity");
    fading.Replace("Another message");
    Check(fading.Opacity() == 1, "Ordinary replacement should not fade");
    const TextMeasure measure = [](std::string_view text) { return static_cast<float>(text.size()); };
    const auto lines = WrapText("one two\n\nabcdef\n", 4, measure);
    Check(lines.size() == 6, "Word wrap/explicit blank lines are incorrect");
    Check(lines[0].begin == 0 && lines[0].end == 3 && lines[1].begin == 4 && lines[1].end == 7, "Word wrapping offsets are incorrect");
    Check(lines[2].begin == lines[2].end && lines.back().begin == lines.back().end, "Blank/trailing lines were lost");
    Check(WrapText("abcdef", 0, measure).size() == 6, "Narrow layout failed to split a long word");
    const auto unicode = WrapText("\xC3\xA9\xC3\xA9", 2, measure);
    Check(unicode.size() == 2 && unicode[0].end == 2 && unicode[1].begin == 2, "Wrapping split a UTF-8 character");
    std::cout << "PASS: multiline reveal, timing, reset/replace/skip, wrapping and UTF-8 boundaries\n";
}
}
void TestUi() {
    TestDialogue();
    TestSliders();
    TestMenuAccents();
}
}
