#pragma once
#include "mystery_records.hpp"
#include "trial_ghost.hpp"

namespace ik::passport {
// A personal record can exist without a medal. A mystery counts as soon as
// the game credits the discovery, even when a quick shot scores below 60.
struct Entry {
    int score = -1, level = -1, autonomy = 0, highestLevel = -1;
    double seconds = 0.;
    Medal medal = Medal::None;
    std::string file;
    bool completed() const { return seconds > 0. || autonomy > 0 || medal != Medal::None; }
};

inline Medal award(int score) {
    return score >= 90 ? Medal::Gold : score >= 75 ? Medal::Silver : score >= 60 ? Medal::Bronze : Medal::None;
}

struct Profile {
    std::array<Entry, mystery::places.size()> photos{};
    std::array<Entry, cityTrials.size()> trials{};
    Entry blue, train;
    static constexpr int total = int(mystery::places.size() + cityTrials.size()) + 2;
    static constexpr std::array thresholds{0, 1, 5, 12, 25, total};
    static constexpr std::array insignia{0xb3cadcu, 0x58fbc8u, 0x72cdffu, 0xc4a4ffu, 0xff947bu, 0xffcf54u};
    static_assert(insignia.size() == thresholds.size());
    int found = 0, races = 0, completed = 0;
    int gold = 0, silver = 0, bronze = 0;
    int rank = 0, next = 1;
    const char *title() const { return titleFor(rank); }
    static const char *titleFor(int rank) {
        constexpr const char *fr[]{"Élève pilote", "Explorateur", "Pilote urbain", "Aviateur",
                                   "Pilote expert", "As du ciel"};
        constexpr const char *en[]{"Student pilot", "Explorer", "Urban pilot", "Aviator",
                                   "Expert pilot", "Flying ace"};
        static_assert(std::size(fr) == thresholds.size() && std::size(en) == thresholds.size());
        return tr(fr[rank], en[rank]);
    }
};

inline constexpr auto bluePath = "local/heure-bleue.txt", trainPath = "local/saint-lazare.txt";
inline bool bluePicture(const std::string &file) {
    constexpr std::string_view prefix = "captures/heure-bleue-";
    return file.starts_with(prefix) && file.size() > prefix.size() + 4 && file.size() < 64 &&
           file.ends_with(".png") && file.find_first_not_of("0123456789", prefix.size()) == file.size() - 4;
}

// The original 0.49 never stored the quality of Blue Hour captures. Do
// not guess a score from a PNG or from a technical benchmark report.
inline Entry readMission(bool blue) {
    namespace fs = std::filesystem;
    const char *path = blue ? bluePath : trainPath;
    std::error_code ec;
    if (!fs::is_regular_file(fs::symlink_status(path, ec)) || fs::file_size(path, ec) > 128 || ec)
        return {};
    std::ifstream in(path);
    Entry e;
    if (!(in >> e.score) || e.score < 0 || e.score > 100 ||
        (blue && (!(in >> e.file) || !bluePicture(e.file))) || !(in >> std::ws).eof())
        return {};
    e.medal = award(e.score);
    return e;
}

// Read once on opening the passport or earning a reward, never per frame. The journals
// remain the authority so deleting a profile cannot leave orphaned progress.
inline Profile load() {
    Profile p;
    auto count = [&](const Entry &e) {
        p.completed += e.completed();
        p.gold += e.medal == Medal::Gold;
        p.silver += e.medal == Medal::Silver;
        p.bronze += e.medal == Medal::Bronze;
    };
    for (int id = 0; id < int(p.photos.size()); ++id) {
        auto &e = p.photos[id];
        for (int level = 0; level < 3; ++level) {
            const auto r = mystery::loadRecord(id, level);
            if (!r.autonomy)
                continue;
            e.highestLevel = level;
            e.autonomy = std::max(e.autonomy, r.autonomy);
            // Keep each picture paired with its actual score and level.
            if (r.score >= e.score) {
                e.level = level;
                e.file = r.file;
                e.score = r.score;
                e.medal = award(e.score);
            }
        }
        p.found += e.completed();
        count(e);
    }
    for (int id = 0; id < int(p.trials.size()); ++id) {
        trial::Personal personal;
        personal.load(id);
        if (personal.best.frames.empty())
            continue;
        auto &e = p.trials[id];
        e.seconds = personal.best.seconds();
        e.medal = cityTrials[id].medals.award(e.seconds);
        ++p.races;
        count(e);
    }
    p.blue = readMission(true);
    p.train = readMission(false);
    count(p.blue);
    count(p.train);
    for (int i = 1; i < int(Profile::thresholds.size()); ++i)
        if (p.completed >= Profile::thresholds[i])
            p.rank = i;
    p.next = p.rank + 1 < int(Profile::thresholds.size()) ? Profile::thresholds[p.rank + 1] : 0;
    return p;
}

// Freeze the result for this debrief. Replaying a mission can improve a
// medal but must never trigger the same promotion twice.
struct Reward {
    int rank = -1, completed = 0, next = 0;
    bool first = false, promoted = false;
    Medal medal = Medal::None;
    bool active() const { return rank >= 0; }
    const char *title() const { return active() ? Profile::titleFor(rank) : ""; }
};

inline Reward earned(bool first, Medal medal) {
    const auto p = load();
    const bool promoted = first && p.rank > 0 && p.completed == Profile::thresholds[p.rank];
    return {p.rank, p.completed, p.next, first, promoted, medal};
}

inline bool saveBlue(int score, const std::string &file, Reward *reward = nullptr) {
    if (reward)
        *reward = {};
    std::error_code ec;
    if (score < 0 || score > 100 || !bluePicture(file) ||
        !std::filesystem::is_regular_file(std::filesystem::symlink_status(file, ec)))
        return false;
    const auto previous = readMission(true);
    const bool keep = previous.score > score ||
                      (previous.score == score && std::filesystem::is_regular_file(previous.file, ec));
    if (!keep && !trial::publish(bluePath, std::to_string(score) + " " + file + "\n"))
        return false;
    if (reward && award(score) != Medal::None)
        *reward = earned(!previous.completed(), award(score));
    return true;
}
inline bool saveTrain(int score, Reward *reward = nullptr) {
    if (reward)
        *reward = {};
    if (score < 0 || score > 100)
        return false;
    const auto previous = readMission(false);
    if (previous.score < score && !trial::publish(trainPath, std::to_string(score) + "\n"))
        return false;
    if (reward && award(score) != Medal::None)
        *reward = earned(!previous.completed(), award(score));
    return true;
}
} // namespace ik::passport
