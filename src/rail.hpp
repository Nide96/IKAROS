#pragma once
#include "actor_probe.hpp"
#include <span>
#include <vector>

namespace ik::rail {
// Distances in metres along the actual pairs of rails in the IKH overlays.
// Each consist stays on one unoccupied track. The fourteen rakes baked into the
// station models are replaced in place or on a clear adjacent siding.
enum class Site { Nord, Est, Lazare, Montparnasse, Austerlitz, Aerial, Bastille, Lyon, Count };
enum class Stock { Express, Regional, Metro, M2 };
struct Profile {
    Stock stock;
    double pitch, width, top, floor, wheel, cab, leaf; // width and leaf are half-widths
    constexpr double end() const { return (pitch - .50) / 2.; }
    constexpr double bogie() const { return pitch * .335; }
    constexpr int doors() const { return stock == Stock::M2 ? 3 : 2; }
    constexpr double door(bool front, int i) const {
        if (stock == Stock::M2)
            return (i - 1) * (front ? 4.37 : 4.81) - (front ? .52 : 0.);
        // Keep the sliding pairs between consecutive posts on the
        // Bastille platform. The module of the canopy is 2.102 m.
        if (stock == Stock::Metro)
            return pitch * (i == 0 ? -.30 : front ? .10 : .30);
        return i == 0 ? -end() + pitch * .16 : end() - (front ? cab : 0.) - pitch * .16;
    }
};
constexpr Profile profile(Stock stock) {
    switch (stock) {
    case Stock::Express:
        return {stock, 20.8, 1.41, 3.64, .675, .372, 4.12, .665};
    case Stock::M2:
        return {stock, 14.76, 1.175, 3.46, .96, .343, 1.35, .645};
    case Stock::Regional:
        return {stock, 18.6, 1.39, 3.61, .655, .366, 2.45, .70};
    default:
        return {stock, 10.51, 1.075, 3.06, .48, .292, 1.27, .59};
    }
}

inline F nose(Profile q, int section) {
    // Each profile is a longitudinal section through the middle of
    // the front fairing. Only the regional stock has a split windscreen.
    const float h = q.top, w = q.width, e = q.end(), d = q.cab;
    constexpr F rim[3][7]{{{.54, .136, .14},
                           {.52, .245, 0},
                           {.53, .355, .072},
                           {.61, .516, .446},
                           {.58, .773, .731},
                           {.55, .911, .89},
                           {.49, .98, .955}},
                          {{.61, .145, .16},
                           {.65, .268, 0},
                           {.70, .401, .076},
                           {.71, .448, .135},
                           {.715, .796, .452},
                           {.63, .917, .584},
                           {.54, .983, .771}},
                          {{.64, .125, .11},
                           {.73, .251, 0},
                           {.78, .349, .017},
                           {.79, .402, .042},
                           {.78, .772, .255},
                           {.69, .921, .355},
                           {.57, .984, .68}}};
    const F p = rim[q.stock == Stock::M2 ? 2 : int(q.stock)][section];
    return {p.x * w, p.y * h, e - p.z * d};
}

struct Motion {
    double start, speed, doors; // First end of the consist, signed speed and door travel.
    int head;                   // Which cab shows white marker lights.
};
struct Car {
    V pivot, axis; // Horizontal unit vector, y carries the rail gradient as in actor.vert.
    bool cab;
    int sign;
    V lateral() const { return {axis.z, 0., -axis.x}; }
    V at(double x, double y, double z) const { return pivot + x * lateral() + y * up + z * axis; }
    V local(V p) const {
        const V v = p - pivot;
        const double z = v.x * axis.x + v.z * axis.z;
        return {glm::dot(v, lateral()), v.y - axis.y * z, z};
    }
};
// The rail heads are shared with paris_bridge_rail.py. Offset the two
// running lines separately: on the Mazas bend their lengths differ.
struct Viaduct {
    static constexpr V centre[] = {
#include "paris_m5.inc"
    };
    std::array<V, std::size(centre)> points;
    std::array<double, std::size(centre)> length{};
    explicit Viaduct(int side) {
        auto flat = [](V p) { return V(p.x, 0., p.z); };
        for (size_t i = 0; i < points.size(); ++i) {
            const V a = flat(centre[i] - centre[i ? i - 1 : 0]);
            const V b = flat(centre[i + 1 < points.size() ? i + 1 : i] - centre[i]);
            // Same nonuniform three-point tangent as the offline sweep.
            const V axis = glm::normalize(!i                       ? b
                                          : i + 1 == points.size() ? a
                                                                   : a * glm::dot(b, b) + b * glm::dot(a, a));
            points[i] = centre[i] + 2.26 * side * V(axis.z, 0., -axis.x);
            if (i)
                length[i] = length[i - 1] + glm::length(flat(points[i] - points[i - 1]));
        }
    }
    V at(double s) const {
        auto end = length.end() - 1;
        size_t i = std::lower_bound(length.begin() + 1, end, s) - length.begin();
        return glm::mix(points[i - 1], points[i], sat((s - length[i - 1]) / (length[i] - length[i - 1])));
    }
};

// Exact surveyed polyline in game coordinates. Distance is horizontal, as
// in Viaduct. Each rigid carriage uses two separate points on this path.
struct Track {
    std::vector<V> points;
    std::vector<double> length{0.};
    explicit Track(std::initializer_list<V> p) : points(p) {
        for (size_t i = 1; i < points.size(); ++i) {
            V d = points[i] - points[i - 1];
            length.push_back(length.back() + std::hypot(d.x, d.z));
        }
    }
    V at(double s) const {
        auto i = std::lower_bound(length.begin()+1, length.end()-1, s) - length.begin();
        return glm::mix(points[i - 1], points[i], sat((s - length[i - 1]) / (length[i] - length[i - 1])));
    }
    double station(V at) const {
        double best = 1.e20, along = 0.;
        for (size_t i = 1; i < points.size(); ++i) {
            V d = points[i] - points[i - 1];
            d.y = 0.;
            double t = sat(glm::dot(at - points[i - 1], d) / glm::dot(d, d));
            V offset = at - (points[i - 1] + t * d);
            double distance = sq(offset.x) + sq(offset.z);
            if (distance < best) {
                best = distance;
                along = std::lerp(length[i - 1], length[i], t);
            }
        }
        return along;
    }
};

struct Service {
    Site site;
    Stock stock;
    int count, platform;
    V origin, direction;
    double strip, edge, phase; // usable length, platform edge offset, seconds
    double run, dwell;         // duration of one leg and boarding
    V shift{0.};               // relocation relative to a legacy parked rake
    const Viaduct *viaduct = nullptr;

