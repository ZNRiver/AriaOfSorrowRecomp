#pragma once

#include "core/config.hpp"
#include "core/localization.hpp"
#include "core/recomp_hooks.hpp"
#include "ui/theme.hpp"

#include <string>

namespace aos {

struct LauncherActions {
    bool requestExit = false;
    bool requestOpenSettings = false;
    bool requestLaunchGame = false;
    bool configDirty = false;
};

class LauncherScreen {
public:
    LauncherActions Render(
        AppConfig& config,
        Localization& loc,
        RecompHooks& hooks,
        const Theme& theme,
        bool modalOpen
    );

private:
    bool langDropdownOpen_ = false;
    std::string errorMessage_;
};

} // namespace aos
