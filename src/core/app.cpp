#include "core/app.hpp"
#include "core/game_identity.hpp"
#include "platform/file_dialog.hpp"
#include "ui/widgets.hpp"

#ifdef __ANDROID__
#include <SDL_opengles2.h>
#else
#include <SDL_opengl.h>
#endif
#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl2.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#endif

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <vector>

namespace aos {

namespace fs = std::filesystem;

App::~App() {
    Shutdown();
}

bool App::Initialize() {
    SDL_SetHint(SDL_HINT_ACCELEROMETER_AS_JOYSTICK, "0");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
#ifdef __ANDROID__
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "1");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
#endif
    config_ = AppConfig::CreateDefault();
    configPath_ = GameIdentity::ConfigFilePath;
#ifdef __ANDROID__
    if (const char* internalDir = SDL_AndroidGetInternalStoragePath()) {
        configPath_ = std::string(internalDir) + "/config.json";
        config_.extractedDataPath = std::string(internalDir) + "/extracted";
    }
#endif
    config_.LoadFromFile(configPath_);

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER | SDL_INIT_HAPTIC | SDL_INIT_TIMER) != 0) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
#ifdef __ANDROID__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
#endif
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

#ifdef __ANDROID__
    Uint32 windowFlags = SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN | SDL_WINDOW_ALLOW_HIGHDPI;
#else
    Uint32 windowFlags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
#endif
    window_ = SDL_CreateWindow(
        GameIdentity::WindowTitle,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        config_.graphics.width,
        config_.graphics.height,
        windowFlags
    );
    if (!window_) {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        return false;
    }

    SDL_SetWindowMinimumSize(window_, 960, 540);

    glContext_ = SDL_GL_CreateContext(window_);
    if (!glContext_) {
        std::fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        return false;
    }
    SDL_GL_MakeCurrent(window_, glContext_);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    io.IniFilename = nullptr;

    ImGui_ImplSDL2_InitForOpenGL(window_, glContext_);
#ifdef __ANDROID__
    ImGui_ImplOpenGL3_Init("#version 300 es");
#else
    ImGui_ImplOpenGL3_Init("#version 330");
#endif

    theme_.Initialize(GameIdentity::FontsDirectory);
    localization_.LoadDirectory(GameIdentity::LocalesDirectory);
    if (config_.language.empty()) {
        config_.language = localization_.DetectSystemLanguage();
    }
    localization_.SetLanguage(config_.language);
    input_.Initialize();
    LoadBackgroundTexture();
    ApplyWindowSettings();

    // On WebAssembly (WASM), skip the launcher completely and boot directly into the game (F1 Settings only)
#ifdef __EMSCRIPTEN__
    LaunchGameWithHint();
#else
    if (captureDir_.empty() && hooks_.HasExtractedGameFiles(config_.extractedDataPath)) {
        LaunchGameWithHint();
    }
#endif

    initialized_ = true;
    running_ = true;
    return true;
}

bool App::SaveFramebufferPng(const std::string& path, int width, int height) {
    if (width <= 0 || height <= 0) return false;
    std::vector<unsigned char> pixels(static_cast<size_t>(width) * static_cast<size_t>(height) * 4u);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

    // Flip vertically (OpenGL origin is bottom-left)
    const size_t rowBytes = static_cast<size_t>(width) * 4u;
    std::vector<unsigned char> flipped(pixels.size());
    for (int y = 0; y < height; ++y) {
        std::memcpy(
            flipped.data() + static_cast<size_t>(y) * rowBytes,
            pixels.data() + static_cast<size_t>(height - 1 - y) * rowBytes,
            rowBytes
        );
    }
    return stbi_write_png(path.c_str(), width, height, 4, flipped.data(), width * 4) != 0;
}

void App::ShowNotification(const std::string& message, float durationSeconds) {
    toastMessage_  = message;
    toastElapsed_  = 0.0f;
    toastDuration_ = durationSeconds;
}

void App::LaunchGameWithHint() {
    if (hooks_.LaunchGame(config_)) {
#ifndef __ANDROID__
        ShowNotification(localization_.Get("notification.f1_settings"), 6.5f);
#endif
    }
}

