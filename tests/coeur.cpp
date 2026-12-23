// Contact tests and a 480 Hz flight. No window, renderer or GPU timings.
#include "coeur_course.hpp"
#include <iostream>

using namespace ik;
using coeur_course::Course;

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
    double radius(V p) const { return hypot(p.x - x, p.z - z); }
};
constexpr Frame oct{2517.2742, -833.565, 0.}, tour{4329.704, -92.789, .375961}, inn{4266.51, -386.809, .38},
    palm{4209.341, -38.203, .107};

void sweep(const Perth &map) {
    int checked = 0;
    auto test = [&](V a, V b, bool expected, const char *why) {
        for (auto rev : {false, true}) {
            if (rev)
                std::swap(a, b);
            Surface surface;
            bool hit = map.intersects(a, b, V(hull, foot, hull), nullptr, &surface);
            if (hit != expected) {
                std::cerr << why << " y=" << a.y << " x,z=" << a.x << "," << a.z << " hit=" << hit;
                if (hit)
                    std::cerr << " at " << surface.point.x << "," << surface.point.y << ","
                              << surface.point.z;
                std::cerr << std::endl;
            }
            require(hit == expected, why);
            ++checked;
        }
    };
    // These are the ten original audit transects, also tested in reverse.
    for (double y : {8., 11., 14., 17., 20.}) {
        test({2477., y, -834.}, {2558., y, -834.}, false, "West-east plateau");
        test({2517., y, -876.}, {2517., y, -792.}, false, "North-south plateau");
    }
    const Frame circle{2894.323, -647.9307, 0.};
    test(circle.at(-12, 0, 6.96), circle.at(12, 0, 6.96), true, "Missing stone bowl");
    test(circle.at(-19, 0, 9.12), circle.at(19, 0, 9.12), false, "Contact with round fountain spray");
    require(map.below(circle.at(9.3, 1.3, 10), 5).kind == Site::Pool, "Round basin water");
    test(oct.at(-22, 0, 6.42), oct.at(22, 0, 6.42), false, "Contact with water spray");
    test(oct.at(11, 4, 6.91), oct.at(11, 4, 4.52), true, "Missing water contact");
    for (double u : {-19., -8., 3., 15., 23.}) {
        const auto water = map.below(oct.at(u, 1.34, 8.36), 4.);
        require(water.kind == Site::Pool && std::abs(water.point.y - 5.171) < .01, "Water level");
    }
    // Place du Carrousel. The top cover slopes gently in four directions.
    // The returns from ten metres below it are not a second landing site.
    const Frame glass{3246.725, -485.094, .370619};
    for (double u : {-7., -4.5, 0., 4.5, 7.})
        for (double v : {-7., -4.5, 0., 4.5, 7.}) {
            auto s = map.below(glass.at(u, v, 14), 13.);
            double expected = 8.477 - .05099 * std::max(std::abs(u), std::abs(v));
            require(s.kind == Site::Roof && s.supports() && std::abs(s.point.y - expected) < .008,
                    "Carrousel roof discontinuity");
        }
    test(glass.at(-5, 1, 10), glass.at(5, 1, 6), true, "Missing skylight contact");
    test(glass.at(-36, 0, 9.5), glass.at(36, 0, 9.5), false, "Blocked pass over skylight");
    // Contact with real kerbs and hedges, clear carriageway all around.
    for (int i = 0; i < 72; ++i) {
        double angle = 2 * pi * i / 72;
        auto p = glass.at(34. * cos(angle), 34. * sin(angle), 12.);
        auto s = map.below(p, 6.);
        require(s.kind == Site::Terrain && s.supports() && s.point.y > 6.8 && s.point.y < 7.6,
                "Broken Carrousel carriageway");
    }
    test(glass.at(0, 13, 9.6), glass.at(0, 13, 8.4), true, "Missing box hedge");
    // Check both landings and all 44 treads. The back wall closes the
    // underground mall, leaving the full above-ground descent playable.
    auto stairs = [&](Frame site, double grade, double landing, double run, int side) {
        for (int i = 0; i < 22; ++i) {
            double u = (i + .5) * run / 22.;
            auto floor = map.below(site.at(u, .3, grade + .6), 6.);
            auto y = grade + (landing - grade) * i / 22.;
            require(floor.kind == Site::Deck && floor.supports() && std::abs(floor.point.y - y) < .005,
                    "Lost step in Carrousel access");
        }
        auto bottom = map.below(site.at(9.2, 0, grade), 5.);
        require(bottom.kind == Site::Terrain && bottom.supports() &&
                    std::abs(bottom.point.y - landing) < .005,
                "Missing Carrousel landing");
        test(site.at(-.3, 0, grade + 1.), site.at(run, 0, landing + 1.), false, "Blocked stair flight");
        test(site.at(8, 0, landing + 1.), site.at(12, 0, landing + 1.), true, "Open underground gallery");
        test(site.at(4, -4, grade + 1.), site.at(4, 4, grade + 1.), true, "Missing stone railing");
        test(site.at(13, 4.52 * side, grade + 2.), site.at(20, 4.52 * side, grade + 2.), true,
             "Missing Carrousel figure pedestal");
    };
    stairs({3176.085, -544.402, .459206}, 8.14, 4.55, 7.122, 1);
    stairs({3147.712, -486.695, .453374}, 8.16, 4.60, 7.104, -1);
    // A real obstacle in the middle, open vaulted passages on either side.
    test(tour.at(0, -8, 15.2), tour.at(0, 8, 15.2), true, "Missing Pascal statue");
    for (double u : {-1.742, 1.742})
        test(tour.at(u, -8, 14.82), tour.at(u, 8, 14.82), false, "Blocked arcade");
    test(tour.at(0, -9, 25), tour.at(0, 9, 25), true, "Hollow tower");
    test(tour.at(-1.8, 0, 63.62), tour.at(1.8, 0, 63.62), true, "Missing metal cover");
    test(tour.at(-1.8, 0, 64.34), tour.at(1.8, 0, 64.34), false, "Cover too high");
    test(tour.at(-13, 0, 73), tour.at(13, 0, 73), false, "False ceiling");
    test(inn.at(-7, 0, 15.77), inn.at(7, 0, 15.77), false, "Solid Renaissance arch");
    test(inn.at(-7, 1.87, 15.77), inn.at(7, 1.87, 15.77), true, "Missing arch pier");
    test(inn.at(0, 0, 24), inn.at(0, 0, 18), true, "Missing cupola");
    test(palm.at(-4, 0, 22), palm.at(4, 0, 22), true, "Missing column");
    test(palm.at(0, 2.4, 12.51), palm.at(0, 5.02, 12.51), true, "Missing sphinx");
    for (auto [at, y] : std::array<std::pair<V, double>, 7>{{{tour.at(0, 0, 80), 63.905},
                                                             {tour.at(0, 3.04, 80), 62.74},
                                                             {tour.at(-4.331, -4.187, 80), 71.45},
                                                             {tour.at(7.7, .54, 14), 11.23},
                                                             {inn.at(0, 0, 34), 22.429},
                                                             {palm.at(0, 0, 32), 26.917},
                                                             {palm.at(6.7, 1.11, 12), 9.738}}}) {
        auto s = map.below(at, 40.);
        if (!s || abs(s.point.y - y) > .635)
            std::cerr << "Survey " << at.x << " " << at.z << " expected " << y << " found " << s.point.y
                      << std::endl;
        require(s && abs(s.point.y - y) < .635, "Outside survey profile");
    }
    std::cout << checked << " bidirectional sweeps, Tuileries 10/10 clear\n";
}

