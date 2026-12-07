#include "core/localization.hpp"
#include "core/game_identity.hpp"

#include <SDL.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>

namespace aos {

namespace fs = std::filesystem;
using json = nlohmann::json;

namespace {

void ReplaceAll(std::string& target, const std::string& from, const std::string& to) {
    if (from.empty()) return;
    size_t pos = 0;
    while ((pos = target.find(from, pos)) != std::string::npos) {
        target.replace(pos, from.length(), to);
        pos += to.length();
    }
}

} // namespace

void Localization::LoadDirectory(const std::string& localesDir) {
    languages_.clear();

#ifdef __ANDROID__
    // On Android, APK assets live inside the APK zip and are read via SDL_RWFromFile
    static constexpr const char* kAndroidLocales[] = {
        "locales/en.json", "locales/pt_br.json", "locales/de.json",
        "locales/es.json", "locales/fr.json", "locales/it.json", "locales/ja.json"
    };
    for (const char* relPath : kAndroidLocales) {
        SDL_RWops* rw = SDL_RWFromFile(relPath, "rb");
        if (!rw) continue;
        Sint64 sz = SDL_RWsize(rw);
        if (sz <= 0) { SDL_RWclose(rw); continue; }
        std::string content(static_cast<size_t>(sz), '\0');
        SDL_RWread(rw, content.data(), 1, static_cast<size_t>(sz));
        SDL_RWclose(rw);
        try {
            json j = json::parse(content);
            LanguageEntry lang;
            lang.code = j.value("code", "en");
            lang.displayName = j.value("name", lang.code);
            lang.filePath = relPath;
            languages_.push_back(std::move(lang));
        } catch (...) {
        }
    }
#else
    if (fs::exists(localesDir) && fs::is_directory(localesDir)) {
        for (const auto& entry : fs::directory_iterator(localesDir)) {
            if (!entry.is_regular_file() || entry.path().extension() != ".json") {
                continue;
            }
            std::ifstream f(entry.path());
            if (!f.is_open()) continue;

            try {
                json j;
                f >> j;
                LanguageEntry lang;
                lang.code = j.value("code", entry.path().stem().string());
                lang.displayName = j.value("name", lang.code);
                lang.filePath = entry.path().string();
                languages_.push_back(std::move(lang));
            } catch (...) {
            }
        }
    }
#endif

    std::sort(languages_.begin(), languages_.end(), [](const LanguageEntry& a, const LanguageEntry& b) {
        if (a.code == "en") return true;
        if (b.code == "en") return false;
        return a.displayName < b.displayName;
    });

    for (const auto& lang : languages_) {
        if (lang.code == "en") {
            LoadLanguageFile(lang.filePath, fallbackStrings_);
            break;
        }
    }

    if (!SetLanguage(currentCode_) && !languages_.empty()) {
        SetLanguage(languages_.front().code);
    }
}

bool Localization::SetLanguage(const std::string& code) {
    for (const auto& lang : languages_) {
        if (lang.code == code) {
            std::unordered_map<std::string, std::string> loaded;
            if (LoadLanguageFile(lang.filePath, loaded)) {
                currentCode_ = lang.code;
                strings_ = std::move(loaded);
                formattedCache_.clear();
                return true;
            }
        }
    }
    return false;
}

bool Localization::LoadLanguageFile(
    const std::string& filePath,
    std::unordered_map<std::string, std::string>& outStrings
) const {
    try {
        json j;
#ifdef __ANDROID__
        SDL_RWops* rw = SDL_RWFromFile(filePath.c_str(), "rb");
        if (!rw) return false;
        Sint64 sz = SDL_RWsize(rw);
        if (sz <= 0) { SDL_RWclose(rw); return false; }
        std::string content(static_cast<size_t>(sz), '\0');
        SDL_RWread(rw, content.data(), 1, static_cast<size_t>(sz));
        SDL_RWclose(rw);
        j = json::parse(content);
#else
        std::ifstream f(filePath);
        if (!f.is_open()) return false;
        f >> j;
#endif
        if (!j.contains("strings") || !j["strings"].is_object()) {
            return false;
        }
        outStrings.clear();
        for (auto it = j["strings"].begin(); it != j["strings"].end(); ++it) {
            if (it.value().is_string()) {
                outStrings[it.key()] = it.value().get<std::string>();
            }
        }
        return true;
    } catch (...) {
        return false;
    }
}

std::string Localization::ApplyTokens(std::string text) const {
    ReplaceAll(text, "{app}", GameIdentity::AppName);
    ReplaceAll(text, "{game}", GameIdentity::GameTitle);
    ReplaceAll(text, "{platform}", GameIdentity::PlatformLabel);
    ReplaceAll(text, "{version}", GameIdentity::VersionString);
    return text;
}

std::string Localization::Get(const std::string& key) const {
    if (auto it = formattedCache_.find(key); it != formattedCache_.end()) {
        return it->second;
    }

    std::string raw;
    if (auto it = strings_.find(key); it != strings_.end()) {
        raw = it->second;
    } else if (auto fb = fallbackStrings_.find(key); fb != fallbackStrings_.end()) {
        raw = fb->second;
    } else {
        raw = key;
    }

    std::string formatted = ApplyTokens(std::move(raw));
    formattedCache_[key] = formatted;
    return formatted;
}

const char* Localization::Tr(const std::string& key) const {
    if (auto it = formattedCache_.find(key); it != formattedCache_.end()) {
        return it->second.c_str();
    }
    (void)Get(key);
    return formattedCache_[key].c_str();
}

std::string Localization::CurrentDisplayName() const {
    for (const auto& lang : languages_) {
        if (lang.code == currentCode_) {
            return lang.displayName;
        }
    }
    return currentCode_;
}

std::string Localization::DetectSystemLanguage() const {
    auto hasCode = [&](const std::string& code) -> bool {
        for (const auto& l : languages_) {
            if (l.code == code) return true;
        }
        return false;
    };

    auto toLower = [](std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char ch) {
            return static_cast<char>(std::tolower(ch));
        });
        return s;
    };

    SDL_Locale* locales = SDL_GetPreferredLocales();
    if (locales) {
        for (SDL_Locale* cur = locales; cur->language != nullptr; ++cur) {
            std::string lang = toLower(cur->language);
            std::string country = cur->country ? toLower(cur->country) : "";

            // Try exact lang_country match first (e.g. "pt_br")
            if (!country.empty()) {
                std::string combined = lang + "_" + country;
                if (hasCode(combined)) {
                    SDL_free(locales);
                    return combined;
                }
            }

            // Try exact language match (e.g. "es", "de", "fr", "it", "ja", "en")
            if (hasCode(lang)) {
                SDL_free(locales);
                return lang;
            }

            // Try prefix match (e.g. "pt" -> "pt_br")
            std::string prefix = lang + "_";
            for (const auto& entry : languages_) {
                if (entry.code.rfind(prefix, 0) == 0) {
                    SDL_free(locales);
                    return entry.code;
                }
            }
        }
        SDL_free(locales);
    }

    return hasCode("en") ? "en" : (languages_.empty() ? "en" : languages_.front().code);
}

} // namespace aos
