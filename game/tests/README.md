# Tests

Run from the repository root with the compiler's runtime directory on `PATH`:

```powershell
cmake --build build/clion --parallel 4
ctest --test-dir build/clion --output-on-failure
& './build/clion/snooze-lose-repeat/snooze-lose-repeat.exe' --smoke-test
```

CTest invokes the same window-free checks as `--self-test`. The smoke suite creates a hidden window and requires graphics support. Audio playback checks skip when no audio device is available. Add `--capture-dir './build/test-captures'` to save representative frames. Both runners continue through independent suites after failures and return a nonzero exit code if any suite fails.

`test_runner.cpp` registers the suites. `test_suites.h` declares their entry points. `test_support.h` provides shared assertions, temporary directories, render targets, menu input helpers, credits completion, captures and result reporting.

| Suite files | Coverage |
|---|---|
| `config_tests.cpp` | YAML parsing, malformed values, tuning round trips and preference/save isolation |
| `ui_tests.cpp`, `session_tests.cpp` | Dialogue, sliders, menus, progression, reset/continue, checkpoint preservation and credits |
| `lives_tests.cpp` | Modes, persisted deaths, infinite replays, exhausted saves, loss sequence and real disk writes |
| `player_tests.cpp`, `crouch_jump_tests.cpp` | Movement, stamina, health, crouching, takeoff events and particles |
| `level_tests.cpp`, `level0_tests.cpp` | Level events, death simulation, checkpoints, keyed doors/traps and all level handoffs at 30/60/144 FPS; rooftop door approaches, save/Continue and final credits |
| `object_tests.cpp`, `collision_tests.cpp`, `event_manager_tests.cpp`, `bird_tests.cpp` | Shared world behavior, collision/contact rules and event lifecycles |
| `asset_tests.cpp`, `audio_tests.cpp` | Data import, animation, texture placement, audio requests and playback |
| `presentation_tests.cpp`, `collision_render_tests.cpp`, `sign_render_tests.cpp` | Native fonts, scaling, clipping, sign alignment and death/Entity rendering |
| `window_tests.cpp` | Windows resize messages; isolated to keep native headers separate from Raylib |

Gameplay tests use explicit fixture settings instead of mutable developer flags. The campus route declares the jump tuning it needs. Save tests write only to temporary directories; the smoke suite's persistence check temporarily enables writes to its own destination and restores the original settings afterward.

Bird regressions cover continuous flight after impact, full knockback at low/zero stamina, invincibility and non-climbable sensors. House checks verify the later fireplace retreat boundary, immediate Entity audio and high vent-anvil drops that stay grounded during death. Audio checks cover the earlier speeder cue and stopping old one-shots/loops at respawn; crush rendering retains blood through the death pause.

Retired checks included the old house walkthrough's furniture coordinates, assertions that every optional art assignment must have a PNG, exact prop/asset inventories, and repeated screenshot galleries. Their useful behavior is covered by focused checkpoint, key/door, transition, asset-manager and rendering tests. Grounding checks now use controlled level geometry; completion checks wait through the actual credits.

`gameplay_regression_tests.cpp` covers pause-menu order, checkpoint/full restarts without life refunds, the raised opening camera, fireplace volleys, persistent hazards, Entity/chicken retreats, the crash camera sequence, final-anvil checkpoints, rainbow catches and school object resets. Frame-dependent cases run at 30/60/144 FPS. The smoke suite checks that fullscreen uses a borderless desktop window and restores decorations. Manual playthroughs remain useful for pacing, reachability and switching applications with Alt+Tab.
