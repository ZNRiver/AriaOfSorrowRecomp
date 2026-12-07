#include "ui/touch_controls.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace aos {

namespace {

ImU32 ColA(int r, int g, int b, float a) {
    int ai = static_cast<int>(std::clamp(a, 0.0f, 1.0f) * 255.0f);
    return IM_COL32(r, g, b, ai);
}

// Draws a crisp rounded capsule pill button (SELECT, START, L, R) matching the classic GBA overlay style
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

// Draws the classic circular-ring GBA Cross D-Pad (matching reference design)
void DrawClassicGbaDpad(
    ImDrawList* dl,
    const ImVec2& c,
    float ringR,
    bool dUp,
    bool dDown,
    bool dLeft,
    bool dRight,
    float alpha
) {
    const bool anyPressed = dUp || dDown || dLeft || dRight;

    // 1. Crisp outer circle ring
    dl->AddCircleFilled(c, ringR, ColA(12, 13, 16, 0.34f * alpha), 56);
    dl->AddCircle(c, ringR, anyPressed ? ColA(232, 236, 244, 0.98f * alpha) : ColA(196, 200, 208, 0.90f * alpha), 56, 2.3f);

    // 2. Classic rounded cross arms inside the circle
    const float armOut   = ringR * 0.86f;
    const float armHalfW = ringR * 0.295f;
    const float cornerR  = armHalfW * 0.38f;
    const float hubHalf  = armHalfW * 0.68f;

    ImU32 baseFill    = ColA(30, 31, 36, 0.88f * alpha);
    ImU32 litFill     = ColA(76, 84, 98, 0.94f * alpha);
    ImU32 rimCol      = ColA(194, 198, 206, 0.92f * alpha);
    ImU32 dividerCol  = ColA(118, 122, 132, 0.58f * alpha);

    // Vertical bar (Up + Down) & Horizontal bar (Left + Right) base fill
    dl->AddRectFilled(
        ImVec2(c.x - armHalfW, c.y - armOut),
        ImVec2(c.x + armHalfW, c.y + armOut),
        baseFill, cornerR
    );
    dl->AddRectFilled(
        ImVec2(c.x - armOut, c.y - armHalfW),
        ImVec2(c.x + armOut, c.y + armHalfW),
        baseFill, cornerR
    );

    // Highlight individual pressed arms
    if (dUp) {
        dl->AddRectFilled(ImVec2(c.x - armHalfW, c.y - armOut), ImVec2(c.x + armHalfW, c.y - hubHalf), litFill, cornerR, ImDrawFlags_RoundCornersTop);
    }
    if (dDown) {
        dl->AddRectFilled(ImVec2(c.x - armHalfW, c.y + hubHalf), ImVec2(c.x + armHalfW, c.y + armOut), litFill, cornerR, ImDrawFlags_RoundCornersBottom);
    }
    if (dLeft) {
        dl->AddRectFilled(ImVec2(c.x - armOut, c.y - armHalfW), ImVec2(c.x - hubHalf, c.y + armHalfW), litFill, cornerR, ImDrawFlags_RoundCornersLeft);
    }
    if (dRight) {
        dl->AddRectFilled(ImVec2(c.x + hubHalf, c.y - armHalfW), ImVec2(c.x + armOut, c.y + armHalfW), litFill, cornerR, ImDrawFlags_RoundCornersRight);
    }

    // Crisp outline around the cross
    dl->AddRect(ImVec2(c.x - armHalfW, c.y - armOut), ImVec2(c.x + armHalfW, c.y + armOut), rimCol, cornerR, 0, 2.0f);
    dl->AddRect(ImVec2(c.x - armOut, c.y - armHalfW), ImVec2(c.x + armOut, c.y + armHalfW), rimCol, cornerR, 0, 2.0f);
    // Re-fill inner intersection so internal rectangle borders don't cut through the center
    dl->AddRectFilled(
        ImVec2(c.x - armHalfW + 1.5f, c.y - armHalfW + 1.5f),
        ImVec2(c.x + armHalfW - 1.5f, c.y + armHalfW - 1.5f),
        baseFill, 0.0f
    );

    // Subtle diagonal segment dividers meeting the center pivot (exact reference detail!)
    dl->AddLine(ImVec2(c.x - armHalfW, c.y - armHalfW), ImVec2(c.x - hubHalf * 0.72f, c.y - hubHalf * 0.72f), dividerCol, 1.4f);
    dl->AddLine(ImVec2(c.x + armHalfW, c.y - armHalfW), ImVec2(c.x + hubHalf * 0.72f, c.y - hubHalf * 0.72f), dividerCol, 1.4f);
    dl->AddLine(ImVec2(c.x - armHalfW, c.y + armHalfW), ImVec2(c.x - hubHalf * 0.72f, c.y + hubHalf * 0.72f), dividerCol, 1.4f);
    dl->AddLine(ImVec2(c.x + armHalfW, c.y + armHalfW), ImVec2(c.x + hubHalf * 0.72f, c.y + hubHalf * 0.72f), dividerCol, 1.4f);

    // Dark recessed rounded-square center pivot
    dl->AddRectFilled(
        ImVec2(c.x - hubHalf * 0.78f, c.y - hubHalf * 0.78f),
        ImVec2(c.x + hubHalf * 0.78f, c.y + hubHalf * 0.78f),
        ColA(10, 11, 14, 0.94f * alpha),
        hubHalf * 0.42f
    );

    // Crisp solid white directional triangles (Up, Down, Left, Right)
    const float triDist = ringR * 0.62f;
    const float triH    = ringR * 0.145f;
    const float triW    = ringR * 0.155f;

    auto drawTri = [&](float dx, float dy, bool lit) {
        ImVec2 fwd(dx, dy);
        ImVec2 perp(-dy, dx);
        ImVec2 tip(c.x + fwd.x * (triDist + triH * 0.65f), c.y + fwd.y * (triDist + triH * 0.65f));
        ImVec2 b1(c.x + fwd.x * (triDist - triH * 0.55f) + perp.x * triW,
                  c.y + fwd.y * (triDist - triH * 0.55f) + perp.y * triW);
        ImVec2 b2(c.x + fwd.x * (triDist - triH * 0.55f) - perp.x * triW,
                  c.y + fwd.y * (triDist - triH * 0.55f) - perp.y * triW);
        ImU32 tCol = lit ? ColA(255, 255, 255, 1.0f * alpha) : ColA(224, 228, 234, 0.94f * alpha);
        dl->AddTriangleFilled(tip, b1, b2, tCol);
    };

    drawTri( 0.0f, -1.0f, dUp);
    drawTri( 0.0f,  1.0f, dDown);
    drawTri(-1.0f,  0.0f, dLeft);
    drawTri( 1.0f,  0.0f, dRight);
}

// Draws a large classic GBA A / B circular button (matching reference design)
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

