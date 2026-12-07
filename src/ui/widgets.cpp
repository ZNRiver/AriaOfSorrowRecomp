#include "ui/widgets.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace aos::widgets {

void DrawTextWithShadow(
    ImDrawList* drawList,
    ImFont* font,
    float fontSize,
    const ImVec2& pos,
    const char* text,
    const ImVec4& textColor,
    const ImVec4& shadowColor
) {
    ImU32 colText   = ImGui::ColorConvertFloat4ToU32(textColor);
    ImU32 colShadow = ImGui::ColorConvertFloat4ToU32(shadowColor);
    drawList->AddText(font, fontSize, ImVec2(pos.x + 1.5f, pos.y + 1.8f), colShadow, text);
    drawList->AddText(font, fontSize, pos, colText, text);
}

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
) {
    std::stringstream ss(text);
    std::string line;
    float y = startY;
    while (std::getline(ss, line)) {
        ImVec2 sz = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, line.c_str());
        DrawTextWithShadow(drawList, font, fontSize, ImVec2(centerX - sz.x * 0.5f, y), line.c_str(), textColor, shadowColor);
        y += fontSize + lineSpacing;
    }
}

bool OrnateButton(
    const char* id,
    const char* label,
    const ImVec2& size,
    const Theme& theme,
    bool enabled,
    bool highlighted
) {
    const auto& c = theme.Colors();
    ImVec2 resolvedSize = size;
    if (resolvedSize.x <= 0.0f) {
        resolvedSize.x = ImGui::GetContentRegionAvail().x;
    }
    ImVec2 pos = ImGui::GetCursorScreenPos();
    ImVec2 maxPos(pos.x + resolvedSize.x, pos.y + resolvedSize.y);

    bool pressed = false;
    bool hovered = false;
    bool held    = false;

    if (enabled) {
        pressed = ImGui::InvisibleButton(id, resolvedSize);
        hovered = ImGui::IsItemHovered();
        held    = ImGui::IsItemActive();
    } else {
        ImGui::Dummy(resolvedSize);
    }

    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImVec4 bgCol = c.buttonBg;
    ImVec4 borderCol = highlighted ? c.goldBorder : c.goldBorderDim;
    ImVec4 textCol = c.textPrimary;

    if (!enabled) {
        bgCol = c.buttonBgDisabled;
        borderCol = ImVec4(c.goldBorderDim.x, c.goldBorderDim.y, c.goldBorderDim.z, 0.22f);
        textCol = c.textDisabled;
    } else if (held) {
        bgCol = c.buttonBgActive;
        borderCol = c.goldBorder;
    } else if (hovered) {
        bgCol = c.buttonBgHover;
        borderCol = c.goldBorder;
    }

    constexpr float rounding = 7.0f;
    dl->AddRectFilled(pos, maxPos, ImGui::ColorConvertFloat4ToU32(bgCol), rounding);
    dl->AddRect(pos, maxPos, ImGui::ColorConvertFloat4ToU32(borderCol), rounding, 0, hovered || highlighted ? 1.5f : 1.0f);

    ImFont* font = theme.FontRegular();
    float fontSize = font->FontSize;
    ImVec2 textSz = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, label);
    ImVec2 textPos(pos.x + (resolvedSize.x - textSz.x) * 0.5f, pos.y + (resolvedSize.y - textSz.y) * 0.5f);

    if (enabled) {
        DrawTextWithShadow(dl, font, fontSize, textPos, label, textCol, c.textShadow);
    } else {
        dl->AddText(font, fontSize, textPos, ImGui::ColorConvertFloat4ToU32(textCol), label);
    }

    return pressed;
}

