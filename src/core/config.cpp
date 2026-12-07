#include "core/config.hpp"

#include <SDL_gamecontroller.h>
#include <SDL_scancode.h>
#include <nlohmann/json.hpp>

#include <fstream>

namespace aos {

using json = nlohmann::json;

const char* AppConfig::GetNativeHostLabel() {
#ifdef _WIN32
    return "Windows (Native)";
#elif defined(__ANDROID__)
    return "Android (Native)";
#elif defined(__APPLE__)
    return "macOS (Native)";
#else
    return "Linux (Native)";
#endif
}

AppConfig AppConfig::CreateDefault() {
    AppConfig cfg;
    cfg.language.clear(); // Auto-detect PC OS language on first run
    cfg.extractedDataPath = "extracted";

    // Castlevania: Aria of Sorrow (GBA) authentic controls
    // Physical GBA layout: B (Attack) on left = Z / Gamepad X (Square),
    //                      A (Jump)   on right = X / Gamepad A (Cross)
    cfg.input.bindings = {
        { "up",           { SDL_SCANCODE_UP,        SDL_CONTROLLER_BUTTON_DPAD_UP } },
        { "down",         { SDL_SCANCODE_DOWN,      SDL_CONTROLLER_BUTTON_DPAD_DOWN } },
        { "left",         { SDL_SCANCODE_LEFT,      SDL_CONTROLLER_BUTTON_DPAD_LEFT } },
        { "right",        { SDL_SCANCODE_RIGHT,     SDL_CONTROLLER_BUTTON_DPAD_RIGHT } },
        { "a",            { SDL_SCANCODE_X,         SDL_CONTROLLER_BUTTON_A } },
        { "b",            { SDL_SCANCODE_Z,         SDL_CONTROLLER_BUTTON_X } },
        { "l",            { SDL_SCANCODE_A,         SDL_CONTROLLER_BUTTON_LEFTSHOULDER } },
        { "r",            { SDL_SCANCODE_S,         SDL_CONTROLLER_BUTTON_RIGHTSHOULDER } },
        { "start",        { SDL_SCANCODE_RETURN,    SDL_CONTROLLER_BUTTON_START } },
        { "select",       { SDL_SCANCODE_BACKSPACE, SDL_CONTROLLER_BUTTON_BACK } }
    };

    return cfg;
}

bool AppConfig::LoadFromFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        return false;
    }

    try {
        json j;
        file >> j;

        if (j.contains("language")) language = j["language"].get<std::string>();
        if (j.contains("target")) target = static_cast<RecompTarget>(j["target"].get<int>());
        if (j.contains("selectedPackagePath")) selectedPackagePath = j["selectedPackagePath"].get<std::string>();
        if (j.contains("extractedDataPath")) extractedDataPath = j["extractedDataPath"].get<std::string>();

        if (j.contains("graphics")) {
            const auto& g = j["graphics"];
            if (g.contains("backend")) {
                graphics.backend = static_cast<GraphicsBackend>(g["backend"].get<int>());
#ifndef _WIN32
                if (graphics.backend == GraphicsBackend::DX11 || graphics.backend == GraphicsBackend::DX12) {
                    graphics.backend = GraphicsBackend::OpenGL;
                }
#endif
            }
            if (g.contains("windowMode")) graphics.windowMode = static_cast<WindowMode>(g["windowMode"].get<int>());
            if (g.contains("width")) graphics.width = g["width"].get<int>();
            if (g.contains("height")) graphics.height = g["height"].get<int>();
            if (g.contains("vsync")) graphics.vsync = g["vsync"].get<bool>();
            if (g.contains("aspectMode")) graphics.aspectMode = static_cast<AspectMode>(g["aspectMode"].get<int>());
            if (g.contains("linearFilter")) graphics.linearFilter = g["linearFilter"].get<bool>();
            if (g.contains("effectType")) graphics.effectType = static_cast<BackgroundEffectType>(g["effectType"].get<int>());
            if (g.contains("effectIntensity")) graphics.effectIntensity = g["effectIntensity"].get<float>();
            if (g.contains("vignetteIntensity")) graphics.vignetteIntensity = g["vignetteIntensity"].get<float>();
            if (g.contains("subtleParallax")) graphics.subtleParallax = g["subtleParallax"].get<bool>();
        }

        if (j.contains("audio")) {
            const auto& a = j["audio"];
            if (a.contains("masterVolume")) audio.masterVolume = a["masterVolume"].get<float>();
            if (a.contains("muted")) audio.muted = a["muted"].get<bool>();
        }

        if (j.contains("system")) {
            const auto& s = j["system"];
            if (s.contains("pauseOnMenu")) system.pauseOnMenu = s["pauseOnMenu"].get<bool>();
            if (s.contains("enableRecomp")) system.enableRecomp = s["enableRecomp"].get<bool>();
        }

        if (j.contains("input")) {
            const auto& in = j["input"];
            if (in.contains("leftStickDeadzone")) input.leftStickDeadzone = in["leftStickDeadzone"].get<float>();
            if (in.contains("leftStickAsDpad")) input.leftStickAsDpad = in["leftStickAsDpad"].get<bool>();
            if (in.contains("rumbleEnabled")) input.rumbleEnabled = in["rumbleEnabled"].get<bool>();
            if (in.contains("touchControlsEnabled")) input.touchControlsEnabled = in["touchControlsEnabled"].get<bool>();
            if (in.contains("showTouchWithController")) input.showTouchWithController = in["showTouchWithController"].get<bool>();
            if (in.contains("touchControlsPreview")) input.touchControlsPreview = in["touchControlsPreview"].get<bool>();
            if (in.contains("touchOpacity")) input.touchOpacity = in["touchOpacity"].get<float>();
            if (in.contains("touchScale")) input.touchScale = in["touchScale"].get<float>();
            if (in.contains("touchDpadScale")) input.touchDpadScale = in["touchDpadScale"].get<float>();
            if (in.contains("touchButtonsScale")) input.touchButtonsScale = in["touchButtonsScale"].get<float>();
            if (in.contains("touchHorizontalMargin")) input.touchHorizontalMargin = in["touchHorizontalMargin"].get<float>();
            if (in.contains("touchVerticalOffset")) input.touchVerticalOffset = in["touchVerticalOffset"].get<float>();
            if (in.contains("bindings") && in["bindings"].is_object()) {
                for (auto it = in["bindings"].begin(); it != in["bindings"].end(); ++it) {
                    ActionBinding b;
                    b.keyboardScancode = it.value().value("key", 0);
                    b.gamepadButton    = it.value().value("pad", -1);
                    input.bindings[it.key()] = b;
                }
            }
        }
        return true;
    } catch (...) {
        return false;
    }
}

