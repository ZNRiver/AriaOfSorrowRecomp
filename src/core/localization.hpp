#pragma once

#include <string>
#include <unordered_map>
#include <vector>

namespace aos {

struct LanguageEntry {
    std::string code;
    std::string displayName;
    std::string filePath;
};

class Localization {
public:
    void LoadDirectory(const std::string& localesDir);
    bool SetLanguage(const std::string& code);

    // Detects the OS preferred UI language via SDL_GetPreferredLocales()
    // and maps it to an available locale code (falls back to "en").
    std::string DetectSystemLanguage() const;

    std::string Get(const std::string& key) const;
    const char* Tr(const std::string& key) const;

    const std::string& CurrentCode() const { return currentCode_; }
    std::string CurrentDisplayName() const;
    const std::vector<LanguageEntry>& Languages() const { return languages_; }

private:
    bool LoadLanguageFile(const std::string& filePath, std::unordered_map<std::string, std::string>& outStrings) const;
    std::string ApplyTokens(std::string text) const;

    std::vector<LanguageEntry> languages_;
    std::unordered_map<std::string, std::string> strings_;
    std::unordered_map<std::string, std::string> fallbackStrings_;
    std::string currentCode_ = "en";
    mutable std::unordered_map<std::string, std::string> formattedCache_;
};

} // namespace aos
