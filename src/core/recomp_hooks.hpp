#pragma once

#include "core/config.hpp"
#include "gba_bus.h"
#include "gba_cpu.h"
#include "ui/texture.hpp"

#include <imgui.h>
#include <atomic>
#include <memory>
#include <string>
#include <thread>

namespace aos {

class InputManager;

struct ExtractionStatus {
    bool running    = false;
    bool finished   = false;
    bool succeeded  = false;
    RecompTarget target = RecompTarget::NativeHost;
    float progress  = 0.0f;
    std::string message;
};

// =============================================================================
// ARIA OF SORROW RECOMP RUNTIME HOOKS
// =============================================================================
// Bridges the UI launcher/settings layer to the real GBA ARM/Thumb -> x86_64
// static recompiler (RomAnalyzer + ArmThumbToX64) and runtime (GbaBus, GbaCpu,
// GbaPpu, GbaApu, AotLoader).
// =============================================================================
class RecompHooks {
public:
    RecompHooks();
    ~RecompHooks();

    bool HasExtractedGameFiles(const std::string& extractedDir) const;
    bool ValidatePackage(const std::string& packagePath, std::string& outError) const;
    void StartExtraction(const std::string& packagePath, const std::string& extractedDir, RecompTarget target = RecompTarget::NativeHost);

    ExtractionStatus GetExtractionStatus() const;
    bool ConsumeExtractionSuccess(RecompTarget* outTarget = nullptr);

    bool LaunchGame(const AppConfig& config);
    void TickGame(const AppConfig& config, const InputManager& input, bool paused);
    void RenderGame(ImDrawList* drawList, const ImVec2& viewportPos, const ImVec2& viewportSize, const GraphicsConfig& graphics);
    void ShutdownGame();

    void ResetGame();
    bool ImportSaveFile(const std::string& externalSavePath);
    bool IsGameRunning() const { return gameRunning_; }

private:
    void StopWorker();
    uint16_t PollGbaKeypad(const InputManager& input, const InputConfig& cfg) const;

    std::thread worker_;
    std::atomic<bool> cancelRequested_{ false };
    std::atomic<bool> running_{ false };
    std::atomic<bool> finished_{ false };
    std::atomic<bool> succeeded_{ false };
    std::atomic<int> lastTarget_{ static_cast<int>(RecompTarget::NativeHost) };
    std::atomic<float> progress_{ 0.0f };
    std::string statusMessage_;

    // Real GBA Recomp Runtime
    gba::GbaBus bus_;
    gba::GbaCpu cpu_;
    Texture2D framebufferTex_;
    std::string sramPath_;
    int sramSaveCooldown_ = 0;
    bool lastLinearFilter_ = false;
    bool gameRunning_ = false;
};

} // namespace aos
