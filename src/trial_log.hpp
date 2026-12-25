#pragma once
#include "blackbox.hpp"
#include "trial_ghost.hpp"

namespace ik::trial {
inline bool eligible(const Record &r) {
    return r.trial >= 0 && r.trial < int(cityTrials.size()) && r.perth &&
           r.paris == (cityTrials[r.trial].map == 0) && r.result == "passed" && !r.assisted &&
           !r.firstSector && std::abs(r.raceSeconds - total(r.split)) < 1.e-6;
}
inline std::optional<Ghost> fromLog(const Log &log, int course, Splits split) {
    if (log.assisted || !log.perth || course < 0 || course >= int(cityTrials.size()) ||
        log.paris != (cityTrials[course].map == 0) || log.frames.size() < 4 ||
        log.frames.size() > maxFrames ||
        std::any_of(log.frames.begin(), log.frames.end(), [](const Sample &s) { return s.mode != SPORT; }))
        return {};
    Ghost g;
    g.course = course;
    g.split = split;
    const auto &track = cityTrials[course];
    // Omit waiting at the start. Keep one sample just before the first gate.
    auto start = log.frames.begin();
    for (auto it = start; it != log.frames.end(); ++it) {
        if (glm::dot(it->a.p - track.gates.front(), track.forward) >= 0.)
            break;
        start = it;
    }
    for (auto it = start; it != log.frames.end(); ++it) {
        g.frames.push_back({it->t - start->t, it->a.p, it->a.q});
    }
    if (!g.validate())
        return {};
    return g;
}

inline fs::path exportFile(const Log &log, const Record &r) {
    if (!eligible(r))
        return {};
    auto ghost = fromLog(log, r.trial, r.split);
    if (!ghost)
        return {};
    std::string base = std::string(cityTrials[r.trial].key) + "-";
    const auto directory = fs::path("runs/partage");
    auto first = std::chrono::duration_cast<std::chrono::milliseconds>(
                     std::chrono::system_clock::now().time_since_epoch())
                     .count();
    auto text = encode(*ghost);
    for (int i = 0; i < 10; ++i) {
        auto path = directory / (base + std::to_string(first + i) + ".ikg");
        if (publish(path, text, false))
            return path;
        std::error_code ec;
        if (!fs::exists(path, ec))
            break;
    }
    return {};
}
} // namespace ik::trial
