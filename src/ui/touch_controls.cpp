#include "ui/touch_controls.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace aos {

namespace {

constexpr float kPi = 3.14159265358979323846f;

ImU32 ColA(int r, int g, int b, float a) {
    int ai = static_cast<int>(std::clamp(a, 0.0f, 1.0f) * 255.0f);
    return IM_COL32(r, g, b, ai);
}

// Carved beveled pentagonal D-Pad arm (SotN Mobile style in Aria of Sorrow eclipse stone)
void DrawDpadArm(ImDrawList* dl, const ImVec2& center, float dirX, float dirY, float armLen, float armHalfW, float innerGap, bool lit, float alpha) {
    ImVec2 fwd(dirX, dirY);
    ImVec2 perp(-dirY, dirX);

    auto pt = [&](float along, float side) -> ImVec2 {
        return ImVec2(center.x + fwd.x * along + perp.x * side,
                      center.y + fwd.y * along + perp.y * side);
    };

    const float tipAlong  = innerGap;
    const float midAlong  = innerGap + armLen * 0.34f;
    const float endAlong  = innerGap + armLen;
    const float bevelW    = armHalfW * 0.78f;

    ImVec2 poly[6] = {
        pt(tipAlong, 0.0f),
        pt(midAlong, armHalfW),
        pt(endAlong - armHalfW * 0.22f, armHalfW),
        pt(endAlong, bevelW),
        pt(endAlong, -bevelW),
        pt(endAlong - armHalfW * 0.22f, -armHalfW),
    };
    // Complete 7-point carved stone pentagon/hexagon pointing inward
    ImVec2 carved[7] = {
        pt(tipAlong, 0.0f),
        pt(midAlong, armHalfW),
        pt(endAlong - armHalfW * 0.22f, armHalfW),
        pt(endAlong, bevelW),
        pt(endAlong, -bevelW),
        pt(endAlong - armHalfW * 0.22f, -armHalfW),
        pt(midAlong, -armHalfW)
    };
    (void)poly;

    ImU32 fillCol   = lit ? ColA(58, 112, 174, 0.88f * alpha) : ColA(22, 32, 52, 0.78f * alpha);
    ImU32 outerRim  = lit ? ColA(196, 232, 255, 0.98f * alpha) : ColA(148, 186, 224, 0.85f * alpha);
    ImU32 innerRim  = lit ? ColA(126, 188, 245, 0.72f * alpha) : ColA(64, 92, 128, 0.45f * alpha);

    dl->AddConvexPolyFilled(carved, 7, fillCol);
    dl->AddPolyline(carved, 7, outerRim, ImDrawFlags_Closed, lit ? 2.4f : 1.7f);

    // Subtle recessed chevron groove inside each carved pad
    ImVec2 cTip = pt(innerGap + armLen * 0.78f, 0.0f);
    ImVec2 cL   = pt(innerGap + armLen * 0.50f, armHalfW * 0.44f);
    ImVec2 cR   = pt(innerGap + armLen * 0.50f, -armHalfW * 0.44f);
    dl->AddTriangleFilled(cTip, cL, cR, innerRim);
}

// Corner diagonal indicator triangle (SotN Mobile style)
void DrawDiagCorner(ImDrawList* dl, const ImVec2& center, float dx, float dy, float dist, float sz, bool lit, float alpha) {
    ImVec2 base(center.x + dx * dist, center.y + dy * dist);
    ImVec2 p1(base.x + dx * sz, base.y + dy * sz);
    ImVec2 p2(base.x - dx * sz * 0.35f, base.y + dy * sz);
    ImVec2 p3(base.x + dx * sz, base.y - dy * sz * 0.35f);
    ImU32 fillCol = lit ? ColA(126, 194, 252, 0.90f * alpha) : ColA(16, 24, 40, 0.58f * alpha);
    ImU32 rimCol  = lit ? ColA(210, 240, 255, 0.96f * alpha) : ColA(122, 162, 204, 0.55f * alpha);
    dl->AddTriangleFilled(p1, p2, p3, fillCol);
    dl->AddTriangle(p1, p2, p3, rimCol, 1.3f);
}

// Base gothic-eclipse circular medallion
void DrawEclipseMedallion(ImDrawList* dl, const ImVec2& c, float r, bool pressed, float alpha, bool primary = false) {
    // Outer soft lunar glow when pressed
    if (pressed) {
        dl->AddCircleFilled(c, r * 1.14f, ColA(110, 182, 250, 0.28f * alpha), 40);
    }
    // Outer metallic shadow & body
    dl->AddCircleFilled(c, r, pressed ? ColA(38, 76, 124, 0.92f * alpha) : (primary ? ColA(12, 22, 42, 0.88f * alpha) : ColA(18, 28, 46, 0.82f * alpha)), 40);
    // Inner recessed dish
    dl->AddCircleFilled(c, r * 0.84f, pressed ? ColA(52, 102, 162, 0.85f * alpha) : ColA(10, 17, 32, 0.72f * alpha), 36);

    // Ornate double lunar-silver rim
    dl->AddCircle(c, r, pressed ? ColA(212, 238, 255, 1.0f * alpha) : ColA(154, 192, 228, 0.88f * alpha), 40, primary ? 2.5f : 1.9f);
    dl->AddCircle(c, r * 0.87f, pressed ? ColA(150, 210, 255, 0.85f * alpha) : ColA(92, 134, 178, 0.55f * alpha), 36, 1.1f);

    if (primary) {
        // Subtle gothic crescent filigree arcs flanking the big Jump medallion (SotN style)
        dl->PathArcTo(c, r * 0.72f, kPi * 0.72f, kPi * 1.28f, 16);
        dl->PathStroke(ColA(126, 181, 232, 0.45f * alpha), 0, 1.6f);
        dl->PathArcTo(c, r * 0.72f, -kPi * 0.28f, kPi * 0.28f, 16);
        dl->PathStroke(ColA(126, 181, 232, 0.45f * alpha), 0, 1.6f);
    }
}

// Icon: Jump (Upward gothic wing/arrow like SotN bottom-right button)
void DrawJumpEmblem(ImDrawList* dl, const ImVec2& c, float r, bool pressed, float alpha) {
    ImU32 mainCol = pressed ? ColA(235, 248, 255, 1.0f * alpha) : ColA(188, 218, 246, 0.92f * alpha);
    ImU32 fillCol = pressed ? ColA(126, 198, 255, 0.90f * alpha) : ColA(54, 88, 130, 0.82f * alpha);

    ImVec2 arrow[4] = {
        ImVec2(c.x, c.y - r * 0.50f),
        ImVec2(c.x + r * 0.36f, c.y + r * 0.24f),
        ImVec2(c.x, c.y + r * 0.04f),
        ImVec2(c.x - r * 0.36f, c.y + r * 0.24f)
    };
    dl->AddConvexPolyFilled(arrow, 4, fillCol);
    dl->AddPolyline(arrow, 4, mainCol, ImDrawFlags_Closed, 2.0f);

    // Lower gothic finial
    dl->AddLine(ImVec2(c.x, c.y + r * 0.14f), ImVec2(c.x, c.y + r * 0.44f), mainCol, 2.0f);
    dl->AddCircleFilled(ImVec2(c.x, c.y + r * 0.46f), r * 0.07f, mainCol, 12);
}

// Icon: Sword / Attack (B button)
void DrawSwordEmblem(ImDrawList* dl, const ImVec2& c, float r, bool pressed, float alpha) {
    ImU32 bladeCol = pressed ? ColA(245, 252, 255, 1.0f * alpha) : ColA(205, 228, 250, 0.95f * alpha);
    ImU32 guardCol = ColA(126, 181, 232, 0.95f * alpha);
    ImU32 hiltCol  = ColA(170, 140, 100, 0.92f * alpha);

    // Diagonal blade from bottom-left to top-right
    ImVec2 tip(c.x + r * 0.46f, c.y - r * 0.46f);
    ImVec2 base(c.x - r * 0.16f, c.y + r * 0.16f);
    ImVec2 bL(c.x + r * 0.06f, c.y - r * 0.24f);
    ImVec2 bR(c.x + r * 0.24f, c.y - r * 0.06f);
    ImVec2 blade[4] = { tip, bR, base, bL };
    dl->AddConvexPolyFilled(blade, 4, bladeCol);
    dl->AddLine(base, tip, ColA(255, 255, 255, 0.75f * alpha), 1.4f);

    // Crossguard
    dl->AddLine(ImVec2(c.x - r * 0.34f, c.y - r * 0.02f), ImVec2(c.x + r * 0.02f, c.y + r * 0.34f), guardCol, 3.4f);
    // Grip & pommel
    dl->AddLine(base, ImVec2(c.x - r * 0.40f, c.y + r * 0.40f), hiltCol, 3.0f);
    dl->AddCircleFilled(ImVec2(c.x - r * 0.44f, c.y + r * 0.44f), r * 0.10f, guardCol, 12);
}

// Icon: Guardian Soul (R button — glowing Aria of Sorrow spectral soul orb)
void DrawSoulEmblem(ImDrawList* dl, const ImVec2& c, float r, bool pressed, float alpha) {
    // Spectral outer halo
    dl->AddCircleFilled(c, r * 0.54f, ColA(64, 152, 245, (pressed ? 0.55f : 0.32f) * alpha), 24);
    // Flame/wisp upper tail
    ImVec2 wisp[3] = {
        ImVec2(c.x, c.y - r * 0.56f),
        ImVec2(c.x + r * 0.26f, c.y - r * 0.08f),
        ImVec2(c.x - r * 0.26f, c.y - r * 0.08f)
    };
    dl->AddTriangleFilled(wisp[0], wisp[1], wisp[2], ColA(118, 206, 255, 0.82f * alpha));
    // Core soul sphere
    dl->AddCircleFilled(ImVec2(c.x, c.y + r * 0.06f), r * 0.30f, ColA(155, 224, 255, 0.94f * alpha), 24);
    dl->AddCircleFilled(ImVec2(c.x - r * 0.07f, c.y - r * 0.02f), r * 0.12f, ColA(245, 252, 255, 0.96f * alpha), 16);
}

// Icon: Backdash (L button — crescent moon + swift dash chevrons)
void DrawBackdashEmblem(ImDrawList* dl, const ImVec2& c, float r, bool pressed, float alpha) {
    ImU32 col = pressed ? ColA(240, 250, 255, 1.0f * alpha) : ColA(194, 222, 248, 0.92f * alpha);
    float s = r * 0.36f;
    // Double swift dash chevron "<<"
    for (int i = 0; i < 2; ++i) {
        float ox = (i == 0) ? -s * 0.36f : s * 0.34f;
        dl->AddLine(ImVec2(c.x + ox + s * 0.42f, c.y - s * 0.65f), ImVec2(c.x + ox - s * 0.32f, c.y), col, 2.5f);
        dl->AddLine(ImVec2(c.x + ox - s * 0.32f, c.y), ImVec2(c.x + ox + s * 0.42f, c.y + s * 0.65f), col, 2.5f);
    }
}

// Icon: Solar Eclipse (START / In-game Status Menu — iconic Aria of Sorrow symbol!)
void DrawEclipseEmblem(ImDrawList* dl, const ImVec2& c, float r, bool pressed, float alpha) {
    // Glowing solar corona
    dl->AddCircleFilled(c, r * 0.50f, ColA(140, 204, 255, (pressed ? 0.55f : 0.35f) * alpha), 28);
    dl->AddCircle(c, r * 0.36f, ColA(220, 242, 255, 0.95f * alpha), 28, 2.2f);
    // Dark eclipsed sun core
    dl->AddCircleFilled(c, r * 0.30f, ColA(8, 13, 25, 0.96f * alpha), 24);
    // Crescent shimmer on upper-right rim
    dl->PathArcTo(c, r * 0.35f, -kPi * 0.65f, kPi * 0.15f, 16);
    dl->PathStroke(ColA(245, 252, 255, 0.98f * alpha), 0, 2.6f);
}

// Icon: Map / Scroll (SELECT button — like SotN bottom-left scroll medallion)
void DrawMapScrollEmblem(ImDrawList* dl, const ImVec2& c, float r, bool pressed, float alpha) {
    ImU32 paper = pressed ? ColA(225, 242, 255, 0.96f * alpha) : ColA(182, 212, 238, 0.88f * alpha);
    ImU32 rod   = ColA(126, 181, 232, 0.95f * alpha);
    ImU32 line  = ColA(28, 48, 78, 0.85f * alpha);

    float w = r * 0.44f;
    float h = r * 0.48f;
    dl->AddRectFilled(ImVec2(c.x - w, c.y - h * 0.72f), ImVec2(c.x + w, c.y + h * 0.72f), paper, 2.0f);
    // Top & bottom scroll rollers
    dl->AddRectFilled(ImVec2(c.x - w * 1.20f, c.y - h), ImVec2(c.x + w * 1.20f, c.y - h * 0.62f), rod, 2.5f);
    dl->AddRectFilled(ImVec2(c.x - w * 1.20f, c.y + h * 0.62f), ImVec2(c.x + w * 1.20f, c.y + h), rod, 2.5f);
    // Castle map mini-rooms inside scroll
    dl->AddRectFilled(ImVec2(c.x - w * 0.55f, c.y - h * 0.28f), ImVec2(c.x + w * 0.15f, c.y + h * 0.02f), line, 1.0f);
    dl->AddRectFilled(ImVec2(c.x - w * 0.10f, c.y + h * 0.04f), ImVec2(c.x + w * 0.55f, c.y + h * 0.34f), line, 1.0f);
}

// Top-Center Ornate Pause/Settings Crest (SotN Mobile top-center "||" crest in Aria of Sorrow style)
void DrawTopPauseCrest(ImDrawList* dl, const ImVec2& rMin, const ImVec2& rMax, bool pressed, float alpha) {
    ImVec2 c((rMin.x + rMax.x) * 0.5f, (rMin.y + rMax.y) * 0.5f);
    float hw = (rMax.x - rMin.x) * 0.5f;
    float hh = (rMax.y - rMin.y) * 0.5f;

    // Ornate hexagonal gothic crest body
    ImVec2 crest[6] = {
        ImVec2(rMin.x + hw * 0.22f, rMin.y),
        ImVec2(rMax.x - hw * 0.22f, rMin.y),
        ImVec2(rMax.x, c.y),
        ImVec2(rMax.x - hw * 0.26f, rMax.y),
        ImVec2(rMin.x + hw * 0.26f, rMax.y),
        ImVec2(rMin.x, c.y)
    };

    dl->AddConvexPolyFilled(crest, 6, pressed ? ColA(42, 84, 136, 0.94f * alpha) : ColA(11, 20, 38, 0.88f * alpha));
    dl->AddPolyline(crest, 6, pressed ? ColA(220, 242, 255, 1.0f * alpha) : ColA(142, 188, 232, 0.92f * alpha), ImDrawFlags_Closed, 2.0f);

    // Subtle filigree side wings
    dl->AddLine(ImVec2(rMin.x - hw * 0.28f, c.y), ImVec2(rMin.x + 2.0f, c.y), ColA(126, 181, 232, 0.65f * alpha), 1.6f);
    dl->AddLine(ImVec2(rMax.x - 2.0f, c.y), ImVec2(rMax.x + hw * 0.28f, c.y), ColA(126, 181, 232, 0.65f * alpha), 1.6f);

    // Crisp Pause "||" bars
    float barW = std::max(4.0f, hw * 0.14f);
    float barH = hh * 0.52f;
    float gap  = barW * 1.15f;
    ImU32 barCol = pressed ? ColA(245, 252, 255, 1.0f * alpha) : ColA(208, 232, 252, 0.95f * alpha);
    dl->AddRectFilled(ImVec2(c.x - gap - barW, c.y - barH), ImVec2(c.x - gap, c.y + barH), barCol, 2.0f);
    dl->AddRectFilled(ImVec2(c.x + gap, c.y - barH), ImVec2(c.x + gap + barW, c.y + barH), barCol, 2.0f);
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
    (void)theme;
    input.ClearTouchStates();

    if (!ShouldShow(cfg, hasController)) {
        settingsButtonWasPressed_ = false;
        return false;
    }

    const float alpha    = std::clamp(cfg.touchOpacity, 0.15f, 1.0f);
    const float scale    = std::clamp(cfg.touchScale, 0.65f, 1.50f);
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

    // =========================================================================
    // 1. LEFT SIDE: SotN-style Carved 8-Way Gothic D-Pad
    // =========================================================================
    const float dpadRadius = std::clamp(baseUnit * 15.0f, 64.0f, 148.0f);
    const ImVec2 dpadCenter(
        vpPos.x + dpadRadius + baseUnit * 4.5f,
        vpPos.y + vpSize.y - dpadRadius - baseUnit * 4.2f
    );

    bool dUp = false, dDown = false, dLeft = false, dRight = false;
    for (const auto& p : points) {
        float dx = p.x - dpadCenter.x;
        float dy = p.y - dpadCenter.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist <= dpadRadius * 1.32f && dist > dpadRadius * 0.16f) {
            float nx = dx / dist;
            float ny = dy / dist;
            if (nx < -0.36f) dLeft  = true;
            if (nx >  0.36f) dRight = true;
            if (ny < -0.36f) dUp    = true;
            if (ny >  0.36f) dDown  = true;
        }
    }

