#pragma once
#include "city_trials.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <optional>
#include <sstream>
#include <unistd.h>

// This format carries a reference flight, never a score to import. Only poses,
// the versioned course key and gate times cross the boundary between players.
namespace ik::trial {
using Splits = std::array<double, 3>;
namespace fs = std::filesystem;
constexpr size_t maxFrames = 36000, maxBytes = 8 * 1024 * 1024;
struct Frame {
    double t;
    V p;
    Q q;
};

inline double total(const Splits &s) {
    return s[0] + s[1] + s[2];
}
struct Ghost {
    int course = -1;
    Splits split{};
    std::vector<Frame> frames;
    std::array<double, 4> gate{};
    double seconds() const { return total(split); }

    bool validate() {
        if (course < 0 || course >= int(cityTrials.size()) || frames.size() < 4 ||
            frames.size() > maxFrames ||
            !std::all_of(split.begin(), split.end(), [](double s) { return s > 0. && s < 1200.; }))
            return false;
        TrialClock clock;
        clock.begin(course);
        const auto &track = clock.route();
        if (frames.front().t != 0. || glm::dot(frames.front().p - track.gates.front(), track.forward) >= 0.)
            return false;
        for (size_t i = 0; i < frames.size(); ++i) {
            auto &a = frames[i];
            const V offset = a.p - track.gates.front();
            if (!(a.t >= 0. && a.t <= 1200.) || !(std::abs(glm::length(a.q) - 1.) < .001) ||
                !(glm::length(offset) <= track.length() + 180.) || !(a.p.y >= 0. && a.p.y < 240.) ||
                std::abs(glm::dot(offset, track.right())) > track.halfWidth ||
                glm::dot(offset, track.forward) < -3.8)
                return false;
            a.q = glm::normalize(a.q);
            if (!i)
                continue;
            const auto &prev = frames[i - 1];
            double dt = a.t - prev.t;
            if (!(dt > 0. && dt <= .034) || glm::distance(prev.p, a.p) > 85. * dt + .001 || clock.complete())
                return false;
            const int next = clock.next;
            if (clock.advance(prev.p, a.p, a.t, dt))
                return false;
            if (next != clock.next)
                gate[next] = clock.last;
        }
        if (!clock.complete())
            return false;
        // The Blackbox normally samples at 30 Hz. Allow small interpolation
        // differences in older logs, never replace official 480 Hz splits.
        for (int i = 0; i < 3; ++i)
            if (std::abs(clock.split[i] - split[i]) > .004)
                return false;
        return true;
    }

    // Map race time onto each recorded segment, independently of the delay on
    // the launch pad. Only the renderer consumes the returned pose.
    std::optional<Frame> at(double t) const {
        if (frames.empty() || !(t >= 0. && t <= seconds()))
            return {};
        int sector = 0;
        double elapsed = t;
        while (sector < 2 && elapsed > split[sector])
            elapsed -= split[sector++];
        double time = glm::mix(gate[sector], gate[sector + 1], clamp(elapsed / split[sector], 0., 1.));
        auto b = std::lower_bound(frames.begin(), frames.end(), time,
                                  [](const Frame &f, double when) { return f.t < when; });
        if (b == frames.begin())
            return frames.front();
        if (b == frames.end())
            return frames.back();
        const auto &a = *(b - 1);
        double part = (time - a.t) / (b->t - a.t);
        return Frame{t, glm::mix(a.p, b->p, part), glm::slerp(a.q, b->q, part)};
    }
};

inline fs::path name(int id, bool personal) {
    auto base = std::string(cityTrials.at(id).key) + "-sport-clean";
    return personal ? fs::path("local/defis") / (base + ".ikpb")
                    : fs::path("local/fantomes") / (base + ".ikg");
}

inline std::string encode(const Ghost &ghost, const Splits *personal = nullptr) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::setprecision(17) << (personal ? "IKAROS-PB" : "IKAROS-GHOST") << " 1 "
        << cityTrials.at(ghost.course).key << " SPORT clean\n";
    if (personal)
        out << (*personal)[0] << ' ' << (*personal)[1] << ' ' << (*personal)[2] << '\n';
    out << ghost.split[0] << ' ' << ghost.split[1] << ' ' << ghost.split[2] << ' ' << ghost.seconds() << ' '
        << ghost.frames.size() << '\n';
    for (const auto &f : ghost.frames)
        out << f.t << ' ' << f.p.x << ' ' << f.p.y << ' ' << f.p.z << ' ' << f.q.w << ' ' << f.q.x << ' '
            << f.q.y << ' ' << f.q.z << '\n';
    return out.str() + "END\n";
}