bool AppConfig::SaveToFile(const std::string& path) const {
    json j;
    j["language"] = language;
    j["target"] = static_cast<int>(target);
    j["selectedPackagePath"] = selectedPackagePath;
    j["extractedDataPath"] = extractedDataPath;

    j["graphics"] = {
        { "backend",           static_cast<int>(graphics.backend) },
        { "windowMode",        static_cast<int>(graphics.windowMode) },
        { "width",             graphics.width },
        { "height",            graphics.height },
        { "vsync",             graphics.vsync },
        { "aspectMode",        static_cast<int>(graphics.aspectMode) },
        { "linearFilter",      graphics.linearFilter },
        { "effectType",        static_cast<int>(graphics.effectType) },
        { "effectIntensity",   graphics.effectIntensity },
        { "vignetteIntensity", graphics.vignetteIntensity },
        { "subtleParallax",    graphics.subtleParallax }
    };

    j["audio"] = {
        { "masterVolume", audio.masterVolume },
        { "muted",        audio.muted }
    };

    j["system"] = {
        { "pauseOnMenu",  system.pauseOnMenu },
        { "enableRecomp", system.enableRecomp }
    };

    json bindingsJson = json::object();
    for (const auto& [action, binding] : input.bindings) {
        bindingsJson[action] = {
            { "key", binding.keyboardScancode },
            { "pad", binding.gamepadButton }
        };
    }

    j["input"] = {
        { "leftStickDeadzone",       input.leftStickDeadzone },
        { "leftStickAsDpad",         input.leftStickAsDpad },
        { "rumbleEnabled",           input.rumbleEnabled },
        { "touchControlsEnabled",    input.touchControlsEnabled },
        { "showTouchWithController", input.showTouchWithController },
        { "touchControlsPreview",    input.touchControlsPreview },
        { "touchOpacity",            input.touchOpacity },
        { "touchScale",              input.touchScale },
        { "touchDpadScale",          input.touchDpadScale },
        { "touchButtonsScale",       input.touchButtonsScale },
        { "touchHorizontalMargin",   input.touchHorizontalMargin },
        { "touchVerticalOffset",     input.touchVerticalOffset },
        { "bindings",                bindingsJson }
    };

    std::ofstream file(path);
    if (!file.is_open()) {
        return false;
    }
    file << j.dump(2);
    return true;
}

} // namespace aos
