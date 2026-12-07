#include "engine/audio/audio_data.h"
#include "engine/audio/audio_manager.h"
#include "engine/config/config.h"
#include "engine/resources/resources.h"
#include "levels/level_1/level_1.h"
#include "levels/level_0/level_0.h"
#include "levels/level_2/level_2.h"
#include "levels/level_3/level_3.h"
#include "test_support.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <unordered_set>

namespace rage
{
namespace
{
using test::Check;
using test::ClickAction;
using test::Near;
using test::TestDirectory;

bool HasProblem(const AudioData& data, const std::string& fragment)
{
    return std::any_of(data.Problems().begin(), data.Problems().end(),
                       [&](const std::string& problem) { return problem.find(fragment) != std::string::npos; });
}

bool Contains(const std::vector<SoundRequest>& list, const std::string& value)
{
    return std::ranges::any_of(list, [&](const SoundRequest &request) { return request.id == value; });
}

const char* sampleAudioCsv =
    "Sound ID,File Name,Category,Volume,Loops,Variants,Notes\r\n"
    "ui_click,click.wav,UI,0.8,,,\r\n"
    "player_jump,jump.wav,SFX,1,,3,\"Three takes, picked at random\"\r\n"
    "level_1_theme,level_1.ogg,Music,0.7,,,\r\n"
    "narrator_hello,,Voice,,No,,no file yet\r\n"
    ",,,,,,\r\n";

void TestAudioImport()
{
    AudioData data;
    Check(data.Parse(sampleAudioCsv, "sample") && data.Size() == 4, "Audio Data did not import every valid row");
    const auto* click = data.Find("ui_click");
    const auto* jump = data.Find("player_jump");
    const auto* theme = data.Find("level_1_theme");
    const auto* hello = data.Find("narrator_hello");
    Check(click && jump && theme && hello, "Audio lookups failed");
    Check(click->category == AudioCategory::Ui && Near(click->volume, 0.8f, 0.001f) && !click->loops,
          "UI row was not parsed");
    Check(jump->variants == 3 && jump->notes == "Three takes, picked at random", "Variants or quoted notes were not parsed");
    Check(theme->IsMusic() && theme->loops && Near(theme->volume, 0.7f, 0.001f), "Music should loop by default");
    Check(hello->category == AudioCategory::Voice && hello->fileName.empty() && hello->volume == 1,
          "A planned sound without a file should import with defaults");

    Check(VariantFileNames(*jump) == std::vector<std::string>{"jump_1.wav", "jump_2.wav", "jump_3.wav"},
          "Variant file names are wrong");
    Check(VariantFileNames(*click) == std::vector<std::string>{"click.wav"} && VariantFileNames(*hello).empty(),
          "Single or missing file names are wrong");
    SoundData folder;
    folder.fileName = "my.folder/rain";
    folder.variants = 2;
    Check(VariantFileNames(folder) == std::vector<std::string>{"my.folder/rain_1", "my.folder/rain_2"},
          "A dot in a folder name was treated as an extension");
    folder.fileName = "sfx/player/death_variation_1.mp3 | sfx/player/death_variation_2.wav";
    Check(VariantFileNames(folder) == std::vector<std::string>{"sfx/player/death_variation_1.mp3", "sfx/player/death_variation_2.wav"},
          "Explicit variants with mixed formats were not resolved");

    Check(Near(EffectiveVolume(*click, 0.5f), 0.4f, 0.001f) && EffectiveVolume(*jump, 2.0f) == 1,
          "Row and category volumes did not combine and clamp");
}

void TestAudioValidation()
{
    AudioData data;
    const bool clean = data.Parse(
        "Sound ID,File Name,Category,Volume,Loops,Variants,Notes\n"
        "good,good.wav,SFX,0.5,,,\n"
        "good,other.wav,SFX,,,,\n"
        ",nameless.wav,SFX,,,,\n"
        "loud,loud.wav,Explosion,loud,maybe,0,\n"
        "too_loud,too_loud.wav,SFX,1.5,,x,\n"
        "theme,theme.ogg,Music,,,2,\n"
        "Bad-Name,bad.wav,SFX,,,,\n",
        "invalid");
    Check(!clean && data.Size() == 5, "Invalid rows were not reported, or valid rows were lost");
    Check(data.Find("good")->fileName == "good.wav", "A duplicate replaced the first row");
    const auto* loud = data.Find("loud");
    Check(loud->category == AudioCategory::Sfx && loud->volume == 1 && !loud->loops && loud->variants == 1,
          "Invalid values did not fall back to defaults");
    Check(data.Find("too_loud")->volume == 1, "An out-of-range volume was not clamped");
    Check(data.Find("theme")->variants == 1, "Music variants were not ignored");
    for (const char* fragment : {"duplicate", "Sound ID is blank", "Category", "Volume", "Loops", "Variants",
                                 "music cannot have variants", "lowercase"})
        Check(HasProblem(data, fragment), "An invalid audio value was not reported");

    AudioData renamed;
    renamed.Parse("Sound ID,File Name,Kind,Volume,Loops,Variants,Notes\nbeep,beep.wav,UI,,,,\n");
    Check(renamed.Find("beep")->category == AudioCategory::Ui && HasProblem(renamed, "column C"),
          "A renamed header was not read by position");
    AudioData noIds;
    // Column A holds another known header, so Sound ID can't be guessed by position.
    Check(!noIds.Parse("File Name,Category\nbeep.wav,SFX\n") && noIds.Size() == 0, "Missing Sound ID column should import nothing");
    AudioData missing;
    Check(!missing.LoadFile("definitely/not/here/audio_data.csv") && missing.Size() == 0 && !missing.Problems().empty(),
          "A missing Audio Data file should be reported, not thrown");
}

void TestAudioSettings()
{
    TestDirectory directory;
    const auto file = directory.path / "audio.yaml";
    {
        std::ofstream output(file);
        output << "audio:\n  master_volume: 0.6\n  muted: false\n  music_volume: 0.3\n  sfx_volume: 0.9\n";
    }
    ConfigStore store;
    Check(store.values.musicVolume == 0.8f && store.values.sfxVolume == 1.0f, "Default music/SFX volumes are wrong");
    Check(store.Load(file) && Near(store.values.musicVolume, 0.3f, 0.001f) && Near(store.values.sfxVolume, 0.9f, 0.001f),
          "Music/SFX volumes were not loaded");
    const auto saved = directory.path / "saved.yaml";
    Check(store.Save(saved), "Settings save failed");
    ConfigStore reloaded;
    Check(reloaded.Load(saved) && Near(reloaded.values.musicVolume, 0.3f, 0.001f) && Near(reloaded.values.sfxVolume, 0.9f, 0.001f),
          "Music/SFX volumes did not survive a save");
}

// A level with no stage behaviour, so the test depends only on Level 0's layout.
class SoundTestLevel final : public Level
{
public:
    explicit SoundTestLevel(const LevelDefinition& definition) : Level(definition) {}
    using Level::MutablePlayer;
    using Level::RequestSound;
    using Level::Die;
    using Level::StartObjectFall;
    using Level::Say;
};

void TestSoundRequests()
{
    GameConfig config;
    Game game(config);
    Check(game.MusicTrack() == menuMusic && game.TakeSoundRequests().empty() && !game.IsLevelPaused(),
          "Menus should play the menu theme and request no sounds");
    game.Update(0, ClickAction(game, ActionKind::StartLevel, static_cast<int>(LevelId::Level0)));
    if (game.Screen() == ScreenId::ModeSelect)
        game.Update(0, ClickAction(game, ActionKind::ChooseMode, static_cast<int>(GameMode::Regular)));
    Check(game.MusicTrack().empty() && !game.IsLevelPaused(), "Level 0 music must wait for stamina recovery");
    game.Update(0, {.pause = true});
    Check(game.IsLevelPaused() && game.MusicTrack() == "pause_theme", "Pause should switch to its looping theme");

    const LevelDefinition& definition = Level0Definition();
    SoundTestLevel level(definition);
    level.Reset(config);
    level.Update(1.0f / 60, {}, config);
    Check(level.TakeSoundRequests().empty(), "Appearing at the spawn point requested a sound");
    for (int i = 0; i < 60; ++i) level.Update(1.0f / 60, {}, config);
    level.TakeSoundRequests();
    Check(level.GetPlayer().Grounded(), "Level 0's spawn should rest on the floor");

    level.Update(1.0f / 60, {.jump = true}, config);
    Check(Contains(level.TakeSoundRequests(), playerSounds::jump), "Jumping did not request the jump sound");
    bool landed = false;
    for (int i = 0; i < 240 && !landed; ++i)
    {
        level.Update(1.0f / 60, {}, config);
        landed = Contains(level.TakeSoundRequests(), playerSounds::land);
    }
    Check(landed, "Landing did not request the land sound");
    Check(level.TakeSoundRequests().empty(), "Sound requests were not cleared after being taken");

    // Being put back at the spawn mid-jump (a respawn or script) is not a landing.
    level.Update(1.0f / 60, {.jump = true}, config);
    for (int i = 0; i < 10; ++i) level.Update(1.0f / 60, {}, config);
    level.TakeSoundRequests();
    level.MutablePlayer().Reset(definition.spawn);
    for (int i = 0; i < 5; ++i) level.Update(1.0f / 60, {}, config);
    Check(!Contains(level.TakeSoundRequests(), playerSounds::land), "A teleport to the spawn was reported as a landing");

    level.RequestSound("door_creak");
    level.RequestSound("");
    Check(level.TakeSoundRequests() == std::vector<SoundRequest>{{"door_creak"}}, "Scripted sound requests failed");
    Check(level.MusicTrack() == "level_0_theme", "Default level music ID is wrong");
}

void TestPackagedAudio()
{
    const auto directory = FindResourceDirectory();
    AudioData data;
    Check(data.LoadFile(directory / audioDataPath), "Packaged audio registry has invalid rows");
    std::unordered_set<std::string> registered;
    for (const auto *sound : data.All()) {
        if (sound->IsMusic()) Check(sound->loops == (sound->soundId != "you_lose" && sound->soundId != "you_win"),
                                   "Packaged themes should loop; victory and loss cues should play once");
        for (const auto &name : VariantFileNames(*sound)) {
            Check(std::filesystem::exists(directory / "audio" / name), "A registered audio file does not exist");
            registered.insert(name);
        }
    }
    // A resource copy can retain removed assets. Audit source assets when available.
    const auto sourceAudio = std::filesystem::path(__FILE__).parent_path().parent_path() / "resources/audio";
    const auto inventory = std::filesystem::is_directory(sourceAudio) ? sourceAudio : directory / "audio";
    for (const auto &entry : std::filesystem::recursive_directory_iterator(inventory)) {
        const auto extension = entry.path().extension().string();
        if (extension != ".mp3" && extension != ".wav" && extension != ".ogg") continue;
        const auto name = std::filesystem::relative(entry.path(), inventory).generic_string();
        Check(registered.contains(name), "A supplied audio asset was omitted from the registry");
    }
    const auto fallback = VariantFileNames(*data.Find(playerSounds::death));
    Check(fallback.size() == 2 && fallback[0].ends_with("death_variation_1.mp3") && fallback[1].ends_with("death_variation_2.wav"),
          "Fallback deaths must choose between both supplied variations");
    for (const auto id : {playerSounds::jump, playerSounds::superJump, playerSounds::footstep}) {
        const auto *row = data.Find(id);
        Check(row && row->category == AudioCategory::Sfx && row->volume > 0 && row->volume <= 0.3f,
              "Player movement effects should have quiet SFX volume defaults");
    }
    const auto *footsteps = data.Find(playerSounds::footstep);
    Check(footsteps->variants == 2 && VariantFileNames(*footsteps) ==
          std::vector<std::string>{"sfx/player/footstep_1.mp3", "sfx/player/footstep_2.mp3"},
          "Footsteps must choose randomly between the two split files");

    Check(SoundEnvelopeGain(0, 4, 1, -1) == 0 && SoundEnvelopeGain(1, 4, 1, -1) == 1 &&
          Near(SoundEnvelopeGain(0.5f, 4, 1, -1), 0.5f) && Near(SoundEnvelopeGain(2.5f, 4, 1, -1), 0.5f) &&
          SoundEnvelopeGain(4, 4, 1, -1) == 0, "Speedy car must peak at one second and fade to silence");
}

void TestDeathCues()
{
    GameConfig config;
    SoundTestLevel level(Level0Definition());
    for (const auto &[source, cue] : {std::pair{"bedroom-trip", "death_trip"}, {"entity-backtrack", "death_entity_jumpscare"},
                                    {"fireball-0", "death_fire"}, {"hearth-embers", "death_fire"},
                                    {"traffic-0", "player_death"}, {"live-wire-0", "death_electric"}, {"fall", "player_death"},
                                    {"vent-anvil", "death_anvil"}, {"hall-light", "player_death"}, {"star-0", "death_star"}}) {
        level.Reset(config);
        level.TakeSoundRequests();
        level.Die(source);
        level.Die(source);
        level.Update(0, {}, config);
        const auto requests = level.TakeSoundRequests();
        Check(std::ranges::count_if(requests, [&](const SoundRequest &r) { return r.id == cue; }) == 1,
              "A death cue was missing or duplicated");
        if (std::string_view(cue) != "player_death")
            Check(!Contains(requests, "player_death"), "A specific death also requested a generic death cue");
        if (std::string_view(source) == "live-wire-0") {
            const auto shock = std::ranges::find_if(requests, [](const auto &r) { return r.id == "death_electric"; });
            Check(shock->maxSeconds == 1.5f && shock->fadeOutSeconds == 0.15f, "Electric death must fade and stop within 1.5 seconds");
        }
        level.Update(2.1f, {}, config);
        const auto respawn = level.TakeSoundRequests();
        const auto stop = std::ranges::find_if(respawn, [](const auto& r) { return r.action == SoundAction::StopEffects; });
        const auto cueAt = std::ranges::find_if(respawn, [](const auto& r) { return r.id == "respawn"; });
        Check(stop != respawn.end() && cueAt != respawn.end() && stop < cueAt,
              "Respawning did not stop previous effects before playing its new cue");
    }
    level.Reset(config);
    Check(level.StartObjectFall("vent-anvil"), "Anvil test fixture did not fall");
    Check(!Contains(level.TakeSoundRequests(), "death_anvil"), "Falling alone must not play the anvil death sound");
    SoundTestLevel school(Level3Definition());
    school.Reset(config);
    school.Die("drop-1");
    Check(Contains(school.TakeSoundRequests(), "death_anvil"), "Anvil deaths with generic object IDs lost their specific cue");
}

void TestMovementAudio()
{
    GameConfig config;
    auto definition = Level0Definition();
    definition.world = {0, 0, 10000, 1000};
    definition.spawn = {100, 650 - config.standingHeight};
    definition.sprites.clear();
    definition.objects = {{.id = "floor", .type = ObjectType::Static, .collision = CollisionType::Solid,
                           .position = {0, 650}, .size = {10000, 50}}};
    SoundTestLevel level(definition);
    constexpr float tick = 1.0f / 60;
    level.Reset(config);
    // Takeoff can happen on the first update, even without a prior grounded frame.
    level.Update(tick, {.jump = true}, config);
    auto requests = level.TakeSoundRequests();
    Check(Contains(requests, playerSounds::jump) && !Contains(requests, playerSounds::superJump),
          "A normal takeoff did not use only its normal jump cue");

    level.Reset(config);
    level.Update(0, {}, config);
    level.Update(tick, {.jump = true, .duck = true}, config);
    requests = level.TakeSoundRequests();
    Check(std::ranges::count_if(requests, [](const auto &r) { return r.id == playerSounds::superJump; }) == 1 &&
          !Contains(requests, playerSounds::jump), "A super jump did not use exactly one distinct cue");
    for (int i = 0; i < 5; ++i) level.Update(tick, {.move = 1, .jump = true, .duck = true}, config);
    requests = level.TakeSoundRequests();
    Check(!Contains(requests, playerSounds::superJump) && !Contains(requests, playerSounds::jump) &&
          !Contains(requests, playerSounds::footstep), "Held airborne inputs repeated movement cues");

    level.Reset(config);
    level.MutablePlayer().EmptyStamina();
    level.Update(tick, {.jump = true, .duck = true}, config);
    requests = level.TakeSoundRequests();
    Check(!Contains(requests, playerSounds::jump) && !Contains(requests, playerSounds::superJump),
          "An unaffordable jump played a takeoff cue");

    level.Reset(config);
    level.Update(0, {}, config);
    level.MutablePlayer().Bounce({100, -300});
    level.Update(tick, {}, config);
    requests = level.TakeSoundRequests();
    Check(!Contains(requests, playerSounds::jump) && !Contains(requests, playerSounds::superJump) &&
          !Contains(requests, playerSounds::footstep), "A scripted bounce played walking or jump cues");

    for (const int fps : {30, 60, 144}) {
        const float dt = 1.0f / fps;
        level.Reset(config);
        level.Update(0, {}, config);
        level.TakeSoundRequests();
        int footsteps = 0;
        for (int i = 0; i < fps; ++i) {
            level.Update(dt, {.move = 1}, config);
            const auto sounds = level.TakeSoundRequests();
            footsteps += std::ranges::count_if(sounds, [](const auto &r) { return r.id == playerSounds::footstep; });
        }
        Check(footsteps >= 3 && footsteps <= 8, "Walking footsteps were missing or repeated every frame");
        for (int i = 0; i < fps; ++i) level.Update(dt, {}, config);
        Check(!Contains(level.TakeSoundRequests(), playerSounds::footstep), "Stopping or coasting continued footsteps");
        level.MutablePlayer().SetPosition({900, definition.spawn.y});
        level.Update(0, {}, config);
        Check(!Contains(level.TakeSoundRequests(), playerSounds::footstep), "A teleport played a footstep");
    }
    level.Reset(config);
    level.Update(0, {}, config);
    for (int i = 0; i < 60; ++i) level.Update(tick, {.move = 1, .duck = true}, config);
    requests = level.TakeSoundRequests();
    const auto crouchSteps = std::ranges::count_if(requests, [](const auto &r) { return r.id == playerSounds::footstep; });
    Check(crouchSteps > 0 && crouchSteps < 3, "Crouching did not slow the footstep cadence");

    level.Reset(config);
    level.MutablePlayer().SetPosition({definition.world.width - config.standingWidth, definition.spawn.y});
    level.Update(0, {}, config);
    for (int i = 0; i < 30; ++i) level.Update(tick, {.move = 1}, config);
    Check(!Contains(level.TakeSoundRequests(), playerSounds::footstep), "Pushing against a wall played footsteps");
}

void TestMenuAudio()
{
    GameConfig config;
    config.gameStarted = true;
    config.unlockAllLevels = true;
    Game game(config);
    auto input = ClickAction(game, ActionKind::OpenLevels);
    input.click = false;
    input.mouseMoved = true;
    game.Update(0, input);
    Check(Contains(game.TakeSoundRequests(), "ui_highlight"), "Entering a menu button did not highlight");
    input.mouseMoved = false;
    game.Update(0, input);
    Check(game.TakeSoundRequests().empty(), "A stationary pointer repeated its highlight");
    input.click = true;
    game.Update(0, input);
    Check(Contains(game.TakeSoundRequests(), "ui_click") && game.MusicTrack() == "level_select_theme", "Level selection click/music missing");
    game.Update(0, ClickAction(game, ActionKind::StartLevel, 2));
    if (game.Screen() == ScreenId::ModeSelect)
        game.Update(0, ClickAction(game, ActionKind::ChooseMode, static_cast<int>(GameMode::Regular)));
    Check(Contains(game.TakeSoundRequests(), "ui_start_game"), "Starting a level did not request its cue");
    const auto *exit = game.ActiveLevel()->Objects().Get("exit-level2");
    Check(exit != nullptr, "Test level exit missing");
    const_cast<Player &>(game.ActiveLevel()->GetPlayer()).Reset(exit->Position(), config);
    game.Update(0, {});
    const auto handoffSounds = game.TakeSoundRequests();
    Check(game.ActiveLevel()->Definition().id == LevelId::Level3 && !Contains(handoffSounds, "door_open") &&
          !Contains(handoffSounds, "ui_start_game"), "The roof fall played an unwanted door or menu cue");
    game.Update(0, {.pause = true});
    Check(game.MusicTrack() == "pause_theme" && Contains(game.TakeSoundRequests(), "ui_pause"), "Pause audio missing");
    game.Update(0, ClickAction(game, ActionKind::OpenSettings));
    game.TakeSoundRequests();
    for (const auto &item : game.Navigation().Items()) {
        const auto *slider = std::get_if<SliderItem>(&item);
        if (!slider) continue;
        const auto b = slider->slider.Bounds();
        const Vector2 pointer{b.x + b.width / 2, b.y + b.height / 2};
        game.Update(0, {.mouse = pointer, .click = true, .mouseDown = true});
        Check(game.TakeSoundRequests().empty(), "Pressing a slider should be silent");
        game.Update(0, {.mouse = {pointer.x + 10, pointer.y}, .mouseMoved = true, .mouseDown = true});
        Check(!Contains(game.TakeSoundRequests(), "ui_click"), "Dragging repeated the click");
        game.Update(0, {.mouse = {-10, -10}});
        Check(game.TakeSoundRequests() == std::vector<SoundRequest>{{"ui_enable"}}, "Releasing a slider outside its bounds must play enable exactly once");
        game.Update(0, {});
        Check(game.TakeSoundRequests().empty(), "Slider release feedback repeated");
        // A press/release at the current value still gives one release cue.
        game.Update(0, {.mouse = pointer, .click = true, .mouseDown = true});
        game.TakeSoundRequests();
        game.Update(0, {.mouse = pointer});
        Check(game.TakeSoundRequests() == std::vector<SoundRequest>{{"ui_enable"}}, "A stationary slider release was silent");
        break;
    }
    game.Update(0, {.back = true});
    game.Update(0, ClickAction(game, ActionKind::MainMenu));
    game.Update(0, ClickAction(game, ActionKind::ConfirmMainMenu));
    Check(!Contains(game.TakeSoundRequests(), "ui_fade_to_menu"), "Disabled transition cue still played");
}

void TestTrafficAudio()
{
    GameConfig config;
    Level1 level;
    level.Reset(config);
    auto &player = const_cast<Player &>(level.GetPlayer());
    const auto car = level.Objects().Get("car-1")->Bounds();
    player.SetPosition({car.x + car.width + 40, car.y});
    const auto near = level.SceneSounds();
    Check(near.size() == 1 && near[0].id == "car_near_player" && near[0].volume > 0, "Nearby ordinary traffic was silent");
    player.SetPosition({car.x, car.y - 700});
    Check(level.SceneSounds().empty(), "Distant traffic was audible");
    bool speedingCue = false;
    bool distantSpeeder = false;
    float previousX = level.Objects().Get("car-5")->Bounds().x;
    for (int i = 0; i < 600 && !speedingCue; ++i) {
        // Keep this test above the road while real traffic advances.
        player.Reset({900, 1180}, config);
        level.Update(1.0f / 60, {}, config);
        const auto car = level.Objects().Get("car-5")->Bounds();
        const float speed = (previousX - car.x) * 60;
        const float dx = car.x + car.width / 2 - player.Bounds().x - player.Bounds().width / 2;
        const auto requests = level.TakeSoundRequests();
        if (speed > 0 && dx > speed * 1.75f) {
            distantSpeeder = true;
            Check(!Contains(requests, "spawn_speedy_car"), "Distant green car played its cue at spawn");
        }
        for (const auto &request : requests)
            if (request.id == "spawn_speedy_car") {
                speedingCue = true;
                Check(speed > 0 && dx / speed > 1.5f && dx / speed <= 1.76f && request.fadeInSeconds <= 0.15f && request.fadeOutSeconds == -1,
                      "Green car cue was not aligned with the approaching car");
            }
        previousX = car.x;
    }
    Check(speedingCue && distantSpeeder, "Green car proximity test never observed a full approach");
}

void TestMusicLifecycle()
{
    GameConfig config;
    Level0 tutorial;
    tutorial.Reset(config);
    Check(tutorial.MusicTrack().empty(), "Sleeping tutorial played music");
    tutorial.Update(0.81f, {}, config);
    for (int i = 0; i < 8; ++i) tutorial.Update(0.01f, {.interact = true}, config);
    tutorial.Update(9.9f, {}, config);
    Check(tutorial.MusicTrack().empty(), "Tutorial music began during stamina recovery");
    tutorial.Update(0.2f, {}, config);
    Check(tutorial.MusicTrack() == "level_0_theme", "Tutorial music did not start after stamina recovery");
    tutorial.ResumeAt(TutorialCheckpoint::Garage);
    Check(tutorial.MusicTrack() == "level_0_theme", "A tutorial checkpoint incorrectly repeated the music delay");

    config.unlockAllLevels = true;
    config.gameStarted = true;
    Game game(config);
    game.Update(0, ClickAction(game, ActionKind::OpenLevels));
    game.Update(0, ClickAction(game, ActionKind::StartLevel, 1));
    if (game.Screen() == ScreenId::ModeSelect)
        game.Update(0, ClickAction(game, ActionKind::ChooseMode, static_cast<int>(GameMode::Regular)));
    auto &player = const_cast<Player &>(game.ActiveLevel()->GetPlayer());
    player.RecordDamageSource("traffic-0");
    player.Kill();
    game.Update(0, {});
    Check(game.ActiveLevel()->IsDying() && game.MusicTrack().empty(), "Death did not request immediate music silence");
    game.Update(0, {.pause = true});
    Check(game.MusicTrack().empty(), "Pause restarted music during a death");
    game.Update(0, {.pause = true});
    game.Update(2.1f, {});
    Check(!game.ActiveLevel()->IsDying() && game.MusicTrack() == "level_1_theme", "Respawn did not restore the level theme");
}

void TestWireAndBirdAudio()
{
    GameConfig config;
    Level1 road;
    road.Reset(config);
    auto &player = const_cast<Player &>(road.GetPlayer());
    const auto electrified = [&] {
        const auto sounds = road.SceneSounds();
        return std::ranges::any_of(sounds, [](const SceneSound &s) { return s.id == "electric_wire"; });
    };
    // Just left of wire 1; the other wires are outside hearing range.
    for (int i = 0; i < 50; ++i) {
        player.Reset({3730, 650}, config);
        road.Update(1.0f / 60, {}, config);
    }
    Check(!electrified(), "Unpowered nearby wire made electricity noise");
    for (int i = 0; i < 35; ++i) {
        player.Reset({3730, 650}, config);
        road.Update(1.0f / 60, {}, config);
    }
    Check(electrified(), "Electrified nearby wire was silent");
    for (int i = 0; i < 65; ++i) {
        player.Reset({3730, 650}, config);
        road.Update(1.0f / 60, {}, config);
    }
    Check(!electrified(), "Wire ambience remained after power switched off");

    Level2 stairs;
    stairs.Reset(config);
    const_cast<Player &>(stairs.GetPlayer()).Reset({250, 1200}, config);
    stairs.Update(1.0f / 60, {}, config);
    Check(Contains(stairs.TakeSoundRequests(), "goose_honk"), "Level 2 bird contact did not honk");
}

void TestDialogueAudio()
{
    GameConfig config;
    config.invincible = true;
    auto definition = Level0Definition();
    definition.intro = {};
    definition.introOptions.clear();
    SoundTestLevel level(definition);
    for (const int fps : {30, 60, 144}) {
        for (const float speed : {40.0f, 120.0f}) {
            config.charactersPerSecond = speed;
            level.Reset(config);
            level.Say({.text = std::string(200, 'a')}, DialoguePolicy::Interrupt);
            int blips = 0;
            for (int i = 0; i < fps; ++i) {
                level.Update(1.0f / fps, {}, config);
                const auto sounds = level.TakeSoundRequests();
                blips += std::ranges::count_if(sounds, [](const auto &s) { return s.id == "blip_entity"; });
                Check(!Contains(sounds, "blip_player"), "Entity dialogue used the player voice");
            }
            Check(blips >= 8 && blips <= 10, "Dialogue blips did not keep a restrained cadence across frame rates");
        }
    }
    config.charactersPerSecond = 40;
    level.Reset(config);
    level.Say({.text = "Player speaking", .speaker = "You", .startDelay = 0.5f}, DialoguePolicy::Interrupt);
    level.Update(0.49f, {}, config);
    Check(level.TakeSoundRequests().empty(), "Delayed dialogue blipped before printing");
    level.Update(0.1f, {}, config);
    const auto playerLine = level.TakeSoundRequests();
    Check(Contains(playerLine, "blip_player") && !Contains(playerLine, "blip_entity"), "Player dialogue used the wrong voice");
    level.Say({.text = "Entity speaking"}, DialoguePolicy::Interrupt);
    level.Update(0.2f, {}, config);
    Check(level.TakeSoundRequests().empty(), "Outgoing speaker fade printed a blip");
    level.Update(0.1f, {}, config);
    Check(Contains(level.TakeSoundRequests(), "blip_entity"), "New speaker failed to resume its voice after fading");
    level.Say({.text = " \n\t "}, DialoguePolicy::Interrupt);
    level.Update(1, {}, config);
    Check(level.TakeSoundRequests().empty(), "Whitespace printed dialogue blips");
    level.Say({.text = "Instant text", .speedMultiplier = 0}, DialoguePolicy::Interrupt);
    level.Update(0.1f, {}, config);
    Check(level.TakeSoundRequests().empty(), "Instant dialogue played a blip burst");
    level.Say({.text = "Changing preference to instant"}, DialoguePolicy::Interrupt);
    config.charactersPerSecond = 0;
    level.Update(0.1f, {}, config);
    Check(level.TakeSoundRequests().empty(), "Switching to instant text printed a blip burst");
}

void TestRemainingLevelAudio()
{
    GameConfig config;
    config.invincible = true;
    config.charactersPerSecond = 0;
    Level3 school;
    school.Reset(config);
    auto &student = const_cast<Player &>(school.GetPlayer());
    const auto book = school.Objects().Get("book-1")->CollisionBounds();
    student.Reset({book.x, book.y - student.StandingBounds().height}, config);
    for (int i = 0; i < 10; ++i) school.Update(0.1f, {}, config);
    const auto bookSounds = school.TakeSoundRequests();
    Check(std::ranges::count_if(bookSounds, [](const auto &s) { return s.id == "book_break"; }) == 1,
          "A book did not request exactly one break when it fell");

    Level1 road;
    road.Reset(config);
    auto &player = const_cast<Player &>(road.GetPlayer());
    const auto spring = road.Objects().Get("road-edge-spring")->Bounds();
    player.Reset({spring.x + 5, spring.y - player.StandingBounds().height}, config);
    road.Update(0.1f, {}, config);
    Check(Contains(road.TakeSoundRequests(), "spring"), "The road spring bounce was silent");
    road.Reset(config);
    player.Reset({3850, 650}, config);
    road.Update(0, {}, config);
    Check(Contains(road.TakeSoundRequests(), "star_warning"), "A falling star did not play its advance audio cue");
    road.Update(0, {}, config);
    Check(!Contains(road.TakeSoundRequests(), "star_warning"), "A pending star drop repeated its audio cue");
}

void TestVictoryAudio()
{
    for (const bool skip : {false, true}) {
        GameConfig config;
        config.gameStarted = true;
        config.highestUnlockedLevel = 3;
        config.charactersPerSecond = 0;
        Game game(config);
        game.Update(0, ClickAction(game, ActionKind::OpenLevels));
        game.Update(0, ClickAction(game, ActionKind::StartLevel, 3));
        auto &player = const_cast<Player &>(game.ActiveLevel()->GetPlayer());
        const auto seat = game.ActiveLevel()->Objects().Get("exit-lecture-hall")->Bounds();
        player.Reset({4120, seat.y + seat.height - player.Bounds().height}, config);
        for (int i = 0; i < 1500 && game.MusicTrack() != "you_win"; ++i)
            game.Update(0.1f, {.confirm = skip});
        Check(game.Screen() == ScreenId::Playing && game.MusicTrack() == "you_win",
              "Natural or skipped credits failed to switch from Level 3 music to victory");
        game.Update(1.1f, {});
        test::FinishCredits(game);
        Check(game.MusicTrack() == menuMusic, "The menu did not request its theme after credits");
    }
}
}

void TestAudioData()
{
    TestAudioImport();
    TestAudioValidation();
    TestAudioSettings();
    TestSoundRequests();
    TestMovementAudio();
    TestPackagedAudio();
    TestDeathCues();
    TestMenuAudio();
    TestTrafficAudio();
    TestMusicLifecycle();
    TestWireAndBirdAudio();
    TestDialogueAudio();
    TestRemainingLevelAudio();
    TestVictoryAudio();
    std::cout << "PASS: Audio Data import/validation, variants, volumes, settings and level sound requests\n";
}

// Needs a raylib window and an audio device; skipped cleanly without speakers.
void TestAudioPlayback()
{
    if (!IsAudioDeviceReady())
    {
        std::cout << "SKIP: audio playback (no audio device)\n";
        return;
    }
    TestDirectory fixture;
    std::filesystem::create_directories((fixture.path / audioDataPath).parent_path());
    std::filesystem::create_directories(fixture.path / sfxFolder);
    std::filesystem::create_directories(fixture.path / musicFolder);
    {
        std::ofstream csv(fixture.path / audioDataPath, std::ios::binary);
        csv << "Sound ID,File Name,Category,Volume,Loops,Variants,Notes\r\n"
               "beep,beep.wav,SFX,1,,,\r\n"
               "multi,multi.wav,SFX,1,,2,\r\n"
               "theme,loop.wav,Music,1,Yes,,\r\n"
               "victory,beep.wav,Music,1,No,,\r\n"
               "silent,,SFX,,,,\r\n"
               "missing,nope.wav,SFX,,,,\r\n";
    }
    // Generated test tones: a 440 Hz sine wave, 16-bit mono.
    const auto writeTone = [&](const std::filesystem::path& path, float seconds) {
        const unsigned int sampleRate = 22050;
        std::vector<short> samples(static_cast<std::size_t>(sampleRate * seconds));
        for (std::size_t i = 0; i < samples.size(); ++i)
            samples[i] = static_cast<short>(8000 * std::sin(2 * 3.14159265 * 440 * static_cast<double>(i) / sampleRate));
        Wave wave{static_cast<unsigned int>(samples.size()), sampleRate, 16, 1, samples.data()};
        return ExportWave(wave, path.string().c_str());
    };
    Check(writeTone(fixture.path / sfxFolder / "beep.wav", 0.5f) && writeTone(fixture.path / sfxFolder / "multi_1.wav", 0.5f) &&
          writeTone(fixture.path / sfxFolder / "multi_2.wav", 0.5f) && writeTone(fixture.path / musicFolder / "loop.wav", 1.0f),
          "Could not create audio fixtures");

    AudioManager incremental;
    incremental.BeginLoad(fixture.path, "multi");
    Check(incremental.RowsLoaded() == 0 && incremental.RowsToLoad() == 6 && !incremental.IsLoaded("beep"),
          "Incremental audio startup loaded all sounds eagerly");
    incremental.LoadNext();
    Check(incremental.IsLoaded("multi") && !incremental.IsLoaded("beep"), "Startup sound was not prioritized");
    for (int i = 0; i < 5; ++i) incremental.LoadNext();
    Check(incremental.RowsLoaded() == 6 && incremental.IsLoaded("beep") && incremental.IsLoaded("multi"),
          "Incremental audio startup failed to load the fixture sounds");
    incremental.Unload();

    Resources resources(fixture.path);
    auto& audio = resources.Audio();
    Check(audio.Data().Size() == 6 && audio.Data().Problems().empty(), "Fixture Audio Data did not load cleanly");
    Check(audio.IsLoaded("beep") && audio.IsLoaded("multi") && !audio.IsLoaded("silent") && !audio.IsLoaded("missing"),
          "Audio files were not loaded, or missing files were not left silent");

    audio.Play("beep");
    Check(audio.IsPlaying("beep"), "A sound effect did not play");
    for (int i = 0; i < AudioManager::voicesPerSound * 2; ++i) audio.Play("beep"); // More than the voices: must not fail.
    audio.Play("multi");
    Check(audio.IsPlaying("multi"), "A sound with variants did not play");
    audio.Play("silent");
    audio.Play("missing");
    audio.Play("no_such_sound"); // All three stay silent without crashing.

    audio.PlayMusic("theme", 0);
    audio.Update(1.0f / 60);
    Check(audio.CurrentMusic() == "theme" && audio.IsMusicPlaying(), "Music did not start");
    audio.PlayMusic("theme", 0); // Same track: must keep playing, not restart.
    Check(audio.IsMusicPlaying(), "Asking for the current track stopped it");

    audio.SetPaused(true);
    Check(!audio.IsPlaying("beep") && !audio.IsPlaying("multi") && audio.IsMusicPlaying(),
          "Pausing should stop sound effects but keep (ducked) music");
    audio.SetPaused(false);

    audio.SetSceneSounds({{"beep", 0.7f}});
    audio.Update(0.1f);
    Check(audio.IsPlaying("beep"), "Scene-owned audio did not start");
    audio.SetSceneSounds({});
    audio.Update(0.2f);
    Check(!audio.IsPlaying("beep"), "Released scene audio did not fade out and stop");
    audio.SetSceneSounds({{"beep", 1}});
    audio.Update(0.1f);
    audio.SetPaused(true);
    Check(!audio.IsPlaying("beep"), "Pausing did not silence scene audio");
    audio.Play("beep");
    Check(audio.IsPlaying("beep"), "Menu sounds could not play while paused");
    audio.SetPaused(false);

    audio.Play("beep");
    audio.Play("multi");
    audio.SetSceneSounds({{"beep", 1}});
    audio.Update(0.1f);
    audio.StopEffects();
    Check(!audio.IsPlaying("beep") && !audio.IsPlaying("multi") && audio.IsMusicPlaying(),
          "Respawn cleanup left one-shots or loops playing, or stopped music");

    audio.StopMusic(0);
    audio.Update(1.0f / 60);
    Check(audio.CurrentMusic().empty() && !audio.IsMusicPlaying(), "Music did not stop");
    audio.PlayMusic("theme", 0);
    audio.StopMusic(1);
    Check(audio.IsMusicPlaying(), "Music fade test did not retain the outgoing stream");
    audio.StopMusic(0);
    Check(!audio.IsMusicPlaying(), "Immediate music stop left an outgoing stream playing");
    audio.PlayMusic("theme", 0);
    Check(audio.CurrentMusic() == "theme" && audio.IsMusicPlaying(), "The same theme could not restart after a death cut");
    audio.StopMusic(0);
    audio.SetPaused(true);
    audio.SetPaused(false);
    audio.Play("beep", 0, 0.05f, 0.15f);
    audio.Update(0.1f);
    Check(audio.IsPlaying("beep"), "Limited cue stopped before its cutoff");
    audio.Update(0.051f);
    Check(!audio.IsPlaying("beep"), "Limited cue played past its cutoff");
    audio.SetSceneSounds({{"beep", 1, 0}});
    audio.Update(0);
    Check(audio.IsPlaying("beep"), "Immediate clucking-style loop did not start");
    audio.SetSceneSounds({});
    audio.Update(0);
    Check(!audio.IsPlaying("beep"), "Released clucking-style loop continued after takeoff");

    audio.PlayMusic("theme", 0);
    // Keep this short fixture's stream buffers small even on 192 kHz audio devices.
    SetAudioStreamBufferSizeDefault(1024);
    audio.PlayMusic("victory", 0.1f);
    SetAudioStreamBufferSizeDefault(0);
    Check(audio.CurrentMusic() == "victory" && audio.IsMusicPlaying(), "Victory cue did not crossfade in");
    audio.PlayMusic("theme", 0, "victory");
    Check(audio.CurrentMusic() == "victory", "Menu music interrupted the victory cue");
    for (int i = 0; i < 150 && audio.CurrentMusic() == "victory"; ++i) {
        WaitTime(0.01);
        audio.Update(0.01f);
        audio.PlayMusic("theme", 0, "victory");
    }
    Check(audio.CurrentMusic() == "theme" && audio.IsMusicPlaying(), "Menu music did not resume after the victory cue ended");
    {
        Resources startup(FindResourceDirectory(), true);
        Check(!startup.Ready() && startup.Audio().RowsLoaded() == 1 && startup.Audio().IsLoaded("chicken_clucking"),
              "Loading-screen clucking was not ready before the remaining resources");
        AudioManager packaged;
        const auto directory = FindResourceDirectory();
        packaged.Load(directory);
        for (const auto *row : packaged.Data().All()) {
            if (row->fileName.empty()) continue;
            if (row->IsMusic()) {
                packaged.PlayMusic(row->soundId, 0);
                packaged.Update(0);
                Check(packaged.IsMusicPlaying(), "A supplied music file could not stream");
            } else {
                Check(packaged.IsLoaded(row->soundId), "A supplied effect could not load");
                if (VariantFileNames(*row).size() > 1)
                    for (const auto &file : VariantFileNames(*row)) {
                        const auto wave = LoadWave((directory / "audio" / file).string().c_str());
                        const bool valid = IsWaveValid(wave);
                        if (valid) UnloadWave(wave);
                        Check(valid, "An audio variation could not decode");
                    }
            }
        }
    }
    std::cout << "PASS: audio playback (sound effects, voices, variants, music, pause and missing files)\n";
}
}
