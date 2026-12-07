#include "ui/screens/settings_modal.hpp"
#include "ui/widgets.hpp"

#include <imgui.h>
#include <algorithm>
#include <array>
#include <string>

namespace aos {

SettingsResult SettingsModal::Render(
    AppConfig& config,
    Localization& loc,
    InputManager& input,
    const RecompHooks& hooks,
    const Theme& theme
) {
    SettingsResult res;
    const auto& c = theme.Colors();

    ImGuiViewport* vp = ImGui::GetMainViewport();
    const ImVec2 vpPos  = vp->Pos;
    const ImVec2 vpSize = vp->Size;

    // Fullscreen dark backdrop drawn directly on background draw list so it never steals touch focus
    ImGui::GetBackgroundDrawList()->AddRectFilled(
        vpPos,
        ImVec2(vpPos.x + vpSize.x, vpPos.y + vpSize.y),
        ImGui::ColorConvertFloat4ToU32(c.modalOverlay)
    );

    // Centered Aria of Sorrow Eclipse-Blue Settings Panel (strictly bounded to viewport for mobile/tablet)
    float maxW = std::max(320.0f, vpSize.x - 24.0f);
    float maxH = std::max(240.0f, vpSize.y - 24.0f);
    float modalW = std::clamp(vpSize.x * 0.84f, std::min(640.0f, maxW), std::min(940.0f, maxW));
    float modalH = std::clamp(vpSize.y * 0.88f, std::min(500.0f, maxH), std::min(700.0f, maxH));
    ImVec2 modalPos(vpPos.x + (vpSize.x - modalW) * 0.5f, vpPos.y + (vpSize.y - modalH) * 0.5f);

    ImGui::SetNextWindowPos(modalPos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(modalW, modalH), ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, c.panelBg);
    ImGui::PushStyleColor(ImGuiCol_Border, c.goldBorder);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 9.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.8f);
    const float padX = (modalW < 620.0f) ? 16.0f : 28.0f;
    const float padY = (modalH < 440.0f) ? 14.0f : 22.0f;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(padX, padY));

    ImGuiWindowFlags modalFlags =
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoSavedSettings;

    if (ImGui::Begin("##SettingsModal", nullptr, modalFlags)) {
        ImGui::PushFont(theme.FontLarge());
        ImGui::TextColored(c.goldBorder, "%s", loc.Tr("settings.title"));
        ImGui::PopFont();

        ImGui::SameLine(modalW - padX - 38.0f);
        if (widgets::TopCornerIconButton("##settings_close", widgets::CornerIcon::Close, 38.0f, theme)) {
            input.CancelRebind();
            res.closed = true;
        }

        ImGui::Spacing();

        float availW = modalW - padX * 2.0f;
        constexpr float tabGap = 8.0f;
        float tabW = (availW - tabGap * 3.0f) * 0.25f;
        float tabH = (modalH < 440.0f) ? 36.0f : 42.0f;

        if (widgets::GoldTabButton("##tab_controls", loc.Tr("settings.tab.controls"), ImVec2(tabW, tabH), activeTab_ == Tab::Controls, theme)) {
            activeTab_ = Tab::Controls;
        }
        ImGui::SameLine(0.0f, tabGap);
        if (widgets::GoldTabButton("##tab_graphics", loc.Tr("settings.tab.graphics"), ImVec2(tabW, tabH), activeTab_ == Tab::Graphics, theme)) {
            input.CancelRebind();
            activeTab_ = Tab::Graphics;
        }
        ImGui::SameLine(0.0f, tabGap);
        if (widgets::GoldTabButton("##tab_audio", loc.Tr("settings.tab.audio"), ImVec2(tabW, tabH), activeTab_ == Tab::Audio, theme)) {
            input.CancelRebind();
            activeTab_ = Tab::Audio;
        }
        ImGui::SameLine(0.0f, tabGap);
        if (widgets::GoldTabButton("##tab_general", loc.Tr("settings.tab.general"), ImVec2(tabW, tabH), activeTab_ == Tab::General, theme)) {
            input.CancelRebind();
            activeTab_ = Tab::General;
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        float footerReserve = 64.0f;
        ImGui::BeginChild("##SettingsBody", ImVec2(0.0f, -footerReserve), false);
        switch (activeTab_) {
            case Tab::Controls: RenderControlsTab(config, loc, input, theme, res); break;
            case Tab::Graphics: RenderGraphicsTab(config, loc, theme, res);        break;
            case Tab::Audio:    RenderAudioTab(config, loc, theme, res);           break;
            case Tab::General:  RenderGeneralTab(config, loc, hooks, theme, res);  break;
        }
        ImGui::EndChild();

        ImGui::Separator();
        ImGui::Spacing();

        if (input.IsRebinding()) {
            ImGui::TextColored(c.goldBorder, "%s", loc.Tr("settings.controls.press_prompt"));
            ImGui::SameLine(modalW - padX - 180.0f);
            if (widgets::OrnateButton("##btn_cancel_rebind", loc.Tr("common.cancel"), ImVec2(180.0f, 40.0f), theme)) {
                input.CancelRebind();
            }
        } else {
            ImGui::SetCursorPosX(modalW - padX - 180.0f);
            if (widgets::OrnateButton("##btn_done_settings", loc.Tr("common.close"), ImVec2(180.0f, 40.0f), theme, true, true)) {
                res.closed = true;
            }
        }
    }
    ImGui::End();

    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);

    return res;
}