    input.SetTouchActionState("up",    dUp);
    input.SetTouchActionState("down",  dDown);
    input.SetTouchActionState("left",  dLeft);
    input.SetTouchActionState("right", dRight);

    const float innerGap = dpadRadius * 0.22f;
    const float armLen   = dpadRadius * 0.78f;
    const float armHalfW = dpadRadius * 0.27f;

    DrawDpadArm(drawList, dpadCenter,  0.0f, -1.0f, armLen, armHalfW, innerGap, dUp,    alpha);
    DrawDpadArm(drawList, dpadCenter,  0.0f,  1.0f, armLen, armHalfW, innerGap, dDown,  alpha);
    DrawDpadArm(drawList, dpadCenter, -1.0f,  0.0f, armLen, armHalfW, innerGap, dLeft,  alpha);
    DrawDpadArm(drawList, dpadCenter,  1.0f,  0.0f, armLen, armHalfW, innerGap, dRight, alpha);

    // Subtle 4 diagonal corner triangles
    const float diagDist = dpadRadius * 0.62f;
    const float diagSz   = dpadRadius * 0.20f;
    DrawDiagCorner(drawList, dpadCenter, -1.0f, -1.0f, diagDist, diagSz, dUp && dLeft,    alpha);
    DrawDiagCorner(drawList, dpadCenter,  1.0f, -1.0f, diagDist, diagSz, dUp && dRight,   alpha);
    DrawDiagCorner(drawList, dpadCenter, -1.0f,  1.0f, diagDist, diagSz, dDown && dLeft,  alpha);
    DrawDiagCorner(drawList, dpadCenter,  1.0f,  1.0f, diagDist, diagSz, dDown && dRight, alpha);

