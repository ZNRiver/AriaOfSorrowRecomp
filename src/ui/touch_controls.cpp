#include "ui/touch_controls.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace aos {

namespace {

constexpr float kRadToDeg = 57.29577951308232f;

ImU32 ColA(int r, int g, int b, float a) {
    int ai = static_cast<int>(std::clamp(a, 0.0f, 1.0f) * 255.0f);
    return IM_COL32(r, g, b, ai);
}

// Draws a crisp rounded capsule pill button (SELECT, START, L, R, Pause)
void DrawCapsulePill(
    ImDrawList* dl,
    const ImVec2& rMin,
    const ImVec2& rMax,
    const char* label,
    ImFont* font,
    float fontSize,
    bool pressed,
    float alpha
) {
    const float h = rMax.y - rMin.y;
    const float rounding = h * 0.5f;

    ImU32 fillCol = pressed ? ColA(72, 78, 92, 0.92f * alpha) : ColA(28, 29, 34, 0.84f * alpha);
    ImU32 rimCol  = pressed ? ColA(245, 248, 255, 1.00f * alpha) : ColA(196, 200, 208, 0.92f * alpha);
    ImU32 textCol = pressed ? ColA(255, 255, 255, 1.00f * alpha) : ColA(236, 238, 244, 0.96f * alpha);

    dl->AddRectFilled(rMin, rMax, fillCol, rounding);
    dl->AddRect(rMin, rMax, rimCol, rounding, 0, pressed ? 2.6f : 2.1f);

    if (label && label[0] != '\0' && font) {
        ImVec2 tsz = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, label);
        ImVec2 tPos(
            (rMin.x + rMax.x - tsz.x) * 0.5f,
            (rMin.y + rMax.y - tsz.y) * 0.5f
        );
        dl->AddText(font, fontSize, tPos, textCol, label);
    }
}

// Draws one well-spaced SotN-style directional pad in the clean matte-charcoal/silver aesthetic
void DrawSpacedDpadPad(
    ImDrawList* dl,
    const ImVec2& center,
    float dirX,
    float dirY,
    float innerGap,
    float armLen,
    float armHalfW,
    bool lit,
    float alpha
) {
    ImVec2 fwd(dirX, dirY);
    ImVec2 perp(-dirY, dirX);

    auto pt = [&](float along, float side) -> ImVec2 {
        return ImVec2(center.x + fwd.x * along + perp.x * side,
                      center.y + fwd.y * along + perp.y * side);
    };

    const float tipAlong = innerGap;
    const float midAlong = innerGap + armLen * 0.30f;
    const float endAlong = innerGap + armLen;
    const float bevelW   = armHalfW * 0.78f;

    ImVec2 poly[7] = {
        pt(tipAlong, 0.0f),
        pt(midAlong, armHalfW),
        pt(endAlong - armHalfW * 0.24f, armHalfW),
        pt(endAlong, bevelW),
        pt(endAlong, -bevelW),
        pt(endAlong - armHalfW * 0.24f, -armHalfW),
        pt(midAlong, -armHalfW)
    };

    ImU32 fillCol = lit ? ColA(78, 86, 102, 0.94f * alpha) : ColA(30, 31, 36, 0.86f * alpha);
    ImU32 rimCol  = lit ? ColA(248, 250, 255, 1.00f * alpha) : ColA(196, 200, 208, 0.92f * alpha);

    dl->AddConvexPolyFilled(poly, 7, fillCol);
    dl->AddPolyline(poly, 7, rimCol, ImDrawFlags_Closed, lit ? 2.6f : 2.0f);

    // Crisp white directional arrow centered on the pad
    const float triCenter = innerGap + armLen * 0.60f;
    const float triH      = armLen * 0.23f;
    const float triW      = armHalfW * 0.44f;
    ImVec2 tip = pt(triCenter + triH * 0.65f, 0.0f);
    ImVec2 b1  = pt(triCenter - triH * 0.55f, triW);
    ImVec2 b2  = pt(triCenter - triH * 0.55f, -triW);
    ImU32 arrowCol = lit ? ColA(255, 255, 255, 1.0f * alpha) : ColA(224, 228, 234, 0.94f * alpha);
    dl->AddTriangleFilled(tip, b1, b2, arrowCol);
}

