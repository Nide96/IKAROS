#pragma once
#include "gpu/endurance_flight.hpp"

namespace ik::gpu::long_flight {
// Untimed inspection only. Produce a complete reference and a deliberately
// wide approach to gate 3 using the ordinary controller and crossing judge.
// The scripted trial stays unranked and never opens a player profile.
inline void inspectReview(Pilot &p, const auto &capture) {
    const int id = trialAt(0, 0);
    Flight reference;
    reference.c = p.f.c;
    reference.launchTrial(id);
    Log log;
    Sticks input;
    for (int i = 0; i < 30 * 480 && !reference.done && !reference.crashed && !reference.drillMiss; ++i) {
        if (!(i % 8))
            input = raceSticks(reference, .94);
        reference.tick(input);
        log.push(reference, input);
    }
    auto best = trial::fromLog(log, id, reference.rush.split);
    if (!reference.done || !best)
        throw std::runtime_error("Référence d’Iéna incomplète");

    // A transient display session holds the synthetic best. Only substitute
    // it for the still image, never while advancing the flight or saving data.
    TrialSession display;
    display.personal.best = std::move(*best);
    display.reference = display.personal.best.split;
    p.startTrial(id, 0, false);
    bool seen = false;
    FailureReplay clip;
    for (int i = 0; i < 30 * 480 && !p.trialFinished(); ++i) {
        if (!(i % 8)) {
            input = raceSticks(p.f, .74);
            if (p.f.rush.next == 2)
                input.roll = clamp(input.roll + .36, -.65, .65);
            clip.seed(p.f, input, F2(0));
        }
        const V before = p.f.a.p;
        p.advanceTrial(input, 1);
        // Feed an explicit preview buffer. Scripted inputs must never
        // activate the automatic replay of the actual pilot.
        clip.record(p.f, input, F2(0), before, 0.);
        if (seen || p.f.rush.next != 1)
            continue;
        const auto pace = display.pace(p.f);
        const auto ghost = display.pose(p.f);
        if (!pace || !ghost || pace->kind != trial::Pace::Distance || pace->delta < 3. || pace->delta > 6.)
            continue;
        const F direction = glm::normalize(F(ghost->p) - p.eye);
        if (glm::dot(direction, p.dir) < .82f)
            continue;
        std::swap(p.race, display);
        capture("arche-5");
        std::swap(p.race, display);
        seen = true;
    }
    if (!seen || !p.f.drillMiss || !clip.pending() || clip.info.gate != 3 || clip.info.offset <= 0. ||
        p.replay.available() || p.race.userFlight() || !p.race.assisted || p.race.saved || p.race.record)
        throw std::runtime_error("Comparaison ou diagnostic d’Iéna manquant");

    clip.advance(0.);
    clip.advance(clip.duration() - .46);
    p.replay = std::move(clip);
    p.advance(0.);
    if (!p.replay.playing() || !p.f.drillMiss || p.renderFlight().rush.next != 2)
        throw std::runtime_error("Relecture d’Iéna interrompue");
    capture("arche-6");
    const double contact = p.f.flying;
    if (!p.replay.control(SDLK_RIGHT))
        throw std::runtime_error("Avance de la relecture indisponible");
    p.advance(.2);
    if (!p.replay.held() || p.f.flying != contact ||
        std::abs(p.replay.duration() - p.replay.position() - .21) > 1.e-6)
        throw std::runtime_error("Arrêt sur image instable");
    capture("pause");

    // Generate a second complete flight, still unranked. Swap only the
    // result card during readback. Neither example owns a writable profile.
    p.startTrial(id, 0, false);
    for (int i = 0; i < 30 * 480 && !p.trialFinished(); i += 8)
        p.advanceTrial(raceSticks(p.f, .74), 8);
    if (!p.f.done || !p.f.rush.complete() || p.race.userFlight() || !p.race.assisted ||
        p.race.record || p.race.saved)
        throw std::runtime_error("Second vol d’Iéna incomplet");
    if (trial::total(p.f.rush.split) <= display.personal.best.seconds())
        throw std::runtime_error("Temps de référence non comparable");
    TrialSession first;
    first.personal.best.course = id;
    first.personal.best.split = p.f.rush.split;
    first.record = true;
    first.medal = display.medal = p.f.rush.route().medals.award(p.f.rush.elapsed(p.f.flying));
    display.personal.previous = display.personal.best.split;
    for (auto *card : {&first, &display}) {
        std::swap(p.race, *card);
        capture(card == &first ? "premier" : "secteurs");
        std::swap(p.race, *card);
    }
}
} // namespace ik::gpu::long_flight
