#pragma once
#include "mystery_catalog.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>

namespace ik::mystery {
struct Record {
    int score = 0, autonomy = 0;
    std::string file;
};
inline bool validEntry(int id, int level) {
    return id >= 0 && id < int(places.size()) && level >= 0 && level <= 2;
}
inline std::string recordPath(int id, int level) {
    return "local/paris-mystere-" + std::to_string(id) + "-" + std::to_string(level) + ".txt";
}
inline bool validPicture(const std::string &file) {
    constexpr std::string_view prefix = "captures/paris-mystere-";
    return file.starts_with(prefix) && file.size() > prefix.size() + 4 && file.size() < 64 &&
           file.ends_with(".png") && file.find_first_not_of("0123456789", prefix.size()) == file.size() - 4;
}
inline Record loadRecord(int id, int level) {
    Record r;
    if (!validEntry(id, level) ||
        !(std::ifstream(recordPath(id, level)) >> r.score >> r.autonomy >> r.file) || r.score < 0 ||
        r.score > 100 || r.autonomy < 1 || r.autonomy > level + 1 || !validPicture(r.file))
        return {};
    return r;
}
inline int best(int id, int level) {
    return loadRecord(id, level).score;
}
inline int stars(int id, int level) {
    return loadRecord(id, level).autonomy;
}
inline std::string picture(int id, int level) {
    return loadRecord(id, level).file;
}
inline bool discovered(int id) {
    return stars(id, 0) || stars(id, 1) || stars(id, 2);
}
// Keep the best composition and the least assisted success independently.
inline bool save(int id, int level, int score, int autonomy, const std::string &file, bool &improved) {
    namespace fs = std::filesystem;
    improved = false;
    std::error_code ec;
    if (!validEntry(id, level) || !validPicture(file) || !fs::is_regular_file(file, ec) || score < 0 ||
        score > 100 || autonomy < 1 || autonomy > level + 1)
        return false;
    auto r = loadRecord(id, level);
    bool better = !r.autonomy || score > r.score;
    if (better || !fs::is_regular_file(r.file, ec)) {
        r.score = score;
        r.file = file;
    } else if (autonomy <= r.autonomy)
        return true;
    r.autonomy = std::max(r.autonomy, autonomy);
    const auto path = recordPath(id, level), tmp = path + ".tmp";
    fs::create_directories("local", ec);
    if (ec)
        return false;
    std::ofstream out(tmp);
    out << r.score << ' ' << r.autonomy << ' ' << r.file << '\n';
    out.close();
    if (!out)
        return false;
    fs::rename(tmp, path, ec);
    improved = better && !ec;
    return !ec;
}
} // namespace ik::mystery
