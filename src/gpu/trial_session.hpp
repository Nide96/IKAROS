#pragma once
#include "passport.hpp"
#include "trial_log.hpp"

namespace ik::gpu {
// The judge and all timed data belong to Flight. This adapter only records
// the tick stream and shares the existing Blackbox and local ghost formats.
struct TrialSession {
    passport::Reward reward;
    trial::Personal personal;
    trial::Ghost imported;
    trial::Splits reference{};
    Log log;
    int ghost = trial::Own;
    Medal medal = Medal::None;
    bool record = false, stored = true, saved = false, assisted = false;
    bool exported = false, exportFailed = false;

    void begin(const Flight &f, bool manual, bool practice = false) {
        int choice = ghost;
        *this = {};
        ghost = choice;
        interactive = manual;
        log.assisted = assisted = !interactive || practice || f.rush.first != 0;
        if (interactive) {
            const int course = f.rush.course;
            personal.load(course);
            if (ghost == trial::Imported)
                trial::read(trial::name(course, false), imported, course);
        }
        if (const auto *pace = rival(f))
            reference = pace->split;
    }

    bool userFlight() const { return interactive; }

    // Programmed control inputs must never change a player's Blackbox,
    // sectors or high score, even if injected into a manual flight.
    void scripted() {
        reward = {};
        interactive = false;
        log.assisted = assisted = true;
    }

    const trial::Ghost *rival(const Flight &f) const {
        if (!f.rush.active || ghost == trial::Off)
            return nullptr;
        const auto &pace = ghost == trial::Imported ? imported : personal.best;
        return pace.course == f.rush.course && !pace.frames.empty() ? &pace : nullptr;
    }

    std::optional<trial::Frame> pose(const Flight &f) const {
        const auto *pace = rival(f);
        if (!pace || f.rush.start < 0. || f.crashed || f.drillMiss || f.done)
            return {};
        double t = f.rush.elapsed(f.flying);
        for (int i = 0; i < f.rush.first; ++i)
            t += pace->split[i];
        return pace->at(t);
    }

    std::optional<trial::Pace> pace(const Flight &f) const {
        if (closed || f.crashed || f.drillMiss || f.done || f.mode != SPORT)
            return {};
        return trial::pace(f.rush, f.a.p, f.flying, rival(f), assisted || log.assisted);
    }

    void sample(const Flight &f, const Sticks &u) {
        if (closed)
            return;
        if (f.mode != SPORT)
            log.assisted = assisted = true;
        // Every sixteenth physics tick plus both sides of each crossing,
        // even at frame rates which do not divide 480 Hz evenly.
        log.push(f, u, f.drillMiss);
        if (f.crashed || f.done || f.drillMiss)
            finish(f);
    }

    void finish(const Flight &f) {
        if (closed || !f.rush.active)
            return;
        closed = true;
        if (const auto *pace = rival(f))
            reference = pace->split;
        if (!interactive)
            return;
        if (eligible(f)) {
            const double seconds = f.rush.elapsed(f.flying);
            medal = f.rush.route().medals.award(seconds);
            auto run = trial::fromLog(log, f.rush.course, f.rush.split);
            if (run) {
                record = personal.best.frames.empty() || run->seconds() < personal.best.seconds();
                stored = personal.consider(std::move(*run), true);
                record = record && stored;
                if (stored)
                    reward = passport::earned(trial::total(personal.previous) == 0., medal,
                                               passport::aceRoute(f.rush.course));
            } else
                stored = false;
        }
        if (log.frames.size() > 1) {
            std::error_code ec;
            std::filesystem::create_directories("runs", ec);
            try {
                saved = !ec && log.save(f, Training{}, f.freeFly);
            } catch (const std::filesystem::filesystem_error &) {
                // Looking up a free Blackbox filename can fail in a locked
                // directory even if the directory itself already exists.
                saved = false;
            }
        }
    }

    void share(const Flight &f) {
        if (!closed || !eligible(f) || exported)
            return;
        Record result;
        result.perth = f.perth;
        result.paris = f.paris;
        result.result = "passed";
        result.trial = f.rush.course;
        result.split = f.rush.split;
        result.raceSeconds = f.rush.elapsed(f.flying);
        exported = !trial::exportFile(log, result).empty();
        exportFailed = !exported;
    }

  private:
    bool interactive = false, closed = false;
    bool eligible(const Flight &f) const {
        return interactive && !assisted && !log.assisted && f.rush.active && !f.rush.first &&
               f.rush.complete() && f.done && !f.crashed && !f.drillMiss && f.mode == SPORT;
    }
};
} // namespace ik::gpu