bool TopCornerIconButton(
    const char* id,
    CornerIcon icon,
    float size,
    const Theme& theme,
    const char* tooltip
) {
    const auto& c = theme.Colors();
    ImVec2 pos = ImGui::GetCursorScreenPos();
    ImVec2 maxPos(pos.x + size, pos.y + size);

    bool pressed = ImGui::InvisibleButton(id, ImVec2(size, size));
    bool hovered = ImGui::IsItemHovered();
    bool held    = ImGui::IsItemActive();

    if (hovered && tooltip && tooltip[0] != '\0') {
        ImGui::SetTooltip("%s", tooltip);
    }

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec4 bgCol = held ? c.buttonBgActive : (hovered ? c.buttonBgHover : c.buttonBg);
    ImVec4 borderCol = hovered ? c.goldBorder : c.goldBorderDim;
    ImU32 iconCol = ImGui::ColorConvertFloat4ToU32(hovered ? c.goldBorder : c.textPrimary);

    dl->AddRectFilled(pos, maxPos, ImGui::ColorConvertFloat4ToU32(bgCol), 6.0f);
    dl->AddRect(pos, maxPos, ImGui::ColorConvertFloat4ToU32(borderCol), 6.0f, 0, hovered ? 1.5f : 1.0f);

    ImVec2 center(pos.x + size * 0.5f, pos.y + size * 0.5f);

    if (icon == CornerIcon::Close) {
        float r = size * 0.23f;
        dl->AddLine(ImVec2(center.x - r, center.y - r), ImVec2(center.x + r, center.y + r), iconCol, 2.2f);
        dl->AddLine(ImVec2(center.x + r, center.y - r), ImVec2(center.x - r, center.y + r), iconCol, 2.2f);
    } else if (icon == CornerIcon::Settings) {
        float outerR = size * 0.26f;
        float innerR = size * 0.14f;
        constexpr int teeth = 8;
        for (int i = 0; i < teeth; ++i) {
            float angle = static_cast<float>(i) * (6.2831853f / static_cast<float>(teeth));
            ImVec2 p0(center.x + std::cos(angle) * (outerR * 0.72f), center.y + std::sin(angle) * (outerR * 0.72f));
            ImVec2 p1(center.x + std::cos(angle) * (outerR * 1.15f), center.y + std::sin(angle) * (outerR * 1.15f));
            dl->AddLine(p0, p1, iconCol, 2.6f);
        }
        dl->AddCircle(center, outerR * 0.80f, iconCol, 20, 2.2f);
        dl->AddCircle(center, innerR * 0.58f, iconCol, 16, 1.8f);
    }

    return pressed;
}

