#include "platform/file_dialog.hpp"

#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#include <vector>
#elif defined(__ANDROID__)
#include <SDL.h>
#include <cctype>
#include <filesystem>
#include <vector>
#else
#include <array>
#include <cstdio>
#endif

namespace aos {

#ifdef _WIN32

namespace {

std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return {};
    int size = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring out(static_cast<size_t>(size - 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, out.data(), size);
    return out;
}

std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int size = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<size_t>(size - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, out.data(), size, nullptr, nullptr);
    return out;
}

} // namespace

std::optional<std::string> OpenNativeFileDialog(
    const std::string& title,
    const std::string& filterLabel,
    const std::string& filterPattern
) {
    std::wstring wTitle   = Utf8ToWide(title);
    std::wstring wLabel   = Utf8ToWide(filterLabel);
    std::wstring wPattern = Utf8ToWide(filterPattern);

    std::wstring filter;
    filter += wLabel + L" (" + wPattern + L")";
    filter.push_back(L'\0');
    filter += wPattern;
    filter.push_back(L'\0');
    filter += L"All Files (*.*)";
    filter.push_back(L'\0');
    filter += L"*.*";
    filter.push_back(L'\0');
    filter.push_back(L'\0');

    std::vector<wchar_t> fileBuf(32768, L'\0');

    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner   = GetActiveWindow();
    ofn.lpstrFilter = filter.c_str();
    ofn.lpstrFile   = fileBuf.data();
    ofn.nMaxFile    = static_cast<DWORD>(fileBuf.size());
    ofn.lpstrTitle  = wTitle.c_str();
    ofn.Flags       = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

    if (GetOpenFileNameW(&ofn)) {
        return WideToUtf8(std::wstring(fileBuf.data()));
    }
    return std::nullopt;
}

#elif defined(__ANDROID__)

std::optional<std::string> OpenNativeFileDialog(
    const std::string& /*title*/,
    const std::string& /*filterLabel*/,
    const std::string& /*filterPattern*/
) {
    namespace fs = std::filesystem;
    std::vector<fs::path> searchDirs;
    if (const char* ext = SDL_AndroidGetExternalStoragePath()) {
        searchDirs.emplace_back(ext);
    }
    if (const char* internal = SDL_AndroidGetInternalStoragePath()) {
        searchDirs.emplace_back(internal);
    }
    searchDirs.emplace_back("/sdcard/Download");
    searchDirs.emplace_back("/sdcard/ROMs");

    for (const auto& dir : searchDirs) {
        std::error_code ec;
        if (!fs::exists(dir, ec) || !fs::is_directory(dir, ec)) continue;
        for (const auto& entry : fs::directory_iterator(dir, ec)) {
            if (!entry.is_regular_file(ec)) continue;
            auto extStr = entry.path().extension().string();
            for (auto& ch : extStr) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            if (extStr == ".gba") {
                return entry.path().string();
            }
        }
    }
    return std::nullopt;
}

#else

std::optional<std::string> OpenNativeFileDialog(
    const std::string& title,
    const std::string& /*filterLabel*/,
    const std::string& /*filterPattern*/
) {
#ifdef __APPLE__
    std::string cmd = "osascript -e 'POSIX path of (choose file with prompt \"" + title + "\")' 2>/dev/null";
#else
    std::string cmd = "zenity --file-selection --title=\"" + title + "\" 2>/dev/null";
#endif
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return std::nullopt;

    std::array<char, 4096> buffer{};
    std::string result;
    while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
        result += buffer.data();
    }
    int code = pclose(pipe);
    if (code != 0 || result.empty()) return std::nullopt;

    while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) {
        result.pop_back();
    }
    return result.empty() ? std::nullopt : std::optional<std::string>(result);
}

#endif

} // namespace aos
