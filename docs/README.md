# Developer documentation

Snooze. Lose. Repeat (v1.1) uses C++20 and raylib. This reference describes the systems, not how to complete the levels.

## Start here

| Guide | Contents |
| --- | --- |
| [Architecture](core/architecture.md) | Game loop, screen ownership and source layout |
| [Build and test](core/testing.md) | Build, regression tests, smoke tests and FPS checks |
| [Configuration and progression](core/configuration.md) | Tuning, settings, saves, lives and unlocks |
| [Debug options](core/debug.md) | Developer flags, post-game overrides and void deaths |
| [Input](core/input.md) | Controls and input snapshots |

## Gameplay

| Guide | Contents |
| --- | --- |
| [Level class](gameplay/levels.md) | Definition, lifecycle, hooks and registration |
| [Objects](gameplay/objects.md) | Definitions, movement, state and ownership |
| [Collision](gameplay/collision.md) | Solids, sensors, swept movement and contacts |
| [Events](gameplay/events.md) | Conditions, dependencies and notifications |
| [Player](gameplay/player.md) | Movement, stamina, health, death and respawn |
| [Hazards and actors](gameplay/actors.md) | Birds, scripted hazards and particle effects |

## Engine and UI

| Guide | Contents |
| --- | --- |
| [Resources](engine/resources.md) | Runtime assets, loading stages, fonts and ownership |
| [Asset loader](engine/assets.md) | Game Data CSV, sprites, animation and placeholders |
| [Audio loader](engine/audio.md) | Audio Data CSV, sound requests and music |
| [Rendering](engine/rendering.md) | Canvas, camera, layers, culling and pixel alignment |
| [Dialogue](ui/dialogue.md) | Entity cues, typewriter, timing and milestones |
| [Menus and HUD](ui/menus-hud.md) | Navigation, controls, student card and overlays |

See [BUILDING.md](../BUILDING.md) for platform setup and [CONVENTIONS.md](../game/CONVENTIONS.md) for code style. Source links in each guide point to the implementation.
