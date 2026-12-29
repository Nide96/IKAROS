#pragma once
#include "trial_reference.hpp"
#include "endurance.hpp"
#include "gpu/pilot.hpp"

namespace ik::gpu::long_flight {
// The simulation always consumes the same sticks at the same tick, even
// when a render boundary falls halfway through a command or after a stall.
struct Runner {
    endurance::Controller controller;
    int tick = 0;
    Sticks command{};
    double metres = 0.;
    std::array<int, 2> inverted{};
    explicit Runner(Pilot &p, const endurance::Route &r) : controller(r) {
        if (p.demo || p.f.paris != r.paris() || p.alpine() != (r.site == endurance::Chalet) || !p.traffic)
            throw std::invalid_argument("Carte incorrecte pour le vol prolongé");
        p.weather = r.weather;
        p.lighting = r.light;
        p.hud = true;
        p.f = controller.begin(p.f.c);
        p.selectCamera(1);
        p.advanceSticks({}, 0);
    }
    void advance(Pilot &p, int end) {
        if (end < tick || end > endurance::ticks)
            throw std::invalid_argument("Horloge du vol prolongé invalide");
        while (tick < end) {
            if (!(tick % 8))
                command = controller.control(p.f, tick);
            const int count = std::min(end - tick, 8 - tick % 8);
            const V previous = p.f.a.p;
            p.advanceSticks(command, count);
            metres += glm::distance(previous, p.f.a.p);
            tick += count;
            controller.check(p.f, tick);
            if ((p.f.a.q * up).y < -.5)
                inverted[tick * step < controller.route.flip ? 0 : 1] += count;
        }
    }
};

// Independently integrate an opponent at a different pitch. This is
// entirely in memory. There is no import from or save to the player folder.
inline Sticks raceSticks(const Flight &f, double pitch) {
    const auto &track = f.rush.route();
    if (track.circuit())
        return referenceCircuit(f, pitch);
    if (track.bent())
        return referenceTurn(f, pitch);
    const V delta = track.gates[f.rush.next] - f.a.p;
    if (f.rush.inGallery())
        return {clamp(.24 * delta.y - .074 * f.a.v.y, -.32, .32), 0., 0., pitch};
    const double roll = .12 * glm::dot(delta, track.right()) - .035 * glm::dot(f.a.v, track.right());
    return {clamp(.38 * delta.y - .077 * f.a.v.y, -.75, .75), 0., clamp(roll, -.65, .65), pitch};
}
// Match the inspection runs to their city, independently of the order of the
// time trials in saved profiles. Each challenge is inspected exactly once.
inline std::span<const int> trialsFor(endurance::Site site) {
    static constexpr int rivoli[]{0, 5, 6, 10, 11, 14, 17, 18, 19, 20}, seine[]{1}, north[]{2, 7, 8, 9, 12, 13, 15, 16}, perth[]{3, 4};
    switch (site) {
    case endurance::RivoliStreet:
        return rivoli;
    case endurance::Iena:
        return seine;
    case endurance::Parvis:
        return north;
    case endurance::Quay:
        return perth;
    case endurance::Chalet:
        return {};
    }
    throw std::invalid_argument("Unknown endurance route");
}
inline void race(Pilot &p, int id, const auto &capture) {
    Flight opponent;
    opponent.c = p.f.c;
    opponent.launchTrial(id);
    Log log;
    Sticks input{};
    for (int i = 0; i < 240 * 480 && !opponent.done && !opponent.crashed && !opponent.drillMiss; ++i) {
        if (!(i % 8))
            input = raceSticks(opponent, .94);
        opponent.tick(input);
        log.push(opponent, input);
    }
    auto ghost = trial::fromLog(log, id, opponent.rush.split);
    if (!opponent.rush.complete() || !ghost)
        throw std::runtime_error("Fantôme de contrôle incomplet");
    p.lighting = 1;
    p.weather = 0;
    p.startTrial(id, 0, false);
    p.race.ghost = trial::Imported;
    p.race.imported = std::move(*ghost);
    p.race.reference = p.race.imported.split;
    capture(0);
    bool seen = false;
    for (int i = 0; i < 240 * 60 && !p.trialFinished(); ++i) {
        p.advanceTrial(raceSticks(p.f, .74), 8);
        if (!seen && p.f.rush.next == 2 && p.ghostPose()) {
            capture(1);
            seen = true;
        }
    }
    if (!seen || !p.f.done || !p.f.rush.complete() || !p.race.assisted || p.race.saved || p.race.record ||
        p.race.userFlight() || p.race.medal != Medal::None)
        throw std::runtime_error("Validation du défi interrompue");
    capture(2);
}
} // namespace ik::gpu::long_flight
