# Build, test and performance

Follow [BUILDING.md](../../BUILDING.md) for the initial CMake configuration (C++20, raylib 6.0). From the repository root, using the configured build directory:

```powershell
cmake --build build/clion --parallel 4
ctest --test-dir build/clion --output-on-failure
& './build/clion/snooze-lose-repeat/snooze-lose-repeat.exe' --smoke-test --capture-dir './build/test-captures'
```

Use `build/vscode` if appropriate; multi-config builds need `--config Release` / `-C Release` and the matching executable path.

- `--self-test` (also CTest): window-free regression checks, including shared physics, objects, dialogue, saves and level transitions. Gameplay cases cover 30/60/144 FPS.
- `--smoke-test`: hidden graphics window, asset/audio checks, drawing all levels, fullscreen and persistence. Captures are for inspection, not pixel-diff assertions. Requires graphics support; unavailable audio can be skipped.
- See [test suite index](../../game/tests/README.md). Add new checks to the matching suite; use explicit fixture config, not local debug settings.

## Measuring performance

Compare baseline and modified Release builds on the same machine, resolution, display mode, assets and save state. Disable the FPS cap for throughput measurements; use the same settings and scripted inputs for both builds. Record frame-time distributions (median and slow frames), not only average FPS. Check capped play separately. Verify captures and complete checkpoint/death/restart cases across all levels. Do not change the simulation timestep, hazard clocks, collision order or RNG calls to improve a benchmark.
