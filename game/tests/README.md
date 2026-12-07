# Tests

Run from the repository root with the compiler's runtime directory on `PATH`:

```powershell
cmake --build build/clion --parallel 4
ctest --test-dir build/clion --output-on-failure
& './build/clion/snooze-lose-repeat/snooze-lose-repeat.exe' --smoke-test
```

CTest invokes the same window-free checks as `--self-test`. The smoke suite creates a hidden window and requires graphics support. Audio playback checks skip when no audio device is available. Add `--capture-dir './build/test-captures'` to save one frame per level for manual inspection. Captures are not compared to reference pixels. Both runners continue through independent suites after failures and return a nonzero exit code if any suite fails.

`test_runner.cpp` registers the suites. `test_suites.h` declares their entry points. `test_support.h` provides shared assertions, temporary directories, render targets, menu input helpers, credits completion, captures and result reporting.

| Suite files | Coverage |
|---|---|
| `config_tests.cpp` | YAML parsing, malformed values, tuning round trips and preference/save isolation |
| `ui_tests.cpp`, `session_tests.cpp` | Dialogue, sliders, menus, progression, reset/continue, checkpoint preservation and credits |
| `lives_tests.cpp` | Modes, persisted deaths, infinite replays, exhausted saves, loss sequence and real disk writes |
| `player_tests.cpp`, `crouch_jump_tests.cpp` | Movement, stamina, health, ground-only crouching and jump clearance |
| `level_tests.cpp`, `level0_tests.cpp` | Level events, death simulation, checkpoints, keyed doors/traps and all level handoffs at 30/60/144 FPS; rooftop fall approaches, save/Continue and final credits |
| `object_tests.cpp`, `collision_tests.cpp`, `event_manager_tests.cpp`, `bird_tests.cpp` | Shared world behavior, collision/contact rules and event lifecycles |
| `gameplay_regression_tests.cpp` | Checkpoint and level restarts, persistent hazards, Entity/chicken attacks, crash timing and rainbow transitions |
| `asset_tests.cpp`, `audio_tests.cpp` | Data import, incremental asset loading, shared textures, missing files, audio requests and playback |

Gameplay tests use explicit fixture settings instead of mutable developer flags. The campus route declares the jump tuning it needs. Save tests write only to temporary directories; the smoke suite's persistence check temporarily enables writes to its own destination and restores the original settings afterward.

The five smoke groups check asset loading, audio playback, drawing all four levels without crashing, entering/leaving borderless fullscreen, and real save writes. Menu clicks and sliders retain input-mapping tests because incorrect hit testing can prevent playing or changing settings.

Cosmetic details are checked manually: fonts, colors, sign alignment, sprite placement, particle appearance, dialogue wording, fade curves and exact camera offsets. Automated tests retain gameplay consequences, including dialogue events that advance scripts, collecting keys, opening doors, audio cue timing, death/respawn and completing credits.

Frame-dependent gameplay cases run at 30/60/144 FPS. Door tests check key collection and door state rather than notification spelling. Gameplay fixtures should follow current level geometry; a visual or text change should not require updating unrelated assertions.
