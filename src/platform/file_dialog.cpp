#include "platform/file_dialog.hpp"

#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include <vector>
#elif defined(__ANDROID__)
#include <SDL.h>
#include <jni.h>
#else
#include <array>
#include <cstdio>
#include <cstdlib>
#endif
#include <filesystem>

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
    JNIEnv* env = reinterpret_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    jobject activity = reinterpret_cast<jobject>(SDL_AndroidGetActivity());
    if (!env || !activity) return std::nullopt;

    jclass clazz = env->GetObjectClass(activity);
    if (!clazz) {
        env->DeleteLocalRef(activity);
        return std::nullopt;
    }

    jmethodID mid = env->GetStaticMethodID(clazz, "openRomPickerBlocking", "()Ljava/lang/String;");
    if (!mid) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        env->DeleteLocalRef(clazz);
        env->DeleteLocalRef(activity);
        return std::nullopt;
    }

    jstring jResult = reinterpret_cast<jstring>(env->CallStaticObjectMethod(clazz, mid));
    std::string result;
    if (jResult) {
        const char* chars = env->GetStringUTFChars(jResult, nullptr);
        if (chars) {
            result = chars;
            env->ReleaseStringUTFChars(jResult, chars);
        }
        env->DeleteLocalRef(jResult);
    }

    if (env->ExceptionCheck()) env->ExceptionClear();
    env->DeleteLocalRef(clazz);
    env->DeleteLocalRef(activity);

    return result.empty() ? std::nullopt : std::optional<std::string>(result);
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

std::string GetSafeSaveDirectory(const std::string& appFolderName) {
    namespace fs = std::filesystem;
    std::string baseDir;

#ifdef _WIN32
    PWSTR docsPath = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &docsPath)) && docsPath) {
        baseDir = WideToUtf8(std::wstring(docsPath));
        CoTaskMemFree(docsPath);
    }
    if (baseDir.empty()) {
        if (const char* prof = std::getenv("USERPROFILE")) {
            baseDir = std::string(prof) + "/Documents";
        } else {
            baseDir = ".";
        }
    }
    fs::path dir = fs::path(std::u8string_view(reinterpret_cast<const char8_t*>(baseDir.data()), baseDir.size()))
                 / appFolderName / "saves";
#elif defined(__ANDROID__)
    const char* ext = SDL_AndroidGetExternalStoragePath();
    if (ext && ext[0] != '\0') {
        baseDir = ext;
    } else if (const char* internal = SDL_AndroidGetInternalStoragePath()) {
        baseDir = internal;
    } else {
        baseDir = ".";
    }
    fs::path dir = fs::path(baseDir) / "saves";
#elif defined(__APPLE__)
    const char* home = std::getenv("HOME");
    baseDir = (home && home[0] != '\0') ? std::string(home) : ".";
    fs::path dir = fs::path(baseDir) / "Library" / "Application Support" / appFolderName / "saves";
#else
    const char* xdg = std::getenv("XDG_DATA_HOME");
    if (xdg && xdg[0] != '\0') {
        baseDir = xdg;
    } else {
        const char* home = std::getenv("HOME");
        baseDir = (home && home[0] != '\0') ? (std::string(home) + "/.local/share") : ".";
    }
    fs::path dir = fs::path(baseDir) / appFolderName / "saves";
#endif

    std::error_code ec;
    fs::create_directories(dir, ec);
    auto u8 = dir.u8string();
    return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
}

bool SyncSaveToPublicDocuments(const std::string& appFolderName, const std::string& fileName, const std::string& localSavePath) {
#ifdef __ANDROID__
    JNIEnv* env = reinterpret_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    jobject activity = reinterpret_cast<jobject>(SDL_AndroidGetActivity());
    if (!env || !activity) return false;
    jclass clazz = env->GetObjectClass(activity);
    if (!clazz) { env->DeleteLocalRef(activity); return false; }
    jmethodID mid = env->GetStaticMethodID(clazz, "syncSaveToDocuments", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)Z");
    bool ok = false;
    if (mid) {
        jstring jApp  = env->NewStringUTF(appFolderName.c_str());
        jstring jFile = env->NewStringUTF(fileName.c_str());
        jstring jPath = env->NewStringUTF(localSavePath.c_str());
        ok = env->CallStaticBooleanMethod(clazz, mid, jApp, jFile, jPath) != JNI_FALSE;
        env->DeleteLocalRef(jApp);
        env->DeleteLocalRef(jFile);
        env->DeleteLocalRef(jPath);
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->DeleteLocalRef(clazz);
    env->DeleteLocalRef(activity);
    return ok;
#else
    (void)appFolderName; (void)fileName; (void)localSavePath;
    return true;
#endif
}

bool RestoreSaveFromPublicDocuments(const std::string& appFolderName, const std::string& fileName, const std::string& localSavePath) {
#ifdef __ANDROID__
    JNIEnv* env = reinterpret_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    jobject activity = reinterpret_cast<jobject>(SDL_AndroidGetActivity());
    if (!env || !activity) return false;
    jclass clazz = env->GetObjectClass(activity);
    if (!clazz) { env->DeleteLocalRef(activity); return false; }
    jmethodID mid = env->GetStaticMethodID(clazz, "restoreSaveFromDocuments", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)Z");
    bool ok = false;
    if (mid) {
        jstring jApp  = env->NewStringUTF(appFolderName.c_str());
        jstring jFile = env->NewStringUTF(fileName.c_str());
        jstring jPath = env->NewStringUTF(localSavePath.c_str());
        ok = env->CallStaticBooleanMethod(clazz, mid, jApp, jFile, jPath) != JNI_FALSE;
        env->DeleteLocalRef(jApp);
        env->DeleteLocalRef(jFile);
        env->DeleteLocalRef(jPath);
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->DeleteLocalRef(clazz);
    env->DeleteLocalRef(activity);
    return ok;
#else
    (void)appFolderName; (void)fileName; (void)localSavePath;
    return false;
#endif
}

} // namespace aos