    ImFont* boldFont  = theme.FontLarge();
    ImFont* labelFont = theme.FontSmall();

    // =========================================================================
    // 1. LEFT SIDE: Classic Circular-Ring Cross D-Pad
    // =========================================================================
    const float dpadR = std::clamp(baseUnit * 19.5f * dpadMul, 68.0f, 185.0f);
    const ImVec2 dpadCenter(
        vpPos.x + hMargin + dpadR + baseUnit * 2.5f,
        vpPos.y + vpSize.y - vOffset - dpadR - baseUnit * 2.5f
    );

    bool dUp = false, dDown = false, dLeft = false, dRight = false;
    for (const auto& p : points) {
        float dx = p.x - dpadCenter.x;
        float dy = p.y - dpadCenter.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist <= dpadR * 1.35f && dist > dpadR * 0.16f) {
            float nx = dx / dist;
            float ny = dy / dist;
            if (nx < -0.35f) dLeft  = true;
            if (nx >  0.35f) dRight = true;
            if (ny < -0.35f) dUp    = true;
            if (ny >  0.35f) dDown  = true;
        }
    }

    input.SetTouchActionState("up",    dUp);
    input.SetTouchActionState("down",  dDown);
    input.SetTouchActionState("left",  dLeft);
    input.SetTouchActionState("right", dRight);

    DrawClassicGbaDpad(drawList, dpadCenter, dpadR, dUp, dDown, dLeft, dRight, alpha);

    // =========================================================================
    // 2. RIGHT SIDE: Classic GBA Tilted B (lower-left) and A (upper-right)
    // =========================================================================
    const float btnR = std::clamp(baseUnit * 9.8f * btnMul, 36.0f, 96.0f);
    const ImVec2 aCenter(
        vpPos.x + vpSize.x - hMargin - btnR - baseUnit * 2.5f,
        vpPos.y + vpSize.y - vOffset - btnR * 2.05f - baseUnit * 2.5f
    );
    const ImVec2 bCenter(
        aCenter.x - btnR * 1.92f,
        aCenter.y + btnR * 1.02f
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
    const float shoulderW = std::clamp(baseUnit * 16.5f, 76.0f, 152.0f);
    const float shoulderH = std::clamp(baseUnit * 6.4f,  30.0f, 58.0f);
    const float shoulderY = vpPos.y + baseUnit * 3.0f;

    ImVec2 lMin(vpPos.x + hMargin + baseUnit * 2.5f, shoulderY);
    ImVec2 lMax(lMin.x + shoulderW, shoulderY + shoulderH);
    bool lPressed = hitRect(ImVec2(lMin.x - 8.0f, lMin.y - 8.0f), ImVec2(lMax.x + 8.0f, lMax.y + 8.0f));
    input.SetTouchActionState("l", lPressed);
    DrawCapsulePill(drawList, lMin, lMax, "L", boldFont, shoulderH * 0.56f, lPressed, alpha);

    ImVec2 rMax(vpPos.x + vpSize.x - hMargin - baseUnit * 2.5f, shoulderY + shoulderH);
    ImVec2 rMin(rMax.x - shoulderW, shoulderY);
    bool rPressed = hitRect(ImVec2(rMin.x - 8.0f, rMin.y - 8.0f), ImVec2(rMax.x + 8.0f, rMax.y + 8.0f));
    input.SetTouchActionState("r", rPressed);
    DrawCapsulePill(drawList, rMin, rMax, "R", boldFont, shoulderH * 0.56f, rPressed, alpha);

    // =========================================================================
    // 4. BOTTOM-CENTER: SELECT and START Capsule Pills (matching reference!)
    // =========================================================================
    const float pillW   = std::clamp(baseUnit * 17.5f, 80.0f, 156.0f);
    const float pillH   = std::clamp(baseUnit * 5.8f,  28.0f, 52.0f);
    const float pillGap = std::clamp(baseUnit * 5.0f,  18.0f, 48.0f);
    const float totalW  = pillW * 2.0f + pillGap;
    const float pillX   = vpPos.x + (vpSize.x - totalW) * 0.5f;
    const float pillY   = vpPos.y + vpSize.y - pillH - baseUnit * 2.2f;

    ImVec2 selMin(pillX, pillY);
    ImVec2 selMax(pillX + pillW, pillY + pillH);
    bool selPressed = hitRect(ImVec2(selMin.x - 6.0f, selMin.y - 8.0f), ImVec2(selMax.x + 6.0f, selMax.y + 6.0f));
    input.SetTouchActionState("select", selPressed);
    DrawCapsulePill(drawList, selMin, selMax, "SELECT", labelFont, pillH * 0.46f, selPressed, alpha);

    ImVec2 stMin(pillX + pillW + pillGap, pillY);
    ImVec2 stMax(stMin.x + pillW, pillY + pillH);
    bool stPressed = hitRect(ImVec2(stMin.x - 6.0f, stMin.y - 8.0f), ImVec2(stMax.x + 6.0f, stMax.y + 6.0f));
    input.SetTouchActionState("start", stPressed);
    DrawCapsulePill(drawList, stMin, stMax, "START", labelFont, pillH * 0.46f, stPressed, alpha);

    // =========================================================================
    // 5. TOP-CENTER: Clean Minimal Pause / Settings Pill ("||")
    // =========================================================================
    const float menuW = std::clamp(baseUnit * 11.0f, 54.0f, 102.0f);
    const float menuH = std::clamp(baseUnit * 5.0f,  26.0f, 44.0f);
    ImVec2 menuMin(vpPos.x + (vpSize.x - menuW) * 0.5f, vpPos.y + baseUnit * 1.8f);
    ImVec2 menuMax(menuMin.x + menuW, menuMin.y + menuH);

    bool menuPressed = hitRect(ImVec2(menuMin.x - 10.0f, menuMin.y - 6.0f), ImVec2(menuMax.x + 10.0f, menuMax.y + 10.0f));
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
