# AGENTS.md — AriaOfSorrowRecomp Architecture & Modification Guide

This project is a **Castlevania: Aria of Sorrow (GBA)** static recompilation built with **C++20 + CMake**, combining a built-in ARM/Thumb -> x86_64 static recompiler, a native GBA runtime, and the gothic **Recomp Template** UI themed with Aria of Sorrow's Solar Eclipse / Lunar Silver & Ice-Blue palette.

---

## 1. Repository Map

| Path | Responsibility |
| --- | --- |
| `CMakeLists.txt` | Builds `AriaOfSorrowRecomp` (SDL2 + OpenGL 3.3 + Dear ImGui + built-in static recompiler + GBA runtime). Copies `assets/` next to the binary on post-build. |
| `src/core/game_identity.hpp` | Branding, version badge (`v1.0.0`), window title, `*.gba` file filter, and asset/output paths. |
| `src/core/app.hpp` / `.cpp` | Main lifecycle, SDL2 + OpenGL 3.3 + ImGui setup, 60Hz GBA frame pacing, `F1`/`Esc`/`F8`/`F11` hotkeys, auto-launch on extraction, and top-center `F1` toast notification. |
| `src/core/config.hpp` / `.cpp` | Persistent `config.json` (Graphics + GBA Aspect/Filter, Audio, Input bindings, System options, Language). |
| `src/core/localization.hpp` / `.cpp` | Auto-discovers `assets/locales/*.json` (`en`, `pt_br`, `de`, `es`, `fr`, `it`, `ja`). |
| `src/core/recomp_hooks.hpp` / `.cpp` | Connects the launcher UI to `RomAnalyzer`, `ArmThumbToX64`, `aot_loader`, `GbaBus`, `GbaCpu`, `GbaPpu`, and `GbaApu`. |
| `src/input/input_manager.hpp` / `.cpp` | Keyboard + `SDL_GameController` hot-plugging, interactive rebinding, Left Stick as D-Pad, deadzone, and rumble test. |
| `src/ui/theme.hpp` / `.cpp` | **Aria of Sorrow** palette (`ThemeColors::AriaOfSorrow()`: Midnight Eclipse Navy `#090E1B`, Lunar Ice-Blue `#7EB5E8`, Deep Eclipse Sapphire `#2B527A`, Spectral Soul Wisps) + Serif/CJK font loader. |
| `src/ui/effects.hpp` / `.cpp` | Full-bleed aspect-cover Ayami Kojima Aria of Sorrow artwork, mouse parallax, dark vignette, and particles (`Embers` / Spectral Soul Wisps, `Dust`, `Snow`, `None`). |
| `src/ui/widgets.hpp` / `.cpp` | Custom widgets (`OrnateButton`, `TopCornerIconButton`, `UpwardLanguageDropdown`, `GoldTabButton`, `GoldProgressBar`, `RenderToastNotification`). |
| `src/ui/touch_controls.hpp` / `.cpp` | SotN Mobile-style adaptive virtual touch controls (Eclipse D-Pad ring, GBA A/B/L/R buttons, MAP/START/MENU pills). Auto-hides when a Bluetooth/USB gamepad is connected. |
| `android/` | Complete Android APK Gradle + NDK project (`org.ariaofsorrow.recomp`, OpenGL ES 3.0, Soma Cruz icons in `res/mipmap-*/`, native Android SAF ROM picker, controller + touch support). |
| `setup.py` | Cross-platform Python toolchain installer (`--check`, `--native`, `--wasm`, `--android`, `--all`) for Windows, Linux, and macOS. |
| `src/ui/screens/launcher_screen.cpp` | Main launcher/extractor screen (`Select File` -> `Extract` -> auto-launch). |
| `src/ui/screens/settings_modal.cpp` | Modal overlay (`F1`) with **Controls**, **Graphics**, **Audio**, and **General** tabs (including Reset Game & Return to Launcher). |
| `recompiler/` | Built-in ARM/Thumb -> x86_64 static recompiler (`rom_analyzer.cpp`, `arm_thumb_to_x64.cpp`). |
| `runtime/` | Native GBA runtime (`aot_loader.cpp`, `gba_cpu.cpp`, `gba_ppu.cpp`, `gba_apu.cpp`, `gba_bus.cpp`, `gba_bios.cpp`). |
| `assets/textures/background.jpg` | Official Ayami Kojima *Castlevania: Aria of Sorrow* key art background. |
| `assets/locales/*.json` | 7 translation files (`en`, `pt_br`, `de`, `es`, `fr`, `it`, `ja`). |

---

## 2. Common Modification Recipes

- **Change background art:** Replace `assets/textures/background.jpg` (or `.png`).
- **Change colors / palette:** Edit `ThemeColors::AriaOfSorrow()` in `src/ui/theme.cpp`.
- **Change or add visual effects:** Edit `BackgroundEffectType` in `src/core/config.hpp` and `src/ui/effects.cpp`.
- **Add or edit languages:** Add or edit JSON files in `assets/locales/*.json`.
- **Modify GBA controls / hotkeys:** Edit defaults in `src/core/config.cpp`, action list in `src/input/input_manager.cpp`, and keypad mapping in `RecompHooks::PollGbaKeypad()` (`src/core/recomp_hooks.cpp`).
- **Graphics Backend (`GraphicsConfig::backend`):** Platform-aware selector in Settings -> Graphics (`OpenGL`, `Vulkan`, `DirectX 11`, `DirectX 12` on Windows; `OpenGL` and `Vulkan` only on Linux/macOS via `#ifdef _WIN32`).
- **Recompile Target (`AppConfig::target`):** Switches strictly between the **current host OS** (`NativeHost`) and **WebAssembly (`Wasm`)** (no Windows ↔ Linux cross-targeting). WASM builds omit the launcher and include only the game + `F1` Settings menu.
