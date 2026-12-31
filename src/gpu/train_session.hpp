#pragma once
#include "passport.hpp"
#include "train_follow.hpp"

namespace ik::gpu {
struct TrainSession {
    passport::Reward reward;
    train::Mission mission;
    bool enabled = false, waiting = false, reference = false;
    bool launched = false, improved = false, recordError = false, reviewing = false;
    double cursor = 0.;
    passport::LastTrain current, best;
    void start(bool active, bool elevated = false) {
        *this = {};
        enabled = waiting = active;
        mission.elevated = elevated;
    }

    // A restart keeps the best take for immediate review, while clearing
    // all tentative credit and the previous attempt's input state.
    void restart() {
        const bool elevated = mission.elevated;
        auto keep = std::move(best);
        const bool menu = launched;
        start(enabled, elevated);
        best = std::move(keep);
        launched = menu;
    }

    void recordPose(const Flight &f) {
        auto &frames = current.frames;
        if (frames.empty())
            frames.reserve(passport::LastTrain::count);
        if (frames.size() < passport::LastTrain::count &&
            (f.flying + 1.e-8 >= double(frames.size()) / passport::LastTrain::hz ||
             f.flying + 1.e-8 >= mission.endTime()))
            frames.push_back({f.flying, f.a.p, f.a.q});
    }

    bool finish(bool persist) {
        if (!enabled || reference || !mission.elevated || !mission.done || mission.interrupted() ||
            reviewing || current.score >= 0)
            return false;
        current.score = mission.score.total();
        if (persist) {
            recordError = !passport::saveLastTrain(current, best, reward, &improved);
            return !recordError;
        }
        // An inspection flight exercises the same full recording in memory.
        // No real profile is read or written on this path.
        if (!current.valid())
            return false;
        improved = current.score > best.score;
        if (improved)
            best = current;
        return true;
    }

    bool reviewable() const { return mission.elevated && (waiting || mission.done) && !best.frames.empty(); }
    double duration() const { return best.frames.empty() ? 0. : best.frames.back().t; }
    void seek(Flight &shown) const {
        const auto &frames = best.frames;
        const size_t i = std::min(frames.size() - 2, size_t(cursor * passport::LastTrain::hz));
        const auto &a = frames[i], &b = frames[i + 1];
        const double part = std::clamp((cursor - a.t) / (b.t - a.t), 0., 1.);
        shown.a.p = glm::mix(a.p, b.p, part);
        shown.a.v = (b.p - a.p) / (b.t - a.t);
        shown.a.q = glm::normalize(glm::slerp(a.q, b.q, part));
        shown.t = shown.flying = cursor;
    }
};
} // namespace ik::gpu
