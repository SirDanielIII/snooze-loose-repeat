# Audio system (Audio Data)

Every sound effect and music track is described in the **Audio** tab of the **CISC 320 Game Data** workbook, not in C++. When the game starts, it reads an exported copy of that tab, loads each sound effect once, and streams music when it plays. Anything missing is silent and logged, never a crash.

- **Adding or changing audio** (a new file, volume, looping, variants) needs **no code**.
- **Triggering a new sound** from gameplay needs one line in a level. Player sounds and music are already hooked up.

Contents: [Folders](#folders) · [1. Make the audio](#1-make-the-audio) · [2. Describe it in Audio Data](#2-describe-it-in-audio-data) · [3. Get it into the game](#3-get-it-into-the-game) · [4. What plays automatically](#4-what-plays-automatically) · [5. Playing sounds from a level](#5-playing-sounds-from-a-level) · [Volume and pause](#volume-and-pause) · [Troubleshooting](#troubleshooting) · [Code reference](#code-reference) · [Tests](#tests)

## Folders

| Path | What goes there |
| --- | --- |
| `game/resources/data/audio_data.csv` | The Audio tab, exported as CSV |
| `game/resources/audio/sfx/` | Sound effects, UI and voice: WAV, MP3 or OGG; organized in `level/`, `player/` and `ui/` |
| `game/resources/audio/music/` | Music: WAV, MP3 or OGG (streamed) |
| `game/src/engine/audio/` | The code (this folder) |

The game reads a copy of `game/resources/` placed next to the executable at build time. **After changing anything in `game/resources/`, click Build before running.**

## 1. Make the audio

- **Sound effects:** export as **WAV** (16-bit, 44.1 or 48 kHz). WAV plays instantly with no decoding delay. Trim silence at the start, or the sound will feel late.
- **Music:** WAV, MP3 and OGG are supported. Themes loop; `you_win` and `you_lose` play once. For seamless loops, the end should flow straight into the start.
- **Variants:** for sounds that repeat a lot (footsteps, jumps), record a few takes and number them: `jump_1.wav`, `jump_2.wav`, `jump_3.wav`. The game picks one at random each time, so it doesn't sound robotic.
- File names are lowercase with underscores.

## 2. Describe it in Audio Data

Add one row per sound to the **Audio** tab:

| Column | What to enter | If left blank |
| --- | --- | --- |
| **Sound ID** | What code asks for, lowercase with underscores (`player_jump`). Must be unique. | Row ignored |
| **File Name** | The file's name (`jump.wav`). With variants, the name *without* the number. | Silent until the file exists |
| **Category** | `SFX`, `UI`, `Music` or `Voice`. Music uses the Music slider; the rest use the Sound Effects slider. | SFX |
| **Volume** | 0 to 1, for balancing sounds against each other | 1 |
| **Loops** | `Yes` to repeat, `No` to play once | Music: Yes. Others: No |
| **Variants** | How many numbered files there are (`3` → `jump_1.wav` … `jump_3.wav`). Not for music. | 1 |
| **Notes** | Anything. The game ignores it. | |

Example rows:

```
Sound ID,File Name,Category,Volume,Loops,Variants,Notes
ui_click,click.wav,UI,1,,,Menu button click
player_jump,jump.wav,SFX,0.8,,3,jump_1.wav to jump_3.wav
level_1_theme,level_1.ogg,Music,0.7,Yes,,Streets theme
level1_slide,,SFX,1,,,Planned: no file yet
```

A row with no File Name is a placeholder: it plays nothing until the file is added, and code can already request it.

Paths containing a folder are relative to `resources/audio/`, for example `sfx/ui/click.wav`
or `music/main_menu.mp3`. A `|`-separated File Name lists exact random alternatives, even
with different formats: `sfx/player/death_variation_1.mp3|sfx/player/death_variation_2.wav`.
This explicit list takes precedence over numbered variant expansion.

## 3. Get it into the game

1. In Google Sheets, on the **Audio** tab: **File → Download → Comma-separated values (.csv)**. Only the tab you are on is exported.
2. Rename the download to `audio_data.csv` and replace `game/resources/data/audio_data.csv`.
3. Put WAVs in `audio/sfx/` and OGGs in `audio/music/`.
4. **Build**, run, and read the console. Problems are listed with their sheet row, for example
   `audio_data.csv: row 4 (player_jump): Volume "loud" is not a number; using 1`.
   A healthy start includes a line like `Audio Data: 10 sounds, 6 files loaded, 4 silent`.

The Google Sheet is the master copy. For real changes, edit the sheet and export again instead of editing the CSV by hand.

## 4. What plays automatically

These Sound IDs are already wired up. Add their files and they just work:

| Sound ID | When |
| --- | --- |
| `ui_click` | A menu button is pressed; sliders stay silent while pressed or dragged |
| `ui_enable` | A checkbox is enabled or a mouse drag on a slider is released |
| `player_jump` | A normal jump takes off (25% row volume) |
| `player_jump_super` | A crouch/super jump takes off (30% row volume) |
| `player_footstep` | Ground walking; random `footstep_1.mp3` or `footstep_2.mp3` per step (18% row volume) |
| `player_land` | The player lands |
| `player_hurt` | The player loses health but survives |
| `player_death` | Random fallback death; entity, fire, trip, anvil and electric deaths use their specific cues |
| `respawn` | Player returns after a death |
| `menu_theme` | Main menu and its settings |
| `level_select_theme` | Level selector |
| `pause_theme` | Pause menu and its settings |
| `level_0_theme` … `level_3_theme` | Music in each level; Level 0 waits for the initial stamina recovery |

Respawning or being moved by a script (checkpoints, Level 1's slide) never counts as a jump or landing.
Jump cues come from actual takeoffs: held airborne inputs, failed jumps and scripted
bounces do not replay them. Footsteps play when walking starts, then every 1.6 body
widths traveled. Crouching slows their cadence; idle, air, coasting and blocked
movement stay silent.

## 5. Playing sounds from a level

Gameplay code never calls the audio system directly. A level **requests** a sound and the game plays it at the end of the frame. That keeps levels testable without speakers.

**A scripted moment** (in an event, `OnUpdate` or `OnTrigger`):

```cpp
RequestSound("level1_slide");
```

For example, inside the event that reacts to `"level1.slide_started"`. Unknown IDs or IDs with no file yet are silent and logged once.

`RequestSound("spawn_speedy_car", 0.15f, -1.0f)` fades in briefly, then
fades out through the rest of the clip. Sound requests carry the envelope through
the game handler; outgoing level cues survive level transitions. The green car
requests its cue about 1.75 seconds before its projected pass by the player, using
the car's distance and closing speed, so the warning is audible well before it arrives.

The optional fourth argument limits duration. Electric deaths use
`RequestSound("death_electric", 0, 0.15f, 1.5f)` to fade quickly at the end of a
maximum 1.5-second cue. `death_anvil` uses `sfx/player/death_anvil.mp3` only when
an anvil kills the player; a falling anvil alone is silent.

The Level 0 Entity cue starts in the same frame as the scare and death. At respawn,
the level queues `SoundAction::StopEffects` before the new `respawn` cue. GameWindow
uses `AudioManager::StopEffects()` to stop all old one-shots and scene loops while
retaining music and loaded audio. The new scene then starts its own loops again.

For scene-owned loops, override `SceneSounds()` and return `{id, volume, fadeSeconds}`
entries. Level 1 uses a 360-world-pixel range and 0.2-second smoothing for ordinary
traffic, excluding the speedy car. Alarm audio uses zero fade so it stops as soon as
the player wakes. Live wires use `electric_wire` with distance gain and 0.15-second
fades as they become electrified or switch off. Scene loops stop on pause, fade out
on death, and resume when the scene requests them.
One-shot gameplay cues include bird collisions, pig gas emission, fire eruptions,
fireball launches, anvil deaths, breaking lights, key collection and door opening.
`you_lose` streams once after the final death animation and fade to black.
The loss message fades in over one second, holds for two seconds, then the return
prompt fades in. Enter shows the Entity and plays
`death_entity_jumpscare` at full volume for 0.75 seconds, then cuts to the main menu.
`you_win` crossfades in when the credits finish or are skipped. Returning to the
main menu (including its settings) lets this track finish before `menu_theme` starts.
`car_crash` starts when the first crash car emerges from the tunnel and brakes.
The follower hits it and launches the pile-up at the cue's 2.25-second climax.
Books request a random `book_break` variant as they start falling; the road spring
requests a random `spring` variant on each bounce. Falling stars play `star_warning`
before dropping, with no visual indicator. Fatal star hits use `death_star` instead
of the fallback death.
`chicken_clucking` loads first and loops on the loading screen and during the crash
cutscene. Loading-screen clucking fades out over half a second as the main menu
opens. Cutscene takeoff stops the loop and plays `chicken_scream`; both chicken
ambushes also use that scream.
Typewriter dialogue uses `blip_entity` or `blip_player` for the current speaker,
at most ten times per second, only when non-whitespace text is newly revealed.
Delays, speaker transitions and instant text are silent.
`ui_fade_to_menu` is registered but currently has no playback hook.

**Different music for a level:** override `MusicTrack` in the level's class. Return `""` for silence:

```cpp
std::string MusicTrack() const override {
    return campusReached ? "campus_theme" : "level_1_theme";
}
```

The game checks this every frame and **crossfades** whenever the answer changes, so music can follow the story.
An empty track cuts all music immediately, including outgoing crossfades. Death
requests an empty track until respawn; the level's theme then loads again from the
beginning. Level 0 also stays silent through sleep, the alarm and stamina recovery.

## Volume and pause

- The final volume is **Master × (Music or Sound Effects slider) × the row's Volume**. Mute keeps the volumes but silences ordinary audio. The game-over Entity scare bypasses all three gains and mute; ordinary Entity deaths still follow preferences.
- The sliders are in **Settings → Audio** and saved in preferences (`audio.music_volume`, `audio.sfx_volume`).
- **Pausing** stops sound effects that are playing and lowers the music to 35%. Menu clicks still play.
- Each sound effect can overlap itself up to 4 times, so rapid repeats don't cut each other off.

## Troubleshooting

| What you see | Likely cause |
| --- | --- |
| Nothing changed after editing audio or the CSV | You didn't build. The game reads the copy made at build time. |
| `... was not found in resources/audio/sfx` | The file name or folder is wrong. With variants, the files must be numbered (`jump_1.wav`). |
| `no sound "x" in data/audio_data.csv` | The ID in `RequestSound("x")` doesn't match the sheet. |
| `... has no File Name yet` | A planned row. Add the file name when the audio exists. |
| `... is not in the Music category` | A music track's Category isn't `Music`. |
| No sound at all | Check Settings → Audio (enabled, sliders up). `Audio: no audio device` in the console means the computer has no output. |
| Music cuts out | It isn't OGG/WAV, or the file is damaged. Check the console. |

## Code reference

| File | What it does |
| --- | --- |
| `audio_data.h/.cpp` | Reads and checks the CSV. `SoundData` is one row; `AudioData` holds all rows. No raylib, so it is testable without speakers. |
| `audio_manager.h/.cpp` | `AudioManager`: loads each file once (with extra voices), plays by ID, streams and crossfades music, applies volumes and pause. |
| `../data/csv.h/.cpp` | CSV parsing and validation helpers shared with Game Data. |

How it fits together:

```
Level::Update ── RequestSound / player state ──► soundRequests
GameWindow::Frame:  audio.SetVolumes(...) → audio.SetPaused(game.IsLevelPaused())
                    → audio.PlayMusic(game.MusicTrack()) → audio.Play(each request) → audio.Update(dt)
```

`Resources` owns the one `AudioManager` (`resources.Audio()`) and unloads it before the audio device closes.

## Tests

The tests are in `game/tests/audio_tests.cpp`. `--self-test` checks CSV import and validation, variants, volumes, settings, and the level's sound requests (jump, land, teleport, scripted, music IDs) without speakers. `--smoke-test` plays generated tones through the real audio device: effects, voices, variants, music, pause and missing files. It is skipped cleanly on a computer with no audio device.
