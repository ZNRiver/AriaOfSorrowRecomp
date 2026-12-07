<div align="center">

# AriaOfSorrowRecomp

**Native PC Static Recompilation of *Castlevania: Aria of Sorrow* (GBA)**

Built in **C++20 + CMake** with a unified gothic **Solar Eclipse** launcher, built-in **ARM/Thumb → x86_64** static recompiler, native GBA runtime, full controller support, and automatic multi-language UI.

[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](https://isocpp.org/)
[![CMake](https://img.shields.io/badge/CMake-3.20%2B-064F8C.svg)](https://cmake.org/)
[![SDL2 + OpenGL 3.3](https://img.shields.io/badge/Graphics-SDL2%20%2B%20OpenGL%203.3-5586A4.svg)](https://www.libsdl.org/)
[![License: MIT](https://img.shields.io/badge/License-MIT-7EB5E8.svg)](LICENSE)

</div>

---

## Screenshots

### Gothic Launcher, Target Switcher & Built-in Static Recompiler
*Ayami Kojima key art, Solar Eclipse Lunar Silver & Ice-Blue theme, drifting spectral soul wisps, automatic OS language detection, one-click `.gba` ROM extraction & recompilation, and a Recompile Target switcher (`Current OS Native` ↔ `WebAssembly (WASM)`).*

![AriaOfSorrowRecomp Launcher](docs/screenshots/launcher.png)

### Native Runtime & In-Game `F1` Notification
*Auto-launches directly into Castlevania: Aria of Sorrow after extraction (and on every subsequent startup), with crisp pixel-perfect 3:2 scaling, native GBA APU audio, and a non-intrusive top-center `F1` hint toast.*

![AriaOfSorrowRecomp Gameplay](docs/screenshots/gameplay.png)

### In-Game Settings & Controller Configuration (`F1`)
*Matching Eclipse-Blue modal overlay with live `SDL_GameController` detection, interactive Keyboard & Gamepad rebinding, analog stick deadzone & D-Pad emulation, vibration test, and language switching.*

![AriaOfSorrowRecomp Settings](docs/screenshots/settings.png)

### Platform-Aware Graphics Backend & Video Options
*Switch between **OpenGL**, **Vulkan**, **DirectX 11**, and **DirectX 12** on Windows (on Linux/macOS, DX11 and DX12 are automatically hidden, showing only **OpenGL** and **Vulkan**), plus GBA Aspect Ratio, Pixel-Perfect/Linear filtering, VSync, and background effects.*

![AriaOfSorrowRecomp Graphics Settings](docs/screenshots/graphics.png)

---

## Features

- **Unified GUI-First Workflow (No CLI Needed)**
  - Launch `AriaOfSorrowRecomp.exe`, pick your own *Castlevania: Aria of Sorrow* `.gba` ROM (supports Unicode/accented filenames like `Ária da Tristeza...`), and click **Extract**.
  - The built-in **ARM/Thumb → x86_64** static recompiler analyzes control flow, compiles native x86_64 machine code into `extracted/aria_of_sorrow.aot`, and **automatically launches the game**.
  - Subsequent launches go straight into the game with automatic persistent SRAM saving in a safe user folder (`Documents/AriaOfSorrowRecomp/saves/aria_of_sorrow.sav` on Windows & Android).
- **Authentic *Aria of Sorrow* Visual Identity**
  - Solar Eclipse Midnight Navy (`#090E1B`), Lunar Ice-Blue/Silver (`#7EB5E8`), and Deep Eclipse Sapphire (`#2B527A`) palette.
  - Configurable background effects (`Spectral Soul Wisps`, `Castle Dust`, `Lunar Snow`, `None`), vignette darkness, and subtle mouse parallax.
- **Full Keyboard & Controller Support (`SDL_GameController`)**
  - Automatic hot-plugging for Xbox, PlayStation, Switch Pro, and generic gamepads.
  - Interactive live rebinding for every GBA button, Left Stick as D-Pad, configurable deadzone, and haptic rumble test.
- **Automatic OS Language Detection (7 Languages)**
  - Automatically detects your PC's system language on first run (`Português (BR)`, `English`, `Deutsch`, `Español`, `Français`, `Italiano`, `日本語`), with instant live switching via the upward-opening language dropdown or Settings menu.
- **Platform-Aware Graphics Backends & Video Options**
  - **Graphics Backend**: `OpenGL`, `Vulkan`, `DirectX 11`, and `DirectX 12` on Windows (`DirectX 11` and `DirectX 12` are automatically excluded on Linux/macOS).
  - **Aspect Ratio**: `Fit (3:2 Original)`, `Integer Scale (Pixel Perfect)`, or `Stretch`.
  - **Filtering**: Crisp nearest-neighbor pixel art (default) or smooth linear filtering.
  - **Window Modes**: Windowed, Borderless Fullscreen (`F11`), and Fullscreen with VSync and smooth 60Hz pacing.
  - **Native GBA APU Audio**: Cycle-locked audio with Master Volume and Mute controls.
- **Native Host, Android APK & WebAssembly (WASM) Support**
  - **Desktop & WASM**: Switch targets strictly between the **current host OS** (`Windows (Native)`, `Linux (Native)`, `Android (Native)`) and **WebAssembly (`WASM`)** (WASM omits the launcher, keeps only the **`F1` Settings** overlay, and displays a clear browser save notice).
  - **Android APK (`android/`, package `org.ariaofsorrow.recomp`)**:
    - Landscape / tablet edge-to-edge fullscreen with gothic castle-stone sidebars framing the 3:2 GBA viewport and custom Soma Cruz icons.
    - Native Android Storage Access Framework (`ACTION_OPEN_DOCUMENT`) file picker to load `.gba` ROMs directly from any folder.
    - Native SDL2 GBA APU audio, Bluetooth/USB controller hot-plugging, and **customizable classic GBA + SotN-ergonomics touch controls** (spaced 60° cardinal D-Pad, tilted `B`/`A` buttons, `L`/`R`/`SELECT`/`START` pills, plus live size, D-Pad scale, A/B scale, opacity, margin, and vertical position sliders in Settings → Controls).
- **Safe Persistent Saves (Never Lost on Update or Uninstall)**
  - **Windows:** `Documents\AriaOfSorrowRecomp\saves\aria_of_sorrow.sav`
  - **Android:** Auto-mirrored to public `Documents/AriaOfSorrowRecomp/saves/aria_of_sorrow.sav` via MediaStore (survives full APK uninstall), plus one-tap **Import Save (.sav)** in Settings → General.
  - **Linux / macOS:** `~/.local/share/AriaOfSorrowRecomp/saves/` and `~/Library/Application Support/AriaOfSorrowRecomp/saves/`.
  - **WASM (Browser):** Displays an in-menu reminder to back up your `.sav` before closing the browser tab.

---

## Controls

Default bindings match the authentic physical Game Boy Advance layout of *Castlevania: Aria of Sorrow* (**B** on the left, **A** on the right). Every binding can be customized at any time via **`F1` → Controls**.

| In-Game Action | GBA Button | Keyboard | Controller (Xbox / PlayStation) |
| --- | --- | --- | --- |
| Move / Duck / Look Up | D-Pad | Arrow Keys (`↑ ↓ ← →`) | D-Pad or Left Analog Stick |
| **Attack / Cancel** *(Up + B = Bullet Soul)* | **B** | **`Z`** | **`X` / Square** |
| **Jump / Confirm** | **A** | **`X`** | **`A` / Cross** |
| **Backdash** *(Grave Keeper / Movement)* | **L** | **`A`** | **`LB` / `L1`** |
| **Guardian Soul** *(Blue Soul)* | **R** | **`S`** | **`RB` / `R1`** |
| **Status / Equipment / Souls Menu** | **Start** | **`Enter`** | **`Start` / `Options`** |
| **Castle Map** | **Select** | **`Backspace`** | **`Back` / `Select`** |

### System Hotkeys

| Key | Action |
| --- | --- |
| **`F1`** / **`Esc`** | Open / Close Settings & Controls |
| **`F8`** | Reset Game |
| **`F11`** | Toggle Borderless Fullscreen |

---

## Getting Started

1. Build `AriaOfSorrowRecomp` (see below) or download a release.
2. Run **`AriaOfSorrowRecomp.exe`**.
3. Click **Select File** and select your legally obtained *Castlevania: Aria of Sorrow* (`.gba`) ROM.
4. Click **Extract** — the recompiler builds `extracted/aria_of_sorrow.aot` and immediately launches the game.
5. Press **`F1`** at any time to adjust Controls, Graphics, Audio, or Language.

---

## Building from Source

### Prerequisites
- **CMake** 3.20+
- **C++20 compiler** (Visual Studio 2022/2026 MSVC on Windows, or GCC/Clang on Linux)
- **Ninja** (recommended) and **Git**

Dependencies (`SDL2`, `nlohmann/json`, `stb`) are fetched automatically via `CMake FetchContent`, and `Dear ImGui` is bundled in `third_party/imgui`.

### Build (Ninja Release)
```powershell
cmake --preset ninja-release
cmake --build --preset ninja-release
```

### Build (Visual Studio MSVC)
```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release
```

The built executable and copied `assets/` directory will be located in `build/ninja-release/` (or `build/windows-msvc/Release/`).

---

## Architecture Overview

| Directory / File | Description |
| --- | --- |
| `src/core/` | Application lifecycle (`app.cpp`), JSON config (`config.cpp`), OS auto-detected localization (`localization.cpp`), and recomp runtime bridge (`recomp_hooks.cpp`). |
| `src/input/` | SDL2 Keyboard & `SDL_GameController` manager with live interactive rebinding (`input_manager.cpp`). |
| `src/ui/` | Aria of Sorrow theme (`theme.cpp`), OpenGL textures (`texture.cpp`), particle effects (`effects.cpp`), custom widgets (`widgets.cpp`), Launcher screen, and `F1` Settings modal. |
| `recompiler/` | Built-in GBA ARM/Thumb control-flow analyzer (`rom_analyzer.cpp`) and native x86_64 code generator (`arm_thumb_to_x64.cpp`). |
| `runtime/` | Native GBA hardware runtime (`gba_cpu`, `gba_ppu`, `gba_apu`, `gba_bus`, `gba_bios`) and AOT executable memory loader (`aot_loader.cpp`). |
| `assets/` | Official key art (`textures/background.jpg`), 7 localization JSON files (`locales/`), and optional custom font overrides (`fonts/`). |

For detailed modification instructions and AI-agent recipes, see [AGENTS.md](AGENTS.md).

---

## Legal Notice

This project **does not** contain any copyrighted game assets, ROMs, or BIOS files. You must provide your own legally obtained copy of *Castlevania: Aria of Sorrow* (`.gba`) to extract and play. *Castlevania* is a registered trademark of Konami Digital Entertainment.