    double approach = 0.; // metres beyond the original rail bed

    const Track *track = nullptr;
    double offset = 0.; // First stopping point along the surveyed track.
    double rise = 0.; // Vertical transition over the first 20 m after the platform.
    double length() const { return profile(stock).pitch * count; }
    double travel() const { return strip - length(); }
    double period() const { return dwell + 2. * run + (stock == Stock::M2 ? dwell : 6.); }
    bool parked() const { return run == 0.; }
    static constexpr double cruise = 10.5, ramp = 14.;
    double junction() const { return strip + 6. - approach; }
    Motion motion(double seconds) const {
        if (parked())
            return {0., 0., 0., 0};
        // A turnaround, not a wrap from the end back to the buffer stop.
        // The quintic ease has zero speed and acceleration at both ends.
        double t = std::fmod(seconds + phase, period());
        if (t < 0.)
            t += period();
        if (t < dwell)
            return {0., 0., platform ? sm(.65, 2.20, t) * (1. - sm(dwell - 2.7, dwell - 1., t)) : 0.,
                    t < dwell * .5 ? -1 : 1};
        t -= dwell;
        if (stock == Stock::M2 && t >= run && t < run + dwell) {
            const double b = t - run;
            return {travel(), 0., sm(.65, 2.20, b) * (1. - sm(dwell - 2.7, dwell - 1., b)),
                    b < .5 * dwell ? 1 : -1};
        }
        if (t >= run && t < run + 6.)
            return {travel(), 0., 0., t < run + 3. ? 1 : -1};
        const bool depart = t < run;
        const double leg = depart ? t : period() - dwell - t;
        if (approach && travel() >= cruise * ramp) {
            // Integrate smoothstep for traction and braking, with a cruise
            // between them. The return cab follows the same speed limits.
            const double a = max(0., min(leg, run - leg));
            const double f = min(a / ramp, 1.);
            const double v = cruise * f * f * (3. - 2. * f);
            const double d = a < ramp ? cruise * ramp * f * f * f * (1. - .5 * f)
                                      : cruise * (a - .5 * ramp);
            return {leg < .5 * run ? d : travel() - d, depart ? v : -v, 0., depart ? 1 : -1};
        }
        const double u = sat(leg / run);
        const double v = travel() * 30. * sq(u * (1. - u)) / run;
        return {travel() * u * u * u * (10. + u * (6. * u - 15.)), depart ? v : -v, 0., depart ? 1 : -1};
    }
    V point(double s) const {
        if (track)
            return track->at(s + offset);
        if (viaduct)
            return viaduct->at(s);
        if (site != Site::Bastille) {
            V p = origin + shift + direction * s;
            if (approach && site == Site::Montparnasse)
                p.y += 4.74 * sm(12., 190., s - junction());
            if (rise)
                p.y += rise * sm(0., 20., s - junction());
            return p;
        }
        // The western end curves under the square. Use the same sections
        // as paris_arsenal.viaduct and their actual arc lengths, not a
        // straight chord across the platform. origin is at local x = 0.
        struct Curve {
            std::array<V, 39> p;
            std::array<double, 39> d{};
            Curve() {
                for (int i = 0; i < 39; ++i) {
                    const double x = std::lerp(-40.46, 39.429, i / 38.);
                    p[i] = {x, .0023 * x, -.018 * (x + 3.) - .01021 * sq(max(0., -x - 5.8))};
                    if (i)
                        d[i] = d[i - 1] + glm::length(p[i] - p[i - 1]);
                }
            }
        };
        static const Curve curve;
        // Start between two posts. Stop before the eastern masonry return.
        const double a = s + curve.d[10] + 1.15;
        int i = int(std::lower_bound(curve.d.begin() + 1, curve.d.end(), a) - curve.d.begin());
        i = min(i, 38);
        const V v =
            glm::mix(curve.p[i - 1], curve.p[i], sat((a - curve.d[i - 1]) / (curve.d[i] - curve.d[i - 1])));
        return origin + direction * v.x + up * v.y + V(-direction.z, 0., direction.x) * v.z;
    }
    Car car(double start, int i) const {
        const Profile q = profile(stock);
        const double d = start + q.pitch * (i + .5);
        // A rigid car bridges its two bogie centres, each on the rail.
        const V a = point(d - q.bogie()), b = point(d + q.bogie());
        const int sign = i == 0 ? -1 : 1;
        V axis = (b - a) * (double(sign) / std::hypot(b.x - a.x, b.z - a.z));
        return {(a + b) * .5, axis, i == 0 || i + 1 == count, sign};
    }
};

// Rail axes and legacy platform dimensions in the five IKH station models.
namespace yards {
using enum Site;
using enum Stock;
constexpr double edge = 1.68; // distance from track centre to the widened platform
struct Yard {
    Site site;
    double x, z, angle, height, first, spacing, start, length;
    Service line(int i, int side, Stock kind, int cars, double phase) const {
        const V east(cos(angle), 0., sin(angle)), south(-sin(angle), 0., cos(angle));
        const double island = first + spacing * i;
        const double offset = site == Lazare ? 4.63 : spacing * .315;
        const double u = island + side * offset;
        const bool cross = site == Austerlitz || site == Bastille;
        V dir = cross ? east : -south;
        V origin = V(x, height, z) + (cross ? u * south + start * east : u * east + start * south);
        double distance = length;
        double edge = yards::edge;
        int platform = side;
        if (site == Lazare) {
            dir = glm::normalize(-.396 * east - .91825 * south);
            distance += .389 * island;
        } else if (site == Bastille) {
            edge = side == -1 ? 1.339 : 1.376;
            platform = -side;
        }
        if (site != Bastille) {
            const double margin = 6.;
            origin += dir * margin;
            distance -= 2. * margin;
        }
        const double travel = distance - cars * profile(kind).pitch;
        const bool metro = kind == Metro;
        const double run = sqrt(travel * (metro ? 5.1 : 7.4));
        return {site, kind, cars, platform, origin, dir, distance, edge, phase, run, metro ? 10. : 15.};
    }
    Service departure(int i, int side, Stock kind, int cars, double phase, double extra, double rise = 0.) const {
        auto s = line(i, side, kind, cars, phase);
        if (site == Montparnasse) {
            // The authored bed runs from the south-west exit to the hall.
            s.origin += s.direction * s.strip;
            s.direction = -s.direction;
            s.platform = -s.platform;
        }
        s.rise = rise;
        s.approach = extra;
        s.strip += extra;
        s.run = s.travel() >= Service::cruise * Service::ramp
                    ? s.travel() / Service::cruise + Service::ramp
                    : sqrt(s.travel() * 7.4);
        return s;
    }
    Service parkedAt(int i, int cars = 5) const {
        auto s = line(i, 1, Stock::Express, cars, 0.);
        s.run = s.dwell = 0.;
        s.platform = 0;
        // The original middle rake in Saint-Lazare intersects six
        // iron supports. Keep its origin to retire the old triangles
        // and use the next clear rail pair for drawing and contacts.
        if (site == Site::Lazare && i == 5)
            s.shift = line(6, -1, Stock::Express, cars, 0.).origin - s.origin;
        if (site == Site::Austerlitz && i == 2)
            s.shift = line(i, -1, Stock::Express, cars, 0.).origin - s.origin;
        return s;
    }
};
constexpr Yard nord{Nord, 4823.8, -2643.3, .305, 25.85, -55.65, 13.75, 79.18, 218.91};
constexpr Yard est{Est, 5181.3, -2361.8, .37, 18.67, -83.3, 14.01, 136., 224.1};
constexpr Yard lazare{Lazare, 2614., -2163.8, -.165, 11.43, -78.37, 14.86, -11.64, 130.};
constexpr Yard montpar{Montparnasse, 2213.6, 1784.3, .714, 30.46, -62.41, 13.93, 247., 224.86};
constexpr Yard auster{Austerlitz, 5566.8, 1683.2, 1.047, 8.11, -1.62, 14.83, -89.21, 269.6};
constexpr std::array all{nord, est, lazare, montpar, auster};
} // namespace yards

inline const auto &fleet() {
    using namespace yards;
    static const Viaduct west(-1), east(1);
    auto line5 = [](const Viaduct &path, double phase) {
        const double length = path.length.back();
        // Keep the 4-car rake and limit the peak speed of the smooth
        // turnaround profile to 10.5 m/s. No passenger platform here.
        const double run = 1.875 * (length - 4. * profile(Metro).pitch) / 10.5;
        return Service{Aerial, Metro, 4,     0,   path.at(0.), glm::normalize(path.at(1.) - path.at(0.)),
                       length, 0.,    phase, run, 10.,         V(0.),
                       &path};
    };
#include "quais_lignes.inc"
    auto regional = [](const Track &path, int cars, V crossing, bool north) {
        const double length = path.length.back();
        Service s{Lazare, Regional, cars, 0, path.at(0.), glm::normalize(path.at(1.) - path.at(0.)),
                  length, 0., 0., 0., 14., V(0.), nullptr, length, &path};
        s.run = s.travel() / Service::cruise + Service::ramp;
        // The two cabs reach different bridges ten seconds into a flight.
        // On return the same consist brakes, waits and reverses in place.
        const double start = path.station(crossing) - (north ? s.length() : 0.);
        const double leg = start / Service::cruise + .5 * Service::ramp;
        s.phase = (north ? s.dwell + leg : s.period() - leg) - 10.;
        return s;
    };
    // A local shuttle on each track. Both turn around at platforms and
    // use exactly the same track samples as the two steel running rails.
    static const Track south2({
#include "m2_sud.inc"
    }), north2({
#include "m2_nord.inc"
    });
    auto line2 = [](const Track &path, int side, double phase) {
        const double a = path.station({4473., 0., -2962.41});
        const double b = path.station({5198.5, 0., -3022.64});
        const double first = a - 2.5 * profile(M2).pitch;
        Service s{Aerial, M2, 5, side, path.at(first), glm::normalize(path.at(first + 1.) - path.at(first)),
                  b - a + 5. * profile(M2).pitch, 1.31, phase, 0., 18., V(0.), nullptr, b - a, &path, first};
        s.run = s.travel() / Service::cruise + Service::ramp;
        return s;
    };
    constexpr Yard canal{Bastille, 5808.974, 456.467, .300, 7.7905, 133.3505, 1.473 / .315, 0., 43.61};
    // Alphabetic tracks run under the historic hall. Numbered tracks
    // start beyond it, on a separate, slightly higher apron.
    auto lyon = [](double u, int side, Stock kind, int cars, double phase, bool numbered = false, double end = 358.) {
        const V lateral = glm::normalize(V(.646, 0., -.763));
        const V along = glm::normalize(V(.763, 0., .646));
        const V base(6086.5, numbered ? 12.35 : 12.212, 1414.1);
        const double start = numbered ? 226. : 40.;
        if (numbered) end = 520.;
        const double exit = numbered ? 447. : 200.;
        Service s{Lyon, kind, cars, side, base + lateral*u + along*start, along, end-start,
                  1.78, phase, 0., 17., V(0.), nullptr, end-exit+6.};
        s.run = s.travel() / Service::cruise + Service::ramp;
        return s;
    };
    static const std::array lines{
        nord.departure(4, -1, Express, 4, 8., 140.),
        nord.departure(3, -1, Regional, 4, -15., 85.),
        nord.departure(6, 1, Regional, 5, 24., 310.),
        est.departure(5, -1, Regional, 4, 0., 220.),
        est.departure(7, 1, Express, 5, 19., 135.),
        est.departure(3, -1, Regional, 4, -20., 160.),
        lazare.departure(9, -1, Regional, 4, 12., 460.),
        lazare.departure(4, -1, Regional, 3, -16., 220.),
        montpar.departure(4, -1, Express, 5, -14., 470.),
        montpar.departure(7, 1, Regional, 4, 18., 470.),
        auster.departure(1, -1, Regional, 3, 10., 65.),
        auster.departure(2, 1, Express, 4, -18., 440.),
        line5(west, 30.), line5(east, -30.),
        canal.line(0, -1, Metro, 3, 0.), canal.line(0, 1, Metro, 3, -9.),
        regional(cardinet, 5, {1842., 10., -3413.}, true),
        regional(legendre, 6, {2015., 10., -3224.}, false),
        line2(south2, -1, -3.), line2(north2, 1, 146.),
        lyon(24.64, 1, Express, 5, -12.),
        lyon(46.56, -1, Express, 6, 18., false, 527.),
        lyon(62.68, -1, Regional, 5, 36., false, 540.),
        lyon(82.42, 1, Express, 5, 35.),
        lyon(95.52, 1, Regional, 3, 5., true),
        lyon(105., -1, Express, 3, -17., true),
        lyon(118.1, -1, Regional, 3, 30., true),
        nord.departure(4, 1, Regional, 4, -45., 188., .21),
        nord.departure(8, 1, Express, 5, 31., 224., .21),
        est.departure(5, 1, Regional, 4, 44., 196., .21),
        est.departure(6, -1, Express, 4, -36., 176., .21),
        lazare.departure(6, 1, Regional, 3, 29., 129., .21),
        // The last fourteen rakes replace the grey boxes authored by
        // paris_quais.bed. Keep their originals for the geometry filter.
        nord.parkedAt(1), nord.parkedAt(3), nord.parkedAt(7), est.parkedAt(1), est.parkedAt(4),
        est.parkedAt(10), est.parkedAt(12), lazare.parkedAt(0, 4), lazare.parkedAt(5), lazare.parkedAt(8),
        montpar.parkedAt(2), montpar.parkedAt(6), auster.parkedAt(0), auster.parkedAt(2)};

    return lines;
}

inline auto parked() {
    return std::span(fleet()).last<14>();
}
inline auto services() {
    return std::span(fleet()).first(fleet().size() - parked().size());
}

// Door offsets and moving step are shared with the mesh and the probe.
inline double doorX(Profile q, double open) {
    return q.width + .022 + .028 * sm(0., .18, open);
}
inline double stepX(const Service &s, double open) {
    // At Bastille the deck is 32 cm below the metro floor. Extend the
    // retractable bridge over the warning strip before anyone steps out.
    const double tip = s.edge + (s.stock == Stock::Metro ? .51 : -.036);
    return std::lerp(profile(s.stock).width, tip, sm(0., .55, open));
}
inline double platformHeight(const Service &s) {
    return s.stock == Stock::M2 ? .88 : s.site == Site::Bastille ? .1555 : .59;
}
// The same inclined plate is used for drawing, contacts and gait.
inline double stepHeight(const Service &s, double open, double x) {
    const Profile q = profile(s.stock);
    const double u = sat((x - q.width + .025) / (stepX(s, open) - q.width + .025));
    const double outer = platformHeight(s) + .014;
    return std::lerp(q.floor - .012, outer, sm(0., .55, open) * u);
}
inline V velocity(const Service &s, const Motion &now, int i, V local) {
    if (!now.speed)
        return V(0.);
    // The outside of a car moves faster than the inside on a bend.
    auto at = [&](double offset) { return s.car(now.start + offset, i).at(local.x, local.y, local.z); };
    return (at(.01) - at(-.01)) * (now.speed / .02);
}
inline ActorHit contact(V point, V radius, double seconds) {
    for (const auto &s : fleet()) {
        const V delta = s.origin - point;
        if ((!s.viaduct && !s.track && abs(delta.y) > (s.site == Site::Montparnasse ? 11. : 6.) + radius.y) ||
            glm::dot(delta, delta) > sq(s.strip + 6. + radius.x))
            continue;
        const Motion now = s.motion(seconds);
        const Profile q = profile(s.stock);
        const double edge = stepX(s, now.doors);
        for (int i = 0; i < s.count; ++i) {
            const Car c = s.car(now.start, i);
            const V p = c.local(point);
            if (abs(p.z) > .5 * q.pitch + radius.z || abs(p.x) > max(q.width + .1, edge) + radius.x)
                continue;
            ActorProbe probe{p, radius};
            auto box = [&](double x, double y, double z, double w, double h, double l) {
                return probe.box({x, y, z}, {w, h, l});
            };
            const double front = q.end() - (c.cab ? q.cab : 0.);
            const double floor = q.floor - .16;
            // The moving panels on the platform side really clear the
            // doorway. Keep the lamp, sill, handrails and back partition.
            const int side = s.platform * c.sign;
            const double clear = q.leaf - .081 - radius.z;
            const bool recess = p.x * side > .11 + radius.x && p.y > q.floor + radius.y &&
                                p.y < .805 * q.top - .09 - radius.y &&
                                (abs(p.z - q.door(c.cab, 0)) < clear || abs(p.z - q.door(c.cab, 1)) < clear ||
                                 (q.doors() == 3 && abs(p.z - q.door(c.cab, 2)) < clear));
            // A vestibule remains hollow after the leaves shut. The walls
            // and moving panels still keep a drone out of a closed car.
            bool hit = !recess && (box(0., (floor + q.top - .21) * .5, (front - q.end()) * .5, q.width,
                                       (q.top - .21 - floor) * .5, (q.end() + front) * .5) ||
                                   box(0., q.top - .155, (front - q.end()) * .5, q.width * .78, .155,
                                       (q.end() + front) * .5));
            // The cab and its physics share the same longitudinal
            // section. Avoid a full-height box above the tapered bonnet.
            if (c.cab && !hit && !recess) {
                const double u = sat((p.z - front) / q.cab);
                double top = q.top;
                F a = nose(q, 1);
                for (int j = 2; j <= 6; ++j) {
                    const F b = nose(q, j);
                    if (p.z >= b.z) {
                        top = std::lerp(a.y, b.y, sat((a.z - p.z) / (a.z - b.z)));
                        break;
                    }
                    a = b;
                }
                const double halfWidth = q.width - (q.width - nose(q, 1).x) * sq(1. - sqrt(1. - u));
                hit = box(0., (floor + top) * .5, (front + q.end()) * .5, halfWidth, (top - floor) * .5,
                          q.cab * .5);
            }
            if (!hit) {
                hit = box(0., q.top + .079, (front - q.end()) * .5, .655, .092, (front + q.end()) * .16) ||
                      box(0., floor - .064, 0., .905, .1235, q.pitch * .235) ||
                      box(0., q.top * .46, -q.end() - .12, .68, q.top * .335, .1245) ||
                      (!c.cab && box(0., q.top * .46, q.end() + .12, .68, q.top * .335, .1245)) ||
                      (c.cab && s.stock != Stock::Express && box(0., .49, q.end() - .195, .206, .127, .322));
            }
            for (double z : {-q.bogie(), q.bogie()})
                if (!hit)
                    hit = box(0., q.wheel, z, 1.03, q.wheel, .053 * q.pitch + q.wheel);
            for (int d = 0; d < q.doors() && !hit; ++d) {
                const double z = q.door(c.cab, d);
                const double sign = p.x < 0. ? -1. : 1.;
                const double open = side == sign ? now.doors : 0.;
                const double half = q.leaf * .5, height = (.805 * q.top - q.floor) * .5;
                for (double panel : {-1., 1.})
                    if (!hit)
                        hit = box(sign * doorX(q, open), q.floor + height, z + panel * (.5 + open) * q.leaf,
                                  .027, height, half);
                if (!hit && side && now.doors > .04 && std::abs(p.z - z) < q.leaf + radius.z) {
                    const double top = stepHeight(s, now.doors, p.x * side);
                    hit =
                        box(side * (q.width + edge) * .5, top - .041, z, (edge - q.width) * .5, .041, q.leaf);
                    if (hit && std::abs(probe.normal.y) > .99) {
                        const double m =
                            (stepHeight(s, now.doors, edge) - (q.floor - .012)) / (edge - q.width + .025);
                        probe.normal = probe.normal.y * glm::normalize(V(-side * m, 1., 0.));
                    }
                }
            }
            if (!hit)
                continue;
            const V f(c.axis.x, 0., c.axis.z), n = probe.normal;
            const V normal = glm::normalize(c.lateral() * n.x + up * n.y + f * (n.z - n.y * c.axis.y));
            return {(s.stock == Stock::Metro || s.stock == Stock::M2) ? "Impact avec une rame de métro" : "Impact avec un train",
                    normal, velocity(s, now, i, p)};
        }
    }
    return {};
}
} // namespace ik::rail
