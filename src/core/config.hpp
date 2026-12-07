#pragma once

#include <string>
#include <unordered_map>

namespace aos {

enum class WindowMode {
    Windowed = 0,
    Borderless = 1,
    Fullscreen = 2
};

enum class GraphicsBackend {
    OpenGL = 0,
    Vulkan = 1,
    DX11   = 2, // Windows only
    DX12   = 3  // Windows only
};

enum class RecompTarget {
    NativeHost = 0, // Current host OS only (no Windows <-> Linux cross-target)
    Wasm       = 1  // WebAssembly (F1 Settings menu only, no launcher)
};

enum class AspectMode {
    Fit = 0,          // 3:2 GBA aspect ratio
    IntegerScale = 1, // Pixel-perfect integer scaling
    Stretch = 2       // Fill viewport
};

enum class BackgroundEffectType {
    Embers = 0,   // Spectral ice-blue soul wisps (Aria of Sorrow default)
    Dust   = 1,   // Soft ambient castle dust
    Snow   = 2,   // Gentle lunar snow
    None   = 3    // Disabled
};

struct GraphicsConfig {
    GraphicsBackend backend = GraphicsBackend::OpenGL;
    WindowMode windowMode = WindowMode::Windowed;
    int width = 1280;
    int height = 720;
    bool vsync = true;
    AspectMode aspectMode = AspectMode::Fit;
    bool linearFilter = false; // Crisp pixel-art by default
    BackgroundEffectType effectType = BackgroundEffectType::Embers;
    float effectIntensity = 1.0f;
    float vignetteIntensity = 0.68f;
    bool subtleParallax = true;
};

struct AudioConfig {
    float masterVolume = 0.85f;
    bool muted         = false;
};

struct ActionBinding {
    int keyboardScancode = 0;  // SDL_Scancode
    int gamepadButton    = -1; // SDL_GameControllerButton (-1 = unbound)
};

struct InputConfig {
    float leftStickDeadzone = 0.22f;
    bool leftStickAsDpad    = true;
    bool rumbleEnabled      = true;
    // Adaptive mobile touch controls (classic GBA ergonomic layout)
    bool touchControlsEnabled    = true;
    bool showTouchWithController = false;
    bool touchControlsPreview    = false;
    float touchOpacity           = 0.78f;
    float touchScale             = 1.00f;
    float touchDpadScale         = 1.00f;
    float touchButtonsScale      = 1.00f;
    float touchHorizontalMargin  = 0.03f;
    float touchVerticalOffset    = 0.05f;
    std::unordered_map<std::string, ActionBinding> bindings;
};

struct SystemConfig {
    bool pauseOnMenu  = true;
    bool enableRecomp = true;
};

struct AppConfig {
    std::string language = "en";
    RecompTarget target = RecompTarget::NativeHost;
    std::string selectedPackagePath;
    std::string extractedDataPath;
    GraphicsConfig graphics;
    AudioConfig audio;
    InputConfig input;
    SystemConfig system;

    static const char* GetNativeHostLabel();
    static AppConfig CreateDefault();
    bool LoadFromFile(const std::string& path);
    bool SaveToFile(const std::string& path) const;
};

} // namespace aos
