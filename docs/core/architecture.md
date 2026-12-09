# Architecture

**Entry points:** [`main.cpp`](../../game/src/main.cpp), [`game.h`](../../game/src/game.h), [`game_window.cpp`](../../game/src/engine/window/game_window.cpp).

`GameWindow` owns the platform context, configuration, `Resources` and `Game`. `Game` owns screen state, menus and the active `Level`. Resources outlive levels and are unloaded before raylib shuts down.

## Frame flow

1. Capture one `InputFrame` and limit elapsed frame time (0–0.1 s).
2. `Game::Update` dispatches to a menu or the active level; `Game::Apply` handles transitions.
3. Apply audio/FPS settings, drain sound requests, stream music and persist dirty settings/save data.
4. Draw the current screen through the logical viewport. Pause/settings retain the level and suspend its simulation; leaving for the main menu or level select releases it.

## Source map

| `game/src/` | Responsibility |
| --- | --- |
| `main.cpp`, `game.h` | Registration, screen transitions and application loop |
| `levels/` | Shared level class, progression, events and numbered subclasses |
| `objects/`, `player/` | World entities, reusable motion and player simulation |
| `engine/` | Collision, assets, audio, resources, graphics, config, input, CSV, window |
| `ui/` | Menus, slider, dialogue, HUD, text and theme |

CMake discovers C++ sources/headers recursively and includes the test sources. `game/resources/` is staged into the runtime directory. Keep generated builds out of source control.
