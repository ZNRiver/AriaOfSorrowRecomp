#pragma once

#include <imgui.h>
#include <string>

namespace aos {

// =============================================================================
// ARIA OF SORROW THEME PALETTE (Solar Eclipse / Lunar Silver & Ice-Blue)
// =============================================================================
struct ThemeColors {
    ImVec4 goldBorder;          // Lunar Ice-Blue / Spectral Silver border (#7EB5E8)
    ImVec4 goldBorderDim;       // Cool slate-silver inactive border
    ImVec4 goldHighlight;       // Deep Eclipse Sapphire highlight (#2B527A)
    ImVec4 goldHighlightHover;  // Luminous Soul Blue hover (#3B6B9E)
    ImVec4 panelBg;             // Deep Midnight Eclipse Navy (#090E1B)
    ImVec4 modalOverlay;        // Dimming backdrop behind settings modal
    ImVec4 buttonBg;            // Translucent obsidian-indigo button idle
    ImVec4 buttonBgHover;       // Cool midnight-blue button hover
    ImVec4 buttonBgActive;      // Active eclipse-blue press
    ImVec4 buttonBgDisabled;    // Dimmed button
    ImVec4 textPrimary;         // Crisp moonlight ivory-blue text
    ImVec4 textMuted;           // Cool silver-blue muted text
    ImVec4 textDisabled;        // Disabled button text
    ImVec4 textShadow;          // Drop shadow behind text over artwork
    ImVec4 emberCore;           // Spectral soul wisp core (ice-blue/white)
    ImVec4 emberOuter;          // Spectral soul wisp outer halo (sapphire)

    static ThemeColors AriaOfSorrow();
};

class Theme {
public:
    void Initialize(const std::string& fontsDir);
    void ApplyImGuiStyle() const;

    const ThemeColors& Colors() const { return colors_; }
    ThemeColors& Colors() { return colors_; }

    ImFont* FontRegular() const { return fontRegular_; }
    ImFont* FontLarge() const { return fontLarge_; }
    ImFont* FontSmall() const { return fontSmall_; }

private:
    ImFont* LoadSerifFontWithCjkFallback(const std::string& fontsDir, float sizePx);

    ThemeColors colors_ = ThemeColors::AriaOfSorrow();
    ImFont* fontRegular_ = nullptr;
    ImFont* fontLarge_   = nullptr;
    ImFont* fontSmall_   = nullptr;
};

} // namespace aos