    // =========================================================================
    // 2. UPPER-LEFT MEDALLION: L (Backdash) — like SotN's upper-left moon button
    // =========================================================================
    const float smallR = std::clamp(baseUnit * 5.2f, 24.0f, 52.0f);
    const ImVec2 lCenter(
        vpPos.x + smallR + baseUnit * 3.5f,
        dpadCenter.y - dpadRadius - smallR * 1.45f
    );
    bool lPressed = hitCircle(lCenter, smallR * 1.20f);
    input.SetTouchActionState("l", lPressed);
    DrawEclipseMedallion(drawList, lCenter, smallR, lPressed, alpha);
    DrawBackdashEmblem(drawList, lCenter, smallR, lPressed, alpha);

    // =========================================================================
    // 3. BOTTOM-CENTER-LEFT MEDALLION: SELECT (Castle Map Scroll — SotN style)
    // =========================================================================
    const ImVec2 mapCenter(
        dpadCenter.x + dpadRadius + smallR * 1.35f,
        vpPos.y + vpSize.y - smallR - baseUnit * 3.2f
    );
    bool mapPressed = hitCircle(mapCenter, smallR * 1.20f);
    input.SetTouchActionState("select", mapPressed);
    DrawEclipseMedallion(drawList, mapCenter, smallR, mapPressed, alpha);
    DrawMapScrollEmblem(drawList, mapCenter, smallR, mapPressed, alpha);

