#include "test_support.h"
#include <algorithm>
#include <iostream>

namespace rage
{
namespace
{
using test::Check;
using test::ClickAction;

class ScriptedTestLevel final : public Level
{
public:
    explicit ScriptedTestLevel(const LevelDefinition& definition) : Level(definition) {}
    using Level::Events;
    using Level::Say;
    using Level::Die;
    using Level::MutablePlayer;
    int resets = 0;
    int updates = 0;
private:
    void OnReset() override { ++resets; updates = 0; }
    void OnUpdate(float, const InputFrame&) override { ++updates; }
};

void TestLevelScripts()
{
    GameConfig config;
    config.charactersPerSecond = 8;
    auto definition = Level0Definition();
    definition.intro = {.text = "abcdefgh", .speedMultiplier = 0.5f, .startDelay = 0.25f};
    ScriptedTestLevel scene(definition);
    scene.Reset(config);
    Check(scene.resets == 1 && scene.Dialogue().VisibleBytes() == 0, "Level reset hook or intro failed");
    scene.Update(0.25f, {}, config);
    Check(scene.Dialogue().VisibleBytes() == 0, "Intro ignored its delay");
    scene.Update(0.5f, {}, config);
    Check(scene.Dialogue().VisibleBytes() == 2, "Level typewriter speed did not multiply user speed");
    Check(scene.updates == 2, "Level update hook was not called once per update");
    const InputFrame skip{.completeDialogue = true};
    scene.Update(0, skip, config);
    Check(scene.Dialogue().IsComplete(), "Skip did not complete the intro");
    scene.Say({.text = "A new message from level code.", .speedMultiplier = 2});
    scene.Update(0.25f, {}, config);
    Check(scene.Dialogue().VisibleBytes() == 4, "Replacement dialogue lost its style");
    const InputFrame replay{.replayDialogue = true};
    scene.Update(0, replay, config);
    Check(scene.Dialogue().VisibleBytes() == 0, "Replay failed to restart text");
    scene.Say({.text = "Locked message", .allowSkip = false, .allowReplay = false}, DialoguePolicy::Interrupt);
    scene.Update(0, skip, config);
    Check(scene.Dialogue().VisibleBytes() == 0, "Disabled skip was ignored");
    scene.Update(0.25f, {}, config);
    scene.Update(0, replay, config);
    Check(scene.Dialogue().VisibleBytes() == 2, "Disabled replay was ignored");
    scene.Update(0, {.resetPlayer = true}, config);
    Check(scene.resets == 2 && scene.updates == 0 && scene.ElapsedSeconds() == 0, "R did not reset the whole level");
    config.charactersPerSecond = 0;
    scene.Reset(config);
    Check(scene.Dialogue().IsComplete(), "Instant user preference failed to override the intro delay");
}

void TestDialogueEvents()
{
    GameConfig config;
    config.charactersPerSecond = 8;
    ScriptedTestLevel scene(Level0Definition());
    DialogueMessageId watched = 0;
    int starts = 0;
    int completions = 0;
    auto expectedMethod = DialogueRevealMethod::Natural;
    scene.Events().RegisterEvent({
        .id = "started",
        .execute = [&] { ++starts; },
        .matchesNotification = [&](const EventNotification& notice) {
            return notice.topic == dialogueEvents::revealStarted && notice.sourceId == watched;
        },
        .repeatable = true
    });
    scene.Events().RegisterEvent({
        .id = "completed",
        .execute = [&] { ++completions; },
        .matchesNotification = [&](const EventNotification& notice) {
            return notice.topic == dialogueEvents::revealCompleted && notice.sourceId == watched
                && notice.revealMethod == expectedMethod;
        },
        .repeatable = true
    });

    scene.Reset(config);
    const auto intro = scene.CurrentDialogueId();
    Check(scene.Say({.text = "Busy"}) == 0 && scene.CurrentDialogueId() == intro, "Unrelated request replaced intro");
    watched = scene.Say({.text = "abcd", .startDelay = 0.5f}, DialoguePolicy::Interrupt);
    scene.Update(0.25f, {}, config);
    Check(starts == 0 && completions == 0, "Dialogue started during its delay");
    scene.Update(0.375f, {}, config);
    Check(starts == 1 && completions == 0 && scene.Dialogue().VisibleText() == "a", "Dialogue start milestone failed");
    scene.Update(0.375f, {}, config);
    Check(completions == 1, "Natural reveal did not publish completion");
    scene.Update(0.5f, {.replayDialogue = true}, config);
    scene.Update(0, {.completeDialogue = true}, config);
    Check(starts == 1 && completions == 1 && scene.CurrentDialogueId() == watched, "Replay published new milestones");

    watched = scene.Say({.text = "abcd", .startDelay = 1.0f});
    const auto replacement = scene.Say({.text = "abcd", .startDelay = 1.0f}, DialoguePolicy::Interrupt);
    scene.Update(0, {.completeDialogue = true}, config);
    Check(replacement != watched && starts == 1 && completions == 1, "Identical replacement text published milestones for the wrong message");
    expectedMethod = DialogueRevealMethod::Instant;
    watched = scene.Say({.text = "abcd", .speedMultiplier = 0, .startDelay = 1.0f});
    Check(scene.Say({.text = "Too soon"}) == 0, "An instant cue was overwritten within the same frame");
    scene.Update(0, {}, config);
    Check(starts == 2 && completions == 2, "Instant reveal did not publish both milestones");

    expectedMethod = DialogueRevealMethod::Enter;
    watched = scene.Say({.text = "Read me", .startDelay = 1});
    scene.Update(0, {.completeDialogue = true}, config);
    Check(starts == 3 && completions == 3, "Enter during the delay did not publish manual completion");

    watched = scene.Say({.text = "Pending", .speedMultiplier = 0});
    expectedMethod = DialogueRevealMethod::Instant;
    scene.Reset(config);
    scene.Update(0, {}, config);
    Check(scene.CurrentDialogueId() == intro && starts == 3 && completions == 3,
          "Reset retained dialogue IDs or undelivered notifications");
}

void TestDialogueEffects()
{
    GameConfig config;
    config.charactersPerSecond = 4;
    ScriptedTestLevel scene(Level0Definition());
    scene.Reset(config);
    const auto id = scene.Say({.text = "abcd",
        .effects = {.shakePixels = 3, .shakeHz = 1, .holdSeconds = 1, .fadeSeconds = 2}}, DialoguePolicy::Interrupt);
    scene.Update(0.25f, {}, config);
    Check(test::Near(scene.Dialogue().TextOffset().x, 3), "Authored shake amplitude or rate was ignored");
    scene.Update(1.75f, {}, config);
    Check(scene.Dialogue().IsComplete() && scene.Dialogue().Opacity() == 1, "Hold did not begin at reveal completion");
    scene.Update(1, {}, config);
    Check(test::Near(scene.Dialogue().Opacity(), 0.5f) && scene.Say({.text = "Busy"}) == 0,
          "The fade was interrupted or did not use the authored duration");
    scene.Update(1, {}, config);
    Check(scene.Dialogue().Opacity() == 0, "Text remained visible after fading");
    scene.Update(0, {.replayDialogue = true}, config);
    Check(scene.CurrentDialogueId() == id && scene.Dialogue().Opacity() == 1 && scene.Dialogue().VisibleBytes() == 0,
          "T did not restore the faded cue");
    scene.Update(4, {}, config);
    Check(scene.Dialogue().Opacity() == 0 && scene.Say({.text = "Next"}) != 0,
          "Replayed fade depends on frame partition or never released the dialogue slot");
}

void WakeUp(Game &game)
{
    game.Update(0.81f, {});
    for (int i = 0; i < 8; ++i) game.Update(0.02f, {.interact = true});
}

void TestBedroomOpening()
{
    GameConfig config;
    Game game(config);
    game.Update(0, ClickAction(game, ActionKind::StartLevel));
    const auto &level = *game.ActiveLevel();
    const auto sleepingCamera = level.Camera().target;
    game.Update(0.5f, {.move = 1, .jump = true, .interact = true});
    Check(level.AmbientSound().empty() && level.GetPlayer().Position().x == level.Definition().spawn.x,
          "Input woke or moved the sleeping player before the alarm");
    game.Update(0.31f, {});
    Check(level.AmbientSound() == "morning_alarm", "Alarm did not start");
    for (int i = 0; i < 7; ++i) game.Update(0.01f, {.interact = true});
    game.Update(1, {.jump = true});
    Check(level.Objects().IsActive("sleeper"), "Woke before the eighth E press");
    game.Update(0, {.interact = true});
    const auto bedside = level.GetPlayer().Position();
    Check(test::Near(level.Camera().target.x, sleepingCamera.x) && test::Near(level.Camera().target.y, sleepingCamera.y),
          "Waking up moved the camera");
    Check(!level.Objects().IsActive("sleeper") && level.AmbientSound().empty() && bedside.x > level.Definition().spawn.x,
          "Wake did not swap the sleeper for the bedside player and silence the alarm");
    game.Update(0.2f, {.move = 1, .jump = true});
    Check(level.GetPlayer().Position().x == bedside.x && level.GetPlayer().Position().y == bedside.y &&
          level.GetPlayer().StaminaPercent() == 0, "Player moved or recovered during exposition");
    game.Update(0, {.completeDialogue = true});
    game.Update(9.9f, {});
    game.Update(0, {.pause = true});
    game.Update(15, {});
    game.Update(0, {.pause = true});
    Check(test::Near(level.GetPlayer().StaminaPercent(), 0.99f, 0.001f), "Pause advanced the recovery timer");
    game.Update(0.01f, {.move = 1});
    Check(level.GetPlayer().IsDead() && level.GetPlayer().LastDamageSource() == "bedroom-trip", "Early movement did not trip the player");
    game.Update(2.01f, {});
    Check(level.Objects().IsActive("sleeper") && level.ElapsedSeconds() == 0, "Trip did not restart in bed");
    WakeUp(game);
    game.Update(0, {.completeDialogue = true});
    game.Update(5, {});
    game.Update(0, {.replayDialogue = true});
    game.Update(5.01f, {});
    Check(level.GetPlayer().StaminaPercent() == 1 && config.tutorialCheckpoint == TutorialCheckpoint::Refreshed,
          "Patient player did not recover ten seconds after the briefing");
    game.Update(0.1f, {.move = 1});
    Check(level.GetPlayer().Position().x > bedside.x, "Movement still locked after recovery");
}

void TestAirborneCrush()
{
    GameConfig config;
    auto definition = Level0Definition();
    definition.spawn = {180, 300};
    definition.objects = {
        SolidPlatform("floor", {0, 650, 1000, 40}),
        SolidPlatform("landing", {140, 450, 150, 20}),
        {.id = "falling-anvil", .type = ObjectType::Moving, .collision = CollisionType::Hazard,
         .position = {155, 150}, .size = {100, 44}, .velocity = {0, 1800},
         .range = {0, 256}, .falls = true}
    };
    definition.sprites.clear();
    class CrushLevel final : public Level {
    public:
        explicit CrushLevel(const LevelDefinition &definition) : Level(definition) {}
        using Level::StartObjectFall;
    };
    for (const int fps : {30, 60, 144}) {
        CrushLevel scene(definition);
        scene.Reset(config);
        scene.StartObjectFall("falling-anvil");
        for (int i = 0; i < fps && !scene.IsDying(); ++i) scene.Update(1.0f / fps, {}, config);
        Check(scene.IsDying() && scene.GetPlayer().Bounds().y + scene.GetPlayer().Bounds().height < 440,
              "Falling anvil did not catch the airborne player");
        const float hitY = scene.GetPlayer().Position().y;
        const float objectY = scene.Objects().Get("falling-anvil")->Position().y;
        scene.Update(0.03f, {}, config);
        Check(scene.GetPlayer().Position().y > hitY + 20 &&
              test::Near(scene.GetPlayer().Position().y - hitY,
                         scene.Objects().Get("falling-anvil")->Position().y - objectY),
              "Airborne crushing did not push the player and obstacle down together");
        scene.Update(0.2f, {}, config);
        Check(test::Near(scene.GetPlayer().Bounds().y + scene.GetPlayer().Bounds().height, 450),
              "Crushing bypassed the closest landing platform");
        scene.Update(1.7f, {}, config);
        Check(scene.IsDying(), "Crushing respawned before two seconds");
        scene.Update(0.08f, {}, config);
        Check(!scene.IsDying() && !scene.GetPlayer().IsDead(), "Crushing did not respawn after two seconds");
    }
}

void TestCameraFraming()
{
    GameConfig config;
    auto definition = Level0Definition();
    definition.world = {0, 0, 5000, 1500};
    definition.spawn = {2400, 606};
    definition.objects = {SolidPlatform("floor", {0, 650, 5000, 40})};
    definition.sprites.clear();
    float previousRunningLead = 0;
    for (const int fps : {30, 60, 144}) {
        ScriptedTestLevel scene(definition);
        scene.Reset(config);
        const float dt = 1.0f / fps;
        const auto lead = [&] {
            const auto body = scene.GetPlayer().VisualStandingBounds();
            return scene.Camera().target.x - (body.x + body.width / 2);
        };
        const auto advance = [&](int frames, float move, bool continuous = true) {
            for (int i = 0; i < frames; ++i) {
                const float before = scene.Camera().target.x;
                scene.Update(dt, {.move = move}, config);
                Check(!continuous || std::abs(scene.Camera().target.x - before) < 1200 * dt + 1,
                      "Camera snapped when its forward focus changed direction");
                Check(scene.Camera().target.x >= 400 && scene.Camera().target.x <= 4600,
                      "Camera moved beyond the world boundary");
            }
        };
        const float start = scene.Camera().target.x;
        advance(1, 1);
        Check(scene.Camera().target.x >= start && scene.Camera().target.x - start < 8,
              "Camera did not ease into the initial movement");
        advance(fps / 10 - 1, 1);
        Check(scene.Camera().target.x - start < 25, "Camera picked up movement too aggressively");
        advance(fps / 2 - fps / 10, 1);
        Check(lead() < 35 && lead() > -50, "A short run filled the camera offset too quickly");
        advance(fps * 5 / 2, 1);
        Check(lead() > 55 && lead() < 65, "Sustained travel did not fill the smaller capped camera offset");
        if (previousRunningLead != 0)
            Check(test::Near(lead(), previousRunningLead, 8), "Camera composition varied too much with frame rate");
        previousRunningLead = lead();

        advance(1, -1);
        Check(scene.GetPlayer().Velocity().x > 0 && lead() > 0,
              "Opposite input reversed the view before the player's momentum changed");
        advance(fps * 3 / 5, -1);
        Check(lead() > 45, "A brief reversal flipped the camera instead of unwinding its meter");
        advance(fps * 6, -1);
        Check(lead() < -55 && lead() > -65, "Sustained reverse travel did not fill the opposite camera offset");
        advance(fps, 0);
        Check(lead() < -55 && lead() > -65, "Stopping discarded the accumulated camera offset");
        advance(fps / 2, 0.01f);
        Check(lead() < -50, "Tiny movement swung the camera across the player");

        scene.Reset(config);
        scene.Update(0.25f, {}, config);
        Check(test::Near(scene.Camera().target.x, start), "Restart retained the old camera lead or momentum");
        config.gravity = 0;
        scene.MutablePlayer().Reset({2400, 206});
        scene.Update(0.05f, {}, config);
        Check(test::Near(scene.Camera().target.y, 210), "Regular vertical follow retained the super-jump lag");
        advance(fps / 2, 0);
        Check(std::abs(scene.Camera().target.y - (228 - 18)) < 10,
              "Vertical camera follow took too long to catch up");
        config.gravity = GameConfig{}.gravity;

        scene.MutablePlayer().SetPosition({4900, 606});
        advance(fps * 2, 1, false);
        Check(test::Near(scene.Camera().target.x, 4600, 1), "Camera revealed space outside the right world edge");
        scene.MutablePlayer().Reset({80, 606});
        advance(fps * 2, -1, false);
        Check(test::Near(scene.Camera().target.x, 400, 1), "Camera revealed space outside the left world edge");
    }

    definition.objects.push_back(SolidPlatform("wall", {2500, 0, 30, 650}));
    config.camera.horizontalFollowRate = 0;
    config.camera.lookAheadBlendRate = 0;
    ScriptedTestLevel blocked(definition);
    blocked.Reset(config);
    for (int i = 0; i < 180; ++i) blocked.Update(1.0f / 60, {.move = 1}, config);
    const auto body = blocked.GetPlayer().VisualStandingBounds();
    const float blockedLead = blocked.Camera().target.x - (body.x + body.width / 2);
    Check(blockedLead > 4 && blockedLead < 10, "Pushing against a wall filled the camera meter");
    const auto held = blocked.Camera().target.x;
    for (int i = 0; i < 60; ++i) blocked.Update(1.0f / 60, {.move = 1}, config);
    Check(test::Near(blocked.Camera().target.x, held), "Camera meter charged without actual travel");
    config.camera.lookAheadMaxFraction = 0;
    blocked.Update(1.0f / 60, {}, config);
    Check(test::Near(blocked.Camera().target.x, body.x + body.width / 2, 0.5f),
          "The configured camera offset cap was ignored");
}

void TestHorizontalCameraComfort()
{
    ConfigStore store;
    Check(store.LoadFile(FindResourceDirectory() / "config.yaml", ConfigFile::Tuning), "Packaged camera tuning unavailable");
    auto definition = Level0Definition();
    definition.world = {0, 0, 5000, 1500};
    definition.spawn = {2400, 606};
    definition.objects = {SolidPlatform("floor", {0, 650, 5000, 40})};
    definition.sprites.clear();
    for (const int fps : {30, 60, 144}) {
        ScriptedTestLevel scene(definition);
        scene.Reset(store.values);
        const float dt = 1.0f / fps;
        const auto step = [&](float move) {
            const float playerBefore = scene.GetPlayer().Position().x;
            const float cameraBefore = scene.Camera().target.x;
            scene.Update(dt, {.move = move}, store.values);
            const float travel = scene.GetPlayer().Position().x - playerBefore;
            const float scroll = scene.Camera().target.x - cameraBefore;
            if (std::abs(travel) > 0.5f)
                Check(scroll * travel >= 0, "Horizontal camera kept scrolling against actual player movement");
            Check(std::abs(scroll - travel) <= std::abs(travel) * 0.12f + 0.55f,
                  "Short direction changes moved the camera independently of the player");
        };
        for (int cycle = 0; cycle < 6; ++cycle) {
            for (int i = 0; i < fps / 3; ++i) step(1);
            for (int i = 0; i < fps / 3; ++i) step(-1);
        }
        for (int i = 0; i < fps && scene.GetPlayer().Velocity().x != 0; ++i) step(0);
        Check(scene.GetPlayer().Velocity().x == 0, "Camera comfort fixture did not stop");
        const float stoppedCamera = scene.Camera().target.x;
        for (int i = 0; i < fps; ++i) step(0);
        Check(scene.Camera().target.x == stoppedCamera, "Camera continued settling after the player stopped");
    }
}

void TestJumpCameraModes()
{
    ConfigStore store;
    Check(store.LoadFile(FindResourceDirectory() / "config.yaml", ConfigFile::Tuning), "Packaged camera tuning unavailable");
    auto definition = Level0Definition();
    definition.world = {0, 0, 5000, 1500};
    definition.spawn = {2400, 606};
    definition.objects = {SolidPlatform("floor", {0, 650, 5000, 40})};
    definition.sprites.clear();
    for (const int fps : {30, 60, 144}) {
        auto config = store.values;
        const float dt = 1.0f / fps;
        ScriptedTestLevel regular(definition);
        regular.Reset(config);
        bool airborne = false;
        for (int i = 0; i < fps * 2; ++i) {
            regular.Update(dt, {.jump = i == 0}, config);
            const auto body = regular.GetPlayer().VisualStandingBounds();
            Check(test::Near(regular.Camera().target.y, body.y + body.height / 2 - 18, 0.3f),
                  "Regular jumping retained delayed vertical camera motion");
            airborne |= !regular.GetPlayer().Grounded();
            if (airborne && regular.GetPlayer().Grounded()) break;
        }
        Check(airborne && regular.GetPlayer().Grounded(), "Regular-jump camera fixture did not land");

        ScriptedTestLevel super(definition);
        ScriptedTestLevel otherRegularTuning(definition);
        auto otherConfig = config;
        otherConfig.camera.regularJumpFollowRate = 30;
        super.Reset(config);
        otherRegularTuning.Reset(otherConfig);
        bool landed = false;
        for (int i = 0; i < fps * 2; ++i) {
            const InputFrame input{.jump = i == 0, .duck = i == 0};
            super.Update(dt, input, config);
            otherRegularTuning.Update(dt, input, otherConfig);
            Check(super.GetPlayer().LastJumpWasCrouched(), "Super-jump camera mode was lost during the arc or landing");
            Check(test::Near(super.Camera().target.y, otherRegularTuning.Camera().target.y),
                  "Regular camera tuning changed super-jump follow");
            if (i + 1 == fps / 10) {
                const auto body = super.GetPlayer().VisualStandingBounds();
                const float lag = super.Camera().target.y - (body.y + body.height / 2 - 18);
                Check(lag > 40 && lag < 95, "Super-jump camera no longer has its existing launch lag");
            }
            if (i > 1 && super.GetPlayer().Grounded()) {
                landed = true;
                break;
            }
        }
        Check(landed, "Super-jump camera fixture did not land");
        const float beforeCamera = super.Camera().target.y;
        const auto before = super.GetPlayer().VisualStandingBounds();
        super.Update(dt, {.jump = true}, config);
        const auto after = super.GetPlayer().VisualStandingBounds();
        Check(!super.GetPlayer().LastJumpWasCrouched() && !super.GetPlayer().Grounded(),
              "A regular jump after a super jump retained the wrong camera mode");
        Check(std::abs((super.Camera().target.y - beforeCamera) - (after.y - before.y)) <
              std::abs(beforeCamera - (before.y + before.height / 2 - 18)) * 0.4f + 1,
              "Starting a regular jump snapped away the remaining super-jump camera lag");
    }
}

void TestCameraAndDeathMotion()
{
    GameConfig config;
    auto definition = Level0Definition();
    definition.world = {0, 0, 3000, 1500};
    definition.spawn = {700, 606};
    definition.objects = {
        SolidPlatform("floor", {0, 650, 3000, 40}),
        {.id = "moving-prop", .type = ObjectType::Moving, .collision = CollisionType::None,
         .position = {1000, 500}, .size = {50, 20}, .velocity = {80, 0}, .range = {500, 0}}
    };
    definition.sprites.clear();
    ScriptedTestLevel scene(definition);
    scene.Reset(config);
    scene.Update(0.1f, {.move = 1}, config);
    scene.MutablePlayer().Reset({1000, 206});
    scene.Update(0.05f, {}, config);
    Check(test::Near(scene.Camera().target.y, 212.5f, 1), "Regular camera follow did not track the player directly");
    scene.Die("traffic");
    const auto frozenCamera = scene.Camera().target;
    const auto prop = scene.Objects().Get("moving-prop")->Position();
    scene.Update(0.5f, {}, config);
    Check(test::Near(scene.Objects().Get("moving-prop")->Position().x, prop.x + 40),
          "World objects froze during a death");
    Check(scene.Camera().target.x == frozenCamera.x && scene.Camera().target.y == frozenCamera.y,
          "Camera chased the dying player");

    config.highestUnlockedLevel = 1;
    Game game(config);
    game.Update(0, ClickAction(game, ActionKind::OpenLevels));
    game.Update(0, ClickAction(game, ActionKind::StartLevel, 1));
    auto &player = const_cast<Player &>(game.ActiveLevel()->GetPlayer());
    player.RecordDamageSource("traffic-1");
    player.Kill();
    game.Update(0, {});
    const auto car = game.ActiveLevel()->Objects().Get("car-2")->Position();
    for (int i = 0; i < 15; ++i) game.Update(1.0f / 60, {});
    Check(game.ActiveLevel()->IsDying() && game.ActiveLevel()->Objects().Get("car-2")->Position().x < car.x - 20,
          "Level 1 traffic stopped during the death animation");
}

void TestShelfCollapse()
{
    ConfigStore store;
    Check(store.LoadFile(FindResourceDirectory() / "config.yaml", ConfigFile::Tuning), "Packaged tuning unavailable");
    auto config = store.values;
    config.gameStarted = true;
    config.tutorialCheckpoint = TutorialCheckpoint::LivingRoom;
    Game game(config);
    game.Update(0, ClickAction(game, ActionKind::ContinueGame));
    const auto &level = *game.ActiveLevel();
    const_cast<Player &>(level.GetPlayer()).Reset({1030, 991}, config);
    game.Update(0, {});
    game.Update(0.5f, {});
    Check(level.Objects().IsActive("fireplace-shelf") && level.Objects().Get("fireplace-shelf")->State() == "cracking",
          "The loaded shelf did not warn before collapsing");
    game.Update(0.45f, {});
    Check(!level.Objects().IsActive("fireplace-shelf"), "The shelf supported the player past its breaking time");
    game.Update(0.5f, {});
    Check(level.IsDying() && level.GetPlayer().LastDamageSource() == "hearth-coals",
          "Camping on the shelf did not drop the player into the coals");
}

// Drive the real controller toward a landing. Tap jump only on takeoff and brake
// near the target so the next jump starts from a reproducible position.
template <typename Update>
void ReachPlayer(const Player &player, float x, bool jump, bool crouch, Update update, float dt = 1.0f / 60)
{
    for (int frame = 0; frame < static_cast<int>(30 / dt); ++frame) {
        const float delta = x - player.Position().x;
        const float steer = std::abs(delta) < 2 ? 0 :
            std::clamp((delta - player.Velocity().x * 0.055f) / 14.0f, -1.0f, 1.0f);
        update(dt, {.move = steer, .jump = jump && frame == 0, .duck = crouch && (!jump || frame == 0)});
        if (player.IsDead()) break;
        if (player.Grounded() && std::abs(x - player.Position().x) < 2 && std::abs(player.Velocity().x) < 12) return;
    }
    throw std::runtime_error("House route toward " + std::to_string(x) + " stopped at (" +
        std::to_string(player.Position().x) + ", " + std::to_string(player.Position().y) + ") " + player.LastDamageSource());
}

void Reach(Game &game, float x, bool jump = false, bool crouch = false, float dt = 1.0f / 60)
{
    ReachPlayer(game.ActiveLevel()->GetPlayer(), x, jump, crouch,
                [&](float seconds, InputFrame input) { game.Update(seconds, input); }, dt);
}

void TestFireplaceFrameRates()
{
    ConfigStore store;
    Check(store.LoadFile(FindResourceDirectory() / "config.yaml", ConfigFile::Tuning), "Packaged tuning unavailable");
    for (const int fps : {30, 144}) for (const float delay : {0.0f, 0.73f}) {
        auto config = store.values;
        config.unlockAllLevels = false;
        config.gameStarted = true;
        config.tutorialCheckpoint = TutorialCheckpoint::LivingRoom;
        const float dt = 1.0f / fps;
        Game game(config);
        game.Update(0, ClickAction(game, ActionKind::ContinueGame));
        const auto &level = *game.ActiveLevel();
        for (int i = 0; i < static_cast<int>(delay * fps); ++i) game.Update(dt, {});
        const auto cross = [&](float waitAt, const char *id, float landAt, bool jump = false) {
            Reach(game, waitAt, false, false, dt);
            bool sawFire = false;
            for (int i = 0; i < fps * 6; ++i) {
                game.Update(dt, {});
                if (level.Objects().IsActive(id)) sawFire = true;
                else if (sawFire) break;
            }
            Check(sawFire && !level.Objects().IsActive(id), "Pillar has no opening");
            Reach(game, landAt, jump, false, dt);
        };
        cross(1500, "fire-pillar-a", 1384);
        cross(1384, "fire-pillar-b", 1270);
        cross(1270, "fire-pillar-c", 1140, true);
        bool lastBreath = level.Objects().IsActive("fire-breath");
        for (int i = 0; i < fps * 3; ++i) {
            game.Update(dt, {});
            const bool breath = level.Objects().IsActive("fire-breath");
            if (!lastBreath && breath) break;
            lastBreath = breath;
        }
        Check(level.Objects().IsActive("fire-breath"), "No low breath on approach");
        Reach(game, 1030, true, false, dt);
        Check(level.Objects().IsActive("fireplace-shelf"), "Shelf broke before the player could jump off");
        Reach(game, 918, true, false, dt);
        Check(config.tutorialCheckpoint == TutorialCheckpoint::Garage && !level.IsDying(),
              "Fireplace crossing did not reach the garage");
    }
}

void TestHouseRoute()
{
    ConfigStore store;
    Check(store.LoadFile(FindResourceDirectory() / "config.yaml", ConfigFile::Tuning), "Packaged tuning unavailable");
    auto &config = store.values;
    config.unlockAllLevels = false;
    config.gameStarted = true;
    config.tutorialCheckpoint = TutorialCheckpoint::Refreshed;
    Game game(config);
    game.Update(0, ClickAction(game, ActionKind::ContinueGame));
    const auto &level = *game.ActiveLevel();
    const auto crossLaundry = [&] {
        Reach(game, 276);
        Reach(game, 350, true);
        Reach(game, 472, true);
    };
    crossLaundry();
    for (int i = 0; i < 120 && !level.IsDying(); ++i) game.Update(1.0f / 60, {.move = 1});
    Check(level.GetPlayer().IsDead() && level.GetPlayer().LastDamageSource() == "hall-light",
          "Standing where the Entity asks did not drop the light on the player");
    game.Update(2.01f, {});
    Check(!level.Objects().IsActive("sleeper") && level.GetPlayer().StaminaPercent() == 1,
          "Hallway death replayed the wake-up or kept stamina depleted");
    crossLaundry();
    Reach(game, 660);
    Reach(game, 615);
    game.Update(0.6f, {});
    Check(level.Objects().IsTriggered("hall-light") && !level.Objects().IsActive("hall-light") && !level.GetPlayer().IsDead(),
          "Retreating after baiting the hall light did not leave a safe crossing");
    const auto hallLight = level.Objects().Get("hall-light")->Bounds();
    Check(test::Near(hallLight.y + hallLight.height, 680), "Hall light passed through the floor before breaking");
    Reach(game, 994);
    Check(config.tutorialCheckpoint == TutorialCheckpoint::Bathroom, "Bathroom arrival did not checkpoint");
    {
        test::TestDirectory directory;
        auto path = directory.path / "game.yaml";
        ConfigStore reloaded;
        Check(store.SaveFile(path, ConfigFile::SaveData) && reloaded.LoadFile(path, ConfigFile::SaveData),
              "Could not round trip the tutorial save");
        Game resumed(reloaded.values);
        resumed.Update(0, ClickAction(resumed, ActionKind::ContinueGame));
        Check(resumed.ActiveLevel()->GetPlayer().Position().x == level.RespawnPoint().x &&
              resumed.ActiveLevel()->GetPlayer().StaminaPercent() == 1, "Continue did not restore the bathroom checkpoint");
    }
    game.Update(0.6f, {.move = -1});
    Check(level.GetPlayer().IsDead() && level.GetPlayer().LastDamageSource() == "backtrack", "Returning to the hall did not spring the trap");
    game.Update(2.01f, {});
    Reach(game, 1040);
    Reach(game, 1155, true);
    Reach(game, 1195);
    Reach(game, 1300, true);
    Reach(game, 1360);
    Reach(game, 1465, true);
    Reach(game, 1505);
    Reach(game, 1640, true);
    Reach(game, 1790, true);
    Reach(game, 1870);
    game.Update(1.4f, {});
    // A straight ordinary jump peaks below the vent lip even with full stamina.
    game.Update(0.31f, {.jump = true});
    Check(level.GetPlayer().Bounds().y + level.GetPlayer().Bounds().height > 428, "Vent allows a normal jump");
    game.Update(0.7f, {});
    Reach(game, 1960, true, true);
    Reach(game, 2070);
    Reach(game, 2410, false, true);
    Reach(game, 2938);
    Reach(game, 2980);
    Check(config.tutorialCheckpoint == TutorialCheckpoint::Kitchen, "Vent did not lead down to the kitchen");
    Reach(game, 2928);
    Reach(game, 2810, true);
    Reach(game, 2750);
    Reach(game, 2780);
    game.Update(0.7f, {});
    Check(level.Objects().IsTriggered("kitchen-light") && !level.Objects().IsActive("kitchen-light") && !level.GetPlayer().IsDead(),
          "The kitchen light could not be baited from the table");
    const auto kitchenLight = level.Objects().Get("kitchen-light")->Bounds();
    Check(test::Near(kitchenLight.y + kitchenLight.height, 1118), "Kitchen light passed through the chair before breaking");
    Reach(game, 2750);
    Reach(game, 2636, true);
    Reach(game, 2506, true);
    Reach(game, 2420);
    Reach(game, 2260, true);
    Reach(game, 2080, true);
    Reach(game, 1930, true);
    Reach(game, 1770, true);
    Reach(game, 1640, true);
    Reach(game, 1620);
    Reach(game, 1520);
    Check(config.tutorialCheckpoint == TutorialCheckpoint::LivingRoom, "Kitchen route did not clear the water");
    const auto crossFire = [&](float waitAt, const char *id, float landAt, bool jump = false) {
        Reach(game, waitAt);
        bool sawFire = false;
        for (int i = 0; i < 300; ++i) {
            game.Update(1.0f / 60, {});
            if (level.Objects().IsActive(id)) sawFire = true;
            else if (sawFire) break;
        }
        Check(sawFire && !level.Objects().IsActive(id), "Fireplace hazard did not cycle");
        Reach(game, landAt, jump);
    };
    crossFire(1500, "fire-pillar-a", 1384);
    crossFire(1384, "fire-pillar-b", 1270);
    crossFire(1270, "fire-pillar-c", 1140, true);
    bool lastBreath = level.Objects().IsActive("fire-breath");
    for (int i = 0; i < 180; ++i) {
        game.Update(1.0f / 60, {});
        const bool breath = level.Objects().IsActive("fire-breath");
        if (!lastBreath && breath) break;
        lastBreath = breath;
    }
    Check(level.Objects().IsActive("fire-breath"), "Monster never breathed on approach");
    Reach(game, 1030, true);
    Reach(game, 918, true);
    Check(config.tutorialCheckpoint == TutorialCheckpoint::Garage, "Hearth route did not reach the garage");
    game.Update(18.1f, {});
    Check(level.GetPlayer().IsDead() && level.GetPlayer().LastDamageSource() == "garage-timeout", "Point B timer did not expire");
    game.Update(2.01f, {});
    const auto crossGarage = [&] {
        Reach(game, 744, true);
        Reach(game, 621, true);
        Reach(game, 540);
        Reach(game, 455, true);
        Reach(game, 420);
        Reach(game, 275);
        game.Update(0.4f, {});
    };
    crossGarage();
    game.Update(0, {.interact = true});
    Check(level.GetPlayer().IsDead() && level.GetPlayer().LastDamageSource() == "side-room",
          "The DOORS trap did not kill the player");
    game.Update(2.01f, {});
    Check(!level.Objects().IsActive("key-light") && !level.Objects().IsActive("key-pocket"),
          "Garage respawn retained the previous falling light or key");
    crossGarage();
    Reach(game, 44);
    game.Update(0, {.interact = true});
    Check(level.IsDying() && level.GetPlayer().LastDamageSource() == "side-room", "The GARAGE door did not spring its trap");
    game.Update(2.01f, {});
    crossGarage();
    Check(level.Objects().IsActive("key-pocket"), "The light between the doors did not drop its key");
    const auto side = level.Objects().Get("side-door")->Bounds();
    Check(side.x + side.width < level.Camera().target.x - worldViewport.width / (2 * level.Camera().zoom),
          "The camera revealed the side exit while the player was at the trap doors");
    Reach(game, 180);
    Check(!level.Objects().IsActive("key-pocket"), "The player could not collect the key between the doors");
    Reach(game, -810);
    game.Update(0, {.interact = true});
    game.Update(0, {.up = true});
    Check(game.ActiveLevel()->Definition().id == LevelId::Level1 && config.highestUnlockedLevel == 1 &&
          config.lastLevel == 1 && config.tutorialCheckpoint == TutorialCheckpoint::Bed && game.TakeSettingsDirty(),
          "Using the shutter did not advance and save Level 1");
}

void TestCampusAndRooftopProgression()
{
    ConfigStore store;
    Check(store.LoadFile(FindResourceDirectory() / "config.yaml", ConfigFile::Tuning), "Packaged tuning unavailable");
    auto &config = store.values;
    config.unlockAllLevels = false;
    config.highestUnlockedLevel = 1;
    SetRandomSeed(7);
    Game game(config);
    game.Update(0, ClickAction(game, ActionKind::OpenLevels));
    game.Update(0, ClickAction(game, ActionKind::StartLevel, 1));
    // This fixture starts at the last cloud to exercise the rainbow, live campus
    // scripts and surprise anvil without replaying the traffic section.
    auto &player = const_cast<Player &>(game.ActiveLevel()->GetPlayer());
    player.Reset({6490, 556}, config);
    bool landed = false;
    for (int i = 0; i < 600; ++i) {
        game.Update(1.0f / 60, {.move = 1});
        Check(!game.ActiveLevel()->IsDying(), "Rainbow approach killed the player");
        if (player.Position().x >= 6990 && player.Grounded()) {
            landed = true;
            break;
        }
    }
    Check(landed, "Rainbow failed to deliver the player to the campus sidewalk");
    Reach(game, 7100);
    Reach(game, 7170);
    Reach(game, 7110);
    game.Update(0.6f, {});
    Check(game.ActiveLevel()->Objects().IsActive("exit-level1"), "Baiting the surprise anvil did not open the lecture hall");
    for (int i = 0; i < 300 && game.ActiveLevel()->Definition().id == LevelId::Level1; ++i)
        game.Update(1.0f / 60, {.move = 1});
    Check(game.ActiveLevel()->Definition().id == LevelId::Level2 && config.highestUnlockedLevel == 2,
          "The campus doorway did not advance and unlock Level 2");

    Reach(game, 165);
    for (int i = 0; i < 90; ++i) game.Update(1.0f / 60, {.climb = true});
    Reach(game, 225);
    Check(test::Near(game.ActiveLevel()->GetPlayer().Bounds().y + game.ActiveLevel()->GetPlayer().Bounds().height, 1300),
          "The first wall climb did not reach the awning");
    // A second fixture covers the last jump and the actual rooftop exit.
    const_cast<Player &>(game.ActiveLevel()->GetPlayer()).Reset({700, 106}, config);
    game.Update(0, {});
    Reach(game, 515, true, true);
    const auto rooftopBody = game.ActiveLevel()->GetPlayer().Bounds();
    Check(test::Near(rooftopBody.y + rooftopBody.height, 70), "Last ledge could not reach the rooftop exit");
    for (int i = 0; i < 180 && game.ActiveLevel()->Definition().id == LevelId::Level2; ++i)
        game.Update(1.0f / 60, {.move = -1});
    Check(game.ActiveLevel()->Definition().id == LevelId::Level3 && config.highestUnlockedLevel == 3 && config.lastLevel == 3,
          "The rooftop exit did not advance and save Level 3");
}
}
void TestLevelAuthoring()
{
    TestLevelScripts();
    TestDialogueEvents();
    TestDialogueEffects();
    TestBedroomOpening();
    TestAirborneCrush();
    TestCameraFraming();
    TestHorizontalCameraComfort();
    TestJumpCameraModes();
    TestCameraAndDeathMotion();
    TestShelfCollapse();
    TestHouseRoute();
    TestFireplaceFrameRates();
    TestCampusAndRooftopProgression();
    std::cout << "PASS: dialogue milestones, house traps, checkpoints, house route and Level 1 handoff\n";
}
}
