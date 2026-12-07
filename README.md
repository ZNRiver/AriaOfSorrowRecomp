# AriaOfSorrowRecomp

Native PC static recompilation of **Castlevania: Aria of Sorrow (GBA)** in **C++20 + CMake**, featuring a unified gothic launcher, built-in ARM/Thumb -> x86_64 static recompiler, native GBA runtime, controller support, and multi-language UI.

## How to Use

1. Launch `AriaOfSorrowRecomp.exe`.
2. Click **Select File** and choose your legally obtained *Castlevania: Aria of Sorrow* (`.gba`) ROM.
3. Click **Extract** — the built-in static recompiler analyzes and compiles ARM/Thumb code to native x86_64 (`extracted/aria_of_sorrow.aot`) and **automatically launches the game**.
4. Press **`F1`** at any time to open **Settings & Controls** (Keyboard/Gamepad rebinding, Aspect Ratio, Pixel-Perfect/Linear filter, Audio, Language).

## Hotkeys

- **`F1`** / **`Esc`** — Open / Close Settings & Controls
- **`F8`** — Reset Game
- **`F11`** — Toggle Borderless Fullscreen

## Building from Source

```powershell
cmake --preset ninja-release
cmake --build --preset ninja-release
```

Dependencies (`SDL2`, `nlohmann/json`, `stb`) are fetched automatically via `CMake FetchContent`, and `Dear ImGui` is bundled in `third_party/imgui`.

See [AGENTS.md](AGENTS.md) for the full architecture and modification guide.
