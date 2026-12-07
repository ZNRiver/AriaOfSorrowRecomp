#pragma once

#include "core/config.hpp"
#include "ui/texture.hpp"
#include "ui/theme.hpp"

#include <imgui.h>
#include <vector>

namespace aos {

struct Particle {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float size = 2.0f;
    float alpha = 1.0f;
    float phase = 0.0f;
    float speed = 1.0f;
};

class BackgroundEffects {
public:
    BackgroundEffects();

    void Update(float dt, BackgroundEffectType effectType);

    void Render(
        ImDrawList* drawList,
        const ImVec2& viewportPos,
        const ImVec2& viewportSize,
        const Texture2D& background,
        const GraphicsConfig& graphics,
        const ThemeColors& colors
    ) const;

private:
    void ResetParticle(Particle& p, BackgroundEffectType type, bool randomY);

    std::vector<Particle> particles_;
    BackgroundEffectType lastType_ = BackgroundEffectType::Embers;
    float elapsed_ = 0.0f;
};

} // namespace aos
