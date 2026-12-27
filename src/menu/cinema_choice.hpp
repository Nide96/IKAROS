#pragma once
#include <filesystem>
#include <fstream>
namespace ik::menu {
// Independent of the flight plan, so a change here cannot commit pending edits.
inline constexpr auto filmOffFile = "local/no-first-flight";
inline bool filmAuto() {
    std::error_code ec;
    return !std::filesystem::exists(filmOffFile, ec) && !ec;
}
inline bool changeFilmAuto(bool enable) {
    std::error_code ec;
    if (enable)
        std::filesystem::remove(filmOffFile, ec);
    else {
        std::filesystem::create_directories("local", ec);
        if (ec || !std::ofstream(filmOffFile).good())
            return false;
    }
    return !ec && filmAuto() == enable;
}
} // namespace ik::menu
