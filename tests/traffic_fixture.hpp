#pragma once
#include "paris_traffic.hpp"

// Flat, straight two-second stretch in the live Perth network. Keep the
// impact setup independent of file order and the legacy IKS road segments.
inline ik::ParisTraffic::Pose perthTestCar(double seconds) {
    using namespace ik;
    const F reference(1654.72f, 13.1504f, -747.021f);
    F predicted = reference + F(-7.28f, -.005f, -.884f) * float(seconds - .5);
    int count = 0;
    ParisTraffic::Pose chosen{};
    perthTraffic().visit(predicted, seconds, .55f, [&](const auto &pose, float) {
        chosen = pose;
        ++count;
    });
    if (count != 1 || chosen.variant != 8 || chosen.parked)
        throw std::runtime_error("Missing car on the Perth impact test straight");
    return chosen;
}
