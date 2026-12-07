#pragma once

#include "core/config.hpp"
#include "core/localization.hpp"
#include "core/recomp_hooks.hpp"
#include "input/input_manager.hpp"
#include "ui/theme.hpp"

namespace aos {

struct SettingsResult {
    bool closed = false;
    bool configDirty = false;
    bool graphicsChanged = false;
    bool requestResetGame = false;
    bool requestReturnToLauncher = false;
    bool requestImportSave = false;
};

class SettingsModal {
public:
    enum class Tab {
        Controls = 0,
        Graphics = 1,
        Audio    = 2,
        General  = 3
    };

    SettingsResult Render(
        AppConfig& config,
        Localization& loc,
        InputManager& input,
        const RecompHooks& hooks,
        const Theme& theme
    );

    void ResetTab() { activeTab_ = Tab::Controls; }
    void SetTab(Tab t) { activeTab_ = t; }

private:
    void RenderControlsTab(AppConfig& config, const Localization& loc, InputManager& input, const Theme& theme, SettingsResult& res);
    void RenderGraphicsTab(AppConfig& config, const Localization& loc, const Theme& theme, SettingsResult& res);
    void RenderAudioTab(AppConfig& config, const Localization& loc, const Theme& theme, SettingsResult& res);
    void RenderGeneralTab(AppConfig& config, Localization& loc, const RecompHooks& hooks, const Theme& theme, SettingsResult& res);

    Tab activeTab_ = Tab::Controls;
};

} // namespace aos
