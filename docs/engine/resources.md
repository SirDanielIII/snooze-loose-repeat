# Resource loading

**Code:** [`resources.h`](../../game/src/engine/resources/resources.h), [`resources.cpp`](../../game/src/engine/resources/resources.cpp), [`asset_paths.h`](../../game/src/engine/resources/asset_paths.h).

`Resources` owns fonts, legacy artwork slots, `AssetManager` and `AudioManager`. `FindResourceDirectory()` locates runtime data. The deferred loader calls `LoadNext()` until `Ready()`; startup can show `LoadingStatus()` rather than loading everything in one frame. Assets and audio are shared across screen changes and unloaded before the context closes.

| `game/resources/` | Contents |
| --- | --- |
| `data/` | `game_data.csv`, `audio_data.csv` |
| `art/static/`, `art/animated/` | PNG props and animation strips/grids |
| `art/levels/`, `art/menus/` | Backdrops and menu art/previews |
| `audio/sfx/`, `audio/music/` | Effects/voice/UI and streamed music |
| `fonts/` | Silkscreen Regular/Bold, Jersey10 Regular |
| root YAML | Default tuning and preferences |

Keep editable source artwork in root `assets/`. Export PNGs/audio into runtime folders and rebuild so CMake stages updates. Missing art has fallbacks; missing audio stays silent and is logged.

`DrawArt`/`HasArt` handle legacy artwork slots. `Assets()` and `Audio()` expose data-driven systems. `MeasureText`, `DrawText`, `DrawCenteredText` use logical font metrics and cached physical-size font atlases. `BeginFrame`, `SetViewport`, `BeginClip` coordinate native rendering. See [rendering](rendering.md).