bool UpwardLanguageDropdown(
    const char* id,
    const char* labelAbove,
    const Localization& loc,
    const Theme& theme,
    float width,
    bool& isOpen,
    std::string& outSelectedCode
) {
    const auto& c = theme.Colors();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    constexpr float boxHeight = 46.0f;
    constexpr float labelGap  = 6.0f;
    constexpr float rounding  = 7.0f;

    ImFont* smallFont = theme.FontSmall();
    ImFont* regFont   = theme.FontRegular();

    ImVec2 startPos = ImGui::GetCursorScreenPos();

    if (labelAbove && labelAbove[0] != '\0') {
        DrawTextWithShadow(dl, smallFont, smallFont->FontSize, startPos, labelAbove, c.textMuted, c.textShadow);
    }

    ImVec2 boxMin(startPos.x, startPos.y + smallFont->FontSize + labelGap);
    ImVec2 boxMax(boxMin.x + width, boxMin.y + boxHeight);

    ImGui::SetCursorScreenPos(boxMin);
    bool toggleClicked = ImGui::InvisibleButton(id, ImVec2(width, boxHeight));
    bool boxHovered = ImGui::IsItemHovered();

    if (toggleClicked) {
        isOpen = !isOpen;
    }

    ImVec4 boxBg = boxHovered ? ImVec4(0.08f, 0.13f, 0.24f, 0.92f) : ImVec4(0.025f, 0.04f, 0.08f, 0.88f);
    dl->AddRectFilled(boxMin, boxMax, ImGui::ColorConvertFloat4ToU32(boxBg), rounding);
    dl->AddRect(boxMin, boxMax, ImGui::ColorConvertFloat4ToU32(c.goldBorder), rounding, 0, 1.6f);

    std::string currentName = loc.CurrentDisplayName();
    ImVec2 textSz = regFont->CalcTextSizeA(regFont->FontSize, FLT_MAX, 0.0f, currentName.c_str());
    dl->AddText(
        regFont,
        regFont->FontSize,
        ImVec2(boxMin.x + 16.0f, boxMin.y + (boxHeight - textSz.y) * 0.5f),
        ImGui::ColorConvertFloat4ToU32(c.textPrimary),
        currentName.c_str()
    );

    ImVec2 triCenter(boxMax.x - 22.0f, boxMin.y + boxHeight * 0.5f);
    ImU32 triCol = ImGui::ColorConvertFloat4ToU32(c.textPrimary);
    dl->AddTriangleFilled(
        ImVec2(triCenter.x, triCenter.y - 4.0f),
        ImVec2(triCenter.x - 6.0f, triCenter.y + 4.0f),
        ImVec2(triCenter.x + 6.0f, triCenter.y + 4.0f),
        triCol
    );

    bool changed = false;

    if (isOpen) {
        const auto& langs = loc.Languages();
        constexpr float itemHeight = 44.0f;
        constexpr float padY       = 4.0f;
        float listHeight = static_cast<float>(langs.size()) * itemHeight + padY * 2.0f;
        float popupGap   = 6.0f;

        ImVec2 listMax(boxMax.x, boxMin.y - popupGap);
        ImVec2 listMin(boxMin.x, listMax.y - listHeight);

        ImGui::SetNextWindowPos(listMin);
        ImGui::SetNextWindowSize(ImVec2(width, listHeight));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, rounding);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.6f);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, c.panelBg);
        ImGui::PushStyleColor(ImGuiCol_Border, c.goldBorder);

        ImGuiWindowFlags popupFlags =
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoSavedSettings;

        if (ImGui::Begin("##LangDropdownPopup", nullptr, popupFlags)) {
            ImDrawList* pdl = ImGui::GetWindowDrawList();
            bool anyPopupHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);

            for (size_t i = 0; i < langs.size(); ++i) {
                const auto& lang = langs[i];
                ImVec2 itemMin(listMin.x + 2.0f, listMin.y + padY + static_cast<float>(i) * itemHeight);
                ImVec2 itemMax(listMax.x - 2.0f, itemMin.y + itemHeight);

                ImGui::SetCursorScreenPos(itemMin);
                std::string btnId = "##lang_item_" + lang.code;
                bool clicked = ImGui::InvisibleButton(btnId.c_str(), ImVec2(itemMax.x - itemMin.x, itemHeight));
                bool itemHovered = ImGui::IsItemHovered();
                bool isSelected  = (lang.code == loc.CurrentCode());

                if (isSelected || itemHovered) {
                    ImVec4 hiCol = itemHovered ? c.goldHighlightHover : c.goldHighlight;
                    pdl->AddRectFilled(itemMin, itemMax, ImGui::ColorConvertFloat4ToU32(hiCol), 5.0f);
                }

                ImVec2 lsz = regFont->CalcTextSizeA(regFont->FontSize, FLT_MAX, 0.0f, lang.displayName.c_str());
                pdl->AddText(
                    regFont,
                    regFont->FontSize,
                    ImVec2(itemMin.x + 16.0f, itemMin.y + (itemHeight - lsz.y) * 0.5f),
                    ImGui::ColorConvertFloat4ToU32(c.textPrimary),
                    lang.displayName.c_str()
                );

                if (clicked) {
                    outSelectedCode = lang.code;
                    changed = true;
                    isOpen = false;
                }
            }

            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !anyPopupHovered && !boxHovered) {
                isOpen = false;
            }
        }
        ImGui::End();
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(3);
    }

    return changed;
}

bool GoldTabButton(
    const char* id,
    const char* label,
    const ImVec2& size,
    bool active,
    const Theme& theme
) {
    const auto& c = theme.Colors();
    ImVec2 pos = ImGui::GetCursorScreenPos();
    ImVec2 maxPos(pos.x + size.x, pos.y + size.y);

    bool pressed = ImGui::InvisibleButton(id, size);
    bool hovered = ImGui::IsItemHovered();

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec4 bgCol = active ? c.goldHighlight : (hovered ? c.buttonBgHover : c.buttonBg);
    ImVec4 borderCol = (active || hovered) ? c.goldBorder : c.goldBorderDim;

    dl->AddRectFilled(pos, maxPos, ImGui::ColorConvertFloat4ToU32(bgCol), 6.0f);
    dl->AddRect(pos, maxPos, ImGui::ColorConvertFloat4ToU32(borderCol), 6.0f, 0, active ? 1.6f : 1.0f);

    ImFont* font = theme.FontRegular();
    ImVec2 tsz = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, label);
    DrawTextWithShadow(
        dl,
        font,
        font->FontSize,
        ImVec2(pos.x + (size.x - tsz.x) * 0.5f, pos.y + (size.y - tsz.y) * 0.5f),
        label,
        c.textPrimary,
        c.textShadow
    );

    return pressed;
}