    // =========================================================================
    // 4. RIGHT SIDE: SotN Mobile Curved Arc Action Medallions (Aria of Sorrow)
    // =========================================================================
    const float jumpR   = std::clamp(baseUnit * 8.6f, 38.0f, 84.0f); // Primary big bottom-right Jump (A)
    const float actionR = std::clamp(baseUnit * 6.5f, 30.0f, 64.0f); // Sword (B) & Guardian Soul (R)

    const ImVec2 jumpCenter(
        vpPos.x + vpSize.x - jumpR - baseUnit * 3.5f,
        vpPos.y + vpSize.y - jumpR - baseUnit * 3.2f
    );
    // Sword (B) sits upper-left of Jump on the thumb arc
    const ImVec2 swordCenter(
        jumpCenter.x - jumpR * 1.48f,
        jumpCenter.y - jumpR * 1.15f
    );
    // Guardian Soul (R) sits lower-left of Jump on the thumb arc
    const ImVec2 soulCenter(
        jumpCenter.x - jumpR * 1.72f,
        jumpCenter.y + jumpR * 0.24f
    );
    // In-Game Status/Menu (START) sits directly above Jump (like SotN's upper-right relic button)
    const ImVec2 startCenter(
        jumpCenter.x + jumpR * 0.12f,
        jumpCenter.y - jumpR * 2.15f
    );

