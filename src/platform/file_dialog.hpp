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

} // namespace aos
