#include "ui/touch_controls.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace aos {

void TouchControls::ProcessEvent(const SDL_Event& event) {
    switch (event.type) {
        case SDL_FINGERDOWN:
        case SDL_FINGERMOTION:
            fingers_[event.tfinger.fingerId] = { event.tfinger.x, event.tfinger.y };
            break;

        case SDL_FINGERUP:
            fingers_.erase(event.tfinger.fingerId);
            break;

        default:
            break;
    }
}

bool TouchControls::ShouldShow(const InputConfig& cfg, bool hasController) {
#ifdef __ANDROID__
    if (!cfg.touchControlsEnabled) return false;
    return !hasController || cfg.showTouchWithController;
#else
    if (!cfg.touchControlsPreview) return false;
    return !hasController || cfg.showTouchWithController;
#endif
}

bool TouchControls::UpdateAndRender(
    ImDrawList* drawList,
    const ImVec2& vpPos,
    const ImVec2& vpSize,
    const InputConfig& cfg,
    InputManager& input,
    const Theme& theme,
    bool hasController
) {
    input.ClearTouchStates();

    if (!ShouldShow(cfg, hasController)) {
        settingsButtonWasPressed_ = false;
        return false;
    }

    const auto& c = theme.Colors();
    const float alpha = std::clamp(cfg.touchOpacity, 0.15f, 1.0f);
    const float scale = std::clamp(cfg.touchScale, 0.65f, 1.50f);
    const float baseUnit = std::min(vpSize.x, vpSize.y) * 0.01f * scale;

    std::vector<ImVec2> points;
    points.reserve(fingers_.size() + 1);
    for (const auto& [id, fp] : fingers_) {
        points.emplace_back(vpPos.x + fp.nx * vpSize.x, vpPos.y + fp.ny * vpSize.y);
    }
#ifndef __ANDROID__
    if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        points.push_back(ImGui::GetIO().MousePos);
    }
