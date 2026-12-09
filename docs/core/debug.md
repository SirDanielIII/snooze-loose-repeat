# Debug options

**Code:** [`config.h`](../../game/src/engine/config/config.h), [`config.cpp`](../../game/src/engine/config/config.cpp), [`progression.h`](../../game/src/levels/progression.h), [`menus.cpp`](../../game/src/ui/menus/menus.cpp), [`level.cpp`](../../game/src/levels/level.cpp).

Developer defaults live under `debug:` in `config.yaml`. After `gameCompleted` becomes true, the Settings menu exposes a Debug Options page. Player choices are optional overrides saved under `postgame_debug:` in `game.yaml`, not in preferences or developer tuning.

| Key / `DebugOption` | Behaviour |
| --- | --- |
| `show_hitboxes` / `Hitboxes` | Draw collision shapes and labels |
| `unlock_all_levels` / `UnlockLevels` | Bypass level selection locks; entering levels still records progression |
| `invincible` / `Invincible` | Prevent ordinary hazard deaths; `world-fall` and `sky-fall` still kill |
| `infinite_stamina` / `InfiniteStamina` | Keep stamina full and prevent exhaustion |
| `checkpoint_shortcuts` / `CheckpointShortcuts` | Number keys 1–9; 1 restarts the level, other supported keys are level-specific |

```cpp
if (config.DebugEnabled(DebugOption::Hitboxes)) {
    // Draw debug geometry.
}
```

`DebugEnabled` returns an explicit completed-save override if present, otherwise the developer default. Do not read raw debug booleans for effective gameplay decisions. `TogglePostgameDebug` rejects incomplete saves and invalid options; `Game` marks successful toggles dirty. `ResetProgression` clears overrides and completion but preserves developer settings. Completed saves have infinite replay lives even if invincibility is off.

Test overrides and persistence in [`session_tests.cpp`](../../game/tests/session_tests.cpp); checkpoint shortcuts in [`gameplay_regression_tests.cpp`](../../game/tests/gameplay_regression_tests.cpp). Keep void-death checks in the shared `Level` path.
