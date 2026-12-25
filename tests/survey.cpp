// Actual Acro controller + Paris collision mesh. This test has no renderer.
// The camera checks use a cone, so do not prove every pixel is unoccluded.
#include "survey_tour.hpp"
#include <iostream>
#include <set>

using namespace ik;
using namespace ik::survey;

namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
struct Check {
    double horizontal = 1.e9, at = 0.;
    int images = 0;
};
} // namespace
int main() try {
    std::set<unsigned> ids;
    double then = -1.;
    for (const auto &place : stops) {
        require(ids.insert(place.id).second && place.name[0] && place.crossing > then,
                "Invalid or repeated landmark");
        then = place.crossing;
    }
    require(ids.size() == 64 && ids.count(71) && ids.count(101) && ids.count(100), "Missing stop");
    Tour tour;
    auto f = Tour::launch();
    std::array<Check, Tour::count> checks{};
    auto last = f.a.p;
    size_t i = 0;
    double length = 0, speed = 0;
    int frames = 0;
    while (!tour.done()) {
        const auto start = tour.ticks();
        tour.advance(f);
        const auto dt = tour.ticks() - start;
        const double t = tour.seconds();
        ++frames;
        require(dt > 0 && dt <= 40 && (tour.done() || dt >= freestyle::ticks), "Playback cadence");
        require(f.paris && f.mode == ACRO && f.liveTraffic && f.continuousTraffic && !f.crashed &&
                    !f.grounded && !f.inWater() && f.a.rpm > 0 && glm::length(f.w) < 3.2 &&
                    std::abs(f.flying - t) < 1.e-6,
                "Unstable Acro flight");
        const auto p = f.a.p;
        const auto delta = glm::distance(last, p);
        require(delta < 26. * dt * step && parisBoundary(p).gap > 85., "Route discontinuity or boundary");
        speed = std::max(speed, glm::length(f.a.v));
        length += delta;
        last = p;
        while (i < tour.count && t > stops[i].crossing + 3.)
            ++i;
        if (i < tour.count && std::abs(t - stops[i].crossing) < 3.) {
            const double distance = horiz(stops[i].ground - p);
            if (distance < checks[i].horizontal) {
                checks[i].horizontal = distance;
                checks[i].at = t;
            }
        }
        const auto &place = stops[tour.index()];
        const auto ray = place.focus - p;
        const auto range = glm::length(ray);
        if (tour.caption() && range < 130. && glm::dot(freestyle::lens(f), ray) > range * std::cos(pi / 6.))
            ++checks[tour.index()].images;
    }
    int least = frames;
    double worst = 0;
    for (size_t j = 0; j < checks.size(); ++j) {
        const auto &test = checks[j];
        if (test.horizontal >= 2. && test.horizontal < 100.)
            std::cerr << "Distant: " << stops[j].name << " " << test.horizontal << '\n';
        if (test.images < 36 || test.horizontal >= 2.)
            throw std::runtime_error(std::string("Missed view ") + stops[j].name + " (" +
                                     std::to_string(test.images) + " frames, " +
                                     std::to_string(test.horizontal) + " m)");
        least = std::min(least, test.images);
        worst = std::max(worst, test.horizontal);
    }
    require(length > 45500 && length < 48000 && speed < 25., "Tour length or speed");
    require(tour.ticks() == 2159 * 480 && frames > 40000 && frames < 60000, "Incomplete traversal");
    std::cout << checks.size() << " stops, " << tour.ticks() << " ticks, " << frames << " frames, "
              << frames / 60. << " s at 60 Hz, " << length << " m, "
              << "max horizontal distance " << worst << " m, min " << least << " captioned views\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
