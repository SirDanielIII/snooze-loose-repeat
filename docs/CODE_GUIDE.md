# Code guide

Start with [`game/src/main.cpp`](../game/src/main.cpp). It lists the levels, chooses the current screen, dispatches updates/drawing, and runs the frame loop.

The current game supports menus, settings, level selection, movement/collision, pause/restart and dialogue. Level 0 teaches movement in a trapped house and exits through a hidden keyed side door beyond two garage traps. Level 1 covers the street, traffic, sky and campus route. Level 2 has vertical climbing and patrol birds. Level 3 has a preliminary layout. See the [house tutorial](TUTORIAL.md) and [level authoring guide](LEVEL_AUTHORING.md).

## Where to make a change

| Task | File |
| --- | --- |
| Start, switch, pause, resume or restart a level | `game/src/main.cpp` (`Game::Apply`, `Game::Update`) |
| Register a new level | `registrations` near the top of `main.cpp` |
| Change a numbered level (0-3) | `game/src/levels/level_<number>/level_<number>.cpp` |
| Assign artwork to level objects | `game/src/levels/level_<number>/level_<number>_sprites.cpp` |
| Change level selection descriptions or menu artwork IDs | `game/src/ui/menus/menus.cpp` |
| Edit a level's scripted events | `game/src/levels/level_<number>/level_<number>_events.cpp` |
| Change shared level behavior or camera follow | `game/src/levels/level.cpp` |
| Change movement or collisions | `game/src/player/player.cpp`, `game/src/engine/collision/collision_system.*` |
| Change obstacle debug outlines | `game/src/engine/collision/collision_system.*`, `game/src/levels/level.cpp` |
| Change crouch-jump air particles | `game/src/player/jump_particles.cpp` |
| Change menu layouts, labels or buttons | `game/src/ui/menus/menus.cpp` |
| Change button/slider interactions | `game/src/ui/menu/menu.cpp`, `game/src/ui/slider/slider.cpp` |
| Change dialogue reveal or panel drawing | `game/src/ui/dialogue/dialogue.cpp` |
| Change colors or text layout | `game/src/ui/theme.h`, `game/src/ui/text/text.cpp` |
| Change input bindings | `game/src/engine/input/input.h` |
| Change initial player preferences / gameplay tuning | `game/resources/settings.yaml` / `game/resources/config.yaml` |
| Change fresh-save defaults | `GameConfig` in `game/src/engine/config/config.h` and `ResetProgression` in `game/src/levels/progression.h` |
| Add settings keys or validation | `game/src/engine/config/config.cpp` |
| Choose fonts and legacy non-menu artwork slots | `game/src/engine/resources/asset_paths.h` |
| Add sprites/animations (no code) | Game Data sheet, exported to `game/resources/data/game_data.csv` ([ART_ASSETS.md](ART_ASSETS.md#game-data-sprites-and-animations)) |
| Change sprite loading, pivots, flipping or layers | `game/src/engine/assets/` |
| Add sounds/music (no code) | Audio tab of Game Data, exported to `game/resources/data/audio_data.csv` ([guide](../game/src/engine/audio/README.md)) |
| Change audio loading, playback, music or volumes | `game/src/engine/audio/` |
| Change resource loading or window rendering | `game/src/engine/resources/resources.cpp`, `game/src/engine/window/game_window.cpp` |

## Source layout

```text
game/
  CMakeLists.txt                 Target, dependencies, resource staging and CTest
  resources/                    Runtime fonts, images, Game Data CSV, defaults and audio
  tests/                        Regression and rendering checks
  projects/VSCode/              Original template workspace (opens repository root)
  projects/VS2022/              Original template projects (not maintained)
  src/
    CMakeLists.txt              Recursive source/header/test discovery
    main.cpp                    Level registration, screen handler, loop, startup
    game.h                      Game handler declarations
    player/                     Movement, stamina and jump particles
    objects/                    Object ownership, colliders and reusable behaviors
    levels/
      level.h / level.cpp       Shared level data, lifecycle and camera
      level_0/level_0.cpp        Level 0 (tutorial)
      level_1/level_1.cpp        Level 1
      level_2/level_2.cpp        Level 2
      level_3/level_3.cpp        Level 3
      level_*/level_*_sprites.cpp Asset ID assignments by object ID
      event_manager.*           Scripted events and notifications
    ui/
      menus/menus.*             All four menu layouts
      menu/menu.*               Shared buttons and menu navigation
      slider/slider.*           Slider control
      dialogue/dialogue.*       Typewriter and dialogue panel
      text/text.*               Text fitting and paragraphs
      hud/                      Gameplay HUD
      theme.h                   Shared UI colors
    engine/
      window/game_window.*      Window, frame rendering and settings persistence
      config/config.*           Settings and YAML reader/writer
      input/input.h             Keyboard and mouse capture
      graphics/layout.h         Canvas size and coordinate conversion
      graphics/placeholder_art.* Fallback drawings for missing artwork
      resources/resources.*     Fonts, texture/audio ownership and native viewport
      resources/asset_paths.h   Runtime fonts and legacy non-menu artwork paths
      collision/                Swept AABBs, contacts and debug overlay
      assets/game_data.*        Game Data CSV import, validation and frame math
      assets/asset_manager.*    Game Data textures, pivots, flipping and placeholders
      assets/animator.h         Per-object animation state and playback time
      assets/render_queue.h     Background/Middle/Foreground/UI draw order
      audio/audio_data.*        Audio Data CSV import and validation
      audio/audio_manager.*     Sound effects, music streaming/crossfades, volumes and pause
      data/csv.*                CSV helpers shared by Game Data and Audio Data
```

Includes are relative to `game/src`, for example `#include "levels/level.h"`. `src/CMakeLists.txt` uses `GLOB_RECURSE` with `CONFIGURE_DEPENDS`: `.cpp`, `.h` and `.hpp` files under `src/` and `.cpp` tests under `tests/` are discovered recursively. Adding, removing or moving a source file triggers a refresh on the next build. Register new playable levels in `main.cpp` as described in the level guide.

CMake stages `game/resources/` on every build of the game target, including asset-only edits. Desktop resources go beside the executable; Web resources go in `${CMAKE_BINARY_DIR}/resources` for Emscripten preloading. Generated output belongs under `build/`. See [BUILDING.md](../BUILDING.md) for the CMake workflow. Makefile and Ninja generators also produce `compile_commands.json` in the build directory; other generators ignore that option.

## How the game runs

1. `main()` loads configuration and creates a `GameWindow`.
2. `GameWindow::Run()` in `main.cpp` captures input and runs one frame at a time.
3. `GameWindow::Frame()` applies timing, audio and preferences, calls `Game::Update()`, and renders the result.
4. `Game::Update()` in `main.cpp` updates the active level or reads a menu action. `Game::Apply()` handles transitions.
5. `Game::Draw()` in `main.cpp` draws the active level or selected menu. `ui/menus/menus.cpp` defines how menus look.

`Game` is declared in `game.h` and implemented in `main.cpp`, so all level routing is in one place. It owns the active `Level` and menu state. Starting a level constructs its registered class and resets it after construction. Pause and Settings retain it; Main Menu and Level Select release it. The house's keyed side exit loads Level 1, the street exit loads Level 2, and the rooftop exit loads Level 3. The final encounter layout remains preliminary.

`GameWindow` handles platform and rendering details. It owns configuration, the Raylib context, resources and `Game`. Destruction releases the level first, then GPU/audio resources, then the context. Navigation tests can create `Game` without opening a window.

`Level` is the common base class. Each numbered folder holds a level file defining its content, a concrete class for its events, and a factory. `LevelDefinition`, `LevelId`, the base class and factory declarations are together in `levels/level.h`. Level IDs keep explicit values 0-3 so existing saved preferences still work.

## Frame loop

Each frame captures input, limits `dt` to 0-0.1 seconds, updates the current screen, applies audio/FPS changes, saves pending settings and draws.

Scene updates run dialogue, shared object/player physics substeps and contact handling, player animation/audio, the stage's `OnUpdate`, scripted contact/event processing, then camera follow. Pause and Settings suspend this sequence. The pause menu contains Resume, Restart Checkpoint, Restart Level, Settings and Main Menu in that order. Restart Checkpoint uses the level's respawn behavior without spending a life. Restart Level asks for confirmation, warns that previously lost lives will not be restored, then resets the player, opening dialogue and elapsed time through `OnReset`. Desktop focus loss pauses play.

Camera tracking follows `CameraFocus()`, clamped to `CameraRegion()` and snapped to pixels. Level 0 lifts the view eight world pixels and hides the side corridor until the player reaches its entrance. Level 1 starts its chicken sequence at the road checkpoint at x = 2700, after passing the chicken. It holds the player facing the chicken, pans to the crash, then pans back and turns the player right before restoring control. The backtracking chicken attack stays disabled until this checkpoint is reached. Camera zoom comes from the level definition.

Define scripted events in the stage's events file. Use `OnReset` to restore stage state and `OnUpdate` to track values the events need, such as time spent standing still. See [LEVEL_AUTHORING.md](LEVEL_AUTHORING.md).

## Rendering

The game draws directly to the physical framebuffer, using 1600×900 logical coordinates. `GameWindow::Draw` passes the aspect-fitted viewport to `Game::DrawFrame`. Normal desktop windows keep a 16:9 resize constraint; non-16:9 outputs letterbox. `MouseOnCanvas` reverses the same mapping, including display DPI.

Draw UI in logical coordinates. `Level::DrawScene` composes the world camera with the native viewport using `ScopedModelview` and `CameraModelview`; ordinary `BeginMode2D` would replace the viewport. The render queue retains its layer-vector storage between frames and clears draw jobs after flushing. Sprite assignment files, stand-ins and `DrawWorldFront` preserve world layering. Opaque menus, including Pause, skip drawing the world entirely. `Level::DrawUi` runs after the world. `resources.BeginClip(bounds)` and `EndScissorMode()` use logical clip bounds.

The UI order is player card, `DrawHud`, dialogue, then `DrawOverlay`. Level 0's Entity overlay deliberately covers all of them. Debug collision labels use fixed canvas coordinates and font size while their outlines continue to follow the world camera.

Font files are read once; `Resources` caches bitmap atlases by role and physical size. `MeasureText` uses logical metrics independently of raster size. Use shared text helpers for UI and world labels, with `FontRole::Heading` (Silkscreen Bold) for headings and `FontRole::Typewriter` (Jersey10) for dialogue, level previews and keycap labels. The cache uses a 48-size / 16 MiB soft atlas budget per face and evicts unused sizes between frames; logical text metrics remain independent of raster size. Desktop fullscreen is toggled from Settings, F11 or Alt+Enter. The Controls panel is a read-only keybinding reference.

The eight menu artwork slots use `resources.Assets()` through `art::DrawMenuArt`, with Game Data Asset IDs and fractional aspect fitting. Missing backgrounds use the solid theme color, and missing level previews leave a dark rectangle. The pause menu uses the current level’s student card at twice its HUD size. See [ART_ASSETS.md](ART_ASSETS.md) for the CSV rows, dimensions and paths.

## Input and menus

`CaptureInput` produces one `InputFrame` per frame. Gameplay consumes its movement/jump values; menus return typed actions to `Game`.

Mouse movement or clicks can change focus. A stationary pointer does not override keyboard navigation. Sliders capture the pointer until release, including outside their bounds. Slider changes keep the existing widget and save on release.

Up/Down navigation is spatial: it moves to the nearest item in that direction, preferring the closest row and then the closest horizontal position. Left/Right moves within the current row only, so the New Game / Level Select row on the main menu is navigable both ways. A disabled button (a locked level) can still be selected, so its description and preview remain visible, but it cannot be activated by mouse or keyboard. Destructive actions (New Game, Reset Progress) open a shared confirmation dialog instead of acting immediately: Cancel is selected by default and Esc cancels, while the confirming button uses the red danger accent.

| Context | Controls |
| --- | --- |
| Menus | Mouse, Up/Down or W/S, Tab, Enter, Esc/Backspace |
| Movement | A/D or Left/Right; Space/W/Up to jump |
| Crouch | Hold S/Down/Shift (either Shift key) |
| Climb (Level 2) | Hold W/Up near a wall |
| Fullscreen (desktop) | F11 or Alt+Enter |
| Pause | Esc/P |
| Credits | Enter to skip the roll / return to the main menu |
| Interact | E |
| Restart checkpoint | Restart Checkpoint in the pause menu |
| Restart level | Restart Level in the pause menu, then confirm |
| Sliders | Drag, Left/Right or A/D, Home/End |

## Movement and dialogue

In Level 1, crossing above the rainbow pole stops horizontal motion while normal gravity brings the player onto the slide. The slide exit saves the campus checkpoint. The final doorway anvil returns the player to the latest checkpoint and resets the anvil for another attempt. Road cars fade away as they enter the left underpass.

All levels use `objects/bird.*` for flight, animation, rendering and a one-second hit cooldown per bird. Perch loops, horizontal patrols/swoops and waypoint routes are flight data; levels provide their routes and spawn triggers. `Level::HitByBird` handles non-solid contact, invincibility, sound and a common launch of 320 horizontally and -180 vertically. Hits preserve their launch velocity for 0.35 seconds regardless of stamina, crouching or opposing input; climbing cannot cancel that launch. Bird sensors cannot be climbed, and hits never interrupt flight or teleport a bird back to its patrol height.

Thirty seconds without gameplay input drops an anvil over the player. Paused menus, forced sequences and the ending do not advance this timer. The inaccessible pockets outside Level 2's lampposts silently trigger an anvil once the player lands on the ground. The top of Level 3's textbook pillar triggers an anvil with the Entity line "I don't think you're supposed to be there." Level 3 anvils remain grounded for one second and then fade over 0.65 seconds. Respawning clears these temporary hazards.

The player uses seconds and substeps of at most 1/120 second. Objects and the player share those steps. `engine/collision/collision_system.*` resolves swept AABBs, including relative object movement, platform carrying, overlap recovery and crush reporting. Ground support is checked before jump input, including immediately after spawn/reset. Level boundaries are explicit colliders; the bottom is a kill zone rather than a clamp. See the collision authoring notes in [LEVEL_AUTHORING.md](LEVEL_AUTHORING.md).

Tune movement in the `player` section of `game/resources/config.yaml`, then rebuild/restart (or supply a tuning file with `--config`). It includes acceleration, counter-strafe acceleration, starting speed, coasting friction, speed, jump impulse, gravity, climbing, body dimensions, crouch multipliers and all stamina values. `GameConfig` supplies fallback defaults when a key is missing; packaged tuning can override them.

`Level::PlayerTuning` applies per-level overrides. Level 0 uses a 16 x 32 standing collider, native player art at zoom 4, 110-pixel/second walking and approximately 39/89-pixel ordinary/crouch jumps under packaged tuning. Its jump costs are 9/25. The shared values described below apply before those house overrides. A vent checkpoint uses `ResetCrouched` to keep the player's feet on its floor under a low roof. See the [house guide](TUTORIAL.md) for the full layout, fireballs, backtracking boundaries and key-gated doors.

Hold Space (or W/Up) to jump whenever grounded and enough stamina is available. Climbing is exclusive to Level 2, where W/Up prioritizes climbing beside a wall; the other levels retain W/Up as jump controls. S/Down/Shift (either Shift key) crouches on the ground to half standing height with feet fixed and moves at 20% speed. Airborne duck input is ignored; jumping or leaving a ledge restores standing height as soon as there is headroom. Low ceilings still prevent expanding the collider through geometry. A jump from crouch, including releasing crouch and jumping together, multiplies takeoff speed by 1.5 with the packaged tuning (1.2 in the C++ fallback) and pays the larger crouch jump cost. Successful crouch jumps emit a brief burst of square air particles at the takeoff point, managed by `player/jump_particles.*` and the shared level lifecycle. Add `crouch` and optionally `crouch_walk` player animation states for dedicated art; until then the standing artwork is compressed to the crouch height.

With packaged `config.yaml`, stamina costs 18 per ordinary jump or 50 per crouch jump (the C++ fallback is 30). Climbing drains 45/second and crouching drains 2/second; these costs stack. Walking and coasting have no stamina cost, and there is no passive airborne drain. Standing or walking on the ground restores 40/second when not crouching or climbing, including during exhaustion. Below `low_stamina_threshold` (30% by default), the bar turns red and both walking and crouch movement use `exhausted_speed_multiplier` (50%): default speeds drop from 220 to 110 and from 44 to 22 respectively. Hitting zero also latches exhaustion and prevents jumping/climbing until the 15% recovery threshold is reached; movement stays slow until stamina leaves the red range. Walking can continue throughout recovery. All thresholds, rates and multipliers are configurable. Respawn restores the configured maximum stamina and clears crouch/exhaustion.

Set `debug.infinite_stamina: true` in `game/resources/config.yaml` to keep stamina full during movement and bypass jump costs, crouch/climb drain and exhaustion. It defaults to `false` and belongs to developer tuning, so settings and saved progress do not override it.

`ui/dialogue/dialogue.h` declares both the reveal state and dialogue panel. `Typewriter` stores the full message and fractional reveal progress. `DialogueBox` wraps the full text, reserves word positions while revealing, clips overflowing lines and follows the latest revealed line. UTF-8 codepoints reveal together; the loaded font supplies glyph coverage.

Each `DialogueCue` specifies text, speaker, speed multiplier, delay, size and effects. `Say` replaces the current cue. Set `dialogue.characters_per_second` in `game/resources/config.yaml` to adjust the base reveal speed (40 by default); 0 skips both reveal time and delay. Per-cue speed multipliers still apply. Restart the game after editing the tuning file.

## Preferences

The runtime YAML files live together beside the executable and have distinct purposes:

- `config.yaml`: developer tuning under `player`, plus `debug.show_hitboxes` and `debug.unlock_all_levels`. Each build updates it from `game/resources/config.yaml`; `--config` can select another tuning file. The obstacle-only debug overlay labels solid bounds (green), one-way platforms (sky blue), hazards (red) and explicitly marked obstacle sensors such as birds (yellow). Decorative bounds, disabled shapes, ordinary triggers and the player box are omitted. Generated world walls and fall hazards remain included because they are collision geometry. Player offsets are `collision_offset_x/y`; `standing_width/height` define the body independently of animation frames.
- `settings.yaml`: player preferences (`window`, `audio`), initially copied from `game/resources/settings.yaml` if absent. Rebuilds preserve existing preferences. Old `dialogue` preferences are ignored in favor of developer tuning. `--settings` selects another preferences path.
- `game.yaml`: runtime save data (`session.last_level` and the `progress` section below), created when progress is saved. Fresh-game defaults come from `GameConfig`; there is no packaged save template. The save lives beside the runtime settings file, including when `--settings` is supplied. An older settings file's session section is migrated when no game save exists.

Progression is stored in the `progress` section of `game.yaml`: `game_started`, `highest_unlocked_level`, `highest_played_level`, `tutorial_checkpoint`, `game_completed`, `game_mode` and `lives_lost`. All new games begin at Level 0. Completing a level unlocks the next one and saves; the rules live in `levels/progression.h` (`IsLevelUnlocked`, `LastPlayedLevel`, `CompleteLevel`, `ResetProgression`) so menus, gameplay and tests share them. Unlocks are monotonic: replaying an earlier level never reduces progression, and completing the final level records `game_completed`. Continue Game loads `session.last_level`, including earlier-level replays; finishing Level 3 keeps it as the last played level. Confirmed exits to the main menu or level selector discard the run's checkpoint, so Continue starts that level from the beginning. Pausing and changing settings preserve checkpoints. A tutorial checkpoint saved before relaunch can still resume until the run is explicitly abandoned. Both reset actions (New Game on the main menu, Reset Progress in Level Select) call the same `ResetProgression` and require confirmation; resetting clears progression, the last played level, lives lost, the tutorial checkpoint and completion status, never settings or tuning. New Game commits the reset only after a mode is selected; cancelling mode selection leaves the previous save intact. Locked levels are greyed out with a lock icon and cannot launch; Level 0 is always available. `debug.unlock_all_levels` opens every level in Level Select. Entering a higher level records it as played and unlocked, completing levels advances progression normally, and turning off the override restores normal restrictions using the updated save. Tutorial checkpoints also save normally with debug enabled. Missing or invalid save data is ignored with diagnostics and the game falls back to a fresh game; rebuilding never overwrites the runtime `game.yaml` beside the settings file.

Load order is C++ defaults, tuning beside the executable (or `--config`), then runtime settings/save data. `ConfigStore::LoadFile`/`SaveFile` select the file's scope so settings cannot mask tuning or contain save data. The legacy `Load`/`Save` API remains available for combined files in tests/tools.

New games choose Regular or Hardcore before starting. Developer-only `lives.regular` (67) and `lives.hardcore` (1) in `config.yaml` set their pools; they do not appear in Settings. `progress.game_mode` and `progress.lives_lost` persist in `game.yaml`. Every death on an unbeaten level spends one life immediately, including when abandoning the death animation through menus or restarting. The highest level actually entered is saved as `progress.highest_played_level` (defaults to 0, independently of `highest_unlocked_level`). Levels below that high-water mark have infinite lives and never spend from the pool; a completed game has infinite lives everywhere. Exhaustion blocks only finite-life levels, including Continue if it would enter one. Earlier levels remain playable. Manual checkpoint/level restarts and returning to the menu do not charge a life or refund deaths. Level Select requires an existing save; resetting returns to the main menu and locks the selector again. Its Lives Left display contains a heart and the shared remaining count (the finished run’s remaining lives after game completion, N/A without a save). Fresh games default to Regular with no spent lives. The student card shows the remaining pool, or an infinity symbol, with `male_character.png` as its photo.

The reader accepts section maps with two-space-indented numeric/bool scalars, comments and a UTF-8 BOM. Unknown keys, duplicate keys and invalid scalar types retain the preceding valid value and produce diagnostics. Finite numeric tuning is accepted without range restrictions. Audio volumes alone must lie in [0, 1]. Existing menu sliders provide convenient ranges; the YAML reader does not impose those ranges.

`--self-test` returns before configuration or window creation. `--smoke-test` loads tuning (or `--config` when supplied) while using C++ preference/save defaults and skipping runtime preferences/save data and all persistence. Preference writes wait until mouse release, with pending changes saved on exit. Life losses and progression resets save immediately even with a mouse button held. The game opens the main menu on startup.

## Build and tests

See [BUILDING.md](../BUILDING.md) for compiler and IDE setup. After configuring a desktop build with `BUILD_TESTING=ON` (the default), run from the repository root:

```powershell
cmake --build build/clion --parallel 4
ctest --test-dir build/clion --output-on-failure
& './build/clion/snooze-lose-repeat/snooze-lose-repeat.exe' --self-test
& './build/clion/snooze-lose-repeat/snooze-lose-repeat.exe' --smoke-test --capture-dir './build/test-captures'
```

Run with the same MinGW runtime used to compile the executable. CLion supplies that environment automatically; a separate terminal may need the toolchain's `bin` directory on `PATH`.

These paths assume a single-configuration Windows build. Use `build/vscode` for a VS Code build. Multi-configuration generators add a configuration folder such as `Debug` below `snooze-lose-repeat`; pass `--config Debug` to the build and `-C Debug` to CTest, and adjust the executable path. `BUILD_TESTING=OFF` disables CTest registration; test sources and the executable's test options are still included.

Test entry points are consolidated in `game/tests/test_runner.cpp`, with shared declarations in `test_suites.h` and fixtures/reporting in `test_support.h`. Feature suites cover configuration, UI/session behavior, lives, player movement, level events and transitions, objects, collisions, birds, assets and audio. Independent suites continue after a failure and the process reports the overall result.

The hidden-window smoke suite checks fonts, scaling, texture replacement, clipping, signs, death/Entity effects, lives screens, audio playback, every level renderer and native window resizing. Its save-persistence check writes to a temporary destination and never changes user preferences. Captures are optional and contain representative frames rather than scripted full-level walkthroughs.

House regressions cover wake-up/recovery, checkpoint respawns, key-gated doors, E entry/queueing, bait traps, retry relocking and the Level 1 handoff at 30/60/144 FPS. Older tests tied to removed furniture coordinates, optional artwork inventories and hidden-window fullscreen restoration have been retired. Manual playthroughs and interactive fullscreen checks remain useful. See [the test guide](../game/tests/README.md) for suite ownership and commands.

Desktop is the tested target. Browser startup code is present; browser persistence still requires IDBFS integration.
