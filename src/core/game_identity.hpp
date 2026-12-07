#pragma once

namespace aos {

// =============================================================================
// GAME IDENTITY & BRANDING — Castlevania: Aria of Sorrow
// =============================================================================
struct GameIdentity {
    static constexpr const char* AppName       = "AriaOfSorrowRecomp";
    static constexpr const char* GameTitle     = "Castlevania: Aria of Sorrow";
    static constexpr const char* PlatformLabel = "Game Boy Advance (.gba)";
    static constexpr const char* VersionString = "v1.0.0";
    static constexpr const char* WindowTitle   = "AriaOfSorrowRecomp [Castlevania: Aria of Sorrow]";

    // Native file dialog filter for GBA ROMs
    static constexpr const char* FileFilterLabel   = "Game Boy Advance ROM";
    static constexpr const char* FileFilterPattern = "*.gba";

    // Asset & data paths
    static constexpr const char* BackgroundImagePath = "assets/textures/background.jpg";
    static constexpr const char* BackgroundFallback  = "assets/textures/background.png";
    static constexpr const char* LocalesDirectory    = "assets/locales";
    static constexpr const char* FontsDirectory      = "assets/fonts";
    static constexpr const char* ConfigFilePath      = "config.json";
    static constexpr const char* ExtractedDataDir    = "extracted";
    static constexpr const char* AotBundleFilename   = "aria_of_sorrow.aot";
    static constexpr const char* SramFilename        = "aria_of_sorrow.sav";
};

} // namespace aos
