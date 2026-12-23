// Phase 5. Bidirectional probes against the installed tiles and a 480 Hz
// Acro flight with moving contacts. No renderer or performance measurement.
#include "rives_course.hpp"
#include <iostream>

using namespace ik;
using rives_course::Course;

namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
struct Frame {
    double x, z, angle;
    V at(double u, double v, double y) const {
        return {x + cos(angle) * u - sin(angle) * v, y, z + sin(angle) * u + cos(angle) * v};
    }
    V local(V p) const {
        auto dx = p.x - x, dz = p.z - z;
        return {cos(angle) * dx + sin(angle) * dz, p.y, cos(angle) * dz - sin(angle) * dx};
    }
};
constexpr Frame lux{3459.55, 1132.219, .041015}, michel{3941.95, 440.395, .595236},
    church{3772.4, -265.3, .201935}, mairie{3758.021, -330.131, .472435}, royal{3521.013, -876.815, .342085};

void sweep(const Perth &map) {
    int checked = 0;
    auto test = [&](V a, V b, bool expected, const char *why) {
        for (int rev = 0; rev != 2; ++rev) {
            const auto hit = map.intersects(a, b, V(hull, foot, hull));
            require(hit == expected, why);
            ++checked;
            std::swap(a, b);
        }
    };
    auto level = [&](V p, double tolerance, const char *why) {
        auto top = map.below(V(p.x, 390, p.z), 400.);
        if (!top || abs(top.point.y - p.y) > tolerance) {
            std::cerr << why << " expected " << p.y << ", got " << top.point.y << '\n';
            throw std::runtime_error(why);
        }
    };
    // Of the three empty strips of the 0.21 audit, only the lowest now
    // touches the surveyed cup. The spray must never block the aircraft.
    test({3428., 20., 1132.}, {3492., 20., 1132.}, true, "Missing rim at centre of Grand Bassin");
    test({3428., 20., 1134.}, {3492., 20., 1134.}, false, "Overwide cup");
    for (double y : {20.18, 23., 26.})
        test({3428., y, 1132.}, {3492., y, 1132.}, false, "False obstacle above Grand Bassin");
    for (V p : {lux.at(10., 2., 17.885), lux.at(-7., 20., 17.885), royal.at(1., 9., 7.02),
                royal.at(-5., -4., 7.02)}) {
        auto top = map.below({p.x, 100., p.z}, 150.);
        require(top.kind == Site::Pool && !top.supports() && abs(top.point.y - p.y) < .02,
                "Water replaced by lawn");
    }
    level(royal.at(12.06, .287, 7.49), .025, "Round rim");
    level(lux.at(34., 0., 18.06), .045, "Luxembourg promenade");
    test(michel.at(-6., -5.84, 10.1), michel.at(-4., -5.84, 10.1), true, "Missing west chimera");
    test(michel.at(6., -5.625, 10.1), michel.at(4., -5.625, 10.1), true, "Missing east chimera");
    test(michel.at(-6., -7.9, 10.), michel.at(6., -7.9, 10.), false, "Obstacle in front of pool");
    test(michel.at(-1., -5., 17.), michel.at(1., 2., 17.), true, "Missing statue");
    // Check the actual projection of the bronze, stopping short of
    // the wall. A lateral pass in front of the niche remains clear.
    test(michel.at(-2., -2., 17.), michel.at(2., -2., 17.), false, "Blocked pass in front of niche");
    for (double x : {-1., 1.})
        test(michel.at(x, -2., 17.12), michel.at(x, -.12, 17.12), true, "Missing wing");
    for (double x : {-7.027, -3.563, 3.563, 7.027})
        test(michel.at(x, -2., 23.8), michel.at(x, -.58, 23.8), true, "Missing cardinal virtue");
    level(michel.at(0., -1., 33.19), .06, "Missing crest");
    for (auto v : {-4.03, .559, 5.14}) {
        test(church.at(-40., v, 11.6), church.at(-31., v, 11.6), false, "Blocked arch");
        test(church.at(-31., v, 11.6), church.at(-27.9, v, 11.6), true, "Walk through closed door");
    }
    for (auto v : {-8.11, 9.229}) {
        test(church.at(-39., v, 11.65), church.at(-31., v, 11.65), false, "Filled secondary arch");
        test(church.at(-31., v, 11.65), church.at(-28., v, 11.65), true, "Missing recessed glazing");
    }
    test(church.at(-32.85, -13., 11.26), church.at(-32.85, 14., 11.26), false, "Covered passage blocked");
    test(church.at(-32.85, -13., 14.91), church.at(-32.85, -9., 14.91), true, "Missing north vault");
    test(church.at(-32.85, 14., 14.91), church.at(-32.85, 10., 14.91), true, "Missing south vault");
    test(church.at(-33., .56, 16.), church.at(-33., .56, 19.1), true, "Missing porch deck");
    level(church.at(-34., .55, 18.25), .02, "Porch terrace");
    level(church.at(0., 1.6, 36.256), .09, "Ridge");
    level(church.at(-30.169, -29.085, 46.705), .06, "Belfry lantern");
    level(church.at(7.775, 9.078, 41.14), .06, "South tower lantern");
    test(mairie.at(-4., 1.43, 11.6), mairie.at(4., 1.43, 11.6), false, "Blocked town hall entrance");
    test(mairie.at(4., 1.43, 11.6), mairie.at(6., 1.43, 11.6), true, "Town hall door");
    test(mairie.at(7., -7., 40.), mairie.at(7., 9., 40.), false, "Old spurious spire");
    level(mairie.at(10., 1.434, 36.29), .04, "Municipal gable distinct from belfry");
    // Fly between the raised ranks below their highest point. Shift one
    // lane to bring the props into contact with the actual cylinders.
    test(royal.at(21.442, 182., 8.53), royal.at(21.442, 144., 8.53), false, "Blocked Buren alley");
    test(royal.at(18.9, 165.784, 8.53), royal.at(21., 165.784, 8.53), true, "Missing cylinder");
    level(royal.at(19.847, 165.784, 9.444), .015, "Raised line");
    level(royal.at(18.238, 126.779, 8.85), .04, "Reflecting sphere");
    for (double v : {113.8, 139.5}) {
        test(royal.at(-.888, v - 3., 9.7), royal.at(-.888, v + 3., 9.7), false, "Gallery blocked");
        test(royal.at(-2.483, v - 3., 9.7), royal.at(-2.483, v + 3., 9.7), true, "Missing gallery pillar");
        test(royal.at(-.888, v, 11.), royal.at(-.888, v, 15.), true, "Missing gallery ceiling");
    }
    for (unsigned i = 25; i < 30; ++i) {
        Flight f;
        f.launchParis(i);
        const auto ground = f.groundBelow(1.);
        require(f.departure == i && ground.supports() && ground.kind != Site::Roof && f.a.p.y < 18.3,
                "Departure not on the plaza");
        test(f.a.p + .45 * up, f.a.p + 12. * up, false, "Launch path obstructed");
    }
    std::cout << checked << " bidirectional contact probes\n";
}