void SettingsModal::RenderControlsTab(
    AppConfig& config,
    const Localization& loc,
    InputManager& input,
    const Theme& theme,
    SettingsResult& res
) {
    const auto& c = theme.Colors();

    ImGui::TextColored(c.textMuted, "%s:", loc.Tr("settings.controls.device"));
    ImGui::SameLine();
    if (input.HasController()) {
        ImGui::TextColored(c.goldBorder, "%s", input.GetControllerName().c_str());
    } else {
        ImGui::TextColored(c.textDisabled, "%s", loc.Tr("settings.controls.no_controller"));
    }

    ImGui::Spacing();

#ifdef __ANDROID__
    const bool showTouchPrimary = !input.HasController();
#else
    const bool showTouchPrimary = false;
#endif

    if (showTouchPrimary) {
        ImGui::TextColored(c.goldBorder, "%s", loc.Tr("settings.controls.touch_mode_title"));
        ImGui::TextWrapped("%s", loc.Tr("settings.controls.touch_mode_hint"));
        ImGui::Spacing();
    }

    if (showTouchPrimary || config.input.touchControlsPreview) {
        ImGui::PushItemWidth(260.0f);
        float opPct = config.input.touchOpacity * 100.0f;
        if (ImGui::SliderFloat(loc.Tr("settings.controls.touch_opacity"), &opPct, 15.0f, 100.0f, "%.0f%%")) {
            config.input.touchOpacity = opPct / 100.0f;
            res.configDirty = true;
        }
        if (ImGui::SliderFloat(loc.Tr("settings.controls.touch_scale"), &config.input.touchScale, 0.65f, 1.50f, "%.2fx")) {
            res.configDirty = true;
        }
        if (ImGui::SliderFloat(loc.Tr("settings.controls.touch_dpad_scale"), &config.input.touchDpadScale, 0.70f, 1.50f, "%.2fx")) {
            res.configDirty = true;
        }
        if (ImGui::SliderFloat(loc.Tr("settings.controls.touch_buttons_scale"), &config.input.touchButtonsScale, 0.70f, 1.50f, "%.2fx")) {
            res.configDirty = true;
        }
        float marginPct = config.input.touchHorizontalMargin * 100.0f;
        if (ImGui::SliderFloat(loc.Tr("settings.controls.touch_margin"), &marginPct, 0.0f, 12.0f, "%.0f%%")) {
            config.input.touchHorizontalMargin = marginPct / 100.0f;
            res.configDirty = true;
        }
        float vertPct = config.input.touchVerticalOffset * 100.0f;
        if (ImGui::SliderFloat(loc.Tr("settings.controls.touch_vertical"), &vertPct, 0.0f, 25.0f, "%.0f%%")) {
            config.input.touchVerticalOffset = vertPct / 100.0f;
            res.configDirty = true;
        }
        ImGui::PopItemWidth();
    }

#ifdef __ANDROID__
    if (ImGui::Checkbox(loc.Tr("settings.controls.touch_enable"), &config.input.touchControlsEnabled)) {
        res.configDirty = true;
    }
    if (input.HasController()) {
        ImGui::SameLine(300.0f);
        if (ImGui::Checkbox(loc.Tr("settings.controls.touch_with_pad"), &config.input.showTouchWithController)) {
            res.configDirty = true;
        }
    }
    if (!input.HasController()) {
        ImGui::Spacing();
        if (widgets::OrnateButton("##btn_reset_controls", loc.Tr("settings.controls.reset"), ImVec2(240.0f, 38.0f), theme)) {
            config.input = AppConfig::CreateDefault().input;
            res.configDirty = true;
        }
        return;
    }
#else
    if (ImGui::Checkbox(loc.Tr("settings.controls.touch_preview"), &config.input.touchControlsPreview)) {
        res.configDirty = true;
    }
#endif

    ImGui::Spacing();

    ImGui::PushItemWidth(260.0f);
    if (ImGui::SliderFloat(loc.Tr("settings.controls.left_deadzone"), &config.input.leftStickDeadzone, 0.0f, 0.50f, "%.2f")) {
        res.configDirty = true;
    }
    ImGui::PopItemWidth();

    if (ImGui::Checkbox(loc.Tr("settings.controls.stick_dpad"), &config.input.leftStickAsDpad)) {
        res.configDirty = true;
    }
    ImGui::SameLine(340.0f);
    if (ImGui::Checkbox(loc.Tr("settings.controls.rumble"), &config.input.rumbleEnabled)) {
        res.configDirty = true;
    }

    if (input.HasController() && config.input.rumbleEnabled) {
        ImGui::SameLine(560.0f);
        if (widgets::OrnateButton("##btn_test_rumble", loc.Tr("settings.controls.test_rumble"), ImVec2(180.0f, 34.0f), theme)) {
            input.TestRumble(config.input);
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::BeginTable("##BindingsTable", 3, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn(loc.Tr("settings.controls.action"), ImGuiTableColumnFlags_WidthStretch, 1.2f);
        ImGui::TableSetupColumn(loc.Tr("settings.controls.keyboard"), ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn(loc.Tr("settings.controls.gamepad"), ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableHeadersRow();

        for (const auto& def : InputManager::GetActionDefinitions()) {
            ActionBinding& binding = config.input.bindings[def.id];
            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(loc.Tr(def.labelKey));

            ImGui::TableSetColumnIndex(1);
            bool waitingKey = input.IsRebinding() && !input.IsRebindingGamepad() && input.RebindingAction() == def.id;
            std::string keyLabel = waitingKey ? loc.Get("settings.controls.listening") : InputManager::GetKeyName(binding.keyboardScancode);
            std::string keyBtnId = "##key_" + def.id;
            if (widgets::OrnateButton(keyBtnId.c_str(), keyLabel.c_str(), ImVec2(-1.0f, 34.0f), theme, true, waitingKey)) {
                input.BeginRebind(def.id, false);
                res.configDirty = true;
            }

            ImGui::TableSetColumnIndex(2);
            bool waitingPad = input.IsRebinding() && input.IsRebindingGamepad() && input.RebindingAction() == def.id;
            std::string padLabel = waitingPad ? loc.Get("settings.controls.listening") : InputManager::GetGamepadButtonName(binding.gamepadButton);
            std::string padBtnId = "##pad_" + def.id;
            if (widgets::OrnateButton(padBtnId.c_str(), padLabel.c_str(), ImVec2(-1.0f, 34.0f), theme, true, waitingPad)) {
                input.BeginRebind(def.id, true);
                res.configDirty = true;
            }
        }

        ImGui::EndTable();
    }

    ImGui::Spacing();
    if (widgets::OrnateButton("##btn_reset_controls", loc.Tr("settings.controls.reset"), ImVec2(240.0f, 38.0f), theme)) {
        input.CancelRebind();
        config.input = AppConfig::CreateDefault().input;
        res.configDirty = true;
    }
}

void SettingsModal::RenderGraphicsTab(
    AppConfig& config,
    const Localization& loc,
    const Theme& /*theme*/,
    SettingsResult& res
) {
    ImGui::PushItemWidth(300.0f);

    // Graphics Backend (platform-aware: DX11/DX12 only appear on Windows)
    struct BackendOption { GraphicsBackend value; const char* label; };
    static constexpr BackendOption kBackends[] = {
        { GraphicsBackend::OpenGL, "OpenGL" },
        { GraphicsBackend::Vulkan, "Vulkan" },
#ifdef _WIN32
        { GraphicsBackend::DX11,   "DirectX 11" },
        { GraphicsBackend::DX12,   "DirectX 12" },
#endif
    };
    const char* currentBackendLabel = kBackends[0].label;
    for (const auto& opt : kBackends) {
        if (opt.value == config.graphics.backend) {
            currentBackendLabel = opt.label;
            break;
        }
    }
    if (ImGui::BeginCombo(loc.Tr("settings.graphics.backend"), currentBackendLabel)) {
        for (const auto& opt : kBackends) {
            bool selected = (opt.value == config.graphics.backend);
            if (ImGui::Selectable(opt.label, selected)) {
                config.graphics.backend = opt.value;
                res.configDirty = true;
                res.graphicsChanged = true;
            }
        }
        ImGui::EndCombo();
    }

    const char* windowModes[] = {
        loc.Tr("settings.graphics.mode_windowed"),
        loc.Tr("settings.graphics.mode_borderless"),
        loc.Tr("settings.graphics.mode_fullscreen")
    };
    int modeIdx = static_cast<int>(config.graphics.windowMode);
    if (ImGui::Combo(loc.Tr("settings.graphics.window_mode"), &modeIdx, windowModes, 3)) {
        config.graphics.windowMode = static_cast<WindowMode>(modeIdx);
        res.configDirty = true;
        res.graphicsChanged = true;
    }

    struct ResPreset { int w; int h; const char* label; };
    static constexpr std::array<ResPreset, 4> kPresets = {{
        { 1280, 720,  "1280 x 720 (HD)" },
        { 1600, 900,  "1600 x 900" },
        { 1920, 1080, "1920 x 1080 (Full HD)" },
        { 2560, 1440, "2560 x 1440 (QHD)" }
    }};
    int currentResIdx = 0;
    for (int i = 0; i < static_cast<int>(kPresets.size()); ++i) {
        if (kPresets[i].w == config.graphics.width && kPresets[i].h == config.graphics.height) {
            currentResIdx = i;
            break;
        }
    }
    if (ImGui::BeginCombo(loc.Tr("settings.graphics.resolution"), kPresets[currentResIdx].label)) {
        for (int i = 0; i < static_cast<int>(kPresets.size()); ++i) {
            bool selected = (i == currentResIdx);
            if (ImGui::Selectable(kPresets[i].label, selected)) {
                config.graphics.width  = kPresets[i].w;
                config.graphics.height = kPresets[i].h;
                res.configDirty = true;
                res.graphicsChanged = true;
            }
        }
        ImGui::EndCombo();
    }

    const char* aspectModes[] = {
        loc.Tr("settings.graphics.aspect_fit"),
        loc.Tr("settings.graphics.aspect_integer"),
        loc.Tr("settings.graphics.aspect_stretch")
    };
    int aspectIdx = static_cast<int>(config.graphics.aspectMode);
    if (ImGui::Combo(loc.Tr("settings.graphics.aspect_ratio"), &aspectIdx, aspectModes, 3)) {
        config.graphics.aspectMode = static_cast<AspectMode>(aspectIdx);
        res.configDirty = true;
    }

    if (ImGui::Checkbox(loc.Tr("settings.graphics.linear_filter"), &config.graphics.linearFilter)) {
        res.configDirty = true;
    }

    if (ImGui::Checkbox(loc.Tr("settings.graphics.vsync"), &config.graphics.vsync)) {
        res.configDirty = true;
        res.graphicsChanged = true;
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    const char* effectNames[] = {
        loc.Tr("settings.graphics.effect_embers"),
        loc.Tr("settings.graphics.effect_dust"),
        loc.Tr("settings.graphics.effect_snow"),
        loc.Tr("settings.graphics.effect_none")
    };
    int effIdx = static_cast<int>(config.graphics.effectType);
    if (ImGui::Combo(loc.Tr("settings.graphics.bg_effect"), &effIdx, effectNames, 4)) {
        config.graphics.effectType = static_cast<BackgroundEffectType>(effIdx);
        res.configDirty = true;
    }

    if (ImGui::SliderFloat(loc.Tr("settings.graphics.effect_intensity"), &config.graphics.effectIntensity, 0.0f, 2.0f, "%.2f")) {
        res.configDirty = true;
    }

    if (ImGui::SliderFloat(loc.Tr("settings.graphics.vignette"), &config.graphics.vignetteIntensity, 0.0f, 1.0f, "%.2f")) {
        res.configDirty = true;
    }

    if (ImGui::Checkbox(loc.Tr("settings.graphics.parallax"), &config.graphics.subtleParallax)) {
        res.configDirty = true;
    }

    ImGui::PopItemWidth();
}

void SettingsModal::RenderAudioTab(
    AppConfig& config,
    const Localization& loc,
    const Theme& /*theme*/,
    SettingsResult& res
) {
    ImGui::PushItemWidth(320.0f);

    if (ImGui::Checkbox(loc.Tr("settings.audio.mute"), &config.audio.muted)) {
        res.configDirty = true;
    }
    ImGui::Spacing();

    float masterPct = config.audio.masterVolume * 100.0f;
    if (ImGui::SliderFloat(loc.Tr("settings.audio.master"), &masterPct, 0.0f, 100.0f, "%.0f%%")) {
        config.audio.masterVolume = masterPct / 100.0f;
        res.configDirty = true;
    }

    ImGui::PopItemWidth();
}

void SettingsModal::RenderGeneralTab(
    AppConfig& config,
    Localization& loc,
    const RecompHooks& hooks,
    const Theme& theme,
    SettingsResult& res
) {
    const auto& c = theme.Colors();

    ImGui::PushItemWidth(300.0f);
    std::string currentDisplay = loc.CurrentDisplayName();
    if (ImGui::BeginCombo(loc.Tr("launcher.language"), currentDisplay.c_str())) {
        for (const auto& lang : loc.Languages()) {
            bool selected = (lang.code == loc.CurrentCode());
            if (ImGui::Selectable(lang.displayName.c_str(), selected)) {
                if (loc.SetLanguage(lang.code)) {
                    config.language = lang.code;
                    res.configDirty = true;
                }
            }
        }
        ImGui::EndCombo();
    }

    if (ImGui::Checkbox(loc.Tr("settings.general.pause_menu"), &config.system.pauseOnMenu)) {
        res.configDirty = true;
    }
    if (ImGui::Checkbox(loc.Tr("settings.general.enable_recomp"), &config.system.enableRecomp)) {
        res.configDirty = true;
    }
    ImGui::PopItemWidth();

#ifndef __EMSCRIPTEN__
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    std::string targetLabel = (config.target == RecompTarget::Wasm)
        ? "WebAssembly (WASM)"
        : AppConfig::GetNativeHostLabel();
    ImGui::TextColored(c.textMuted, "%s:", loc.Tr("launcher.target"));
    ImGui::SameLine();
    if (widgets::OrnateButton("##btn_settings_target", targetLabel.c_str(), ImVec2(240.0f, 36.0f), theme, true, config.target == RecompTarget::Wasm)) {
        config.target = (config.target == RecompTarget::NativeHost) ? RecompTarget::Wasm : RecompTarget::NativeHost;
        res.configDirty = true;
    }
    if (config.target == RecompTarget::Wasm) {
        ImGui::TextColored(c.goldBorder, "%s", loc.Tr("settings.general.wasm_note"));
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.10f, 0.17f, 0.28f, 0.72f));
        ImGui::BeginChild("##WasmSaveNotice", ImVec2(0.0f, 76.0f), true);
        ImGui::TextColored(c.goldBorder, "%s", loc.Tr("settings.general.wasm_save_title"));
        ImGui::TextWrapped("%s", loc.Tr("settings.general.wasm_save_notice"));
        ImGui::EndChild();
        ImGui::PopStyleColor();
    }
#else
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.10f, 0.17f, 0.28f, 0.72f));
    ImGui::BeginChild("##WasmSaveNotice", ImVec2(0.0f, 82.0f), true);
    ImGui::TextColored(c.goldBorder, "%s", loc.Tr("settings.general.wasm_save_title"));
    ImGui::TextWrapped("%s", loc.Tr("settings.general.wasm_save_notice"));
    ImGui::EndChild();
    ImGui::PopStyleColor();
#endif

    if (hooks.IsGameRunning()) {
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (widgets::OrnateButton("##btn_resetgame", loc.Tr("game.reset"), ImVec2(200.0f, 38.0f), theme)) {
            res.requestResetGame = true;
        }
#ifndef __EMSCRIPTEN__
        ImGui::SameLine();
        if (widgets::OrnateButton("##btn_return_launcher", loc.Tr("game.return_launcher"), ImVec2(240.0f, 38.0f), theme)) {
            res.requestReturnToLauncher = true;
            res.closed = true;
        }
#endif
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::TextColored(c.textMuted, "%s:", loc.Tr("settings.general.extracted_path"));
    ImGui::TextWrapped("%s", config.extractedDataPath.c_str());

    ImGui::Spacing();
    if (widgets::OrnateButton("##btn_import_save", loc.Tr("settings.general.import_save"), ImVec2(240.0f, 38.0f), theme)) {
        res.requestImportSave = true;
    }

    ImGui::Spacing();
    if (widgets::OrnateButton("##btn_reset_all", loc.Tr("settings.general.reset_all"), ImVec2(260.0f, 40.0f), theme)) {
        std::string keepPkg = config.selectedPackagePath;
        config = AppConfig::CreateDefault();
        config.selectedPackagePath = keepPkg;
        config.language = loc.DetectSystemLanguage();
        loc.SetLanguage(config.language);
        res.configDirty = true;
        res.graphicsChanged = true;
    }
}

} // namespace aos