// Validate in a temporary object. A bad external file cannot replace the
// current opponent, and the personal file has a distinct mandatory header.
inline bool read(const fs::path &path, Ghost &destination, int course = -1, Splits *personal = nullptr) {
    std::error_code ec;
    if (!fs::is_regular_file(fs::symlink_status(path, ec)) || ec)
        return false;
    auto size = fs::file_size(path, ec);
    if (ec || size > maxBytes || size < 64)
        return false;
    std::ifstream file(path, std::ios::binary);
    std::string bytes(size, '\0');
    if (!file.read(bytes.data(), size) || file.peek() != EOF || !bytes.ends_with("\nEND\n"))
        return false;
    std::istringstream input(std::move(bytes));
    input.imbue(std::locale::classic());
    std::string magic, key, mode, assists, end;
    int version;
    if (!(input >> magic >> version >> key >> mode >> assists) || version != 1 || mode != "SPORT" ||
        assists != "clean" || magic != (personal ? "IKAROS-PB" : "IKAROS-GHOST"))
        return false;
    Ghost g;
    for (int i = 0; i < int(cityTrials.size()); ++i)
        if (key == cityTrials[i].key)
            g.course = i;
    if (g.course < 0 || (course >= 0 && course != g.course))
        return false;
    Splits best{};
    if (personal && !(input >> best[0] >> best[1] >> best[2]))
        return false;
    size_t count;
    double seconds;
    if (!(input >> g.split[0] >> g.split[1] >> g.split[2] >> seconds >> count) || count > maxFrames ||
        count > size / 16 || !(std::abs(g.seconds() - seconds) < 1.e-7))
        return false;
    g.frames.resize(count);
    for (auto &s : g.frames)
        if (!(input >> s.t >> s.p.x >> s.p.y >> s.p.z >> s.q.w >> s.q.x >> s.q.y >> s.q.z))
            return false;
    if (!(input >> end) || end != "END" || !(input >> std::ws).eof() || !g.validate())
        return false;
    if (personal) {
        for (int i = 0; i < 3; ++i)
            if (!(best[i] > 0. && best[i] <= g.split[i]))
                return false;
        *personal = best;
    }
    destination = std::move(g);
    return true;
}

// Write a sibling exclusively, then publish it with one filesystem operation.
// Exports use a fresh name, so re-exporting never truncates the previous file.
inline bool publish(const fs::path &path, const std::string &bytes, bool replace = true) {
    std::error_code ec;
    if (!path.parent_path().empty())
        fs::create_directories(path.parent_path(), ec);
    if (ec || bytes.size() > maxBytes)
        return false;
    auto tmp = path;
    tmp += "." + std::to_string(getpid()) + ".tmp";
    FILE *f = std::fopen(tmp.c_str(), "wbx");
    if (!f)
        return false;
    bool ok = std::fwrite(bytes.data(), 1, bytes.size(), f) == bytes.size();
    if (std::fclose(f) == 0 && ok) {
        if (replace)
            fs::rename(tmp, path, ec);
        else
            fs::create_hard_link(tmp, path, ec);
        if (!ec && replace)
            return true;
        ok = !ec;
    } else
        ok = false;
    fs::remove(tmp, ec);
    return ok;
}

inline bool importFile(const fs::path &file, int &course) {
    Ghost g;
    if (file.extension() != ".ikg" || !read(file, g) || !publish(name(g.course, false), encode(g)))
        return false;
    course = g.course;
    return true;
}

struct Personal {
    Ghost best;
    Splits sectors{};
    void load(int id) {
        *this = {};
        read(name(id, true), best, id, &sectors);
    }
    bool consider(Ghost run, bool persist) {
        bool better = best.frames.empty() || run.seconds() < best.seconds();
        bool changed = better;
        for (int i = 0; i < 3; ++i)
            if (sectors[i] == 0 || run.split[i] < sectors[i]) {
                sectors[i] = run.split[i];
                changed = true;
            }
        if (better)
            best = std::move(run);
        return !changed || !persist || publish(name(best.course, true), encode(best, &sectors));
    }
};
} // namespace ik::trial