// Corner diagonal indicator triangle (SotN Mobile ergonomics)
void DrawDiagCorner(ImDrawList* dl, const ImVec2& center, float dx, float dy, float dist, float sz, bool lit, float alpha) {
    ImVec2 base(center.x + dx * dist, center.y + dy * dist);
    ImVec2 p1(base.x + dx * sz, base.y + dy * sz);
    ImVec2 p2(base.x - dx * sz * 0.35f, base.y + dy * sz);
    ImVec2 p3(base.x + dx * sz, base.y - dy * sz * 0.35f);
    ImU32 fillCol = lit ? ColA(110, 118, 136, 0.92f * alpha) : ColA(24, 25, 30, 0.56f * alpha);
    ImU32 rimCol  = lit ? ColA(245, 248, 255, 0.98f * alpha) : ColA(168, 174, 184, 0.58f * alpha);
    dl->AddTriangleFilled(p1, p2, p3, fillCol);
    dl->AddTriangle(p1, p2, p3, rimCol, 1.4f);
}

// Draws a large classic GBA A / B circular button
void DrawClassicFaceButton(
    ImDrawList* dl,
    const ImVec2& c,
    float r,
    const char* label,
    ImFont* font,
    bool pressed,
    float alpha
) {
    ImU32 fillCol = pressed ? ColA(74, 80, 94, 0.94f * alpha) : ColA(30, 31, 36, 0.88f * alpha);
    ImU32 rimCol  = pressed ? ColA(248, 250, 255, 1.00f * alpha) : ColA(198, 202, 210, 0.94f * alpha);
    ImU32 textCol = pressed ? ColA(255, 255, 255, 1.00f * alpha) : ColA(235, 238, 244, 0.98f * alpha);

    if (pressed) {
        dl->AddCircleFilled(c, r * 1.08f, ColA(200, 215, 235, 0.22f * alpha), 44);
    }
    dl->AddCircleFilled(c, r, fillCol, 44);
    dl->AddCircle(c, r, rimCol, 44, pressed ? 3.0f : 2.4f);

    if (label && font) {
        float fontSize = r * 0.95f;
        ImVec2 tsz = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, label);
        dl->AddText(
            font,
            fontSize,
            ImVec2(c.x - tsz.x * 0.5f, c.y - tsz.y * 0.5f),
            textCol,
            label
        );
    }
}

} // namespace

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

    const float alpha    = std::clamp(cfg.touchOpacity, 0.15f, 1.0f);
    const float scale    = std::clamp(cfg.touchScale, 0.65f, 1.50f);
    const float dpadMul  = std::clamp(cfg.touchDpadScale, 0.70f, 1.50f);
    const float btnMul   = std::clamp(cfg.touchButtonsScale, 0.70f, 1.50f);
    const float hMargin  = std::clamp(cfg.touchHorizontalMargin, 0.0f, 0.12f) * vpSize.x;
    const float vOffset  = std::clamp(cfg.touchVerticalOffset, 0.0f, 0.25f) * vpSize.y;
    const float minDim   = std::min(vpSize.x, vpSize.y);
    const float baseUnit = minDim * 0.01f * scale;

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

    ImFont* boldFont  = theme.FontLarge();
    ImFont* labelFont = theme.FontSmall();

    // =========================================================================
    // 1. LEFT SIDE: SotN-style Well-Spaced 8-Way D-Pad (Zero Misclicks!)
    //    Scales freely with touchScale * touchDpadScale on any DPI/resolution.
    // =========================================================================
    const float dpadR = std::clamp(minDim * 0.195f * scale * dpadMul, minDim * 0.10f, minDim * 0.36f);
    const ImVec2 dpadCenter(
        vpPos.x + hMargin + dpadR + minDim * 0.025f,
        vpPos.y + vpSize.y - vOffset - dpadR - minDim * 0.025f
    );

    bool dUp = false, dDown = false, dLeft = false, dRight = false;
    for (const auto& p : points) {
        float dx = p.x - dpadCenter.x;
        float dy = p.y - dpadCenter.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        // Generous outer radius, crisp center deadzone, and wide 60-degree pure cardinal zones
        // so walking Left/Right never accidentally triggers Up or Down!
        if (dist <= dpadR * 1.38f && dist >= dpadR * 0.18f) {
            float deg = std::atan2(dy, dx) * kRadToDeg; // -180..180
            if (deg >= -30.0f && deg <= 30.0f) {
                dRight = true;
            } else if (deg > 30.0f && deg < 60.0f) {
                dRight = true; dDown = true;
            } else if (deg >= 60.0f && deg <= 120.0f) {
                dDown = true;
            } else if (deg > 120.0f && deg < 150.0f) {
                dDown = true; dLeft = true;
            } else if (deg >= 150.0f || deg <= -150.0f) {
                dLeft = true;
            } else if (deg > -150.0f && deg < -120.0f) {
                dLeft = true; dUp = true;
            } else if (deg >= -120.0f && deg <= -60.0f) {
                dUp = true;
            } else {
                dUp = true; dRight = true;
            }
        }
    }

    input.SetTouchActionState("up",    dUp);
    input.SetTouchActionState("down",  dDown);
    input.SetTouchActionState("left",  dLeft);
    input.SetTouchActionState("right", dRight);

    // Wide spacing between the 4 directional pads (SotN Mobile ergonomics)
    const float innerGap = dpadR * 0.28f;
    const float armLen   = dpadR * 0.72f;
    const float armHalfW = dpadR * 0.28f;

    DrawSpacedDpadPad(drawList, dpadCenter,  0.0f, -1.0f, innerGap, armLen, armHalfW, dUp,    alpha);
    DrawSpacedDpadPad(drawList, dpadCenter,  0.0f,  1.0f, innerGap, armLen, armHalfW, dDown,  alpha);
    DrawSpacedDpadPad(drawList, dpadCenter, -1.0f,  0.0f, innerGap, armLen, armHalfW, dLeft,  alpha);
    DrawSpacedDpadPad(drawList, dpadCenter,  1.0f,  0.0f, innerGap, armLen, armHalfW, dRight, alpha);

    // Subtle corner diagonal indicators
    const float diagDist = dpadR * 0.64f;
    const float diagSz   = dpadR * 0.19f;
    DrawDiagCorner(drawList, dpadCenter, -1.0f, -1.0f, diagDist, diagSz, dUp && dLeft,    alpha);
    DrawDiagCorner(drawList, dpadCenter,  1.0f, -1.0f, diagDist, diagSz, dUp && dRight,   alpha);
    DrawDiagCorner(drawList, dpadCenter, -1.0f,  1.0f, diagDist, diagSz, dDown && dLeft,  alpha);
    DrawDiagCorner(drawList, dpadCenter,  1.0f,  1.0f, diagDist, diagSz, dDown && dRight, alpha);

    // =========================================================================
    // 2. RIGHT SIDE: Classic GBA Tilted B (lower-left) and A (upper-right)
    //    Scales freely with touchScale * touchButtonsScale on any DPI/resolution.
    // =========================================================================
    const float btnR = std::clamp(minDim * 0.092f * scale * btnMul, minDim * 0.05f, minDim * 0.18f);
    const ImVec2 aCenter(
        vpPos.x + vpSize.x - hMargin - btnR - minDim * 0.025f,
        vpPos.y + vpSize.y - vOffset - btnR * 2.10f - minDim * 0.025f
    );
    const ImVec2 bCenter(
        aCenter.x - btnR * 1.98f,
        aCenter.y + btnR * 1.04f
    );

    bool aPressed = hitCircle(aCenter, btnR * 1.18f);
    bool bPressed = hitCircle(bCenter, btnR * 1.18f);

    input.SetTouchActionState("a", aPressed);
    input.SetTouchActionState("b", bPressed);

    DrawClassicFaceButton(drawList, bCenter, btnR, "B", boldFont, bPressed, alpha);
    DrawClassicFaceButton(drawList, aCenter, btnR, "A", boldFont, aPressed, alpha);

    // =========================================================================
    // 3. TOP-LEFT (L) & TOP-RIGHT (R) SHOULDER CAPSULE PILLS
    // =========================================================================
    const float shoulderW = std::clamp(baseUnit * 16.5f, minDim * 0.10f, minDim * 0.28f);
    const float shoulderH = std::clamp(baseUnit * 6.4f,  minDim * 0.042f, minDim * 0.11f);
    const float shoulderY = vpPos.y + minDim * 0.028f;

    ImVec2 lMin(vpPos.x + hMargin + minDim * 0.025f, shoulderY);
    ImVec2 lMax(lMin.x + shoulderW, shoulderY + shoulderH);
    bool lPressed = hitRect(ImVec2(lMin.x - 10.0f, lMin.y - 10.0f), ImVec2(lMax.x + 10.0f, lMax.y + 10.0f));
    input.SetTouchActionState("l", lPressed);
    DrawCapsulePill(drawList, lMin, lMax, "L", boldFont, shoulderH * 0.56f, lPressed, alpha);

    ImVec2 rMax(vpPos.x + vpSize.x - hMargin - minDim * 0.025f, shoulderY + shoulderH);
    ImVec2 rMin(rMax.x - shoulderW, shoulderY);
    bool rPressed = hitRect(ImVec2(rMin.x - 10.0f, rMin.y - 10.0f), ImVec2(rMax.x + 10.0f, rMax.y + 10.0f));
    input.SetTouchActionState("r", rPressed);
    DrawCapsulePill(drawList, rMin, rMax, "R", boldFont, shoulderH * 0.56f, rPressed, alpha);

    // =========================================================================
    // 4. BOTTOM-CENTER: SELECT and START Capsule Pills
    // =========================================================================
    const float pillW   = std::clamp(baseUnit * 17.5f, minDim * 0.11f, minDim * 0.28f);
    const float pillH   = std::clamp(baseUnit * 5.8f,  minDim * 0.040f, minDim * 0.10f);
    const float pillGap = std::clamp(baseUnit * 5.0f,  minDim * 0.025f, minDim * 0.09f);
    const float totalW  = pillW * 2.0f + pillGap;
    const float pillX   = vpPos.x + (vpSize.x - totalW) * 0.5f;
    const float pillY   = vpPos.y + vpSize.y - pillH - minDim * 0.022f;

    ImVec2 selMin(pillX, pillY);
    ImVec2 selMax(pillX + pillW, pillY + pillH);
    bool selPressed = hitRect(ImVec2(selMin.x - 8.0f, selMin.y - 10.0f), ImVec2(selMax.x + 8.0f, selMax.y + 8.0f));
    input.SetTouchActionState("select", selPressed);
    DrawCapsulePill(drawList, selMin, selMax, "SELECT", labelFont, pillH * 0.46f, selPressed, alpha);

    ImVec2 stMin(pillX + pillW + pillGap, pillY);
    ImVec2 stMax(stMin.x + pillW, pillY + pillH);
    bool stPressed = hitRect(ImVec2(stMin.x - 8.0f, stMin.y - 10.0f), ImVec2(stMax.x + 8.0f, stMax.y + 8.0f));
    input.SetTouchActionState("start", stPressed);
    DrawCapsulePill(drawList, stMin, stMax, "START", labelFont, pillH * 0.46f, stPressed, alpha);

    // =========================================================================
    // 5. TOP-CENTER: Clean Minimal Pause / Settings Pill ("||")
    // =========================================================================
    const float menuW = std::clamp(baseUnit * 11.0f, minDim * 0.075f, minDim * 0.19f);
    const float menuH = std::clamp(baseUnit * 5.0f,  minDim * 0.036f, minDim * 0.09f);
    ImVec2 menuMin(vpPos.x + (vpSize.x - menuW) * 0.5f, vpPos.y + minDim * 0.018f);
    ImVec2 menuMax(menuMin.x + menuW, menuMin.y + menuH);

    bool menuPressed = hitRect(ImVec2(menuMin.x - 12.0f, menuMin.y - 8.0f), ImVec2(menuMax.x + 12.0f, menuMax.y + 12.0f));
    DrawCapsulePill(drawList, menuMin, menuMax, nullptr, labelFont, 0.0f, menuPressed, alpha);

    // Crisp "||" bars centered in the top pill
    ImVec2 mc((menuMin.x + menuMax.x) * 0.5f, (menuMin.y + menuMax.y) * 0.5f);
    float barW = std::max(3.0f, menuH * 0.12f);
    float barH = menuH * 0.28f;
    float barG = barW * 1.15f;
    ImU32 barCol = menuPressed ? ColA(255, 255, 255, 1.0f * alpha) : ColA(232, 236, 242, 0.95f * alpha);
    drawList->AddRectFilled(ImVec2(mc.x - barG - barW, mc.y - barH), ImVec2(mc.x - barG, mc.y + barH), barCol, 1.5f);
    drawList->AddRectFilled(ImVec2(mc.x + barG, mc.y - barH), ImVec2(mc.x + barG + barW, mc.y + barH), barCol, 1.5f);

    bool openSettingsTap = menuPressed && !settingsButtonWasPressed_;
    settingsButtonWasPressed_ = menuPressed;
    return openSettingsTap;
}

} // namespace aos
