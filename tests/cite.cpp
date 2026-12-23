// Phase 4. Bidirectional probes against the installed tiles and a 480 Hz
// Acro flight with moving contacts. No renderer or performance measurement.
#include "cite_course.hpp"
#include <iostream>

using namespace ik;
using cite_course::Course;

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
constexpr Frame chapel{4043.484, 196.969, .547673}, exchange{3887.502, -632.115, .378264},
    square{5432.001, -1140.94, .724141};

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
    // Reproduce all thirteen affected transects from the 0.21 audit.
    for (double y : {34., 38., 44., 50., 56.})
        test({4025., y, 195.}, {4055., y, 195.}, true, "Missing west roof or spire");
    for (double y : {36., 40., 45., 51.})
        test({4043.5, y, 188.}, {4043.5, y, 205.}, true, "Open ridge along the spire");
    for (double y : {13., 18., 22., 27.})
        test({5415., y, -1141.}, {5448., y, -1141.}, true, "Missing statue or drum");

    for (double y : {8.64, 16.91}) {
        test(chapel.at(-27, 0, y), chapel.at(-17, 0, y), false, "Blocked west porch");
        test(chapel.at(-17, 0, y), chapel.at(-14, 0, y), true, "Missing double door");
    }
    test(chapel.at(-18, -1, 12), chapel.at(-18, -1, 15), true, "Missing porch deck");
    // The figures project beyond the doors. A skim across the porch
    // must clear both trumeaux, while a close approach meets the stone.
    for (double y : {8.91, 15.87}) {
        test(chapel.at(-16.76, -.81, y), chapel.at(-16.76, .81, y), false, "Porch approach obstructed");
        test(chapel.at(-16.76, 0, y), chapel.at(-15.65, 0, y), true, "Missing figure on trumeau");
    }
    test(chapel.at(-25, 11, 12), chapel.at(20, 11, 12), false, "Former courtyard wall");
    test(chapel.at(4, 4, 23), chapel.at(4, 10, 23), true, "Unprotected glazing");
    test(chapel.at(5, -14, 23), chapel.at(19, -14, 23), false, "Gallery roof too high");
    test(chapel.at(4, -4, 52), chapel.at(4, 4, 52), false, "Invisible obstacle beside spire");
    level(chapel.at(0, 0, 69.6), .2, "Missing finial");
    level(chapel.at(-6, 1, 43.296), .15, "Incorrect roof pitch");
    level(chapel.at(10, -13, 20.98), .10, "Missing north gallery");
    level(chapel.at(33, 4, 29.05), .4, "Missing Palace wing");
    level(chapel.at(32.4, 19.5, 33.08), .1, "Missing pavilion");

    test(exchange.at(-45, 0, 14), exchange.at(-34.74, 0, 14), false, "Portico filled in");
    test(exchange.at(-34.74, 0, 14), exchange.at(-31, 0, 14), true, "Door has no contact");
    for (double v : {-5.426, -3.681, 3.681, 5.426}) {
        test(exchange.at(-39, v, 16), exchange.at(-34.35, v, 16), true, "Column missing");
    }
    test(exchange.at(-38, 1.12, 24), exchange.at(-34, 1.12, 24), true, "Architrave missing");
    test(exchange.at(20., 26.354, 27), exchange.at(27., 26.354, 27), true, "Médicis column absent");
    test(exchange.at(26.87, 26.354, 12), exchange.at(26.87, 26.354, 43), false, "Column apron blocked");
    level(exchange.at(23.114, 26.354, 38.46), .09, "Column mast missing");
    level(exchange.at(0, 0, 46.419), .12, "Dome peak");
    level(exchange.at(9, 2, 40.5), .32, "Dome glazing");
    level(exchange.at(18, 1, 32.), .39, "Dome skirt");
    for (int i = 0; i < 100; ++i) {
        double r = 19.25 + i * .025;
        level(exchange.at(r * cos(i), r * sin(i), i < 20 ? 29. : 26.83), 2.13, "Hole at annular gutter");
    }
    for (double x : {-15., 15.})
        test(square.at(x, -17, 13), square.at(x, 16, 13), false, "Former apartments on the square");
    test(square.at(-1.3, 9, 13), square.at(-1.3, 6.7, 13), true, "Missing bronze lion");
    test(square.at(0, 0, 35.9), square.at(0, 0, 32.2), true, "Missing Marianne");
    test(square.at(-2.2, -1, 34.2), square.at(-2.2, 2, 34.2), true, "Missing olive branch");
    test(square.at(-.51, -7.3, 16.61), square.at(-.51, -5.58, 16.61), true, "Missing seated readers");
    test(square.at(-1.6, -7., 16.61), square.at(1.6, -7., 16.61), false, "Obstacle behind the readers");
    level(square.at(0, 0, 33.48), .17, "Head of Marianne");
    level(square.at(-1.3, 7.23, 13.79), .14, "Lion scale");
    level(square.at(5.5, 0, 15.2), .2, "Pedestal step");
    level(square.at(15, 0, 10.15), .07, "Public square");

    for (unsigned i : {22u, 23u, 24u}) {
        Flight f;
        f.launchParis(i);
        const auto ground = f.groundBelow(1.);
        require(f.departure == i && ground.supports() && ground.kind != Site::Roof && f.a.p.y < 11.,
                "Departure not on the plaza");
        test(f.a.p + .45 * up, f.a.p + 12. * up, false, "Launch path obstructed");
    }
    std::cout << checked << " bidirectional contact probes and 100 radial roof samples\n";
}

