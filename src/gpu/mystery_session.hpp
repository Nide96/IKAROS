#pragma once
#include "passport.hpp"
#include "mystery.hpp"

namespace ik::gpu {
struct MysterySession {
    passport::Reward reward;
    static constexpr int count = int(mystery::places.size());
    mystery::Mission mission;
    bool request = false, result = false, error = false, recordError = false, improved = false;
    // The flight journal reads the profile once. Never open files from the HUD.
    std::array<bool, count> visited{};
    std::array<int, count> usedHints{};
    int cursor = -1, suggested = -1;
    bool restorePause = false;

    bool active() const { return mission.active; }
    bool credited() const { return result && !recordError && mission.ready(); }
    int progress() const { return int(std::count(visited.begin(), visited.end(), true)); }
    bool browsing() const { return cursor >= 0; }
    int guidance(int id) const {
        return mission.level - (id == mission.id ? mission.hints : usedHints.at(id));
    }
    void record(const std::string &file) {
        reward = {};
        improved = recordError = false;
        if (mission.ready()) {
            const bool first = !mystery::discovered(mission.id);
            recordError = !mystery::save(mission.id, mission.level, mission.score.total(),
                                         mission.effectiveLevel() + 1, file, improved);
            if (!recordError) {
                visited[mission.id] = true;
                reward = passport::earned(first, passport::award(mission.score.total()),
                                          mission.id < passport::acePhotos);
            }
        }
    }
    void start(int id, int level) {
        *this = {};
        if (id < 0)
            return;
        mission.start(id, level);
        for (int i = 0; i < count; ++i)
            visited[i] = mystery::discovered(i);
    }
    // Preserve the cost of each clue even when revisiting a card later in the same flight.
    void select(int id) {
        reward = {};
        usedHints[mission.id] = mission.hints;
        mission.start(id, mission.level);
        mission.hints = usedHints[id];
        request = result = error = recordError = improved = restorePause = false;
        cursor = suggested = -1;
    }
    void retry() {
        if (active())
            select(mission.id);
    }
    void finish(V position) {
        result = true;
        suggested = -1;
        if (!credited())
            return;
        // Never leak location by ordering the unaided puzzles by distance.
        double nearest = 0.;
        for (int step = 1; step < count; ++step) {
            const int id = (mission.id + step) % count;
            if (visited[id])
                continue;
            const double distance = glm::distance(position, mystery::places[id].eye);
            if (suggested < 0 || distance < nearest) {
                nearest = distance;
                suggested = id;
            }
            if (mission.level == 2)
                break;
        }
    }
    void browse(bool paused) {
        restorePause = paused;
        cursor = suggested >= 0 ? suggested : mission.id;
    }
    void move(int direction) { cursor = (cursor + direction + count) % count; }
};
} // namespace ik::gpu
