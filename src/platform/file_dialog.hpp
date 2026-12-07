#pragma once

#include <optional>
#include <string>

namespace aos {

std::optional<std::string> OpenNativeFileDialog(
    const std::string& title,
    const std::string& filterLabel,
    const std::string& filterPattern
);

// Returns a persistent, user-safe save directory (e.g. Documents/<app>/saves on Windows,
// ~/.local/share/<app>/saves on Linux, ~/Library/Application Support/<app>/saves on macOS,
// and external app storage saves/ on Android) so saves survive rebuilds and updates.
std::string GetSafeSaveDirectory(const std::string& appFolderName);

// On Android, mirrors a save file to public Documents/<appFolderName>/saves/<fileName>
// via MediaStore so saves survive full APK uninstall. No-op (returns true) on desktop
// where GetSafeSaveDirectory already points directly to Documents/.
bool SyncSaveToPublicDocuments(const std::string& appFolderName, const std::string& fileName, const std::string& localSavePath);
bool RestoreSaveFromPublicDocuments(const std::string& appFolderName, const std::string& fileName, const std::string& localSavePath);

} // namespace aos
