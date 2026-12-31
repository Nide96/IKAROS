#pragma once
#include "mystery_records.hpp"
#include "passport_train.hpp"
#include <cerrno>
#include <chrono>
#include <fcntl.h>
#include <sys/file.h>
#include <thread>
#include <unistd.h>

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

// The original achievement is a fixed collection. Photos use their persistent
// journal indices, races use route keys (the menu may reorder them).
inline constexpr int acePhotos = 50;
inline constexpr std::array<std::string_view, 19> aceRoutes{
    "rivoli-v1", "iena-v1", "etoile-v1", "quay-v1", "swan-v1", "grandcerf-v1", "bourg-v1",
    "panoramas-v1", "jouffroy-v1", "verdeau-v1", "vivienne-v1", "colbert-v1", "brady-v1",
    "caire-v1", "vero-v1", "prado-v1", "verrieres-sport-v1", "ventre-sport-v1", "sentier-sport-v1"};
inline bool aceRoute(int id) {
    return std::find(aceRoutes.begin(), aceRoutes.end(), cityTrials.at(id).key) != aceRoutes.end();
}

struct Profile {
    std::array<Entry, mystery::places.size()> photos{};
    std::array<Entry, cityTrials.size()> trials{};
    Entry blue, train, lastTrain;
    static constexpr int total = int(mystery::places.size() + cityTrials.size()) + 3;
    static constexpr std::array thresholds{0, 1, 5, 12, 25, total};
    static constexpr std::array insignia{0xb3cadcu, 0x58fbc8u, 0x72cdffu, 0xc4a4ffu, 0xff947bu, 0xffcf54u};
    static_assert(insignia.size() == thresholds.size());
    static constexpr int ace = int(thresholds.size()) - 1;
    int missingRaces = int(aceRoutes.size()), missingOther = acePhotos + 2;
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
inline Entry readLastTrain() {
    Entry e;
    e.score = LastTrain::load().score;
    e.medal = award(e.score);
    return e;
}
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
        if (id < acePhotos && e.completed())
            --p.missingOther;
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
        if (aceRoute(id))
            --p.missingRaces;
        ++p.races;
        count(e);
    }
    p.blue = readMission(true);
    p.train = readMission(false);
    count(p.blue);
    count(p.train);
    p.lastTrain = readLastTrain();
    count(p.lastTrain);
    p.missingOther -= p.blue.completed() + p.train.completed();
    for (int i = 1; i < Profile::ace; ++i)
        if (p.completed >= Profile::thresholds[i])
            p.rank = i;
    if (!p.missingOther && !p.missingRaces) {
        p.rank = Profile::ace;
        p.next = 0;
    } else if (p.rank + 1 == Profile::ace) {
        p.next = p.completed + p.missingOther + p.missingRaces;
    } else {
        p.next = Profile::thresholds[p.rank + 1];
    }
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

inline Reward earned(bool first, Medal medal, bool aceObjective = true) {
    const auto p = load();
    const bool promoted = first && p.rank > 0 &&
                          (p.rank == Profile::ace ? aceObjective : p.completed == Profile::thresholds[p.rank]);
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
// Keep the original Flying Ace collection unchanged. A new challenge may
// earn an intermediate rank, never a second promotion for a returning ace.
inline bool saveLastTrain(const LastTrain &run, LastTrain &best, Reward &reward, bool *improved = nullptr) {
    reward = {};
    if (improved)
        *improved = false;
    if (!run.valid())
        return false;
    // Two games can finish on the same profile. Lock a stable sibling, as
    // publish() replaces the record's inode between comparison and commit.
    std::error_code ec;
    std::filesystem::create_directories("local", ec);
    if (ec)
        return false;
    struct Lock {
        int fd = ::open("local/derniere-rame.lock", O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
        ~Lock() { if (fd >= 0) ::close(fd); }
        bool acquire() const {
            // A suspended instance must not freeze the result screen.
            using Clock = std::chrono::steady_clock;
            const auto deadline = Clock::now() + std::chrono::milliseconds(250);
            do {
                if (::flock(fd, LOCK_EX | LOCK_NB) == 0)
                    return true;
                if (errno != EWOULDBLOCK && errno != EAGAIN && errno != EINTR)
                    return false;
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            } while (Clock::now() < deadline);
            return false;
        }
    } lock;
    if (lock.fd < 0 || !lock.acquire())
        return false;
    auto previous = LastTrain::load();
    const int score = previous.score;
    if (run.score > score) {
        // Never overwrite an unreadable or newer-format record. In particular
        // a temporary read failure must not downgrade an existing best.
        if (!trial::publish(lastTrainPath, run.encode(), score >= 0))
            return false;
        best = run;
        if (improved)
            *improved = true;
    } else {
        best = std::move(previous);
    }
    ::flock(lock.fd, LOCK_UN); // Do not hold the lock while reading the rest of the passport.
    if (award(run.score) != Medal::None)
        reward = earned(award(score) == Medal::None, award(run.score), false);
    return true;
}
} // namespace ik::passport
