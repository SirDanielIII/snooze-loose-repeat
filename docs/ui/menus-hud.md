# Menus and HUD

**Code:** [`menus.cpp`](../../game/src/ui/menus/menus.cpp), [`menu.h`](../../game/src/ui/menu/menu.h), [`slider.h`](../../game/src/ui/slider/slider.h), [`gameplay_hud.cpp`](../../game/src/ui/hud/gameplay_hud.cpp), [`theme.h`](../../game/src/ui/theme.h).

`Game` owns menu state and applies actions (start, select, pause, resume, restart, settings, exit). Menu layouts live in `ui/menus`; shared navigation, button hit testing and slider logic live in `ui/menu` and `ui/slider`. Use `InputFrame` for mouse/keyboard navigation and logical rectangles for placement. UI controls update configuration through the game/window path, not by writing save files.

After completion, Settings exposes Debug Options (main and pause menus). `Game::Apply` handles `OpenDebugSettings` and `TogglePostgameDebug`; the save is marked dirty. See [Debug options](../core/debug.md).

The gameplay HUD is separate from world rendering. `DrawPlayerCard` displays lives and stamina; the ID header is Queen’s blue (`#002456`), the slot is red (`#C9002C`), and stamina retains its original green/gold/red palette. progression determines infinite lives. `hud_entrance` handles entrance animation. Level `DrawHud`/`DrawOverlay` can add local display effects. Level 3's ending/credits logic is in `level_3_ending.cpp`; Level 1's timer implementation is in `fake_timer.cpp`.

`theme.h` defines shared colors. `ui/text` handles text fitting, paragraphs and signs; `Resources` draws fonts in logical coordinates. Menu artwork uses Game Data and fallback theme fills. Keep the Controls panel synchronized with `CaptureInput`. Pause, settings and fullscreen must preserve viewport/input alignment.
