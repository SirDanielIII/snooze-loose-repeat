# 🎮 Snooze. Lose. Repeat

## About

Group C++ project for CISC 320 Group 7 (2026 Fall).

![Snooze. Lose. Repeat. — Cover Art](game/resources/art/menus/cover_image.png)

## Credits

- **Project Lead:** Daniel Zhuo
- **Level Architects:** Boaz Park, Ethan See-To, Noah Segal
- **Assistant Programmers:** Kavin Arasu, Keya Patel
- **Art Designers:** Kenny Devine, Hunter Anwar

### Music

| Location   | Track                          | Artist                          |
|------------|--------------------------------|---------------------------------|
| Level 0    | 2AM                            | Lud & Schlatts Musical Emporium |
| Level 1    | At The Fair                    | The Green Orbs                  |
| Level 2    | Sunset Pier                    | Lud & Schlatts Musical Emporium |
| Level 3    | Wagner - Ride of the Valkyries | Lud & Schlatts Musical Emporium |
| Main Menu  | TipToes                        | Myuu                            |
| Pause Menu | 10AM                           | Lud & Schlatts Musical Emporium |

### Sound Effects & Additional Assets

Minecraft, Lethal Company, Trap Adventure 2, Untitled Goose Game, online memes and the wider internet.

Original creations belong to their respective creators.

## Start developing here

Open [`game/src/main.cpp`](game/src/main.cpp) for the level handler: level registration, screen switching, pause/restart and the frame loop.

```text
game/
  CMakeLists.txt       CMake target, raylib dependency and resource staging
  src/
    main.cpp          Level handler and game loop
    game.h            Game state declarations
    player/           Movement and collisions
    levels/           Shared Level class + level_0/ through level_3/
    ui/               Feature folders: menus, menu, slider, dialogue, text
    engine/           Feature folders: window, config, input, resources, graphics, assets, audio, data
  resources/          Runtime fonts, exported images, audio and defaults
  tests/              Gameplay and rendering checks
  projects/VSCode/    VS Code workspace
docs/                 Development guides
assets/               Source artwork (PSD, etc.)
build/                Generated builds and captures; do not commit
```

- [Build and run](BUILDING.md): Windows prerequisites, VS Code and CLion setup.
- [Developer documentation](docs/README.md): architecture, systems, APIs and tests.
- [Level class](docs/gameplay/levels.md): lifecycle and extension hooks.
- [Assets](docs/engine/assets.md) and [audio](docs/engine/audio.md): resource authoring.
- [Code conventions](game/CONVENTIONS.md): naming and organization.
