# Audio loader and playback

**Code:** [`audio_manager.h`](../../game/src/engine/audio/audio_manager.h), [`audio_data.h`](../../game/src/engine/audio/audio_data.h), [`sound_request.h`](../../game/src/engine/audio/sound_request.h).

`AudioData` parses `game/resources/data/audio_data.csv` (Audio tab of the workbook). `AudioManager` loads effect files once with multiple playback voices, selects variants and streams music. Missing files/devices are logged and silent; gameplay does not depend on playback.

| CSV field | Meaning |
| --- | --- |
| Sound ID | Unique key requested from code |
| File Name | File under `audio/sfx/` or `audio/music/`; can specify a relative path from `audio/` |
| Category | SFX, UI, Music or Voice |
| Volume / Loops | Row gain (0–1) and looping |
| Variants | Numbered variants; pipe-separated filenames specify explicit alternatives |
| Notes | Ignored |

Use WAV/MP3/OGG (WAV recommended for short effects). Export the workbook's Audio tab as CSV, copy files, rebuild. Music defaults to looping; nonmusic defaults to nonlooping.

```cpp
RequestSound("player_jump"); // Level method, not direct device playback
```

`Level::TakeSoundRequests` drains requests in order; `GameWindow` handles playback and music changes. `RequestSound` supports fade-in, fade-out and maximum duration; `MusicTrack`, `AmbientSound` and `SceneSounds` describe persistent tracks/loops. Player takeoffs, footsteps, landing, death and UI clicks are already wired up. Audio manager applies row/category/master volume, mute and pause transitions; the game-over full-volume request is a deliberate exception. Preserve cue ordering and avoid calling `Play` every frame for a one-shot event.
