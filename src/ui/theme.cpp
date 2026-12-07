#include "ui/theme.hpp"

#include <filesystem>
#include <vector>

namespace aos {

namespace fs = std::filesystem;

ThemeColors ThemeColors::AriaOfSorrow() {
    ThemeColors c;
    // Castlevania: Aria of Sorrow — Solar Eclipse, Soma Cruz & Lunar Silver-Blue palette
    c.goldBorder         = ImVec4(0.494f, 0.710f, 0.910f, 1.00f); // #7EB5E8 Lunar Ice-Blue
    c.goldBorderDim      = ImVec4(0.450f, 0.560f, 0.690f, 0.45f);
    c.goldHighlight      = ImVec4(0.169f, 0.322f, 0.478f, 0.92f); // #2B527A Deep Eclipse Sapphire
    c.goldHighlightHover = ImVec4(0.231f, 0.420f, 0.620f, 0.95f); // #3B6B9E Soul Blue Hover
    c.panelBg            = ImVec4(0.035f, 0.055f, 0.106f, 0.95f); // #090E1B Midnight Eclipse Navy
    c.modalOverlay       = ImVec4(0.015f, 0.022f, 0.045f, 0.74f);
    c.buttonBg           = ImVec4(0.030f, 0.045f, 0.085f, 0.76f);
    c.buttonBgHover      = ImVec4(0.095f, 0.175f, 0.300f, 0.86f);
    c.buttonBgActive     = ImVec4(0.145f, 0.265f, 0.430f, 0.92f);
    c.buttonBgDisabled   = ImVec4(0.030f, 0.040f, 0.070f, 0.44f);
    c.textPrimary        = ImVec4(0.935f, 0.960f, 0.995f, 1.00f); // Crisp Moonlight White
    c.textMuted          = ImVec4(0.640f, 0.730f, 0.835f, 0.88f);
    c.textDisabled       = ImVec4(0.500f, 0.560f, 0.640f, 0.42f);
    c.textShadow         = ImVec4(0.000f, 0.000f, 0.010f, 0.88f);
    c.emberCore          = ImVec4(0.720f, 0.900f, 1.000f, 0.94f); // Spectral Soul Wisp Core
    c.emberOuter         = ImVec4(0.260f, 0.550f, 0.920f, 0.38f); // Spectral Cyan-Blue Halo
    return c;
}

void Theme::Initialize(const std::string& fontsDir) {
    colors_ = ThemeColors::AriaOfSorrow();

    fontRegular_ = LoadSerifFontWithCjkFallback(fontsDir, 22.0f);
    fontLarge_   = LoadSerifFontWithCjkFallback(fontsDir, 26.0f);
    fontSmall_   = LoadSerifFontWithCjkFallback(fontsDir, 17.0f);

    ApplyImGuiStyle();
}

ImFont* Theme::LoadSerifFontWithCjkFallback(const std::string& fontsDir, float sizePx) {
    ImGuiIO& io = ImGui::GetIO();

    std::vector<std::string> serifCandidates = {
        fontsDir + "/serif.ttf",
        fontsDir + "/Cinzel-Regular.ttf",
        fontsDir + "/CrimsonText-Regular.ttf",
        fontsDir + "/CormorantGaramond-Regular.ttf",
        fontsDir + "/EBGaramond-Regular.ttf",
#ifdef _WIN32
        "C:/Windows/Fonts/georgia.ttf",
        "C:/Windows/Fonts/times.ttf",
        "C:/Windows/Fonts/palabi.ttf",
#elif defined(__ANDROID__)
        "/system/fonts/NotoSerif-Regular.ttf",
        "/system/fonts/DroidSerif-Regular.ttf",
        "/system/fonts/Roboto-Regular.ttf",
#elif defined(__APPLE__)
        "/System/Library/Fonts/Supplemental/Georgia.ttf",
        "/System/Library/Fonts/Supplemental/Times New Roman.ttf",
#else
        "/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSerif-Regular.ttf",
#endif
    };

    ImFont* loaded = nullptr;
    for (const auto& path : serifCandidates) {
        if (fs::exists(path)) {
            ImFontConfig cfg;
            cfg.OversampleH = 3;
            cfg.OversampleV = 2;
            cfg.PixelSnapH  = true;
            loaded = io.Fonts->AddFontFromFileTTF(path.c_str(), sizePx, &cfg, io.Fonts->GetGlyphRangesDefault());
            if (loaded) break;
        }
    }

    if (!loaded) {
        ImFontConfig cfg;
        cfg.SizePixels = sizePx;
        loaded = io.Fonts->AddFontDefault(&cfg);
    }

    std::vector<std::string> cjkCandidates = {
        fontsDir + "/cjk.ttf",
        fontsDir + "/NotoSerifJP-Regular.otf",
#ifdef _WIN32
        "C:/Windows/Fonts/YuGothR.ttc",
        "C:/Windows/Fonts/meiryo.ttc",
        "C:/Windows/Fonts/msgothic.ttc",
#elif defined(__ANDROID__)
        "/system/fonts/NotoSerif-Regular.ttf",
        "/system/fonts/DroidSerif-Regular.ttf",
        "/system/fonts/Roboto-Regular.ttf",
#elif defined(__APPLE__)
        "/System/Library/Fonts/Hiragino Sans GB.ttc",
#else
        "/usr/share/fonts/opentype/noto/NotoSerifCJK-Regular.ttc",
        "/usr/share/fonts/truetype/noto/NotoSansCJK-Regular.ttc",
#endif
    };

    for (const auto& cjkPath : cjkCandidates) {
        if (fs::exists(cjkPath)) {
            ImFontConfig mergeCfg;
            mergeCfg.MergeMode = true;
            mergeCfg.OversampleH = 2;
            mergeCfg.OversampleV = 2;
            io.Fonts->AddFontFromFileTTF(cjkPath.c_str(), sizePx * 0.92f, &mergeCfg, io.Fonts->GetGlyphRangesJapanese());
            break;
        }
    }

    return loaded;
}

void Theme::ApplyImGuiStyle() const {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding    = 8.0f;
    style.ChildRounding     = 6.0f;
    style.FrameRounding     = 6.0f;
    style.PopupRounding     = 8.0f;
    style.ScrollbarRounding = 6.0f;
    style.GrabRounding      = 4.0f;
    style.WindowBorderSize  = 1.5f;
    style.FrameBorderSize   = 1.0f;
    style.PopupBorderSize   = 1.5f;
    style.WindowPadding     = ImVec2(24.0f, 20.0f);
    style.FramePadding      = ImVec2(14.0f, 10.0f);
    style.ItemSpacing       = ImVec2(14.0f, 12.0f);
#ifdef __ANDROID__
    style.ScrollbarSize     = 22.0f;
    style.GrabMinSize       = 22.0f;
    style.TouchExtraPadding = ImVec2(6.0f, 6.0f);
#endif

    auto& col = style.Colors;
    col[ImGuiCol_Text]                 = colors_.textPrimary;
    col[ImGuiCol_TextDisabled]         = colors_.textDisabled;
    col[ImGuiCol_WindowBg]             = colors_.panelBg;
    col[ImGuiCol_ChildBg]              = ImVec4(0.0f, 0.0f, 0.0f, 0.25f);
    col[ImGuiCol_PopupBg]              = colors_.panelBg;
    col[ImGuiCol_Border]               = colors_.goldBorder;
    col[ImGuiCol_BorderShadow]         = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    col[ImGuiCol_FrameBg]              = colors_.buttonBg;
    col[ImGuiCol_FrameBgHovered]       = colors_.buttonBgHover;
    col[ImGuiCol_FrameBgActive]        = colors_.buttonBgActive;
    col[ImGuiCol_Button]               = colors_.buttonBg;
    col[ImGuiCol_ButtonHovered]        = colors_.buttonBgHover;
    col[ImGuiCol_ButtonActive]         = colors_.buttonBgActive;
    col[ImGuiCol_Header]               = colors_.goldHighlight;
    col[ImGuiCol_HeaderHovered]        = colors_.goldHighlightHover;
    col[ImGuiCol_HeaderActive]         = colors_.goldHighlight;
    col[ImGuiCol_SliderGrab]           = colors_.goldBorder;
    col[ImGuiCol_SliderGrabActive]     = ImVec4(0.75f, 0.90f, 1.00f, 1.0f);
    col[ImGuiCol_CheckMark]            = colors_.goldBorder;
    col[ImGuiCol_ScrollbarBg]          = ImVec4(0.03f, 0.04f, 0.08f, 0.60f);
    col[ImGuiCol_ScrollbarGrab]        = ImVec4(0.24f, 0.42f, 0.62f, 0.72f);
    col[ImGuiCol_ScrollbarGrabHovered] = colors_.goldBorder;
    col[ImGuiCol_ScrollbarGrabActive]  = ImVec4(0.72f, 0.88f, 1.00f, 1.0f);
    col[ImGuiCol_Separator]            = ImVec4(0.494f, 0.710f, 0.910f, 0.35f);
}

} // namespace aos
