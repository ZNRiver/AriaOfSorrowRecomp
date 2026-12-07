#pragma once

#include <optional>
#include <string>

namespace aos {

std::optional<std::string> OpenNativeFileDialog(
    const std::string& title,
    const std::string& filterLabel,
    const std::string& filterPattern
);

} // namespace aos
