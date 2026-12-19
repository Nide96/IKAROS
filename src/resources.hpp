#pragma once
#include <cstdlib>
#include <filesystem>

namespace ik {
// Installed builds keep data on a read-only mount. Source builds keep the
// historical working directory, including test fixtures and custom maps.
inline std::filesystem::path resource(const std::filesystem::path &file) {
    const char *root = std::getenv("IKAROS_RESOURCES");
    return root && *root ? std::filesystem::path(root) / file : file;
}
} // namespace ik
