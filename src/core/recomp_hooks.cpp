#include "core/recomp_hooks.hpp"
#include "core/game_identity.hpp"
#include "input/input_manager.hpp"
#include "platform/file_dialog.hpp"

#include "aot_loader.h"
#include "arm_thumb_codegen.h"
#include "arm_thumb_to_x64.h"
#include "recomp_abi.h"
#include "rom_analyzer.h"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>

namespace aos {

namespace fs = std::filesystem;

namespace {

fs::path PathFromUtf8(const std::string& utf8) {
    return fs::path(std::u8string_view(reinterpret_cast<const char8_t*>(utf8.data()), utf8.size()));
}

std::string PathToUtf8(const fs::path& p) {
    auto u8 = p.u8string();
    return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
}

void CopyFixedStr(char* dst, size_t dstSize, const std::string& src) {
    std::memset(dst, 0, dstSize);
    if (dstSize == 0) return;
    size_t n = std::min(src.size(), dstSize - 1);
    std::memcpy(dst, src.data(), n);
}

} // namespace

RecompHooks::RecompHooks() : cpu_(bus_) {}

RecompHooks::~RecompHooks() {
    StopWorker();
    ShutdownGame();
}

void RecompHooks::StopWorker() {
    cancelRequested_.store(true);
    if (worker_.joinable()) {
        worker_.join();
    }
    cancelRequested_.store(false);
}

bool RecompHooks::HasExtractedGameFiles(const std::string& extractedDir) const {
    if (extractedDir.empty()) return false;
    std::error_code ec;
    return fs::exists(PathFromUtf8(extractedDir) / GameIdentity::AotBundleFilename, ec);
}

bool RecompHooks::ValidatePackage(const std::string& packagePath, std::string& outError) const {
    if (packagePath.empty()) {
        outError = "No GBA ROM selected.";
        return false;
    }
    std::error_code ec;
    fs::path romPath = PathFromUtf8(packagePath);
    if (!fs::exists(romPath, ec) || !fs::is_regular_file(romPath, ec)) {
        outError = "Selected ROM file does not exist.";
        return false;
    }
    auto sz = fs::file_size(romPath, ec);
    if (ec || sz < 0xC0) {
        outError = "File is too small to be a valid GBA ROM.";
        return false;
    }
    return true;
}

void RecompHooks::StartExtraction(const std::string& packagePath, const std::string& extractedDir, RecompTarget target) {
    StopWorker();

    running_.store(true);
    finished_.store(false);
    succeeded_.store(false);
    lastTarget_.store(static_cast<int>(target));
    progress_.store(0.05f);
    statusMessage_.clear();

    worker_ = std::thread([this, packagePath, extractedDir, target]() {
        std::error_code ec;
        fs::path outDir = PathFromUtf8(extractedDir);
        fs::path romPath = PathFromUtf8(packagePath);
        fs::create_directories(outDir, ec);
        if (ec) {
            statusMessage_ = "Failed to create extracted directory.";
            running_.store(false);
            finished_.store(true);
            return;
        }

        // 1. Read GBA ROM bytes (UTF-8 safe for accented/Unicode paths)
        std::vector<uint8_t> romBytes;
        {
            std::ifstream in(romPath, std::ios::binary | std::ios::ate);
            if (!in.is_open()) {
                statusMessage_ = "Could not open GBA ROM file.";
                running_.store(false);
                finished_.store(true);
                return;
            }
            std::streamsize sz = in.tellg();
            in.seekg(0, std::ios::beg);
            romBytes.resize(static_cast<size_t>(sz));
            if (!in.read(reinterpret_cast<char*>(romBytes.data()), sz)) {
                statusMessage_ = "Failed to read GBA ROM bytes.";
                running_.store(false);
                finished_.store(true);
                return;
            }
        }
        progress_.store(0.20f);
        if (cancelRequested_.load()) { running_.store(false); return; }

        // 2. Analyze ARM/Thumb control flow
        ::recomp::RomAnalyzer analyzer;
        if (!analyzer.LoadRom(packagePath)) {
            statusMessage_ = "Invalid GBA ROM header.";
            running_.store(false);
            finished_.store(true);
            return;
        }
        progress_.store(0.42f);
        if (cancelRequested_.load()) { running_.store(false); return; }

        auto funcs = analyzer.DiscoverFunctions(4000);
        progress_.store(0.68f);
        if (cancelRequested_.load()) { running_.store(false); return; }

        if (target == RecompTarget::Wasm) {
            // Generate portable C++20 WebAssembly project (F1 Settings menu only, no launcher)
            fs::path wasmGenDir = outDir / "wasm_generated";
            fs::create_directories(wasmGenDir, ec);
            fs::path tempRom = outDir / "wasm_input.gba";
            {
                std::ofstream tmpOut(tempRom, std::ios::binary | std::ios::trunc);
                tmpOut.write(reinterpret_cast<const char*>(romBytes.data()), static_cast<std::streamsize>(romBytes.size()));
            }
            ::recomp::ArmThumbCodegen cppGen;
            cppGen.GenerateAll(analyzer, funcs, PathToUtf8(wasmGenDir), PathToUtf8(tempRom), 250);
            fs::remove(tempRom, ec);

            progress_.store(1.0f);
            succeeded_.store(true);
            statusMessage_ = "WebAssembly C++20 project generated in extracted/wasm_generated/";
            running_.store(false);
            finished_.store(true);
            return;
        }

        // 3. Statically recompile ARM/Thumb -> native x86_64 machine code on x64 hosts
        // (On ARM64/Android, store portable bundle and run the GBA CPU runtime directly)
        std::vector<gba::AotFuncRecord> funcRecords;
        std::vector<uint8_t> codeBlob;
        uint32_t totalInsns = 0;
#if defined(__x86_64__) || defined(_M_X64)
#ifdef _WIN32
        constexpr auto nativeAbi = ::recomp::X64Abi::Win64;
#else
        constexpr auto nativeAbi = ::recomp::X64Abi::SysV64;
#endif
        ::recomp::ArmThumbToX64 compiler;
        auto compiled = compiler.CompileAll(analyzer, funcs, nativeAbi);
        funcRecords = std::move(compiled.funcRecords);
        codeBlob = std::move(compiled.x64CodeBlob);
        totalInsns = compiled.totalInstructions;
#endif
        progress_.store(0.90f);
        if (cancelRequested_.load()) { running_.store(false); return; }

        // 4. Write standalone AOT bundle (extracted/aria_of_sorrow.aot)
        fs::path outBundle = outDir / GameIdentity::AotBundleFilename;
        std::ofstream out(outBundle, std::ios::binary | std::ios::trunc);
        if (!out.is_open()) {
            statusMessage_ = "Failed to write recompiled AOT bundle.";
            running_.store(false);
            finished_.store(true);
            return;
        }

        const auto& hdr = analyzer.Header();
        gba::AotBundleHeader aotHdr{};
        aotHdr.magic             = gba::AOT_BUNDLE_MAGIC;
        aotHdr.version           = 1;
        aotHdr.funcCount         = static_cast<uint32_t>(funcRecords.size());
        aotHdr.totalInstructions = totalInsns;
        aotHdr.codeBlobSize      = static_cast<uint32_t>(codeBlob.size());
        aotHdr.romSize           = static_cast<uint32_t>(romBytes.size());
        CopyFixedStr(aotHdr.title, sizeof(aotHdr.title), hdr.title);
        CopyFixedStr(aotHdr.gameCode, sizeof(aotHdr.gameCode), hdr.gameCode);
        CopyFixedStr(aotHdr.makerCode, sizeof(aotHdr.makerCode), hdr.makerCode);
        CopyFixedStr(aotHdr.romFilename, sizeof(aotHdr.romFilename), PathToUtf8(romPath.filename()));

        out.write(reinterpret_cast<const char*>(&aotHdr), sizeof(aotHdr));
        if (!funcRecords.empty()) {
            out.write(reinterpret_cast<const char*>(funcRecords.data()),
                      static_cast<std::streamsize>(funcRecords.size() * sizeof(gba::AotFuncRecord)));
        }
        if (!codeBlob.empty()) {
            out.write(reinterpret_cast<const char*>(codeBlob.data()),
                      static_cast<std::streamsize>(codeBlob.size()));
        }
        if (!romBytes.empty()) {
            out.write(reinterpret_cast<const char*>(romBytes.data()),
                      static_cast<std::streamsize>(romBytes.size()));
        }
        out.close();

        progress_.store(1.0f);
        succeeded_.store(true);
        statusMessage_ = "Static recompilation complete.";
        running_.store(false);
        finished_.store(true);
    });
}

ExtractionStatus RecompHooks::GetExtractionStatus() const {
    ExtractionStatus st;
    st.running   = running_.load();
    st.finished  = finished_.load();
    st.succeeded = succeeded_.load();
    st.target    = static_cast<RecompTarget>(lastTarget_.load());
    st.progress  = progress_.load();
    st.message   = statusMessage_;
    return st;
}

bool RecompHooks::ConsumeExtractionSuccess(RecompTarget* outTarget) {
    if (finished_.load() && succeeded_.load()) {
        if (outTarget) *outTarget = static_cast<RecompTarget>(lastTarget_.load());
        finished_.store(false);
        return true;
    }
    return false;
}

bool RecompHooks::LaunchGame(const AppConfig& config) {
    ShutdownGame();

    fs::path bundlePath = fs::path(config.extractedDataPath) / GameIdentity::AotBundleFilename;
    if (!gba::LoadAotBundleFromFile(bundlePath.string())) {
        return false;
    }

    size_t romSize = 0;
    const uint8_t* romPtr = gba::GetEmbeddedRomData(romSize);
    if (!romPtr || romSize == 0) {
        gba::UnloadEmbeddedAotBundle();
        return false;
    }

    // Store SRAM saves in a persistent, user-safe directory (Documents/AriaOfSorrowRecomp/saves on Windows,
    // mirrored to public Documents/AriaOfSorrowRecomp/saves/ on Android via MediaStore so saves survive uninstall)
    fs::path safeSaveDir = PathFromUtf8(GetSafeSaveDirectory(GameIdentity::AppName));
    fs::path safeSramPath = safeSaveDir / GameIdentity::SramFilename;
    fs::path legacySramPath = PathFromUtf8(config.extractedDataPath) / GameIdentity::SramFilename;
    {
        std::error_code ec;
        fs::create_directories(safeSaveDir, ec);
        if (!fs::exists(safeSramPath, ec)) {
            if (!RestoreSaveFromPublicDocuments(GameIdentity::AppName, GameIdentity::SramFilename, PathToUtf8(safeSramPath)) &&
                fs::exists(legacySramPath, ec)) {
                fs::copy_file(legacySramPath, safeSramPath, fs::copy_options::skip_existing, ec);
            }
        }
    }
    sramPath_ = PathToUtf8(safeSramPath);
    bus_.AttachRom(romPtr, romSize);
    bus_.LoadSram(sramPath_);
    cpu_.Reset();

    bus_.apu.InitAudioOutput();
    bus_.apu.SetVolume(config.audio.masterVolume, config.audio.muted);

    lastLinearFilter_ = config.graphics.linearFilter;
    framebufferTex_.CreateDynamic(gba::SCREEN_WIDTH, gba::SCREEN_HEIGHT, lastLinearFilter_);

    sramSaveCooldown_ = 0;
    gameRunning_ = true;
    return true;
}

uint16_t RecompHooks::PollGbaKeypad(const InputManager& input, const InputConfig& cfg) const {
    uint16_t mask = 0;
    if (input.IsActionHeld("a", cfg))      mask |= gba::BTN_A;
    if (input.IsActionHeld("b", cfg))      mask |= gba::BTN_B;
    if (input.IsActionHeld("select", cfg)) mask |= gba::BTN_SELECT;
    if (input.IsActionHeld("start", cfg))  mask |= gba::BTN_START;
    if (input.IsActionHeld("right", cfg))  mask |= gba::BTN_RIGHT;
    if (input.IsActionHeld("left", cfg))   mask |= gba::BTN_LEFT;
    if (input.IsActionHeld("up", cfg))     mask |= gba::BTN_UP;
    if (input.IsActionHeld("down", cfg))   mask |= gba::BTN_DOWN;
    if (input.IsActionHeld("r", cfg))      mask |= gba::BTN_R;
    if (input.IsActionHeld("l", cfg))      mask |= gba::BTN_L;

    if (cfg.leftStickAsDpad) {
        StickState stick = input.GetLeftStick(cfg);
        if (stick.x < -0.35f) mask |= gba::BTN_LEFT;
        if (stick.x >  0.35f) mask |= gba::BTN_RIGHT;
        if (stick.y < -0.35f) mask |= gba::BTN_UP;
        if (stick.y >  0.35f) mask |= gba::BTN_DOWN;
    }

    return mask;
}

void RecompHooks::TickGame(const AppConfig& config, const InputManager& input, bool paused) {
    if (!gameRunning_) return;

    if (paused) {
        bus_.apu.OnPaused();
        return;
    }

    bus_.SetKeypadState(PollGbaKeypad(input, config.input));
    bus_.apu.SetVolume(config.audio.masterVolume, config.audio.muted);

    cpu_.RunFrame(config.system.enableRecomp);

    if (lastLinearFilter_ != config.graphics.linearFilter) {
        lastLinearFilter_ = config.graphics.linearFilter;
        framebufferTex_.SetLinearFilter(lastLinearFilter_);
    }

    framebufferTex_.UpdateRGBA(
        reinterpret_cast<const unsigned char*>(bus_.ppu.GetFramebuffer()),
        gba::SCREEN_WIDTH,
        gba::SCREEN_HEIGHT
    );

    if (bus_.sramDirty) {
        sramSaveCooldown_++;
        if (sramSaveCooldown_ >= 60) {
            if (bus_.SaveSram(sramPath_)) {
                SyncSaveToPublicDocuments(GameIdentity::AppName, GameIdentity::SramFilename, sramPath_);
            }
            bus_.sramDirty = false;
            sramSaveCooldown_ = 0;
        }
    }
}

void RecompHooks::RenderGame(
    ImDrawList* drawList,
    const ImVec2& viewportPos,
    const ImVec2& viewportSize,
    const GraphicsConfig& graphics
) {
    if (!gameRunning_ || !framebufferTex_.IsValid()) return;

    const ImVec2 vpMax(viewportPos.x + viewportSize.x, viewportPos.y + viewportSize.y);
    drawList->AddRectFilled(viewportPos, vpMax, IM_COL32(4, 6, 12, 255));

    ImVec2 imgMin = viewportPos;
    ImVec2 imgMax = vpMax;

    if (graphics.aspectMode == AspectMode::Fit) {
        float targetAspect = static_cast<float>(gba::SCREEN_WIDTH) / static_cast<float>(gba::SCREEN_HEIGHT);
        float winAspect    = viewportSize.x / std::max(1.0f, viewportSize.y);
        if (winAspect > targetAspect) {
            float w = viewportSize.y * targetAspect;
            imgMin.x = viewportPos.x + (viewportSize.x - w) * 0.5f;
            imgMax.x = imgMin.x + w;
        } else {
            float h = viewportSize.x / targetAspect;
            imgMin.y = viewportPos.y + (viewportSize.y - h) * 0.5f;
            imgMax.y = imgMin.y + h;
        }
    } else if (graphics.aspectMode == AspectMode::IntegerScale) {
        int scale = std::max(1, std::min(
            static_cast<int>(viewportSize.x) / gba::SCREEN_WIDTH,
            static_cast<int>(viewportSize.y) / gba::SCREEN_HEIGHT
        ));
        float w = static_cast<float>(gba::SCREEN_WIDTH * scale);
        float h = static_cast<float>(gba::SCREEN_HEIGHT * scale);
        imgMin.x = viewportPos.x + (viewportSize.x - w) * 0.5f;
        imgMin.y = viewportPos.y + (viewportSize.y - h) * 0.5f;
        imgMax.x = imgMin.x + w;
        imgMax.y = imgMin.y + h;
    }

    drawList->AddImage(framebufferTex_.ImGuiId(), imgMin, imgMax);

    // Aria of Sorrow Lunar Eclipse Castle Stone sidebars on widescreen/tablet displays
    const float leftBarW  = imgMin.x - viewportPos.x;
    const float rightBarW = vpMax.x - imgMax.x;
    if (leftBarW > 8.0f || rightBarW > 8.0f) {
        auto drawCastleSidebar = [&](float x0, float x1, bool isLeft) {
            if (x1 - x0 <= 2.0f) return;
            const float y0 = viewportPos.y;
            const float y1 = vpMax.y;
            const ImU32 outerCol = IM_COL32(5, 9, 18, 255);
            const ImU32 innerCol = IM_COL32(13, 24, 44, 255);
            drawList->AddRectFilledMultiColor(
                ImVec2(x0, y0), ImVec2(x1, y1),
                isLeft ? outerCol : innerCol,
                isLeft ? innerCol : outerCol,
                isLeft ? innerCol : outerCol,
                isLeft ? outerCol : innerCol
            );

            // Subtle Dracula's Castle stone brick masonry pattern
            const float brickH = std::max(28.0f, viewportSize.y * 0.065f);
            const float brickW = brickH * 2.1f;
            const ImU32 mortarCol = IM_COL32(4, 7, 15, 165);
            const ImU32 bevelCol  = IM_COL32(95, 145, 200, 22);
            drawList->PushClipRect(ImVec2(x0, y0), ImVec2(x1, y1), true);
            int row = 0;
            for (float y = y0; y < y1; y += brickH, ++row) {
                drawList->AddLine(ImVec2(x0, y), ImVec2(x1, y), mortarCol, 1.5f);
                drawList->AddLine(ImVec2(x0, y + 1.5f), ImVec2(x1, y + 1.5f), bevelCol, 1.0f);
                float offset = (row & 1) ? (brickW * 0.5f) : 0.0f;
                for (float x = x0 - offset; x < x1 + brickW; x += brickW) {
                    drawList->AddLine(ImVec2(x, y), ImVec2(x, y + brickH), mortarCol, 1.5f);
                }
            }
            drawList->PopClipRect();

            // Ornate Lunar Silver-Blue vertical border trim framing the GBA viewport
            const float edgeX = isLeft ? x1 : x0;
            const float dir   = isLeft ? -1.0f : 1.0f;
            drawList->AddLine(ImVec2(edgeX, y0), ImVec2(edgeX, y1), IM_COL32(126, 181, 232, 165), 2.0f);
            drawList->AddLine(ImVec2(edgeX + dir * 5.0f, y0), ImVec2(edgeX + dir * 5.0f, y1), IM_COL32(72, 118, 168, 95), 1.0f);
        };

        drawCastleSidebar(viewportPos.x, imgMin.x, true);
        drawCastleSidebar(imgMax.x, vpMax.x, false);
    }
}

void RecompHooks::ResetGame() {
    if (!gameRunning_) return;
    bus_.Reset();
    cpu_.Reset();
}

bool RecompHooks::ImportSaveFile(const std::string& externalSavePath) {
    if (externalSavePath.empty()) return false;
    fs::path src = PathFromUtf8(externalSavePath);
    std::error_code ec;
    if (!fs::exists(src, ec) || fs::file_size(src, ec) == 0) return false;

    fs::path safeSaveDir = PathFromUtf8(GetSafeSaveDirectory(GameIdentity::AppName));
    fs::create_directories(safeSaveDir, ec);
    fs::path dst = safeSaveDir / GameIdentity::SramFilename;

    fs::copy_file(src, dst, fs::copy_options::overwrite_existing, ec);
    if (ec) return false;

    sramPath_ = PathToUtf8(dst);
    SyncSaveToPublicDocuments(GameIdentity::AppName, GameIdentity::SramFilename, sramPath_);

    if (gameRunning_) {
        bus_.LoadSram(sramPath_);
        bus_.Reset();
        cpu_.Reset();
    }
    return true;
}

void RecompHooks::ShutdownGame() {
    if (!gameRunning_) return;
    if (bus_.sramDirty && !sramPath_.empty()) {
        if (bus_.SaveSram(sramPath_)) {
            SyncSaveToPublicDocuments(GameIdentity::AppName, GameIdentity::SramFilename, sramPath_);
        }
        bus_.sramDirty = false;
    }
    bus_.apu.ShutdownAudioOutput();
    framebufferTex_.Destroy();
    gba::UnloadEmbeddedAotBundle();
    gameRunning_ = false;
}

} // namespace aos
