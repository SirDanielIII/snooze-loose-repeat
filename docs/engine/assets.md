# Asset loader and animation

**Code:** [`asset_manager.h`](../../game/src/engine/assets/asset_manager.h), [`game_data.h`](../../game/src/engine/assets/game_data.h), [`animator.h`](../../game/src/engine/assets/animator.h), [`render_queue.h`](../../game/src/engine/assets/render_queue.h).

`GameData` parses `game/resources/data/game_data.csv`, exported from the Assets tab of the CISC 320 Game Data workbook. `AssetManager` loads each referenced PNG once and exposes rows by animation ID or asset/state. Missing/bad rows are logged; missing textures use a placeholder, while File Name `none` is intentionally invisible.

| CSV field | Meaning |
| --- | --- |
| Animation ID / Asset ID | Unique animation key; grouping key for an object |
| File Name | PNG in `art/static/` or `art/animated/` (or path relative to art); blank is placeholder |
| Frame Width / Height | Dimensions of one frame, not the entire sheet |
| Frames / Frames per Row / FPS / Loops | Defaults: one frame, all in one row, zero FPS, loop if animated |
| Pivot / Faces / Layer | `bottom-centre` (default), `top-left`, `centre`; `left`/`right` or blank; Background/Middle/Foreground/UI |
| Notes | Ignored by runtime |

Export transparent PNGs at native size (100%); equal-sized cells in row-major order, no gaps or borders. Default world scale is 2; camera zoom and fitted bounds may override visual size. Edit the workbook, export CSV, place the art, rebuild. Sprite assignments in `*_sprites.cpp` map instance IDs to asset IDs; trailing `*` matches a prefix, later assignments override earlier ones. No collision changes are needed to replace art.

```cpp
const auto &assets = resources.Assets();
if (const auto *a = assets.Find("player_character", "walk"))
    queue.Submit(assets, *a, animator.Frame(*a), feet, Facing::Right);
```

`Animator::SetState` only restarts on a state change; `Update(dt)` advances time, `Frame` samples the row. Empty state lookup returns the first row; state lookup prefers exact `<asset>_<state>` then the first matching suffix. Rows remain valid until reload/unload. `Draw` uses the pivot and native pixel scale; `DrawFitted` fits a target with preserved aspect; `DrawFrameSlice` tiles/crops without stretching. See [rendering](rendering.md) for layer ordering. Keep texture ownership in `Resources` and use placeholders for missing art.
