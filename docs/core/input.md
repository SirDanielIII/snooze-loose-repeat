# Input

**Code:** [`input.h`](../../game/src/engine/input/input.h), [`player.cpp`](../../game/src/player/player.cpp), [`menu.cpp`](../../game/src/ui/menu/menu.cpp).

`CaptureInput()` reads raylib once per frame. Pass the resulting `InputFrame` into game/level/menu updates instead of reading keys from physics or event code. Tests construct snapshots directly.

| Field | Binding / meaning |
| --- | --- |
| `move`, `face` | A/D or Left/Right; signed movement and directional press |
| `jump` | Held W, Up or Space |
| `duck` | Held S, Down or either Shift |
| `climb` | Held W or Up; only enabled by the level when supported |
| `interact` | E, pressed once |
| `pause`, `back`, `confirm` | Esc/P, Esc/Backspace, Enter (including keypad) |
| `up`, `down`, `decrease`, `increase` | Menu navigation and sliders; Tab also moves down |
| `minimum`, `maximum` | Home/End for slider limits |
| `mouse`, `click`, `mouseDown` | Logical canvas position and button state |
| `toggleFullscreen` | Desktop F11 or Alt+Enter |
| `checkpointShortcut` | 1–9; only used with effective debug checkpoint shortcuts; 1 restarts the level |

Movement buttons are held inputs; interaction and menu actions are edge-triggered. `Level::PlayerControls` can transform a copy for scripted sequences. Keep original input for stage logic when needed. Update the Controls panel in `ui/menus/menus.cpp` if bindings change.