#endif

    auto hitCircle = [&](const ImVec2& center, float radius) -> bool {
        const float r2 = radius * radius;
        for (const auto& p : points) {
            float dx = p.x - center.x;
            float dy = p.y - center.y;
            if (dx * dx + dy * dy <= r2) return true;
        }
        return false;
    };

    auto hitRect = [&](const ImVec2& rMin, const ImVec2& rMax) -> bool {
        for (const auto& p : points) {
            if (p.x >= rMin.x && p.x <= rMax.x && p.y >= rMin.y && p.y <= rMax.y) return true;
        }
        return false;
    };

    auto colWithAlpha = [&](const ImVec4& v, float mult) -> ImU32 {
        return ImGui::ColorConvertFloat4ToU32(ImVec4(v.x, v.y, v.z, v.w * alpha * mult));
    };

    // 1. Left Side: SotN Mobile-style Floating Eclipse D-Pad Ring
    const float dpadRadius = std::clamp(baseUnit * 13.5f, 58.0f, 128.0f);
    const ImVec2 dpadCenter(vpPos.x + dpadRadius + baseUnit * 6.0f, vpPos.y + vpSize.y - dpadRadius - baseUnit * 6.0f);

    bool dUp = false, dDown = false, dLeft = false, dRight = false;
    ImVec2 thumbIndicator = dpadCenter;
    bool dpadActive = false;

    for (const auto& p : points) {
        float dx = p.x - dpadCenter.x;
        float dy = p.y - dpadCenter.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist <= dpadRadius * 1.35f) {
            dpadActive = true;
            float clamped = std::min(dist, dpadRadius * 0.58f);
            if (dist > 0.001f) {
                thumbIndicator = ImVec2(dpadCenter.x + (dx / dist) * clamped, dpadCenter.y + (dy / dist) * clamped);
            }
            if (dist > dpadRadius * 0.20f) {
                float nx = dx / dist;
                float ny = dy / dist;
                if (nx < -0.38f) dLeft  = true;
                if (nx >  0.38f) dRight = true;
                if (ny < -0.38f) dUp    = true;
                if (ny >  0.38f) dDown  = true;
            }
            break;
        }
    }

    input.SetTouchActionState("up",    dUp);
    input.SetTouchActionState("down",  dDown);
    input.SetTouchActionState("left",  dLeft);
    input.SetTouchActionState("right", dRight);

    drawList->AddCircleFilled(dpadCenter, dpadRadius, colWithAlpha(c.panelBg, 0.72f), 40);
    drawList->AddCircle(dpadCenter, dpadRadius, colWithAlpha(c.goldBorder, dpadActive ? 1.0f : 0.70f), 40, dpadActive ? 2.2f : 1.5f);
    drawList->AddCircle(dpadCenter, dpadRadius * 0.88f, colWithAlpha(c.goldBorderDim, 0.45f), 36, 1.0f);

    const float arrowDist = dpadRadius * 0.62f;
    const float arrowSz   = dpadRadius * 0.16f;
    auto drawArrow = [&](ImVec2 dir, bool lit) {
        ImVec2 tip(dpadCenter.x + dir.x * (arrowDist + arrowSz), dpadCenter.y + dir.y * (arrowDist + arrowSz));
        ImVec2 perp(-dir.y, dir.x);
        ImVec2 b1(dpadCenter.x + dir.x * (arrowDist - arrowSz * 0.5f) + perp.x * arrowSz,
                  dpadCenter.y + dir.y * (arrowDist - arrowSz * 0.5f) + perp.y * arrowSz);
        ImVec2 b2(dpadCenter.x + dir.x * (arrowDist - arrowSz * 0.5f) - perp.x * arrowSz,
                  dpadCenter.y + dir.y * (arrowDist - arrowSz * 0.5f) - perp.y * arrowSz);
        drawList->AddTriangleFilled(tip, b1, b2, colWithAlpha(lit ? c.goldBorder : c.textMuted, lit ? 1.0f : 0.65f));
    };
    drawArrow(ImVec2(0.0f, -1.0f), dUp);
    drawArrow(ImVec2(0.0f,  1.0f), dDown);
    drawArrow(ImVec2(-1.0f, 0.0f), dLeft);
    drawArrow(ImVec2( 1.0f, 0.0f), dRight);

    drawList->AddCircleFilled(thumbIndicator, dpadRadius * 0.28f, colWithAlpha(dpadActive ? c.goldHighlightHover : c.buttonBg, 0.90f), 24);
    drawList->AddCircle(thumbIndicator, dpadRadius * 0.28f, colWithAlpha(c.goldBorder, 0.95f), 24, 1.6f);

    // 2. Right Side: Authentic GBA Aria of Sorrow Buttons (B left = Attack, A right = Jump, L = Backdash, R = Guardian Soul)
    const float btnR = std::clamp(baseUnit * 6.0f, 28.0f, 54.0f);
    const float rightBaseX = vpPos.x + vpSize.x - btnR - baseUnit * 6.5f;
    const float rightBaseY = vpPos.y + vpSize.y - btnR - baseUnit * 7.5f;
    const float spread = btnR * 2.25f;

    const TouchButtonDef buttons[] = {
        { "a", "A", ImVec2(rightBaseX - spread * 0.05f, rightBaseY - spread * 0.25f), btnR },
        { "b", "B", ImVec2(rightBaseX - spread * 1.10f, rightBaseY + spread * 0.05f), btnR },
        { "l", "L", ImVec2(vpPos.x + btnR * 1.35f + baseUnit * 3.0f, vpPos.y + vpSize.y - dpadRadius * 2.40f - baseUnit * 5.0f), btnR * 0.84f },
        { "r", "R", ImVec2(rightBaseX - spread * 0.15f, rightBaseY - spread * 1.45f), btnR * 0.84f }
    };

    ImFont* font = theme.FontRegular();
    for (const auto& b : buttons) {
        bool pressed = hitCircle(b.center, b.radius * 1.15f);
        input.SetTouchActionState(b.actionId, pressed);

        drawList->AddCircleFilled(b.center, b.radius, colWithAlpha(pressed ? c.goldHighlightHover : c.panelBg, pressed ? 0.95f : 0.76f), 32);
        drawList->AddCircle(b.center, b.radius, colWithAlpha(c.goldBorder, pressed ? 1.0f : 0.78f), 32, pressed ? 2.4f : 1.5f);

        ImVec2 tsz = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, b.label);
        drawList->AddText(
            font,
            font->FontSize,
            ImVec2(b.center.x - tsz.x * 0.5f, b.center.y - tsz.y * 0.5f),
            colWithAlpha(c.textPrimary, pressed ? 1.0f : 0.88f),
            b.label
        );
    }

    // 3. Top-Center Pill Bar: MAP (Select) | PAUSE (Start) | MENU (Settings)
    const float pillW = std::clamp(baseUnit * 13.0f, 72.0f, 118.0f);
    const float pillH = std::clamp(baseUnit * 4.8f, 30.0f, 44.0f);
    const float pillGap = 12.0f;
    const float totalW = pillW * 3.0f + pillGap * 2.0f;
    const float startX = vpPos.x + (vpSize.x - totalW) * 0.5f;
    const float topY = vpPos.y + 14.0f;

    auto drawPill = [&](float x, const char* label, bool& outPressed) {
        ImVec2 rMin(x, topY);
        ImVec2 rMax(x + pillW, topY + pillH);
        outPressed = hitRect(rMin, rMax);
        drawList->AddRectFilled(rMin, rMax, colWithAlpha(outPressed ? c.goldHighlightHover : c.panelBg, 0.80f), 8.0f);
        drawList->AddRect(rMin, rMax, colWithAlpha(c.goldBorder, outPressed ? 1.0f : 0.72f), 8.0f, 0, 1.4f);
        ImFont* sf = theme.FontSmall();
        ImVec2 tsz = sf->CalcTextSizeA(sf->FontSize, FLT_MAX, 0.0f, label);
        drawList->AddText(sf, sf->FontSize, ImVec2(x + (pillW - tsz.x) * 0.5f, topY + (pillH - tsz.y) * 0.5f), colWithAlpha(c.textPrimary, 0.92f), label);
    };

    bool selPressed = false, startPressed = false, gearPressed = false;
    drawPill(startX, "MAP", selPressed);
    drawPill(startX + pillW + pillGap, "START", startPressed);
    drawPill(startX + (pillW + pillGap) * 2.0f, "MENU", gearPressed);

    input.SetTouchActionState("select", selPressed);
    input.SetTouchActionState("start",  startPressed);

    bool openSettingsTap = gearPressed && !settingsButtonWasPressed_;
    settingsButtonWasPressed_ = gearPressed;
    return openSettingsTap;
}

} // namespace aos
