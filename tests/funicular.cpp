// Off-line. Exercise the actual streamed bed, both moving shells, carried
// velocity, dense mesh and inactive culling without making a graphics context.
#include "sim.hpp"
#include "mesh.hpp"
#include <iostream>

using namespace ik;
int main() try {
    using namespace ik::funicular;
    auto check = [](bool pass, const char *why) {
        if (!pass)
            throw std::runtime_error(why);
    };
    const auto &land = perthMap(true);
    int stops = 0, passing = 0, positions = 0;
    for (int tick = 0; tick < 2 * 110 * 8; ++tick) {
        double seconds = tick / 8.;
        const auto west = cabin(0, seconds), east = cabin(1, seconds);
        check(glm::distance(west.center, east.center) > 5.63, "Two cars share a rail");
        if (std::abs(west.track - east.track) < 2.)
            ++passing;
        for (unsigned track : {0u, 1u}) {
            const auto &car = track ? east : west;
            ++positions;
            check(car.track >= low && car.track <= high, "Past the stops");
            const auto speed = glm::length(car.velocity);
            check(speed <= 3.5, "Overspeed");
            auto derivative =
                (cabin(track, seconds + .001).center - cabin(track, seconds - .001).center) * 500.;
            check(glm::length(car.velocity - derivative) < .00001, "Velocity jump");
            const auto repeat = cabin(track, seconds + (track ? 110. : 104.));
            check(glm::distance(repeat.center, car.center) < .00001, "Loop seam");
            if (speed == 0.) {
                ++stops;
                double expected = car.track == low ? 54.098 : 89.956;
                check(std::abs(car.center.y - expected) < .025, "Floor not level with platform");
            }
            const auto hit = contact(car.at(.46, 2.597, .45), V(.114, .071, .114), seconds);
            check(hit.cause && hit.normal.y > .98 && glm::distance(hit.velocity, car.velocity) < 1.e-7,
                  "Cabin roof contact");
            check(!contact(car.at(0., 2.746, 0.), V(.1), seconds).cause, "Invisible roof");
            check(!contact(car.at(track ? -2.82 : 2.82, 1.3, 0.), V(.18), seconds).cause,
                  "Centre aisle blocked");
            check(contact(car.at(1.301, 1.27, .1), V(.16), seconds).cause, "Missing side pane");
            if (tick % 8)
                continue;
            Mesh body;
            append(body, F(car.center), seconds);
            check(!body.idx.empty() && body.idx.size() / 3 < 400, "Cabin geometry budget");
            for (const auto &v : body.v)
                check(std::abs(glm::length(v.n) - 1.f) < .001f && std::isfinite(glm::length(v.p)),
                      "Invalid vertex");
            for (const auto &q : corners(car, rings[5])) {
                Surface surface;
                if (land.intersects(q, q, V(.073), nullptr, &surface)) {
                    std::cerr << seconds << " s • " << q.x << " " << q.y << " " << q.z << " "
                              << surface.point.y << "\n";
                    throw std::runtime_error("Portal or tree crosses a moving cabin");
                }
            }
        }
    }
    check(stops > 500 && passing > 8, "Cars never pause or cross");
    for (double x : {-gaugeOffset, gaugeOffset}) {
        for (int s = 0; s <= 108; ++s) {
            V a = point(s, x + .781, .39);
            const auto rail = land.below(a, .46);
            check(rail && std::abs(a.y - rail.point.y - .24) < .065, "Grade discontinuity");
        }
        check(!land.intersects(point(10., x, 2.81), point(97., x, 2.81), V(.18)), "Obstructed tracks");
        for (double s : {2.92, 104.}) {
            V p = point(s, x, deck);
            const auto roof = land.below(p + 7. * up, 5.);
            // The upper canopy falls towards the track. Compare the
            // surveyed section through the cabin, not the peak at the exit.
            const double elevation = s < 10. ? 59.74 : 94.16;
            check(roof && std::abs(roof.point.y - elevation) < .16, "Station roof");
        }
    }
    Mesh culled;
    append(culled, F(0, 15, 0), 12.);
    check(culled.v.empty(), "Rendering a distant cabin");
    std::cout << positions << " cabin poses, " << stops << " at a platform, " << passing
              << " passing samples\n";
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
