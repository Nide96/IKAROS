// Use the common two-minute movement test without counting neighbouring
// districts that are now dispatched by the same runtime visitor.
namespace district {
using ik::onze_walks::firstSeed;
using ik::onze_walks::grades;
using ik::onze_walks::interval;
using ik::onze_walks::near;
using ik::onze_walks::ways;
inline void visit(bool paris, F eye, double seconds, float r, const paris_walk::Aircraft &drone,
                  auto callback) {
    ik::onze_walks::visit(paris, eye, seconds, r, drone, [&](const auto &p) {
        if (p.seed >= firstSeed && p.seed < firstSeed + std::size(ways) * interval)
            callback(p);
    });
}

// Check every adjacent 60 Hz simulation sample, including the instant
// when two walkers exchange priority or an opposite window becomes closer.
inline void checkPromenadeFrames() {
    struct Frame {
        F at, forward;
        float gaze;
    };
    constexpr unsigned existing = 17;
    constexpr unsigned visitors = 294;
    std::array<Frame, visitors> previous{};
    float maxStride = 0.f, maxTurn = 0.f, maxGaze = 0.f;
    unsigned children = 0, couriers = 0, bags = 0, transitions = 0;
    for (unsigned tick = 0; tick < 120 * 60; ++tick) {
        unsigned n = 0;
        visit(true, {6500.f, 11.f, 410.f}, tick / 60., 540.f, {}, [&](const auto &p) {
            if ((p.seed - firstSeed) / interval < existing)
                return;
            Frame now{p.place.point, p.place.forward, p.place.manner.gaze};
            auto &prior = previous.at(n++);
            if (tick) {
                float chord = glm::distance(prior.at, now.at);
                float turn = glm::degrees(acosf(std::clamp(glm::dot(prior.forward, now.forward), -1.f, 1.f)));
                float gaze = glm::degrees(std::abs(now.gaze - prior.gaze));
                if (!(chord < .04f && turn < 12.f && gaze < 9.f))
                    throw std::runtime_error("Abrupt stride, turn or gaze on Charonne or Lappe");
                maxStride = std::max(maxStride, chord);
                maxTurn = std::max(maxTurn, turn);
                maxGaze = std::max(maxGaze, gaze);
                ++transitions;
            } else {
                children += p.role == city_walks::Role::Youth;
                couriers += p.role == city_walks::Role::Courier;
                bags += p.carriesBag;
            }
            prior = now;
        });
        if (n != visitors)
            throw std::runtime_error("Missing visitor on Charonne or Lappe");
    }
    std::cout << "Charonne and Lappe, " << transitions << " adjacent samples at 60 Hz, "
              << "max stride " << maxStride << " m, turn " << maxTurn << " deg, gaze " << maxGaze << " deg, "
              << children << " children, " << couriers << " couriers, " << bags << " bags\n";
}
} // namespace district
