#include "test_support.h"
#include "test_suites.h"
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
    using Level::DialoguePanelVisible;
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
    definition.world = {-1000, 0, 4100, 1250};
    definition.spawn = {100, 606};
    definition.intro = {.text = "abcdefgh", .speedMultiplier = 0.5f, .startDelay = 0.25f};
    ScriptedTestLevel scene(definition);
    scene.Reset(config);
    Check(scene.resets == 1 && scene.Dialogue().VisibleBytes() == 0, "Level reset hook or intro failed");
    scene.Update(0.25f, {}, config);
    Check(scene.Dialogue().VisibleBytes() == 0, "Intro ignored its delay");
    scene.Update(0.5f, {}, config);
    Check(scene.Dialogue().VisibleBytes() == 2, "Level typewriter speed did not multiply user speed");
    Check(scene.updates == 2, "Level update hook was not called once per update");
    const InputFrame enter{.confirm = true};
    scene.Update(0, enter, config);
    Check(scene.Dialogue().VisibleBytes() == 2 && !scene.Dialogue().IsComplete(), "Enter skipped the intro");
    scene.Update(1.5f, {}, config);
    Check(scene.Dialogue().IsComplete(), "Intro did not complete naturally");
    scene.Say({.text = "A new message from level code.", .speedMultiplier = 2});
    scene.Update(0.25f, {}, config);
    Check(scene.Dialogue().VisibleBytes() == 4, "Replacement dialogue lost its style");
    scene.Say({.text = "Another message"}, DialoguePolicy::Interrupt);
    scene.Update(0, enter, config);
    Check(scene.Dialogue().VisibleBytes() == 0, "Enter skipped replacement dialogue");
    scene.Update(0.25f, {}, config);
    Check(scene.Dialogue().VisibleBytes() == 2, "Replacement message did not reveal naturally");
    scene.Reset(config);
    Check(scene.resets == 2 && scene.updates == 0 && scene.ElapsedSeconds() == 0, "Level reset did not reset the whole level");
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
    scene.Update(0.5f, {}, config);
    scene.Update(0, {.confirm = true}, config);
    Check(starts == 1 && completions == 1 && scene.CurrentDialogueId() == watched, "Completed dialogue published duplicate milestones");

    watched = scene.Say({.text = "abcd", .startDelay = 1.0f});
    const auto replacement = scene.Say({.text = "abcd", .startDelay = 1.0f}, DialoguePolicy::Interrupt);
    scene.Update(0, {.confirm = true}, config);
    Check(replacement != watched && starts == 1 && completions == 1, "Identical replacement text published milestones for the wrong message");
    expectedMethod = DialogueRevealMethod::Instant;
    watched = scene.Say({.text = "abcd", .speedMultiplier = 0, .startDelay = 1.0f});
    Check(scene.Say({.text = "Too soon"}) == 0, "An instant cue was overwritten within the same frame");
    scene.Update(0, {}, config);
    Check(starts == 2 && completions == 2, "Instant reveal did not publish both milestones");

    expectedMethod = DialogueRevealMethod::Natural;
    watched = scene.Say({.text = "Read me", .startDelay = 1});
    scene.Update(0, {.confirm = true}, config);
    Check(starts == 2 && completions == 2 && scene.Dialogue().VisibleBytes() == 0,
          "Enter bypassed the dialogue delay");
    scene.Update(2.0f, {.confirm = true}, config);
    Check(starts == 3 && completions == 3, "Delayed message did not complete naturally");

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
    Check(scene.CurrentDialogueId() == id && scene.Say({.text = "Next"}) != 0,
          "Completed fade never released the dialogue slot");
    scene.Say({.text = "abcd", .effects = {.holdSeconds = 2}}, DialoguePolicy::Interrupt);
    scene.Update(1.5f, {}, config);
    Check(scene.Dialogue().IsComplete() && scene.Dialogue().Opacity() == 1 && scene.Say({.text = "Busy"}) == 0,
          "Non-fading dialogue did not hold after revealing");
    scene.Update(2.0f, {}, config);
    Check(scene.Dialogue().Opacity() == 1 && scene.Say({.text = "Next"}) != 0,
          "Non-fading dialogue disappeared or failed to release the slot");
}