void App::LoadBackgroundTexture() {
#ifdef __ANDROID__
    if (backgroundTexture_.LoadFromFile(GameIdentity::BackgroundImagePath)) return;
    if (backgroundTexture_.LoadFromFile(GameIdentity::BackgroundFallback))  return;
#else
    if (fs::exists(GameIdentity::BackgroundImagePath) &&
        backgroundTexture_.LoadFromFile(GameIdentity::BackgroundImagePath)) {
        return;
    }
    if (fs::exists(GameIdentity::BackgroundFallback) &&
        backgroundTexture_.LoadFromFile(GameIdentity::BackgroundFallback)) {
        return;
    }
#endif
    backgroundTexture_.CreateProceduralFallback(1280, 720);
}

void App::ApplyWindowSettings() {
    if (!window_) return;

    SDL_GL_SetSwapInterval(config_.graphics.vsync ? 1 : 0);

#ifndef __ANDROID__
    switch (config_.graphics.windowMode) {
        case WindowMode::Windowed:
            SDL_SetWindowFullscreen(window_, 0);
            SDL_SetWindowSize(window_, config_.graphics.width, config_.graphics.height);
            SDL_SetWindowPosition(window_, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
            break;

        case WindowMode::Borderless:
            SDL_SetWindowFullscreen(window_, SDL_WINDOW_FULLSCREEN_DESKTOP);
            break;

        case WindowMode::Fullscreen:
            SDL_SetWindowSize(window_, config_.graphics.width, config_.graphics.height);
            SDL_SetWindowFullscreen(window_, SDL_WINDOW_FULLSCREEN);
            break;
    }
#endif
}

int App::Run() {
    if (!initialized_) return 1;

#ifdef _WIN32
    timeBeginPeriod(1);
#endif
    using Clock = std::chrono::steady_clock;
    constexpr auto kFrameDuration = std::chrono::microseconds(16667);

    auto lastTime = Clock::now();
    auto nextFrameTime = lastTime + kFrameDuration;

    while (running_) {
        auto now = Clock::now();
        float dt = std::chrono::duration<float>(now - lastTime).count();
        if (dt > 0.1f) dt = 0.1f;
        lastTime = now;

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running_ = false;
                continue;
            }

            touchControls_.ProcessEvent(event);

            if (input_.ProcessEvent(event, config_.input)) {
                config_.SaveToFile(configPath_);
                continue;
            }

            ImGui_ImplSDL2_ProcessEvent(&event);

            if (event.type == SDL_KEYDOWN && !event.key.repeat) {
                SDL_Scancode sc = event.key.keysym.scancode;
                if (sc == SDL_SCANCODE_F1) {
                    settingsOpen_ = !settingsOpen_;
                    if (settingsOpen_) toastDuration_ = 0.0f;
                } else if (sc == SDL_SCANCODE_ESCAPE || sc == SDL_SCANCODE_AC_BACK) {
                    if (settingsOpen_) {
                        settingsOpen_ = false;
                    } else if (hooks_.IsGameRunning()) {
                        settingsOpen_ = true;
                        toastDuration_ = 0.0f;
                    }
                } else if (sc == SDL_SCANCODE_F11) {
                    config_.graphics.windowMode = (config_.graphics.windowMode == WindowMode::Windowed)
                        ? WindowMode::Borderless : WindowMode::Windowed;
                    ApplyWindowSettings();
                    config_.SaveToFile(configPath_);
                } else if (hooks_.IsGameRunning() && !settingsOpen_) {
                    if (sc == SDL_SCANCODE_F8) {
                        hooks_.ResetGame();
                        ShowNotification(localization_.Get("notification.game_reset"), 2.5f);
                    }
                }
            }
        }

        // Auto-launch game immediately after native extraction finishes, or notify when WASM project is generated
        RecompTarget doneTarget = RecompTarget::NativeHost;
        if (hooks_.ConsumeExtractionSuccess(&doneTarget)) {
            if (doneTarget == RecompTarget::Wasm) {
                ShowNotification(localization_.Get("notification.wasm_generated"), 6.5f);
            } else {
                LaunchGameWithHint();
            }
        }

        // Update toast timer
        if (toastDuration_ > 0.0f) {
            toastElapsed_ += dt;
            if (toastElapsed_ >= toastDuration_) {
                toastDuration_ = 0.0f;
                toastMessage_.clear();
            }
        }

        // Real-time controller hot-plug / disconnect sync (Bluetooth & USB)
        input_.Update();

        // Keep ImGui gamepad navigation active only in menus, never stealing in-game controls
        {
            ImGuiIO& io = ImGui::GetIO();
            if (hooks_.IsGameRunning() && !settingsOpen_) {
                io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableGamepad;
            } else {
                io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
            }
        }

        // Step GBA runtime or launcher particle effects
        if (hooks_.IsGameRunning()) {
            bool paused = settingsOpen_ && config_.system.pauseOnMenu;
            hooks_.TickGame(config_, input_, paused);
        } else {
            effects_.Update(dt, config_.graphics.effectType);
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        ImGuiViewport* vp = ImGui::GetMainViewport();

        if (hooks_.IsGameRunning()) {
            hooks_.RenderGame(ImGui::GetBackgroundDrawList(), vp->Pos, vp->Size, config_.graphics);
        } else {
#ifndef __EMSCRIPTEN__
            effects_.Render(
                ImGui::GetBackgroundDrawList(),
                vp->Pos,
                vp->Size,
                backgroundTexture_,
                config_.graphics,
                theme_.Colors()
            );

            LauncherActions launcherActions = launcherScreen_.Render(
                config_,
                localization_,
                hooks_,
                theme_,
                settingsOpen_
            );

            if (launcherActions.requestExit) running_ = false;
            if (launcherActions.requestOpenSettings) {
                settingsOpen_ = true;
                toastDuration_ = 0.0f;
            }
            if (launcherActions.requestLaunchGame) {
                LaunchGameWithHint();
            }
            if (launcherActions.configDirty) {
                config_.SaveToFile(configPath_);
            }
#endif
        }

        // Adaptive SotN Mobile-style touch controls while playing (auto-hides when gamepad connected)
        if (hooks_.IsGameRunning() && !settingsOpen_) {
            if (touchControls_.UpdateAndRender(
                    ImGui::GetForegroundDrawList(),
                    vp->Pos,
                    vp->Size,
                    config_.input,
                    input_,
                    theme_,
                    input_.HasController())) {
                settingsOpen_ = true;
                toastDuration_ = 0.0f;
                touchControls_.Clear();
            }
        } else {
            input_.ClearTouchStates();
            if (settingsOpen_) {
                touchControls_.Clear();
            }
        }

        bool pendingImportSave = false;
        if (settingsOpen_) {
            SettingsResult sRes = settingsModal_.Render(config_, localization_, input_, hooks_, theme_);
            if (sRes.graphicsChanged) ApplyWindowSettings();
            if (sRes.configDirty)     config_.SaveToFile(configPath_);
            if (sRes.requestResetGame) {
                hooks_.ResetGame();
                ShowNotification(localization_.Get("notification.game_reset"), 2.5f);
            }
            if (sRes.requestReturnToLauncher) {
                hooks_.ShutdownGame();
            }
            if (sRes.requestImportSave) {
                pendingImportSave = true;
            }
            if (sRes.closed) settingsOpen_ = false;
        }

        if (toastDuration_ > 0.0f && !toastMessage_.empty()) {
            constexpr float fadeIn  = 0.35f;
            constexpr float fadeOut = 0.65f;
            float alpha = 1.0f;
            if (toastElapsed_ < fadeIn) {
                alpha = toastElapsed_ / fadeIn;
            } else if (toastElapsed_ > toastDuration_ - fadeOut) {
                alpha = std::max(0.0f, (toastDuration_ - toastElapsed_) / fadeOut);
            }
            widgets::RenderToastNotification(
                ImGui::GetForegroundDrawList(),
                vp->Pos,
                vp->Size,
                toastMessage_,
                alpha,
                theme_
            );
        }

        ImGui::Render();
        int fbW = 0, fbH = 0;
        SDL_GL_GetDrawableSize(window_, &fbW, &fbH);
        glViewport(0, 0, fbW, fbH);
        glClearColor(0.02f, 0.03f, 0.06f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        // Optional automated pixel-perfect screenshot capture (--capture-screenshots <dir>)
        if (!captureDir_.empty()) {
            captureFrames_++;
            fs::path outDir(std::u8string_view(reinterpret_cast<const char8_t*>(captureDir_.data()), captureDir_.size()));
            std::error_code ec;
            fs::create_directories(outDir, ec);

            if (captureStage_ == 0 && captureFrames_ >= 45) {
                SaveFramebufferPng((outDir / "launcher.png").string(), fbW, fbH);
                captureStage_ = 1;
                captureFrames_ = 0;
                if (hooks_.HasExtractedGameFiles(config_.extractedDataPath)) {
                    LaunchGameWithHint();
                } else {
                    settingsOpen_ = true;
                    captureStage_ = 2;
                }
            } else if (captureStage_ == 1 && captureFrames_ >= 1550) {
                // Keep toast crisp at full alpha for the gameplay/title shot
                if (captureFrames_ == 1550) {
                    ShowNotification(localization_.Get("notification.f1_settings"), 6.5f);
                    toastElapsed_ = 1.0f;
                } else if (captureFrames_ >= 1552) {
                    SaveFramebufferPng((outDir / "gameplay.png").string(), fbW, fbH);
                    settingsOpen_ = true;
                    toastDuration_ = 0.0f;
                    captureStage_ = 2;
                    captureFrames_ = 0;
                }
            } else if (captureStage_ == 2 && captureFrames_ >= 6) {
                SaveFramebufferPng((outDir / "settings.png").string(), fbW, fbH);
                settingsModal_.SetTab(SettingsModal::Tab::Graphics);
                captureStage_ = 3;
                captureFrames_ = 0;
            } else if (captureStage_ == 3 && captureFrames_ >= 6) {
                SaveFramebufferPng((outDir / "graphics.png").string(), fbW, fbH);
                running_ = false;
            }
        }

        SDL_GL_SwapWindow(window_);

        // Run blocking native file picker safely BETWEEN frames (prevents Android EGL/viewport cut-off)
        if (pendingImportSave) {
            auto picked = OpenNativeFileDialog("Import Save (.sav)", "GBA Save Files", "*.sav");
            SDL_GL_MakeCurrent(window_, glContext_);
            SDL_PumpEvents();
            if (picked && hooks_.ImportSaveFile(*picked)) {
                ShowNotification(localization_.Get("notification.save_imported"), 3.5f);
            }
        }

        // Smooth 60Hz pacing when playing GBA (skip sleep during fast automated screenshot capture)
        if (hooks_.IsGameRunning() && captureDir_.empty()) {
            auto frameEnd = Clock::now();
            if (frameEnd < nextFrameTime) {
                auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(nextFrameTime - frameEnd);
                if (remaining.count() > 2) {
                    SDL_Delay(static_cast<Uint32>(remaining.count() - 1));
                }
                while (Clock::now() < nextFrameTime) {
                }
            }
            nextFrameTime += kFrameDuration;
            if (Clock::now() > nextFrameTime + std::chrono::milliseconds(50)) {
                nextFrameTime = Clock::now() + kFrameDuration;
            }
        } else {
            nextFrameTime = Clock::now() + kFrameDuration;
        }
    }

#ifdef _WIN32
    timeEndPeriod(1);
#endif
    return 0;
}

void App::Shutdown() {
    if (!initialized_) return;

    config_.SaveToFile(configPath_);
    hooks_.ShutdownGame();
    input_.Shutdown();
    backgroundTexture_.Destroy();

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    if (glContext_) {
        SDL_GL_DeleteContext(glContext_);
        glContext_ = nullptr;
    }
    if (window_) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }
    SDL_Quit();
    initialized_ = false;
}

} // namespace aos
