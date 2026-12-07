#include "ui/effects.hpp"

#include <algorithm>
#include <cmath>
#include <random>

namespace aos {

namespace {

float RandRange(float minVal, float maxVal) {
    static std::mt19937 rng(0x414F5331u);
    std::uniform_real_distribution<float> dist(minVal, maxVal);
    return dist(rng);
}

} // namespace

BackgroundEffects::BackgroundEffects() {
    particles_.resize(56);
    for (auto& p : particles_) {
        ResetParticle(p, BackgroundEffectType::Embers, true);
    }
}

void BackgroundEffects::ResetParticle(Particle& p, BackgroundEffectType type, bool randomY) {
    p.x = RandRange(0.0f, 1.0f);
    p.phase = RandRange(0.0f, 6.28318f);

    switch (type) {
        case BackgroundEffectType::Embers:
            p.y     = randomY ? RandRange(0.0f, 1.0f) : RandRange(0.95f, 1.08f);
            p.vx    = RandRange(-0.012f, 0.015f);
            p.vy    = RandRange(-0.055f, -0.020f);
            p.size  = RandRange(1.6f, 4.0f);
            p.alpha = RandRange(0.35f, 0.92f);
            p.speed = RandRange(1.2f, 3.0f);
            break;

        case BackgroundEffectType::Dust:
            p.y     = randomY ? RandRange(0.0f, 1.0f) : RandRange(0.0f, 1.0f);
            p.vx    = RandRange(-0.008f, 0.008f);
            p.vy    = RandRange(-0.006f, 0.006f);
            p.size  = RandRange(1.2f, 3.0f);
            p.alpha = RandRange(0.18f, 0.50f);
            p.speed = RandRange(0.5f, 1.5f);
            break;

        case BackgroundEffectType::Snow:
            p.y     = randomY ? RandRange(0.0f, 1.0f) : RandRange(-0.08f, -0.01f);
            p.vx    = RandRange(-0.010f, 0.012f);
            p.vy    = RandRange(0.028f, 0.075f);
            p.size  = RandRange(1.8f, 4.0f);
            p.alpha = RandRange(0.35f, 0.80f);
            p.speed = RandRange(0.8f, 2.2f);
            break;

        case BackgroundEffectType::None:
        default:
            break;
    }
}

void BackgroundEffects::Update(float dt, BackgroundEffectType effectType) {
    elapsed_ += dt;

    if (effectType != lastType_) {
        lastType_ = effectType;
        for (auto& p : particles_) {
            ResetParticle(p, effectType, true);
        }
    }

    if (effectType == BackgroundEffectType::None) return;

    for (auto& p : particles_) {
        float sway = std::sin(elapsed_ * p.speed + p.phase) * 0.012f;
        p.x += (p.vx + sway) * dt;
        p.y += p.vy * dt;

        if (effectType == BackgroundEffectType::Embers && p.y < -0.05f) {
            ResetParticle(p, effectType, false);
        } else if (effectType == BackgroundEffectType::Snow && p.y > 1.05f) {
            ResetParticle(p, effectType, false);
        } else if (effectType == BackgroundEffectType::Dust) {
            if (p.x < -0.02f) p.x = 1.02f;
            if (p.x > 1.02f)  p.x = -0.02f;
            if (p.y < -0.02f) p.y = 1.02f;
            if (p.y > 1.02f)  p.y = -0.02f;
        }
    }
}

void BackgroundEffects::Render(
    ImDrawList* drawList,
    const ImVec2& viewportPos,
    const ImVec2& viewportSize,
    const Texture2D& background,
    const GraphicsConfig& graphics,
    const ThemeColors& colors
) const {
    const ImVec2 pMin = viewportPos;
    const ImVec2 pMax = ImVec2(viewportPos.x + viewportSize.x, viewportPos.y + viewportSize.y);

    if (background.IsValid() && viewportSize.x > 1.0f && viewportSize.y > 1.0f) {
        float viewAspect = viewportSize.x / viewportSize.y;
        float texAspect  = static_cast<float>(background.Width()) / static_cast<float>(background.Height());

        ImVec2 uv0(0.0f, 0.0f);
        ImVec2 uv1(1.0f, 1.0f);

        if (viewAspect > texAspect) {
            float scale = texAspect / viewAspect;
            float pad = (1.0f - scale) * 0.5f;
            uv0.y = pad * 0.65f; // Bias slightly upward to keep Soma's face & castle spires centered
            uv1.y = uv0.y + scale;
        } else {
            float scale = viewAspect / texAspect;
            float pad = (1.0f - scale) * 0.5f;
            uv0.x = pad;
            uv1.x = 1.0f - pad;
        }

        ImVec2 drawMin = pMin;
        ImVec2 drawMax = pMax;
        if (graphics.subtleParallax) {
            ImVec2 mouse = ImGui::GetIO().MousePos;
            float nx = std::clamp((mouse.x - viewportPos.x) / viewportSize.x, 0.0f, 1.0f) - 0.5f;
            float ny = std::clamp((mouse.y - viewportPos.y) / viewportSize.y, 0.0f, 1.0f) - 0.5f;
            constexpr float kOverscan = 14.0f;
            float ox = -nx * kOverscan;
            float oy = -ny * kOverscan;
            drawMin = ImVec2(pMin.x - kOverscan + ox, pMin.y - kOverscan + oy);
            drawMax = ImVec2(pMax.x + kOverscan + ox, pMax.y + kOverscan + oy);
        }

        drawList->AddImage(background.ImGuiId(), drawMin, drawMax, uv0, uv1);
    } else {
        drawList->AddRectFilled(pMin, pMax, IM_COL32(8, 12, 24, 255));
    }

    float vig = std::clamp(graphics.vignetteIntensity, 0.0f, 1.0f);
    if (vig > 0.001f) {
        ImU32 centerTint = IM_COL32(6, 10, 20, static_cast<int>(vig * 75.0f));
        drawList->AddRectFilled(pMin, pMax, centerTint);

        ImU32 edgeDark = IM_COL32(4, 7, 16, static_cast<int>(vig * 205.0f));
        ImU32 trans    = IM_COL32(4, 7, 16, 0);

        float topH = viewportSize.y * 0.28f;
        drawList->AddRectFilledMultiColor(pMin, ImVec2(pMax.x, pMin.y + topH), edgeDark, edgeDark, trans, trans);

        float botH = viewportSize.y * 0.36f;
        drawList->AddRectFilledMultiColor(ImVec2(pMin.x, pMax.y - botH), pMax, trans, trans, edgeDark, edgeDark);

        float sideW = viewportSize.x * 0.22f;
        drawList->AddRectFilledMultiColor(pMin, ImVec2(pMin.x + sideW, pMax.y), edgeDark, trans, trans, edgeDark);
        drawList->AddRectFilledMultiColor(ImVec2(pMax.x - sideW, pMin.y), pMax, trans, edgeDark, edgeDark, trans);
    }

    if (graphics.effectType == BackgroundEffectType::None || graphics.effectIntensity <= 0.01f) {
        return;
    }

    size_t activeCount = static_cast<size_t>(
        std::clamp(static_cast<float>(particles_.size()) * graphics.effectIntensity * 0.7f, 0.0f, static_cast<float>(particles_.size()))
    );

    for (size_t i = 0; i < activeCount; ++i) {
        const Particle& p = particles_[i];
        float px = viewportPos.x + p.x * viewportSize.x;
        float py = viewportPos.y + p.y * viewportSize.y;

        float flicker = 0.70f + 0.30f * std::sin(elapsed_ * (p.speed * 2.1f) + p.phase);
        float a = std::clamp(p.alpha * flicker * std::min(graphics.effectIntensity, 1.35f), 0.0f, 1.0f);

        if (graphics.effectType == BackgroundEffectType::Embers) {
            ImU32 outerCol = ImGui::ColorConvertFloat4ToU32(ImVec4(
                colors.emberOuter.x, colors.emberOuter.y, colors.emberOuter.z, colors.emberOuter.w * a
            ));
            ImU32 coreCol = ImGui::ColorConvertFloat4ToU32(ImVec4(
                colors.emberCore.x, colors.emberCore.y, colors.emberCore.z, colors.emberCore.w * a
            ));
            drawList->AddCircleFilled(ImVec2(px, py), p.size * 2.4f, outerCol, 12);
            drawList->AddCircleFilled(ImVec2(px, py), p.size, coreCol, 10);
        } else if (graphics.effectType == BackgroundEffectType::Snow) {
            ImU32 snowCol = IM_COL32(230, 240, 252, static_cast<int>(a * 210.0f));
            drawList->AddCircleFilled(ImVec2(px, py), p.size, snowCol, 10);
        } else {
            ImU32 dustCol = IM_COL32(180, 205, 235, static_cast<int>(a * 160.0f));
            drawList->AddCircleFilled(ImVec2(px, py), p.size, dustCol, 10);
        }
    }
}

} // namespace aos