void fly(std::ostream *trace) {
    Course course;
    auto f = course.launch();
    require(f.grounded && f.paris && f.departure == 22 && f.liveTraffic, "Departure at Sainte-Chapelle");
    if (trace)
        *trace << freestyle::Sample::fields << '\n' << std::fixed << std::setprecision(7);
    int porch = 0, glass = 0, belfry = 0, river = 0, column = 0, portico = 0, dome = 0, garden = 0,
        street = 0, lion = 0, pedestal = 0, marianne = 0;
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
        auto c = chapel.local(p), b = exchange.local(p), r = square.local(p);
        if (c.x > -20.64 && c.x < -16 && abs(c.z) < 2 && p.y < 11)
            ++porch;
        if (porch && c.x > -16 && c.x < 15 && c.z > 8 && c.z < 18 && p.y > 20 && p.y < 32)
            ++glass;
        if (glass && horiz(c) < 16 && p.y > 47)
            ++belfry;
        if (belfry && p.x > 3820 && p.x < 3960 && p.z < 0 && p.z > -80 && p.y < 14)
            ++river;
        if (river && hypot(b.x - 23.114, b.z - 26.354) < 10 && p.y > 18)
            ++column;
        if (column && b.x < -34.05 && b.x > -36.54 && abs(b.z) < 2.6 && p.y < 20)
            ++portico;
        if (portico && horiz(b) < 18 && p.y > 41)
            ++dome;
        if (dome && p.x > 3965 && p.x < 4080 && p.z < -596 && p.z > -658 && p.y < 19)
            ++garden;
        if (garden && p.x > 4170 && p.x < 5300 && p.y < 17)
            ++street;
        if (street && hypot(r.x + 1.3, r.z - 7.11) < 9 && p.y < 14.25)
            ++lion;
        if (lion && horiz(r) < 14 && p.y > 15 && p.y < 23)
            ++pedestal;
        if (pedestal && horiz(r) < 12 && p.y > 27.5)
            ++marianne;
    }
    std::cout << Course::frames << " Acro frames, " << length << " m • porch " << porch << ", glass " << glass
              << ", spire " << belfry << ", river " << river << ", column " << column << ", portico "
              << portico << ", dome " << dome << ", garden " << garden << ", street " << street << ", lion "
              << lion << ", pedestal " << pedestal << ", Marianne " << marianne << std::endl;
    require(Course::frames == 15300 && length > 3070. && length < 3250. && porch > 80 && glass > 190 &&
                belfry > 650 && river > 195 && column > 440 && portico > 85 && dome > 195 && garden > 140 &&
                street > 720 && lion > 195 && pedestal > 550 && marianne > 530,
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
