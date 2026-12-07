#include "ui/screens/launcher_screen.hpp"
#include "core/game_identity.hpp"
#include "platform/file_dialog.hpp"
#include "ui/widgets.hpp"

#include <imgui.h>
#include <algorithm>
#include <filesystem>

namespace aos {

namespace fs = std::filesystem;

LauncherActions LauncherScreen::Render(
    AppConfig& config,
    Localization& loc,
    RecompHooks& hooks,
    const Theme& theme,
    bool modalOpen
) {
    LauncherActions actions;
    const auto& c = theme.Colors();

    ImGuiViewport* vp = ImGui::GetMainViewport();
    const ImVec2 vpPos  = vp->Pos;
    const ImVec2 vpSize = vp->Size;

    if (modalOpen) {
        langDropdownOpen_ = false;
    }

    ImGui::SetNextWindowPos(vpPos);
    ImGui::SetNextWindowSize(vpSize);
    ImGuiWindowFlags rootFlags =
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoScrollWithMouse |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBringToFrontOnFocus;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("##LauncherRoot", nullptr, rootFlags);

    ImDrawList* dl = ImGui::GetWindowDrawList();

    // Top-Left: Version badge
    widgets::DrawTextWithShadow(
        dl,
        theme.FontSmall(),
        theme.FontSmall()->FontSize,
        ImVec2(vpPos.x + 26.0f, vpPos.y + 22.0f),
        GameIdentity::VersionString,
        c.textPrimary,
        c.textShadow
    );

    // Top-Right: Settings (Gear) + Close ("X")
    constexpr float iconSize = 44.0f;
    constexpr float cornerPad = 24.0f;
    constexpr float iconGap = 12.0f;

    ImGui::SetCursorScreenPos(ImVec2(vpPos.x + vpSize.x - cornerPad - iconSize * 2.0f - iconGap, vpPos.y + cornerPad));
    if (widgets::TopCornerIconButton("##btn_settings", widgets::CornerIcon::Settings, iconSize, theme, loc.Tr("settings.title"))) {
        actions.requestOpenSettings = true;
    }

    ImGui::SetCursorScreenPos(ImVec2(vpPos.x + vpSize.x - cornerPad - iconSize, vpPos.y + cornerPad));
    if (widgets::TopCornerIconButton("##btn_close", widgets::CornerIcon::Close, iconSize, theme, loc.Tr("launcher.exit"))) {
        actions.requestExit = true;
    }

    // Center Prompt & Action Buttons
    const float centerX = vpPos.x + vpSize.x * 0.5f;
    const ExtractionStatus extractStatus = hooks.GetExtractionStatus();
    const bool hasExtracted = hooks.HasExtractedGameFiles(config.extractedDataPath);

    float promptY = vpPos.y + vpSize.y * 0.36f;
    std::string promptText = hasExtracted ? loc.Get("launcher.prompt_ready") : loc.Get("launcher.prompt_setup");

    widgets::DrawCenteredMultilineText(
        dl,
        theme.FontLarge(),
        theme.FontLarge()->FontSize,
        centerX,
        promptY,
        10.0f,
        promptText,
        c.textPrimary,
        c.textShadow
    );

    if (!config.selectedPackagePath.empty() && !hasExtracted) {
        fs::path selPath(std::u8string_view(
            reinterpret_cast<const char8_t*>(config.selectedPackagePath.data()),
            config.selectedPackagePath.size()
        ));
        auto u8name = selPath.filename().u8string();
        std::string filename(reinterpret_cast<const char*>(u8name.data()), u8name.size());
        std::string selectedLine = loc.Get("launcher.selected_file") + ": " + filename;
        widgets::DrawCenteredMultilineText(
            dl,
            theme.FontSmall(),
            theme.FontSmall()->FontSize,
            centerX,
            promptY + 115.0f,
            4.0f,
            selectedLine,
            c.goldBorder,
            c.textShadow
        );
    }

    if (!errorMessage_.empty()) {
        widgets::DrawCenteredMultilineText(
            dl,
            theme.FontSmall(),
            theme.FontSmall()->FontSize,
            centerX,
            promptY + 145.0f,
            4.0f,
            errorMessage_,
            ImVec4(0.95f, 0.40f, 0.38f, 1.0f),
            c.textShadow
        );
    }

    float btnW = std::clamp(vpSize.x * 0.24f, 240.0f, 340.0f);
    constexpr float btnH   = 56.0f;
    constexpr float btnGap = 24.0f;
    float btnY = vpPos.y + vpSize.y * 0.66f;

    if (extractStatus.running) {
        float barW = btnW * 2.0f + btnGap;
        ImGui::SetCursorScreenPos(ImVec2(centerX - barW * 0.5f, btnY + 12.0f));
        widgets::GoldProgressBar(extractStatus.progress, ImVec2(barW, 24.0f), theme);

        int pct = static_cast<int>(extractStatus.progress * 100.0f);
        std::string progText = loc.Get("launcher.extracting") + " " + std::to_string(pct) + "%";
        widgets::DrawCenteredMultilineText(
            dl,
            theme.FontSmall(),
            theme.FontSmall()->FontSize,
            centerX,
            btnY + 46.0f,
            4.0f,
            progText,
            c.textMuted,
            c.textShadow
        );
    } else if (hasExtracted) {
        ImGui::SetCursorScreenPos(ImVec2(centerX - btnW - btnGap * 0.5f, btnY));
        if (widgets::OrnateButton("##btn_play", loc.Tr("launcher.play"), ImVec2(btnW, btnH), theme, !modalOpen, true)) {
            actions.requestLaunchGame = true;
        }

        ImGui::SetCursorScreenPos(ImVec2(centerX + btnGap * 0.5f, btnY));
        if (widgets::OrnateButton("##btn_select_reextract", loc.Tr("launcher.select_file"), ImVec2(btnW, btnH), theme, !modalOpen, false)) {
            auto picked = OpenNativeFileDialog(
                loc.Get("launcher.select_file"),
                GameIdentity::FileFilterLabel,
                GameIdentity::FileFilterPattern
            );
            if (picked.has_value()) {
                config.selectedPackagePath = *picked;
                errorMessage_.clear();
                actions.configDirty = true;
                hooks.StartExtraction(config.selectedPackagePath, config.extractedDataPath, config.target);
            }
        }
    } else {
        ImGui::SetCursorScreenPos(ImVec2(centerX - btnW - btnGap * 0.5f, btnY));
        if (widgets::OrnateButton("##btn_select_file", loc.Tr("launcher.select_file"), ImVec2(btnW, btnH), theme, !modalOpen, false)) {
            auto picked = OpenNativeFileDialog(
                loc.Get("launcher.select_file"),
                GameIdentity::FileFilterLabel,
                GameIdentity::FileFilterPattern
            );
            if (picked.has_value()) {
                config.selectedPackagePath = *picked;
                errorMessage_.clear();
                actions.configDirty = true;
            }
        }

        bool canExtract = !modalOpen && !config.selectedPackagePath.empty();
        ImGui::SetCursorScreenPos(ImVec2(centerX + btnGap * 0.5f, btnY));
        if (widgets::OrnateButton("##btn_extract", loc.Tr("launcher.extract"), ImVec2(btnW, btnH), theme, canExtract, false)) {
            std::string err;
            if (hooks.ValidatePackage(config.selectedPackagePath, err)) {
                errorMessage_.clear();
                hooks.StartExtraction(config.selectedPackagePath, config.extractedDataPath, config.target);
            } else {
                errorMessage_ = err;
            }
        }
    }

    // Bottom-Left: Recompile Target switcher (Current OS Native <-> WebAssembly)
    if (!modalOpen) {
        constexpr float targetW = 250.0f;
        constexpr float targetH = 46.0f;
        constexpr float leftMargin = 28.0f;
        constexpr float bottomMargin = 24.0f;
        float labelH = theme.FontSmall()->FontSize + 6.0f;
        float startY = vpPos.y + vpSize.y - bottomMargin - targetH - labelH;

        widgets::DrawTextWithShadow(
            dl,
            theme.FontSmall(),
            theme.FontSmall()->FontSize,
            ImVec2(vpPos.x + leftMargin, startY),
            loc.Tr("launcher.target"),
            c.textMuted,
            c.textShadow
        );

        std::string targetLabel = (config.target == RecompTarget::Wasm)
            ? "WebAssembly (WASM)"
            : AppConfig::GetNativeHostLabel();

        ImGui::SetCursorScreenPos(ImVec2(vpPos.x + leftMargin, startY + labelH));
        if (widgets::OrnateButton("##btn_toggle_target", targetLabel.c_str(), ImVec2(targetW, targetH), theme, true, config.target == RecompTarget::Wasm)) {
            config.target = (config.target == RecompTarget::NativeHost) ? RecompTarget::Wasm : RecompTarget::NativeHost;
            actions.configDirty = true;
        }
    }

    // Bottom-Right: Upward-opening Language dropdown
    if (!modalOpen) {
        constexpr float langWidth = 225.0f;
        constexpr float rightMargin = 28.0f;
        constexpr float bottomMargin = 24.0f;
        float dropdownTotalH = theme.FontSmall()->FontSize + 6.0f + 46.0f;

        ImGui::SetCursorScreenPos(ImVec2(
            vpPos.x + vpSize.x - rightMargin - langWidth,
            vpPos.y + vpSize.y - bottomMargin - dropdownTotalH
        ));

        std::string selectedLang;
        if (widgets::UpwardLanguageDropdown(
                "##launcher_lang_dropdown",
                loc.Tr("launcher.language"),
                loc,
                theme,
                langWidth,
                langDropdownOpen_,
                selectedLang)) {
            if (loc.SetLanguage(selectedLang)) {
                config.language = selectedLang;
                actions.configDirty = true;
            }
        }
    }

    ImGui::End();
    ImGui::PopStyleVar();

    return actions;
}

} // namespace aos