void fly(std::ostream *trace) {
    Course course;
    auto f = course.launch();
    require(f.grounded && f.paris && f.departure == 29 && f.liveTraffic, "Departure at Luxembourg");
    if (trace)
        *trace << freestyle::Sample::fields << '\n' << std::fixed << std::setprecision(7);
    int boats = 0, archangel = 0, river = 0, porch = 0, lateral = 0, rose = 0, belfry = 0, columns = 0,
        gap = 0, south = 0, north = 0, garden = 0;
    auto last = f.a.p;
    double length = 0.;
    for (int i = 0; i < Course::frames; ++i) {
        auto zone = course.zone();
        auto u = course.advance(f);
        const auto p = f.a.p;
        const double d = glm::distance(p, last);
        require(f.paris && f.liveTraffic && f.mode == ACRO && !f.crashed && !f.grounded && !f.inWater() &&
                    f.a.rpm > 0 && d < .55 && abs(f.flying - (i + 1) / 60.) < 1.e-6,
                "Discontinuous Acro flight");
        length += d;
        last = p;
        if (trace) {
            freestyle::Sample{f, u, zone}.write(*trace, i);
            *trace << '\n';
        }
        auto l = lux.local(p), m = michel.local(p), c = church.local(p), r = royal.local(p);
        if (horiz(l) < 24 && p.y < 22)
            ++boats;
        if (boats && horiz(m) < 12 && p.y > 15 && p.y < 21)
            ++archangel;
        if (archangel && p.x > 3710 && p.x < 3945 && p.z > -145 && p.z < 0 && p.y < 15)
            ++river;
        if (river && c.x > -35.6 && c.x < -30 && abs(c.z - .56) < 2 && p.y < 13)
            ++porch;
        if (porch && abs(c.x + 32.85) < 1 && c.z > 10.9 && c.z < 12.2 && p.y < 12)
            ++lateral;
        if (lateral && c.x > -46 && c.x < -37 && abs(c.z - .56) < 5 && p.y > 20 && p.y < 26)
            ++rose;
        if (rose && hypot(c.x + 30.169, c.z + 29.085) < 21 && p.y > 35)
            ++belfry;
        if (belfry && abs(r.x) < 30 && r.z < 175 && r.z > 145 && p.y < 10)
            ++columns;
        // The new flight actually crosses the high rank in the gap between
        // two cylinders, instead of just passing above their tops.
        if (columns && abs(r.x - 19.847) < .655 && abs(r.z - 164.189) < .947 && p.y < 8.65)
            ++gap;
        if (gap && abs(r.x - 11.872) < 1 && r.z < 141.09 && r.z > 137.72 && p.y < 11)
            ++south;
        if (south && abs(r.x + 13.648) < 1 && r.z < 115.85 && r.z > 111.87 && p.y < 11)
            ++north;
        if (north && hypot(r.x + .559, r.z - .287) < 12.7 && p.y < 14)
            ++garden;
    }
    std::cout << Course::frames << " Acro frames, " << length << " m • boats " << boats << ", archangel "
              << archangel << ", river " << river << ", porch " << porch << " / " << lateral << ", rose "
              << rose << ", belfry " << belfry << ", columns " << columns << ", gap " << gap << ", galleries "
              << south << " / " << north << ", pool " << garden << std::endl;
    require(Course::frames == 17700 && length > 3180. && length < 3210. && boats > 450 && archangel > 340 &&
                river > 360 && porch > 135 && lateral > 17 && rose > 165 && belfry > 550 && columns > 295 &&
                gap > 23 && south > 31 && north > 30 && garden > 365,
            "Incomplete itinerary");
}
} // namespace
int main(int argc, char **argv) try {
    std::ofstream trace;
    if (argc != 1) {
        if (argc != 3 || std::string_view(argv[1]) != "--trace" || std::filesystem::exists(argv[2]))
            return 2;
        trace.open(argv[2]);
        require(bool(trace), "Cannot open trace");
    }
    sweep(perthMap(true));
    fly(trace.is_open() ? &trace : nullptr);
    if (trace.is_open())
        require(bool(trace.flush()), "Truncated trace");
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << std::endl;
    return 1;
}