void TestSpeakerTransition()
{
    GameConfig config;
    config.charactersPerSecond = 20;
    ScriptedTestLevel scene(Level0Definition());
    scene.Reset(config);
    scene.Say({.text = "Entity line"}, DialoguePolicy::Interrupt);
    scene.Update(0.6f, {}, config);
    scene.Say({.text = "Player line", .speaker = "You"}, DialoguePolicy::Interrupt);
    Check(scene.DialoguePanelVisible() && scene.Dialogue().Opacity() == 0,
          "Speaker switch did not retain the outgoing panel");
    scene.Update(0.125f, {}, config);
    Check(scene.DialoguePanelVisible() && scene.Dialogue().VisibleBytes() == 0,
          "Incoming dialogue revealed during the outgoing fade");
    scene.Update(0.125f, {}, config);
    Check(!scene.DialoguePanelVisible(), "Speaker swap did not reach zero opacity");
    scene.Update(0.175f, {}, config);
    Check(scene.DialoguePanelVisible() && test::Near(scene.Dialogue().Opacity(), 0.5f),
          "New speaker did not fade in");
    scene.Update(0.5f, {}, config);
    Check(scene.Dialogue().Opacity() == 1 && scene.Dialogue().IsComplete(),
          "New speaker did not finish revealing");
    scene.Say({.text = "Player again", .speaker = "You"}, DialoguePolicy::Interrupt);
    Check(scene.Dialogue().Opacity() == 1, "Same-speaker replacement faded unnecessarily");
    scene.Say({.text = "Entity again"}, DialoguePolicy::Interrupt);
    Check(scene.Dialogue().Opacity() == 0 && scene.DialoguePanelVisible(),
          "Player-to-Entity transition did not fade");
}

