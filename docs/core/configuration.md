# Configuration and progression

**Code:** [`config.h`](../../game/src/engine/config/config.h), [`config.cpp`](../../game/src/engine/config/config.cpp), [`progression.h`](../../game/src/levels/progression.h).

| Runtime file | Purpose |
| --- | --- |
| `config.yaml` | Developer tuning: physics, lives, dialogue speed, debug flags |
| `settings.yaml` | User preferences: display, FPS, audio and related settings |
| `game.yaml` | Save/progression: played/unlocked levels, mode, lives lost, checkpoint, completion and post-game debug overrides |

CMake refreshes developer tuning from `game/resources/config.yaml`; it seeds settings from `game/resources/settings.yaml` only if absent. Fresh saves use C++ defaults. The three runtime YAML files live beside `resources/` on desktop. Rebuild after changing packaged defaults. Window code handles dirty saves; do not write from level scripts.

`GameConfig` is the typed representation. Update parsing, validation and serialization when adding a key, plus defaults and tests. Use `Level::PlayerTuning` for temporary local physics overrides rather than changing persisted tuning.

`progression.h` is authoritative for lives, unlocks, Continue and reset. Level IDs are stable numeric save values. Completion unlocks the next level; replaying an earlier level never reduces progression. Earlier played levels and completed games have infinite replay lives. Developer flags and completed-save overrides are described in [Debug options](debug.md). Restart checkpoint/level does not restore spent lives.