void fly(const Perth &map, std::ostream *trace) {
    Course course;
    auto f = course.launch();
    require(f.grounded && f.paris && f.departure == 20 && f.liveTraffic, "Departure at Les Halles");
    if (trace)
        *trace << freestyle::Sample::fields << '\n' << std::fixed << std::setprecision(7);
    int naiads = 0, vault = 0, spire = 0, tetramorph = 0, victory = 0, sphinx = 0, water = 0, beaubourg = 0;
    bool spray = false, exit = false, roundPool = false;
    V last = f.a.p;
    double length = 0;
    for (int i = 0; i < Course::frames; ++i) {
        const auto *zone = course.zone();
        const auto input = course.advance(f);
        const V p = f.a.p;
        const double delta = glm::distance(p, last);
        require(f.paris && f.liveTraffic && f.mode == ACRO && !f.crashed && !f.grounded && !f.inWater() &&
                    f.a.rpm > 0 && delta < .55 && abs(f.flying - (i + 1) / 60.) < 1.e-6,
                "Discontinuity in Acro flight");
        length += delta;
        last = p;
        if (trace) {
            freestyle::Sample{f, input, zone}.write(*trace, i);
            *trace << '\n';
        }
        if (inn.radius(p) < 12 && p.y < 24)
            ++naiads;
        if (naiads && horiz(p - V(4519, 0, -254)) < 15 && p.y < 18)
            ++beaubourg;
        if (beaubourg && tour.radius(p) < 6 && p.y < 19) {
            ++vault;
            require(map.below(p, 5.).supports() && map.below({p.x, 22., p.z}, 8.),
                    "Missing portico surfaces");
        }
        if (vault && tour.radius(p) < 18 && p.y > 22 && p.y < 62)
            ++spire;
        if (spire && tour.radius(p) < 16 && p.y >= 62)
            ++tetramorph;
        if (tetramorph && palm.radius(p) < 10 && p.y > 22 && p.y < 28)
            ++victory;
        if (victory && palm.radius(p) < 8 && p.y < 16)
            ++sphinx;
        if (sphinx && horiz(p - V(2894.323, 0., -647.931)) < 18 && p.y < 18)
            roundPool |= map.below(p, 14.).kind == Site::Pool;
        if (roundPool && oct.radius(p) < 29 && p.y < 8.5) {
            if (oct.radius(p) > .97) {
                require(map.below(p, 4.).kind == Site::Pool, "Flight misses water");
                ++water;
            }
            spray |= oct.radius(p) < .29 && p.y > 5.74;
        }
        exit |= spray && p.y > 10 && oct.radius(p) > 14;
    }
    std::cout << "Acro " << Course::frames << " frames, " << length << " m, Innocents " << naiads
              << ", Stravinsky " << beaubourg << ", vault " << vault << ", belfry " << spire << ", figures "
              << tetramorph << ", Victory " << victory << ", sphinx " << sphinx << ", low water " << water
              << std::endl;
    require(naiads > 390 && beaubourg > 75 && vault > 124 && spire > 450 && tetramorph > 285 &&
                victory > 180 && sphinx > 285 && water > 300 && exit && length > 3400. && length < 3600.,
            "Incomplete circuit");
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
    const auto &map = perthMap(true);
    sweep(map);
    fly(map, trace.is_open() ? &trace : nullptr);
    if (trace.is_open())
        require(bool(trace.flush()), "Truncated trace");
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << std::endl;
    return 1;
}