void TestAirborneCrush()
{
    GameConfig config;
    auto definition = Level0Definition();
    definition.world = {-1000, 0, 4100, 1250};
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

void TestDeathWorldMotion()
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
    scene.Die("traffic");
    const auto prop = scene.Objects().Get("moving-prop")->Position();
    scene.Update(0.5f, {}, config);
    Check(test::Near(scene.Objects().Get("moving-prop")->Position().x, prop.x + 40),
          "World objects froze during a death");

    config.highestUnlockedLevel = 1;
    config.gameStarted = true;
    Game game(config);
    game.Update(0, ClickAction(game, ActionKind::OpenLevels));
    game.Update(0, ClickAction(game, ActionKind::StartLevel, 1));
    if (game.Screen() == ScreenId::ModeSelect)
        game.Update(0, ClickAction(game, ActionKind::ChooseMode, static_cast<int>(GameMode::Regular)));
    auto &player = const_cast<Player &>(game.ActiveLevel()->GetPlayer());
    player.RecordDamageSource("traffic-1");
    player.Kill();
    game.Update(0, {});
    const auto car = game.ActiveLevel()->Objects().Get("car-2")->Position();
    for (int i = 0; i < 15; ++i) game.Update(1.0f / 60, {});
    Check(game.ActiveLevel()->IsDying() && game.ActiveLevel()->Objects().Get("car-2")->Position().x < car.x - 20,
          "Level 1 traffic stopped during the death animation");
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

void TestCampusAndRooftopProgression(float dt)
{
    GameConfig config;
    // This route requires the authored super-jump, independent of local debug/tuning edits.
    config.jumpSpeed = 620;
    config.crouchJumpMultiplier = 1.5f;
    config.unlockAllLevels = false;
    config.highestUnlockedLevel = 1;
    config.gameStarted = true;
    SetRandomSeed(7);
    Game game(config);
    game.Update(0, ClickAction(game, ActionKind::OpenLevels));
    game.Update(0, ClickAction(game, ActionKind::StartLevel, 1));
    if (game.Screen() == ScreenId::ModeSelect)
        game.Update(0, ClickAction(game, ActionKind::ChooseMode, static_cast<int>(GameMode::Regular)));
    // This fixture starts at the last cloud to exercise the rainbow, live campus
    // scripts and surprise anvil without replaying the traffic section.
    auto &player = const_cast<Player &>(game.ActiveLevel()->GetPlayer());
    player.Reset({6490, 556}, config);
    bool landed = false;
    for (int i = 0; i < static_cast<int>(10 / dt); ++i) {
        game.Update(dt, {.move = 1});
        Check(!game.ActiveLevel()->IsDying(), "Rainbow approach killed the player");
        if (player.Position().x >= 6990 && player.Grounded()) {
            landed = true;
            break;
        }
    }
    Check(landed, "Rainbow failed to deliver the player to the campus sidewalk");
    Reach(game, 7100, false, false, dt);
    Reach(game, 7170, false, false, dt);
    Reach(game, 7110, false, false, dt);
    game.Update(0.6f, {});
    Check(game.ActiveLevel()->Objects().IsActive("exit-level1"), "Baiting the surprise anvil did not open the lecture hall");
    for (int i = 0; i < static_cast<int>(5 / dt) && game.ActiveLevel()->Definition().id == LevelId::Level1; ++i)
        game.Update(dt, {.move = 1});
    Check(game.ActiveLevel()->Definition().id == LevelId::Level2 && config.highestUnlockedLevel == 2,
          "The campus doorway did not advance and unlock Level 2");

    Reach(game, 165, false, false, dt);
    for (int i = 0; i < static_cast<int>(1.5f / dt); ++i) game.Update(dt, {.climb = true});
    Reach(game, 225, false, false, dt);
    Check(test::Near(game.ActiveLevel()->GetPlayer().Bounds().y + game.ActiveLevel()->GetPlayer().Bounds().height, 1300),
          "The first wall climb did not reach the awning");
    // A second fixture covers the last jump and the actual rooftop exit.
    const_cast<Player &>(game.ActiveLevel()->GetPlayer()).Reset({700, 106}, config);
    game.Update(0, {});
    Reach(game, 515, true, true, dt);
    const auto rooftopBody = game.ActiveLevel()->GetPlayer().Bounds();
    Check(test::Near(rooftopBody.y + rooftopBody.height, 70), "Last ledge could not reach the rooftop exit");
    for (int i = 0; i < static_cast<int>(3 / dt) && game.ActiveLevel()->Definition().id == LevelId::Level2; ++i)
        game.Update(dt, {.move = -1});
    Check(game.ActiveLevel()->Definition().id == LevelId::Level3 && config.highestUnlockedLevel == 3 && config.lastLevel == 3,
          "The rooftop exit did not advance and save Level 3");
}

void TestRooftopFallTransitions(float dt)
{
    test::TestDirectory directory;
    enum class Approach { Left, Right, Above };
    for (const auto approach : {Approach::Left, Approach::Right, Approach::Above}) {
        for (const bool debugUnlock : {false, true}) {
            for (const auto mode : {GameMode::Regular, GameMode::Hardcore}) {
                ConfigStore store;
                auto &config = store.values;
                config.gameStarted = true;
                config.highestUnlockedLevel = debugUnlock ? 0 : 2;
                config.unlockAllLevels = debugUnlock;
                config.gameMode = mode;
                Game game(config);
                game.Update(0, ClickAction(game, ActionKind::OpenLevels));
                game.Update(0, ClickAction(game, ActionKind::StartLevel, 2));
                auto *level = const_cast<Level *>(game.ActiveLevel());
                Check(level && level->Definition().id == LevelId::Level2, "Rooftop fixture did not load Level 2");
                const auto opening = level->Objects().Get("exit-level2")->Bounds();
                const auto roof = level->Objects().Get("rooftop")->Bounds();
                auto &player = const_cast<Player &>(level->GetPlayer());
                const auto body = player.Bounds();
                const float x = approach == Approach::Left ? roof.x - body.width / 2 :
                    approach == Approach::Right ? roof.x + roof.width - body.width :
                    opening.x + (opening.width - body.width) / 2;
                const float y = approach == Approach::Above ? opening.y - body.height - 40 : roof.y - body.height;
                player.Reset({x, y}, config);
                game.Update(0, {});
                Check(game.ActiveLevel()->Definition().id == LevelId::Level2,
                      "The rooftop handoff completed before the player reached the opening");
                game.TakeSettingsDirty();
                game.TakeSoundRequests();
                const float move = approach == Approach::Left ? 1.0f : approach == Approach::Right ? -1.0f : 0.0f;
                for (int i = 0; i < static_cast<int>(4 / dt) &&
                     game.ActiveLevel()->Definition().id == LevelId::Level2; ++i)
                    game.Update(dt, {.move = move, .duck = approach == Approach::Right});
                Check(game.Screen() == ScreenId::Playing && game.ActiveLevel()->Definition().id == LevelId::Level3,
                      "Falling into the rooftop opening from the side or above did not load Level 3");
                Check(config.lastLevel == 3 && config.highestUnlockedLevel == 3 && config.highestPlayedLevel == 3 &&
                      !config.gameCompleted && config.livesLost == 0 && config.gameMode == mode && game.TakeSettingsDirty(),
                      "The rooftop handoff lost progress, mode or lives, or incorrectly completed the game");
                const auto sounds = game.TakeSoundRequests();
                Check(std::ranges::none_of(sounds, [](const auto &sound) {
                    return sound.id == "door_open" || sound.id == "ui_start_game";
                }), "The rooftop handoff played a door or menu sound");
                const auto &fallingPlayer = game.ActiveLevel()->GetPlayer();
                Check(!fallingPlayer.Grounded() && fallingPlayer.Position().y < 260,
                      "The roof handoff placed the player on the hallway floor");
                for (int i = 0; i < static_cast<int>(2 / dt) && !fallingPlayer.Grounded(); ++i)
                    game.Update(dt, {.move = 1, .jump = true});
                Check(fallingPlayer.Grounded() && test::Near(fallingPlayer.Bounds().y + fallingPlayer.Bounds().height, 650),
                      "The player did not land in the hallway after falling through the roof");

                Check(store.SaveFile(directory.path / "game.yaml", ConfigFile::SaveData), "Rooftop progress did not save");
                ConfigStore loaded;
                loaded.values.unlockAllLevels = debugUnlock;
                Check(loaded.LoadFile(directory.path / "game.yaml", ConfigFile::SaveData), "Rooftop progress did not reload");
                Game continued(loaded.values);
                continued.Update(0, ClickAction(continued, ActionKind::ContinueGame));
                Check(continued.ActiveLevel() && continued.ActiveLevel()->Definition().id == LevelId::Level3,
                      "Continue after falling through the roof did not resume Level 3");
                continued.Update(dt, {});
                Check(!continued.ActiveLevel()->IsDying() && !continued.ActiveLevel()->IsComplete() &&
                      continued.ActiveLevel()->GetPlayer().Grounded() && continued.MusicTrack() == "level_3_theme",
                      "The rooftop handoff left Level 3 in an invalid initial state");
            }
        }
    }
}

void TestChickenApproach(float dt)
{
    GameConfig config;
    config.invincible = true;
    auto level = CreateLevel(LevelId::Level1, config);
    auto &player = const_cast<Player &>(level->GetPlayer());
    player.Reset({2735, 1436}, config);
    level->Update(0, {}, config);
    Check(test::Near(player.Position().x, 2735), "The chicken event teleported the player");
    for (int i = 0; i < static_cast<int>(3 / dt); ++i) {
        const float before = player.Position().x;
        level->Update(dt, {.move = 1, .jump = true}, config);
        Check(std::abs(player.Position().x - before) <= config.moveSpeed * dt + 2.0f,
              "The chicken cutscene jumped to its viewing mark");
    }
    Check(std::abs(player.Position().x - 2700.0f) <= 3.0f, "The chicken cutscene did not walk to its viewing mark");
}

void TestFinalLevelTransition(float dt, float roomX)
{
    GameConfig config;
    config.gameStarted = true;
    config.highestUnlockedLevel = 3;
    Game game(config);
    game.Update(0, ClickAction(game, ActionKind::OpenLevels));
    game.Update(0, ClickAction(game, ActionKind::StartLevel, 3));
    auto *level = const_cast<Level *>(game.ActiveLevel());
    const auto *exit = level->Objects().Get("exit-lecture-hall");
    Check(exit && !exit->IsActive(), "The final seat opened before the Entity encounter");
    const auto seat = exit->Bounds();
    auto &player = const_cast<Player &>(level->GetPlayer());
    player.Reset({roomX, seat.y + seat.height - player.Bounds().height}, config);
    game.Update(0, {});
    Check(!level->IsComplete() && !config.gameCompleted, "The closed final seat bypassed the ending");
    game.TakeSettingsDirty();
    game.TakeSoundRequests();
    // No directional input: the player walks to the seat, then Enter skips credits.
    float lastX = player.Position().x;
    bool reachedSeat = false;
    bool victoryMusic = false;
    for (int i = 0; i < static_cast<int>(60 / dt) && game.Screen() == ScreenId::Playing; ++i) {
        Check(game.ActiveLevel()->Definition().id == LevelId::Level3 && !game.ActiveLevel()->IsDying(),
              "The ending left Level 3 or killed the player");
        game.Update(dt, {.confirm = true});
        victoryMusic |= game.MusicTrack() == "you_win";
        if (game.ActiveLevel()) {
            const auto x = game.ActiveLevel()->GetPlayer().Position().x;
            Check(std::abs(x - lastX) <= config.moveSpeed * dt + 2.0f, "The ending teleported the player to the seat");
            reachedSeat |= std::abs(x + player.VisualStandingBounds().width / 2 - 4475.0f) <= 3.0f;
            lastX = x;
        }
        Check(std::ranges::none_of(game.TakeSoundRequests(), [](const auto &sound) {
            return sound.id == "door_open";
        }), "The final cutscene requested a door sound");
    }
    Check(reachedSeat, "The player did not walk automatically to the seat");
    Check(victoryMusic, "Finishing or skipping credits did not request the victory track");
    Check(game.Screen() == ScreenId::MainMenu && !game.ActiveLevel() && config.gameCompleted &&
          config.highestUnlockedLevel == 3 && config.lastLevel == 3 && game.TakeSettingsDirty(),
          "The final encounter and credits did not save completion and return to the main menu");
}
}
void TestLevelAuthoring()
{
    TestLevelScripts();
    TestDialogueEvents();
    TestDialogueEffects();
    TestSpeakerTransition();
    TestAirborneCrush();
    TestDeathWorldMotion();
    TestLevel0();
    for (const int fps : {30, 60, 144}) {
        TestCampusAndRooftopProgression(1.0f / fps);
        TestRooftopFallTransitions(1.0f / fps);
        TestChickenApproach(1.0f / fps);
        for (const float x : {3815.0f, 4120.0f, 4440.0f})
            TestFinalLevelTransition(1.0f / fps, x);
    }
    std::cout << "PASS: level dialogue/events, death simulation, house checkpoints and all level handoffs at 30/60/144 FPS\n";
}
}
