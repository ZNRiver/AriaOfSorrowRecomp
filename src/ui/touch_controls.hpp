#pragma once

#include "core/config.hpp"
#include "input/input_manager.hpp"
#include "ui/theme.hpp"

#include <SDL_events.h>
#include <imgui.h>
#include <unordered_map>

namespace aos {

struct TouchButtonDef {
    const char* actionId;
    const char* label;
    ImVec2 center;
    float radius;
};

// =============================================================================
// SOTN MOBILE-STYLE ADAPTIVE VIRTUAL TOUCH CONTROLS (Aria of Sorrow GBA Layout)
// =============================================================================
class TouchControls {
public:
    void ProcessEvent(const SDL_Event& event);
    void Clear() {
        fingers_.clear();
        settingsButtonWasPressed_ = false;
    }
    static bool ShouldShow(const InputConfig& cfg, bool hasController);

    // Returns true if the mobile top-bar MENU button was tapped.
    bool UpdateAndRender(
        ImDrawList* drawList,
        const ImVec2& viewportPos,
        const ImVec2& viewportSize,
        const InputConfig& cfg,
        InputManager& input,
        const Theme& theme,
        bool hasController
    );

private:
    struct FingerPoint {
        float nx = 0.0f;
        float ny = 0.0f;
    };

    std::unordered_map<SDL_FingerID, FingerPoint> fingers_;
    bool settingsButtonWasPressed_ = false;
};

} // namespace aos