    bool aPressed     = hitCircle(jumpCenter,  jumpR * 1.12f);
    bool bPressed     = hitCircle(swordCenter, actionR * 1.15f);
    bool rPressed     = hitCircle(soulCenter,  actionR * 1.15f);
    bool startPressed = hitCircle(startCenter, smallR * 1.18f);

    input.SetTouchActionState("a",     aPressed);
    input.SetTouchActionState("b",     bPressed);
    input.SetTouchActionState("r",     rPressed);
    input.SetTouchActionState("start", startPressed);

    DrawEclipseMedallion(drawList, jumpCenter,  jumpR,   aPressed,     alpha, true);
    DrawJumpEmblem(drawList,       jumpCenter,  jumpR,   aPressed,     alpha);

    DrawEclipseMedallion(drawList, swordCenter, actionR, bPressed,     alpha);
    DrawSwordEmblem(drawList,      swordCenter, actionR, bPressed,     alpha);

    DrawEclipseMedallion(drawList, soulCenter,  actionR, rPressed,     alpha);
    DrawSoulEmblem(drawList,       soulCenter,  actionR, rPressed,     alpha);

    DrawEclipseMedallion(drawList, startCenter, smallR,  startPressed, alpha);
    DrawEclipseEmblem(drawList,    startCenter, smallR,  startPressed, alpha);

    // =========================================================================
    // 5. TOP-CENTER ORNATE PAUSE / SETTINGS CREST (SotN Mobile "||" header)
    // =========================================================================
    const float crestW = std::clamp(baseUnit * 14.5f, 76.0f, 138.0f);
    const float crestH = std::clamp(baseUnit * 5.6f, 32.0f, 54.0f);
    const ImVec2 crestMin(vpPos.x + (vpSize.x - crestW) * 0.5f, vpPos.y + baseUnit * 1.4f);
    const ImVec2 crestMax(crestMin.x + crestW, crestMin.y + crestH);

    // Slightly generous tap hitbox around the top crest
    bool pausePressed = hitRect(
        ImVec2(crestMin.x - 10.0f, crestMin.y - 6.0f),
        ImVec2(crestMax.x + 10.0f, crestMax.y + 10.0f)
    );
    DrawTopPauseCrest(drawList, crestMin, crestMax, pausePressed, alpha);

    bool openSettingsTap = pausePressed && !settingsButtonWasPressed_;
    settingsButtonWasPressed_ = pausePressed;
    return openSettingsTap;
}

} // namespace aos
