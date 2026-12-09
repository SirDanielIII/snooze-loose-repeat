# Level class

**Code:** [`level.h`](../../game/src/levels/level.h), [`level.cpp`](../../game/src/levels/level.cpp), [`main.cpp`](../../game/src/main.cpp).

`LevelDefinition` is immutable level data: ID, title, intro, accent, backdrop, world rectangle, spawn, objects, boundary flags, sprite assignments, camera zoom and player sprite scale. A numbered subclass owns only its local scripts/state. Define its factory and add it to `registrations` in `main.cpp`; preserve existing numeric IDs. Definitions must outlive level instances (normally static storage).

## Lifecycle and hooks

| API | Responsibility |
| --- | --- |
| `Reset(config)` / `OnReset()` | New level run; initialize local state and reset registered events and objects |
| `RestartCheckpoint()` / `OnRespawn()` | Clear death state and restore checkpoint-specific state |
| `Update(dt,input,config)` / `OnUpdate()` | Shared clock and physics, then local scripts |
| `OnPlayerDeath()` / `OnDeathUpdate(dt)` | Choose death response; keep intentional environmental motion during death |
| `SimulatePlayer`, `PlayerControls`, `PlayerTuning` | Scripted pose, input and physics overrides |
| `CameraRegion`, `CameraFocus`, `ShowPlayer` | Camera and player display overrides |
| `OnTrigger` | Handle custom object triggers; delegate common cases to base |
| `DrawWorld`, `SubmitSprites`, `DrawWorldFront`, `DrawWorldOverlay`, `DrawHud`, `DrawOverlay` | Render hooks only |

`Level::Update` advances dialogue, then objects/player in <=1/120 s substeps; it checks hazards/triggers, updates animation and sound, runs `OnUpdate`, publishes script contacts, updates events/punishment and follows the camera. During death, shared objects, death hooks and explicitly allowed events still update. Keep draw methods free of simulation changes.

Use `Objects()` for queries, `MutablePlayer()` for scripted changes, `SetRespawnPoint()` for checkpoint state, `Die(source)` for scripted lethal hazards, `CompleteLevel()` for completion. Default `OnTrigger` handles IDs beginning `checkpoint-` and `exit-`. Use [events](events.md), [objects](objects.md) and [dialogue](../ui/dialogue.md) for the related APIs.

Register events once in the subclass constructor (either directly or through `CreateEvents`); `Reset` re-arms them. A numbered folder typically contains its class/definition, `*_events.cpp` and `*_sprites.cpp`; helpers may be split into additional files. CMake finds them automatically. No gameplay walkthrough is required to use this interface.