void GoldProgressBar(float fraction, const ImVec2& size, const Theme& theme) {
    const auto& c = theme.Colors();
    float clamped = std::clamp(fraction, 0.0f, 1.0f);
    ImVec2 pos = ImGui::GetCursorScreenPos();
    ImVec2 maxPos(pos.x + size.x, pos.y + size.y);
    ImGui::Dummy(size);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(pos, maxPos, ImGui::ColorConvertFloat4ToU32(c.buttonBg), 6.0f);

    if (clamped > 0.001f) {
        ImVec2 fillMax(pos.x + size.x * clamped, maxPos.y);
        dl->AddRectFilled(pos, fillMax, ImGui::ColorConvertFloat4ToU32(c.goldHighlightHover), 6.0f);
    }
    dl->AddRect(pos, maxPos, ImGui::ColorConvertFloat4ToU32(c.goldBorder), 6.0f, 0, 1.3f);
}

void RenderToastNotification(
    ImDrawList* drawList,
    const ImVec2& viewportPos,
    const ImVec2& viewportSize,
    const std::string& message,
    float alpha,
    const Theme& theme
) {
    if (message.empty() || alpha <= 0.005f) return;

    const auto& c = theme.Colors();
    ImFont* font = theme.FontRegular();
    const float fontSize = font->FontSize;
    const ImVec2 textSz = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, message.c_str());

    constexpr float padX = 24.0f;
    constexpr float padY = 14.0f;
    constexpr float accentW = 4.0f;
    constexpr float rounding = 8.0f;

    const float boxW = textSz.x + padX * 2.0f + accentW + 8.0f;
    const float boxH = textSz.y + padY * 2.0f;

    const float slideOffset = (1.0f - alpha) * 14.0f;
    const float centerX = viewportPos.x + viewportSize.x * 0.5f;
    const ImVec2 boxMin(centerX - boxW * 0.5f, viewportPos.y + 24.0f - slideOffset);
    const ImVec2 boxMax(boxMin.x + boxW, boxMin.y + boxH);

    ImVec4 bgCol     = c.panelBg;     bgCol.w     *= alpha;
    ImVec4 borderCol = c.goldBorder;  borderCol.w *= alpha;
    ImVec4 textCol   = c.textPrimary; textCol.w   *= alpha;
    ImVec4 shadowCol = c.textShadow;  shadowCol.w *= alpha;

    drawList->AddRectFilled(
        ImVec2(boxMin.x + 2.0f, boxMin.y + 4.0f),
        ImVec2(boxMax.x + 2.0f, boxMax.y + 4.0f),
        IM_COL32(0, 0, 0, static_cast<int>(140.0f * alpha)),
        rounding
    );

    drawList->AddRectFilled(boxMin, boxMax, ImGui::ColorConvertFloat4ToU32(bgCol), rounding);
    drawList->AddRect(boxMin, boxMax, ImGui::ColorConvertFloat4ToU32(borderCol), rounding, 0, 1.6f);

    drawList->AddRectFilled(
        ImVec2(boxMin.x + 8.0f, boxMin.y + 9.0f),
        ImVec2(boxMin.x + 8.0f + accentW, boxMax.y - 9.0f),
        ImGui::ColorConvertFloat4ToU32(borderCol),
        2.0f
    );

    ImVec2 textPos(boxMin.x + padX + accentW + 4.0f, boxMin.y + (boxH - textSz.y) * 0.5f);
    DrawTextWithShadow(drawList, font, fontSize, textPos, message.c_str(), textCol, shadowCol);
}

} // namespace aos::widgets
