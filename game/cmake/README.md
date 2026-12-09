# Distribution builds

CMake source: `game/`. Keep native and WebAssembly build directories separate.

## Windows (MinGW / CLion)

New Windows desktop MinGW configurations default to `GAME_PORTABLE_BUILD=ON` and `GAME_EMBED_ASSETS=ON`. In an existing CLion profile, set both options explicitly under **Settings > Build, Execution, Deployment > CMake**, then reset the CMake cache and reload. Choose Release for distribution.

```powershell
cmake -S game -B build/windows-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DGAME_PORTABLE_BUILD=ON -DGAME_EMBED_ASSETS=ON
cmake --build build/windows-release --parallel 4
ctest --test-dir build/windows-release --output-on-failure
cmake --build build/windows-release --target package
```

- Normal build output: `build/windows-release/snooze-lose-repeat/` (or the active CLion profile's build directory).
- ZIP: `build/windows-release/dist/snooze-lose-repeat-windows.zip`. `package` includes fresh defaults, not your saves.
- Extract to a writable folder; ship the EXE, `config.yaml` and `settings.yaml`. `game.yaml` is created by the game. No separately shipped compiler, GLFW or raylib DLLs are intended; Windows system DLLs and graphics drivers are still required.
- Assets are embedded as Windows RCDATA. The executable extracts them into a unique OS temporary directory on launch, retains them for streamed music, and removes them on normal exit. Allow approximately 172 MiB of temporary disk space; abrupt termination can leave that folder behind.
- Asset-only edits trigger relinking. For fast asset iteration, use `-DGAME_EMBED_ASSETS=OFF` to keep static linking but stage a loose `resources/` directory. To restore the old native development mode use `-DGAME_PORTABLE_BUILD=OFF` (embedding is then disabled). Use a fresh build directory to avoid stale staged files.

## WebAssembly (Emscripten)

Install and activate the [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html). Run from the repository root in its activated environment:

```powershell
emcmake cmake -S game -B build/web -G Ninja -DPLATFORM=Web -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/web --parallel 4
python -m http.server 8000 --directory build/web/snooze-lose-repeat
```

Open `http://localhost:8000/snooze-lose-repeat.html`. The output folder contains `.html`, `.js`, `.wasm`, `.data` and `icon.png` (favicon); host them together over HTTP(S). The `.data` includes assets and default YAMLs (about 172 MiB before transport compression). Do not distribute just the HTML. Click the canvas for keyboard focus; browser audio may require interaction. This is a desktop-keyboard game, not a touch port. Browser saves/settings are session-only; desktop fullscreen behavior is not available. Web builds are not yet runtime-verified.

Embed the hosted page in a website (adjust the path to your deployment):

```html
<iframe src="/game/snooze-lose-repeat.html" title="Snooze. Lose. Repeat."
        style="width:100%; aspect-ratio:16/9; border:0;" allow="autoplay; fullscreen"></iframe>
```
