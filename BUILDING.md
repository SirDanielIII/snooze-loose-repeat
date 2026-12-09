# 🚀 Building the Game

The game uses **C++20**, **CMake 3.24 or newer**, and **raylib**. This guide covers Windows desktop builds with **MinGW/GCC** and browser builds with **Emscripten**.

> The game source lives in `game`.  
> VS Code and CLion use separate build folders under `build`.

---

## 📚 Table of Contents

- [1. Prerequisites](#1-prerequisites)
    - [C/C++ Compiler](#cc-compiler)
    - [CMake](#cmake)
    - [Ninja](#ninja)
- [2. Project Build Layout](#2-project-build-layout)
- [3. Visual Studio Code](#3-visual-studio-code)
    - [Install Extensions](#install-extensions)
    - [Open the Workspace](#open-the-workspace)
    - [Select CMake](#select-cmake)
    - [Select the Compiler](#select-the-compiler)
    - [Configure](#configure)
    - [Build](#build)
    - [Run and Debug with CMake Tools](#run-and-debug-with-cmake-tools)
- [4. CLion](#4-clion)
    - [Open the Project](#open-the-project)
    - [Set the Toolchain](#set-the-toolchain)
    - [Set the Build Directory](#set-the-build-directory)
    - [Build and Run](#build-and-run)
- [5. Windows Standalone Builds](#5-windows-standalone-builds)
    - [Portable Windows builds in CLion](#portable-windows-builds-in-clion)
    - [Package a Windows release](#package-a-windows-release)
    - [Embedded assets and development options](#embedded-assets-and-development-options)
- [6. Building for the Web (WebAssembly)](#6-building-for-the-web-webassembly)
    - [Install Emscripten](#install-emscripten)
    - [Configure and Build](#configure-and-build)
    - [Run Locally](#run-locally)
    - [Hosting and Embedding](#hosting-and-embedding)
    - [Current Limitations](#current-limitations)
- [7. Testing](#7-testing)
    - [Build for Testing](#build-for-testing)
    - [Automated Tests](#automated-tests)
    - [Smoke Tests](#smoke-tests)
    - [Smoke Tests with Screenshots](#smoke-tests-with-screenshots)
    - [Command-Line Options](#command-line-options)
- [8. Troubleshooting](#8-troubleshooting)
    - [`raylib.h` is not found](#raylibh-is-not-found)
    - [CMake cannot download raylib](#cmake-cannot-download-raylib)
    - [VS Code is using the wrong CMake](#vs-code-is-using-the-wrong-cmake)
    - [CLion is using the wrong CMake or compiler](#clion-is-using-the-wrong-cmake-or-compiler)
    - [CLion fails to reload after successful CMake configuration](#clion-fails-to-reload-after-successful-cmake-configuration)
    - [VS Code hides `.exe` files](#vs-code-hides-exe-files)
    - [Wrong build directory](#wrong-build-directory)
    - [PowerShell `where cmake` does nothing](#powershell-where-cmake-does-nothing)
- [Runtime assets and source layout](#runtime-assets-and-source-layout)

---

# 1. Prerequisites

The examples in this guide use:

```text
C:\Tools
```

as the folder where development tools are stored.

You may use a different location, but update the paths in the examples accordingly.

## C/C++ Compiler

Install a Windows C/C++ compiler with C++20 support, such as **MinGW-w64 / GCC**.

If you need a tutorial, you can watch this one: https://youtu.be/3OUu7t9nsFk.

The video uses **[WinLibs](https://winlibs.com/)** and extracts the MinGW folder into:

```text
C:\Tools\mingw64
```

After extracting it, add the compiler's `bin` folder to your Windows `PATH`:

```text
C:\Tools\mingw64\bin
```

Verify the installation:

```powershell
gcc --version
g++ --version
(Get-Command gcc).Source
(Get-Command g++).Source
```

The version commands should print compiler information, and the paths should point to `C:\Tools\mingw64\bin`. WinLibs GCC 16.2.0 (x86_64, UCRT, POSIX, SEH) is the recommended Windows toolchain for this project.

---

## CMake

Download the Windows x64 ZIP binary distribution of a **stable CMake release (3.24 or newer)** from the [CMake download page](https://cmake.org/download/). The `3.30` in `cmake_minimum_required(VERSION 3.24...3.30)` sets the policy compatibility level, not a maximum supported CMake version.

Extract the ZIP into your "Tools" directory.

For the examples in this guide, the extracted folder is **renamed to `cmake`**, giving:

```text
C:\Tools\cmake
```

The CMake executable should therefore be located at:

```text
C:\Tools\cmake\bin\cmake.exe
```

Add the CMake `bin` folder to your Windows `PATH`. Make sure it takes precedence over the WinLibs `bin` folder for CMake commands:

```text
C:\Tools\cmake\bin
```

Verify:

```powershell
cmake --version
(Get-Command cmake).Source
where.exe cmake
```

Confirm that the reported version is at least 3.24 and that the selected executable is `C:\Tools\cmake\bin\cmake.exe`. Reopen your terminal after changing `PATH`.

> [!IMPORTANT]
> WinLibs may include its own copy of CMake at:
>
> ```text
> C:\Tools\mingw64\bin\cmake.exe
> ```
>
> For this project, use the standalone Kitware CMake installation:
>
> ```text
> C:\Tools\cmake\bin\cmake.exe
> ```
>
> Use this standalone CMake installation in VS Code and for command-line builds. In CLion, use its bundled CMake if the standalone version fails to reload the project (see [CLion reload troubleshooting](#clion-fails-to-reload-after-successful-cmake-configuration)). Keep GCC and G++ from WinLibs. The CMake bundled with WinLibs has encountered TLS certificate verification errors when downloading raylib.

With the example layout used throughout this guide:

```text
C:\Tools\
├── cmake\
│   └── bin\
│       └── cmake.exe
└── mingw64\
    └── bin\
        ├── gcc.exe
        └── g++.exe
```

A typical setup is therefore:

```text
CMake:
C:\Tools\cmake\bin\cmake.exe

C compiler:
C:\Tools\mingw64\bin\gcc.exe

C++ compiler:
C:\Tools\mingw64\bin\g++.exe
```

---

## Ninja

CLion can use its bundled Ninja executable. For the command-line Windows and WebAssembly examples, Ninja must also be available on `PATH`.

If `ninja --version` fails, download the Windows binary from the [Ninja releases page](https://github.com/ninja-build/ninja/releases), extract it to `C:\Tools\ninja`, and add that directory to `PATH`. Reopen the terminal and verify:

```powershell
ninja --version
```

---

# 2. Project Build Layout

The CMake source directory is:

```text
game/
```

Each IDE gets its own build directory; browser builds use a separate directory:

```text
build/
├── vscode/
├── clion/
└── web/
```

This keeps CMake caches and generated files separate between IDEs.

The intended layout is:

```text
CISC_320_RagebaitGame/
├── assets/
├── build/
│   ├── vscode/
│   ├── clion/
│   └── web/
└── game/
    ├── CMakeLists.txt
    ├── src/
    ├── resources/
    └── projects/
```

> [!NOTE]
> Portable Windows builds and WebAssembly builds fetch and build raylib 6.0 with the selected toolchain rather than using an installed native raylib package. Other desktop configurations first try an installed raylib package through `FetchContent`'s `FIND_PACKAGE_ARGS`; if none is found, they download raylib 6.0. The installed-package lookup does not specify a version constraint.
>
> Desktop builds also use GLFW for native 16:9 window resizing. The downloaded raylib supplies it automatically. When using an installed raylib package, install its matching GLFW development package so CMake can find `glfw3`.

---

# 3. Visual Studio Code

## Install Extensions

Install these Microsoft extensions:

- **C/C++**
- **CMake Tools**

---

## Open the Workspace

In VS Code, do:

```text
File → Open Workspace from File...
```

and open:

```text
game/projects/VSCode/main.code-workspace
```

The workspace opens the repository root so you can access `assets`, `build`, and `game` in one VS Code window.

---

## Select CMake

Open VS Code settings:

```text
Ctrl+Shift+P
→ Preferences: Open Workspace Settings (JSON)
```

Add the following settings to the workspace's existing `settings` object. This selects CMake and sets the source and build directories for this project:

```json
{
  "cmake.cmakePath": "C:/Tools/cmake/bin/cmake.exe",
  "cmake.sourceDirectory": "${workspaceFolder}/game",
  "cmake.buildDirectory": "${workspaceFolder}/build/vscode"
}
```

> [!NOTE]
> `C:/Tools/...` is only the example location used in this guide. If you installed the tools somewhere else, use your own paths.

---

## Select the Compiler

Open the Command Palette:

```text
Ctrl+Shift+P
```

Run:

```text
CMake: Select a Kit
```

Choose the MinGW/GCC toolchain, for example:

```text
GCC x86_64-w64-mingw32
```

using:

```text
C:\Tools\mingw64\bin\gcc.exe
C:\Tools\mingw64\bin\g++.exe
```

---

## Configure

Run:

```text
Ctrl+Shift+P
→ CMake: Configure
```

VS Code should configure:

```text
game/ → build/vscode/
```

In the CMake output, confirm the command starts with:

```text
C:/Tools/cmake/bin/cmake.exe
```

and not:

```text
C:/Tools/mingw64/bin/cmake.exe
```

---

## Build

Use either:

- the **Build** button in the CMake Tools status bar (see bottom-left), or
- `Ctrl+Shift+P → CMake: Build`

The resulting files will be generated under:

```text
build/vscode/
```

For a single-configuration Windows build, the executable is:

```text
build/vscode/snooze-lose-repeat/snooze-lose-repeat.exe
```

## Run and Debug with CMake Tools

Use `CMake: Set Launch/Debug Target` to select `snooze-lose-repeat`, then run `CMake: Run Without Debugging` or `CMake: Debug` from the Command Palette.

The existing root `.vscode/tasks.json` and `.vscode/launch.json` invoke the legacy Makefile. Use the CMake Tools commands above for the current workflow.

---

# 4. CLion

## Open the Project

Open the parent project folder:

```text
CISC_320_RagebaitGame/
```

If CLion does not automatically detect the game target, locate:

```text
game/CMakeLists.txt
```

right-click the file, and load it as a CMake project.

---

## Set the Toolchain

Go to **File → Settings → Build, Execution, Deployment → Toolchains**.
Add or select a MinGW toolchain using the separately installed WinLibs compiler.

| Setting | Value |
| --- | --- |
| Toolset | `C:\Tools\mingw64` |
| CMake | Bundled (recommended for CLion); standalone Kitware CMake if compatible |
| Build Tool | Bundled Ninja |
| C Compiler | `C:\Tools\mingw64\bin\gcc.exe` |
| C++ Compiler | `C:\Tools\mingw64\bin\g++.exe` |
| Debugger | Bundled GDB |

> [!IMPORTANT]
> CLion's bundled GCC 15.2.0 encountered static linking errors (`__intrinsic_setjmpex` and `__ms_vsnprintf`) when building the portable executable. Use the separately installed WinLibs GCC 16.2.0 (x86_64, UCRT, POSIX, SEH) instead.
>
> In the CMake field, select **Bundled** if the standalone Kitware executable installed in [Prerequisites](#cmake) fails to reload the project. Standalone CMake has successfully generated build files, but CLion has failed to import them, including with CMake 4.5.0-rc3 and after updating CMake. Bundled CMake previously worked with the external compiler. Do not use the CMake executable shipped with WinLibs or disable TLS certificate verification. See [CLion reload troubleshooting](#clion-fails-to-reload-after-successful-cmake-configuration).

Select this toolchain in the active profile under **Settings → Build, Execution, Deployment → CMake**. After switching compilers, select **Tools → CMake → Reset Cache and Reload Project**. A fresh build directory is recommended when changing toolchains to avoid mixing compiled libraries.

Confirm the CMake configuration command uses the selected executable (CLion bundled or standalone Kitware CMake), not the WinLibs copy. The configuration output should identify the intended compiler:

```text
-- The C compiler identification is GNU 16.2.0
-- The CXX compiler identification is GNU 16.2.0
```

The reported version may differ if a newer compiler is installed. The compiler paths should point to your WinLibs installation, not CLion's bundled MinGW folder.

---

## Set the Build Directory

Go to:

```text
File
→ Settings
→ Build, Execution, Deployment
→ CMake
```

Select the WinLibs toolchain configured above, set **Generator** to Ninja, and set the **Build directory** to an absolute path under your repository checkout, for example:

```text
C:/Game_Dev_Projects/CISC_320_RagebaitGame/build/clion
```

Replace `C:/Game_Dev_Projects/CISC_320_RagebaitGame` with the actual location of your checkout.

---

## Build and Run

Use CLion's normal:

- **Build**
- **Run**
- **Debug**

controls.

The generated build files will stay under:

```text
build/clion/
```

---

# 5. Windows Standalone Builds

## Portable Windows builds in CLion

New Windows MinGW configurations default to `GAME_PORTABLE_BUILD=ON` and
`GAME_EMBED_ASSETS=ON`. The normal game target statically links raylib, GLFW
and the compiler runtimes, and embeds the game assets in the executable.
Windows system DLLs and working graphics drivers are still required.

For an existing CLion profile:

1. Open **Settings → Build, Execution, Deployment → CMake**.
2. Add `-DGAME_PORTABLE_BUILD=ON -DGAME_EMBED_ASSETS=ON` to **CMake options**.
3. Select **Tools → CMake → Reset Cache and Reload Project**.
4. Build normally. Use a Release profile for distribution.

The single-configuration output in `build/clion/snooze-lose-repeat/` contains:

```text
snooze-lose-repeat.exe
config.yaml
settings.yaml
```

The game creates `game.yaml` when saving progress. Distribute from a writable
folder. No loose `resources/` folder or separate compiler runtime DLLs should
be required with both options enabled.

## Package a Windows release

Alternatively, from the repository root, with WinLibs GCC/G++, standalone Kitware CMake and Ninja on `PATH`. Verify `(Get-Command cmake).Source` points to the standalone installation before configuring:

```powershell
cmake -S game -B build/windows-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DGAME_PORTABLE_BUILD=ON -DGAME_EMBED_ASSETS=ON
cmake --build build/windows-release --parallel 4
ctest --test-dir build/windows-release --output-on-failure
cmake --build build/windows-release --target package
```

The ZIP is `build/windows-release/dist/snooze-lose-repeat-windows.zip`.
In CLion, build the `package` target in the Release profile (or run the same
package command with the active profile's build directory instead).
The package contains fresh default YAML files, not your personal settings or save.

For an unpacked distribution instead of a ZIP:

```powershell
cmake --install build/windows-release --prefix build/standalone --component GameRuntime
```

## Embedded assets and development options

The Windows resource compiler bundles runtime assets as native executable
resources. At startup, the game extracts them into a unique OS temporary
folder so existing file loaders and streamed music continue working. Normal
exit removes this folder; a crash can leave it behind. Allow approximately
172 MiB of temporary disk space. Embedding increases executable size and
asset edits require relinking.

| CMake option | Effect |
| --- | --- |
| `-DGAME_PORTABLE_BUILD=ON -DGAME_EMBED_ASSETS=ON` | Portable EXE with embedded assets (Windows MinGW default) |
| `-DGAME_PORTABLE_BUILD=ON -DGAME_EMBED_ASSETS=OFF` | Portable EXE with loose assets; useful for asset development |
| `-DGAME_PORTABLE_BUILD=OFF -DGAME_EMBED_ASSETS=OFF` | Original non-portable development build |

Use a fresh build directory when switching modes to avoid stale output files.
An **Entry Point Not Found** error involving a C++ symbol can indicate an
incompatible runtime DLL. Use the portable build for distribution, or the
runtime DLLs from the exact compiler used by a non-portable build.

---

# 6. Building for the Web (WebAssembly)

## Install Emscripten

The browser build uses Emscripten, not MinGW. Keep its build directory separate
from CLion and VS Code desktop builds.

Install the [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html).
For Windows, open **Command Prompt** (cmd.exe), then run the following from a
folder outside the game repository. Git is required:

```bat
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
emsdk.bat install latest
emsdk.bat activate latest
emsdk_env.bat
```

## Configure and Build

Keep using the same Command Prompt so the activated SDK environment remains
available. Change to the game repository root (replace the path as needed):

```bat
cd /d C:\Game_Dev_Projects\CISC_320_RagebaitGame
emcc --version
where.exe cmake
ninja --version
emcmake cmake -S game -B build/web -G Ninja -DPLATFORM=Web -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/web --parallel 4
```

Use the standalone Kitware CMake from the prerequisites (the first result from `where.exe cmake` should point to it). Ninja must also be available in this environment. Emscripten supplies the web compiler, so do not force the native MinGW compiler in this profile. The expected output
in `build/web/snooze-lose-repeat/` is:

```text
snooze-lose-repeat.html
snooze-lose-repeat.js
snooze-lose-repeat.wasm
snooze-lose-repeat.data
icon.png
```

The `.data` file contains the runtime assets and default YAML files. Host all
five files together; the HTML file alone is not the game.

## Run Locally

With Python installed, run from the repository root:

```powershell
python -m http.server 8000 --directory build/web/snooze-lose-repeat
```

Open [http://localhost:8000/snooze-lose-repeat.html](http://localhost:8000/snooze-lose-repeat.html).
Use HTTP rather than opening the HTML directly from disk. Click the canvas to
focus keyboard input and enable browser audio if required.

## Hosting and Embedding

Upload all five build files to the same directory on a static web host, then
embed the hosted page using an iframe. Adjust the URL to your deployment:

```html
<iframe
    src="/game/snooze-lose-repeat.html"
    title="Snooze. Lose. Repeat."
    style="width: 100%; aspect-ratio: 16/9; border: 0;"
    allow="autoplay; fullscreen"
    allowfullscreen>
</iframe>
```

Serve `.wasm` as `application/wasm`. The web build can also be packaged as an
HTML5 game for a compatible hosting service.

## Current Limitations

- The asset download is approximately 172 MiB before transport compression.
- Settings and saves are session-only; persistent storage requires IndexedDB integration.
- Keyboard controls are required; this is not a touch/mobile port.
- Audio may require a click, and native desktop fullscreen behavior is unavailable.
- The WebAssembly build still requires local compilation and runtime verification.

See [CMake distribution notes](game/cmake/README.md) for the build-system reference.

---

# 7. Testing

Run the commands below from the repository root after configuring a desktop build. Ensure the compiler's `bin` directory and the standalone Kitware CMake `bin` directory are available on `PATH`; use `ctest` from the same standalone CMake installation. Use `build/vscode` or your configured build directory instead of `build/clion` where appropriate.

## Build for Testing

```powershell
cmake --build build/clion --parallel 4
```

These examples assume a single-configuration Windows build. For multi-configuration generators, pass `--config Debug` to the build, `-C Debug` to CTest, and adjust the executable path to include the configuration directory.

## Automated Tests

```powershell
ctest --test-dir build/clion --output-on-failure
```

Alternatively, run the window-free regression tests directly:

```powershell
& './build/clion/snooze-lose-repeat/snooze-lose-repeat.exe' --self-test
```

Both commands run the same tests covering configuration, save data, movement, stamina, collision, objects, events, level progression, menus, dialogue, assets and audio data. CTest registers `game_self_tests` for desktop builds with `BUILD_TESTING=ON` (the default). The test sources and executable test options are compiled regardless of that setting.

## Smoke Tests

Smoke tests create a hidden window and require graphics support. They check asset loading, audio playback, rendering all four levels, borderless fullscreen transitions and save operations.

```powershell
& './build/clion/snooze-lose-repeat/snooze-lose-repeat.exe' --smoke-test
```

Audio playback checks are skipped if no audio device is available. Persistence checks use isolated test destinations rather than normal player preferences or saves.

## Smoke Tests with Screenshots

```powershell
& './build/clion/snooze-lose-repeat/snooze-lose-repeat.exe' --smoke-test --capture-dir './build/test-captures'
```

This saves one rendered frame per level in `build/test-captures/` for manual visual inspection. Captures are not automatically compared with reference images.

## Command-Line Options

| Argument | Description |
| --- | --- |
| `--self-test` | Run window-free regression tests |
| `--smoke-test` | Run graphical and audio smoke tests |
| `--capture-dir <directory>` | Save screenshots during smoke testing |
| `--config <file>` | Use an alternative tuning configuration file |
| `--settings <file>` | Use an alternative settings file |

Both test runners return a nonzero exit code if any suite fails. See the [test guide](game/tests/README.md) for suite ownership and coverage.

---

# 8. Troubleshooting

## `raylib.h` is not found

Before the first successful CMake configuration, the IDE may show `#include "raylib.h"` as missing.

This is expected because raylib is downloaded through CMake's `FetchContent`.

To fix it, run **CMake: Configure** in VS Code, or **Tools → CMake → Reset Cache and Reload Project** in CLion.

After configuration, the IDE should receive the correct include paths.

---

## CMake cannot download raylib

If you see an SSL error such as:

```text
SSL Trust Anchors:
  no trust anchors configured

SSL certificate verification failed
```

CMake could not find the trusted certificates needed to verify the download. Check which CMake executable the IDE is using. In CLion, set the CMake field to Bundled or a compatible standalone Kitware executable. In VS Code and the terminal, use the standalone Kitware installation. Do not disable TLS certificate verification.

Check available CMake executables:

```powershell
where.exe cmake
```

With the example installation used in this guide, prefer:

```text
C:\Tools\cmake\bin\cmake.exe
```

instead of:

```text
C:\Tools\mingw64\bin\cmake.exe
```

---

## VS Code is using the wrong CMake

Set:

```json
"cmake.cmakePath": "C:/Tools/cmake/bin/cmake.exe"
```

Then run:

```text
Ctrl+Shift+P
→ CMake: Delete Cache and Reconfigure
```

Check the CMake output and make sure the command starts with:

```text
C:/Tools/cmake/bin/cmake.exe
```

---

## CLion is using the wrong CMake or compiler

Open **Settings → Build, Execution, Deployment → Toolchains** and check that the active MinGW toolchain uses:

```text
CMake:        Bundled (or compatible standalone Kitware CMake)
C compiler:   C:\Tools\mingw64\bin\gcc.exe
C++ compiler: C:\Tools\mingw64\bin\g++.exe
```

If static linking fails with `__intrinsic_setjmpex` or `__ms_vsnprintf`, check that CLion is not using its bundled GCC 15.2.0. Use the standalone WinLibs compiler recommended above.

Select the correct toolchain in the active CMake profile, then run **Tools → CMake → Reset Cache and Reload Project**. Use a fresh build directory when switching compilers. Check the configuration output before rebuilding.

---

## CLion fails to reload after successful CMake configuration

If the output ends with:

```text
-- Configuring done
-- Generating done
-- Build files have been written to: ...
CMake File API: Index: 0
[Failed to reload]
```

CMake generated the build files successfully, but CLion could not import the project. This is distinct from a compiler, linker or raylib download failure. A similar CMake File API compatibility issue is reported in [JetBrains CPP-53085](https://youtrack.jetbrains.com/issue/CPP-53085). The exact cause in this project has not been confirmed from the IDE log.

This symptom occurred with standalone CMake 4.5.0-rc3 and persisted after updating CMake. Updating CMake, resetting caches and using a fresh build directory alone are not guaranteed fixes.

1. In **Settings → Build, Execution, Deployment → Toolchains**, switch only CMake to **Bundled**. Keep the external WinLibs GCC/G++ and Ninja.
2. Select **Tools → CMake → Reset Cache and Reload Project**.
3. If the reload still fails, open **Help → Show Log in Explorer** and inspect `idea.log` for `CMakeApiTargetReader`, `IndexOutOfBoundsException` or `CMake File API`. Record the CLion version and both CMake versions when reporting the issue.

To check the generated build independently of CLion, run from the repository root (adjust the build directory to match your profile):

```powershell
& "C:\Tools\cmake\bin\cmake.exe" --build build/clion --target snooze-lose-repeat --parallel 8
```

A successful command-line build isolates the failure to the IDE reload. If it fails, inspect its compiler or linker output separately. Do not modify the game source or CMakeLists.txt solely because CLion cannot reload the project.

---

## VS Code hides `.exe` files

The raylib template may contain workspace settings that hide generated executables.

Check:

```json
"files.exclude"
```

inside the workspace or `.vscode/settings.json`.

Remove or disable any rule that hides:

```text
*.exe
```

---

## Wrong build directory

The expected layout is:

```text
build/
├── vscode/
├── clion/
└── web/
```

VS Code should use:

```text
build/vscode/
```

CLion should use:

```text
build/clion/
```

Keeping them separate prevents one IDE from overwriting another IDE's CMake cache or generator files.

---

## PowerShell `where cmake` does nothing

In PowerShell, `where` is an alias for `Where-Object`.

Use:

```powershell
where.exe cmake
```

or:

```powershell
(Get-Command cmake).Source
```

instead.

## Runtime assets and source layout

Runtime assets live in `game/resources/`. Embedded Windows builds store assets in the EXE and extract them to a temporary directory at startup; other desktop builds stage them in `resources/` beside the executable. Desktop `config.yaml`, `settings.yaml` and the generated `game.yaml` stay beside the executable. Builds refresh tuning from source and seed preferences only if absent; existing settings and saves are preserved. Web builds preload the assets and default YAMLs into a browser virtual filesystem; saves are session-only. See the [distribution build guide](game/cmake/README.md). Fonts live under `game/resources/fonts/`, runtime art under `game/resources/art/`, and archival source artwork under the root `assets/` folder. See the [developer documentation](docs/README.md) for asset and level system references.

Start at `game/src/main.cpp` for the level handler and frame loop. Level code is in `game/src/levels/`, menus and dialogue are in `game/src/ui/`, and window/settings/rendering support is in `game/src/engine/`. Player movement lives in `game/src/player/player.cpp`. Tests are in `game/tests`. CMake recursively discovers sources and headers under `game/src/`, including new feature folders, and test `.cpp` files under `game/tests/`. Add files and build normally; no manual source list is needed. Levels use numbered folders `level_0/` through `level_3/`. The original VS2022 template projects are not maintained; use the CMake workflow above.

Makefile and Ninja generators produce `compile_commands.json` in the build directory. Other generators ignore `CMAKE_EXPORT_COMPILE_COMMANDS`.
