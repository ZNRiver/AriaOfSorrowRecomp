#pragma once

#include "core/localization.hpp"
#include "ui/theme.hpp"

#include <imgui.h>
#include <string>

namespace aos::widgets {

enum class CornerIcon {
    Close,
    Settings
};

void DrawTextWithShadow(
    ImDrawList* drawList,
    ImFont* font,
    float fontSize,
    const ImVec2& pos,
    const char* text,
    const ImVec4& textColor,
    const ImVec4& shadowColor
);

void DrawCenteredMultilineText(
    ImDrawList* drawList,
    ImFont* font,
    float fontSize,
    float centerX,
    float startY,
    float lineSpacing,
    const std::string& text,
    const ImVec4& textColor,
    const ImVec4& shadowColor
);

bool OrnateButton(
    const char* id,
    const char* label,
    const ImVec2& size,
    const Theme& theme,
    bool enabled = true,
    bool highlighted = false
);

bool TopCornerIconButton(
    const char* id,
    CornerIcon icon,
    float size,
    const Theme& theme,
    const char* tooltip = nullptr
);

bool UpwardLanguageDropdown(
    const char* id,
    const char* labelAbove,
    const Localization& loc,
    const Theme& theme,
    float width,
    bool& isOpen,
    std::string& outSelectedCode
);

bool GoldTabButton(
    const char* id,
    const char* label,
    const ImVec2& size,
    bool active,
    const Theme& theme
);

void GoldProgressBar(
    float fraction,
    const ImVec2& size,
    const Theme& theme
);

void RenderToastNotification(
    ImDrawList* drawList,
    const ImVec2& viewportPos,
    const ImVec2& viewportSize,
    const std::string& message,
    float alpha,
    const Theme& theme
);

} // namespace aos::widgets
