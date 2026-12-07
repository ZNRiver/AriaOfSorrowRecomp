#pragma once

#include "core/config.hpp"
#include "core/localization.hpp"
#include "core/recomp_hooks.hpp"
#include "input/input_manager.hpp"
#include "ui/effects.hpp"
#include "ui/screens/launcher_screen.hpp"
#include "ui/screens/settings_modal.hpp"
#include "ui/texture.hpp"
#include "ui/theme.hpp"
#include "ui/touch_controls.hpp"

#include <SDL.h>
#include <string>

namespace aos {

class App {
public:
    App() = default;
    ~App();

    bool Initialize();
    int Run();
    void Shutdown();

    void SetScreenshotCaptureDir(const std::string& dir) { captureDir_ = dir; }
    void ShowNotification(const std::string& message, float durationSeconds = 6.5f);

private:
    void ApplyWindowSettings();
    void LoadBackgroundTexture();
    void LaunchGameWithHint();
    static bool SaveFramebufferPng(const std::string& path, int width, int height);

    SDL_Window* window_ = nullptr;
    SDL_GLContext glContext_ = nullptr;
    bool initialized_ = false;
    bool running_ = false;
    bool settingsOpen_ = false;

    std::string configPath_;
    std::string captureDir_;
    int captureStage_ = 0;
    int captureFrames_ = 0;

    std::string toastMessage_;
    float toastElapsed_  = 0.0f;
    float toastDuration_ = 0.0f;

    AppConfig config_;
    Localization localization_;
    InputManager input_;
    RecompHooks hooks_;
    Theme theme_;
    Texture2D backgroundTexture_;
    BackgroundEffects effects_;
    LauncherScreen launcherScreen_;
    SettingsModal settingsModal_;
    TouchControls touchControls_;
};

} // namespace aos
