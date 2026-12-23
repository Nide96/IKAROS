#pragma once
#include "perth.hpp"
#include "traffic_rules.hpp"
#include <fstream>

namespace ik {
// IKT1 stores closed, quarter-second trajectories. Every 32 samples another
// vehicle follows with the same timing. The offline solver assigns a phase
// per junction circuit, with local queues layered onto that schedule.
class ParisTraffic {
  public:
    struct Pose {
        F position, axis;
        float wheel, brake;
        int variant;
        bool parked;
        unsigned route = ~0u;
        double station = 0., rate = 1.;
        bool following = false;
        bool tall() const { return variant == 14 || variant == 15; }
    };

  private:
    struct Point {
        F p, axis;
        float distance, brake;
    };
    struct Route {
        std::vector<Point> points;
        float length;
        unsigned phase;
        bool service;
        std::vector<traffic::Driver> rules;
    };
    struct Slot {
        Bounds bounds;
        unsigned route, index;
    };
    // Index the swept bounds of an eight-second section, including the end
    // point shared with the next section. One cell query per physics step.
    static constexpr int side = 64;
    static constexpr unsigned step = 32, stationary = ~0u;
    std::array<std::vector<unsigned>, side * side> cells;
    std::vector<Route> routes;
    std::vector<Pose> fixed;
    std::vector<traffic::Site> sites;
    std::array<std::vector<unsigned>, side * side> junctionCells;
    std::vector<Slot> slots;
    // IKS1 covers a wider area than the Paris strip. Keep the existing
    // Paris grid unchanged and centre the Perth grid on the Swan.
    const bool perth;
    int cell(float x) const { return int(std::clamp(x / (perth ? 192.f : 128.f), 0.f, float(side - 1))); }
    int col(F p) const { return cell(p.x + (perth ? 6144.f : 2048.f)); }
    int row(F p) const { return cell(p.z + (perth ? 6144.f : 4096.f)); }
    void insert(Slot s) {
        for (int z = row(s.bounds.lo); z <= row(s.bounds.hi); ++z)
            for (int x = col(s.bounds.lo); x <= col(s.bounds.hi); ++x)
                cells[z * side + x].push_back(unsigned(slots.size()));
        slots.push_back(s);
    }
    template <class Visitor> bool query(F eye, float radius, Visitor visit) const {
        F lo = eye - F(radius), hi = eye + F(radius);
        int x0 = col(lo), z0 = row(lo);
        for (int z = z0; z <= row(hi); ++z)
            for (int x = x0; x <= col(hi); ++x)
                for (unsigned id : cells[z * side + x]) {
                    const auto &s = slots[id];
                    // The first shared cell owns this section. No mutable
                    // stamp table between the render and simulation threads.
                    if (!s.bounds.overlaps({lo, hi}) || (x > x0 && col(s.bounds.lo) != x) ||
                        (z > z0 && row(s.bounds.lo) != z))
                        continue;
                    if (visit(s))
                        return true;
                }
        return false;
    }
    struct Stride {
        unsigned seed;
        double distance, rate;
        int destination;
    };
    Pose pose(const Slot &s, double seconds, V *velocity = nullptr, Stride *stride = nullptr) const {
        if (s.route == stationary)
            return fixed[s.index];
        const Route &r = routes[s.route];
        const unsigned n = unsigned(r.points.size());
        const double time = std::max(0., seconds) * 4. + .25 * r.phase;
        const auto whole = uint64_t(time / step);
        const unsigned count = n / step;
        const unsigned driver = (s.index + count - unsigned(whole % count)) % count;
        const unsigned key = s.route * 617u + driver * 179u;
        double u = time - double(whole) * step;
        if (stride) {
            // Each slot covers 32 samples at 4/3 Hz in pedestrian time.
            // A new clock at each join is safe because both endpoints
            // match the unmodified track in position and velocity.
            auto clock = paris_walk::itinerary(key + unsigned(whole) * 373u, .75 * u, 24., 24., 1.);
            stride->destination = clock.destination;
            u += clock.offset / .75;
            stride->rate = clock.rate;
        }
        traffic::Motion motion;
        double station = (s.index * step + u) * .25;
        bool previousLap = false;
        if (!r.rules.empty()) {
            for (const auto &rule : r.rules) {
                // Leave five seconds for anticipation before the stop. Only
                // the free-flow clock selects the driver and the section.
                double approach = traffic::wrap(station - rule.station + 5., n * .25) - 5.;
                motion = rule.motion(approach, std::max(0., seconds) - approach);
                if (motion.delay > 0.)
                    break;
            }
            station -= motion.delay;
            if (station < 0.) {
                previousLap = true;
                station += n * .25;
            }
        }
        u = 4. * station;
        const unsigned i = unsigned(u) % n;
        const float f = float(u - unsigned(u));
        const auto &a = r.points[i], &b = r.points[(i + 1) % n];
        F position;
        if (stride) {
            position = glm::mix(a.p, b.p, f);
            if (velocity)
                *velocity = 4. * V(b.p - a.p);
        } else {
            // Periodic cubic Hermite in local metres. Match both the baked
            // positions and their central tangents, including the last turn.
            // Use the analytical derivative for impact velocity.
            const F chord = b.p - a.p;
            const F left = .5f * (chord - (a.p - r.points[i ? i - 1 : n - 1].p));
            const F right = .5f * (r.points[(i + 2) % n].p - b.p - chord);
            const F bend = glm::mix(left, right, f);
            position = a.p + f * (chord - (1.f - f) * bend);
            if (velocity)
                *velocity =
                    (4. * motion.rate) * V(chord + (2.f * f - 1.f) * bend - f * (1.f - f) * (right - left));
        }
        // The junction solver plans clearance using the longer baseline
        // through two neighbouring samples. A car spans several metres.
        // Avoid swinging the nose out on a single short spline segment.
        F axis = glm::mix(a.axis, b.axis, f);
        axis /= glm::length(F2(axis.x, axis.z));
        // Keep the livery and odometer attached to the driver when crossing
        // a slot boundary or the seam of a circuit.
        const double travel = (double((whole + driver) / count) - double(previousLap)) * r.length +
                              glm::mix(a.distance, i + 1 == n ? r.length : b.distance, f);
        if (stride) {
            stride->seed = key;
            stride->distance = travel;
        }
        int model = r.service || (key % 11 == 0) ? 14 + int(key % 3) : int((key ^ (key >> 6)) % 12);
        // The archived turn cue assumes cruising speed. Suppress it when
        // pulling away from a stop, where the car is still accelerating.
        float curve = glm::mix(a.brake, b.brake, f);
        float brake = std::max(motion.brake, curve * float(sm(.40, .96, motion.rate)));
        return {position,        axis,    float(traffic::wrap(travel / .32, 2 * pi)),
                brake,           model,   false,
                s.route,         station, motion.rate,
                motion.following};
    }

    void regulate(const std::filesystem::path &path) {
        using namespace traffic;
        std::ifstream in(path);
        auto require = [&](bool ok) {
            if (!ok)
                throw std::runtime_error("Carrefours invalides dans " + path.string());
        };
        std::string magic;
        unsigned total, count;
        require(bool(in >> magic >> total >> count) && magic == "IKJ1" && total == routes.size() &&
                count <= total);
        auto read = [&](Approach &lane, bool optional) {
            require(bool(in >> lane.route >> lane.stop >> lane.conflict));
            if (optional && lane.route == ~0u)
                return;
            require(lane.route < total);
            const auto &route = routes[lane.route];
            const auto &points = route.points;
            require(lane.stop < points.size() && lane.conflict < points.size());
            const auto &p = points[lane.stop];
            lane.center = p.p;
            lane.grade = p.axis.y;
            lane.forward = p.axis * F(1, 0, 1);
            lane.post = lane.center + 2.85f * p.axis +
                        (perth ? -2.35f : 2.35f) * glm::cross(lane.forward, F(0, 1, 0)) - F(0, .8f, 0);
            lane.arrival = .25 * lane.stop - route.phase / 16.;
        };
        auto install = [&](Approach &lane, bool yield, int emptySlot = -1) {
            auto &r = routes[lane.route];
            double length = r.points.size() * .25;
            require(length >= (yield ? 16. : 32.));
            if (!yield) {
                double wait = wrap(lane.release - lane.arrival, interval);
                require(wait >= 2. && wait <= 6.);
                // Convert 4.48 m of body plus 2 m of clear space into a
                // conservative time at the slowest part of this approach.
                double slowest = 20.;
                for (unsigned i = 0; i < r.points.size(); ++i) {
                    double u = wrap(.25 * (double(i) - lane.stop) + 5., length) - 5.;
                    if (u > 17.)
                        continue;
                    float speed = 4.f * glm::length(r.points[(i + 1) % r.points.size()].p - r.points[i].p);
                    slowest = std::min(slowest, double(speed));
                }
                lane.gap = 6.48 / slowest;
                require(lane.gap < 3.);
            }
            double recovery = yield ? 9. : 16.;
            for (auto &other : r.rules) {
                double next = wrap(.25 * lane.stop - other.station, length);
                require(std::min(next, length - next) >= 25.);
                other.recovery = std::min(other.recovery, next - 14.);
                recovery = std::min(recovery, length - next - 14.);
            }
            r.rules.push_back({.25 * lane.stop, lane.release, lane.gap, recovery, yield, emptySlot});
        };
        for (unsigned id = 0; id < count; ++id) {
            traffic::Site site;
            unsigned rule;
            require(bool(in >> rule) && rule <= 3);
            site.id = id;
            site.rule = Rule(rule);
            read(site.a, false);
            read(site.b, site.pedestrian());
            auto &a = site.a;
            auto &b = site.b;
            auto anchor = [&](Approach &lane) {
                require(bool(in >> lane.post.y) && abs(lane.center.y - .8f - lane.post.y) < .46f);
            };
            anchor(a);
            if (site.paired() && site.rule != Rule::GiveWay)
                anchor(b);
            if (site.rule == Rule::GiveWay) {
                // The priority route retains its original through speed.
                // Predict its last arrival before the secondary stream.
                auto at = [&](const Approach &l) { return .25 * l.conflict - routes[l.route].phase / 16.; };
                double headway = wrap(at(a) - at(b), interval);
                a.gap = std::clamp(3.75 - headway, 0., 2.5);
                install(a, true);
            } else {
                double offset = site.paired() ? std::remainder(b.arrival - a.arrival, interval) : 0.;
                double green = a.arrival + .5 * offset;
                if (site.pedestrian()) {
                    require(bool(in >> site.start.x >> site.start.z >> site.end.x >> site.end.z));
                    for (auto &h : site.floor)
                        require(bool(in >> h) && abs(h) < 500);
                    site.start.y = site.floor.front();
                    site.end.y = site.floor.back();
                    float distance = glm::length((site.end - site.start) * F(1, 0, 1));
                    require(distance > 5.f && distance < 12.f && glm::distance(site.start, a.center) < 20.f);
                    site.duration = std::max(5.5, distance / 1.77 + .5);
                    // Longer walks start earlier if they need more than the
                    // normal crossing window. Short ones clear independently.
                    site.crossingStart = green + std::min(-1.65, 4.30 - site.duration);
                    // Even an unsignalled zebra reserves the whole crossing
                    // until the pedestrian has reached the opposite kerb.
                    a.release = b.release = site.crossingStart + site.duration + .62;
                } else {
                    a.release = green + 4.15;
                    b.release = a.release + interval;
                }
                install(a, false, site.emptySlot());
                if (site.paired())
                    install(b, false, site.emptySlot());
            }
            // Index once on the primary stop. A nearby query includes the
            // opposing stop, signs and the entire measured walking strip.
            if (site.paired())
                require(glm::distance(a.center, b.center) < 46.f);
            junctionCells[row(a.center) * side + col(a.center)].push_back(id);
            sites.push_back(site);
        }
        require((in >> std::ws).eof());
    }

  public:
    explicit ParisTraffic(const std::filesystem::path &file, bool australian = false,
                          const std::filesystem::path &controls = {})
        : perth(australian) {
        static_assert(sizeof(F) == 12);
        std::ifstream in(file, std::ios::binary);
        auto require = [&](bool ok) {
            if (!ok)
                throw std::runtime_error("Circulation absente ou invalide : " + file.string());
        };
        auto read = [&](auto &v) { require(bool(in.read(reinterpret_cast<char *>(&v), sizeof(v)))); };
        auto valid = [this](F p) {
            return glm::all(glm::lessThan(glm::abs(p), F(8300, 500, perth ? 6150 : 5000)));
        };
        uint32_t magic, total, parked;
        read(magic);
        read(total);
        read(parked);
        require(magic == 0x31544b49 && total && total <= 4096 && parked <= 50000);
        routes.reserve(total);
        unsigned remaining = 1u << 20;
        for (unsigned id = 0; id < total; ++id) {
            uint32_t n, service, phase;
            read(n);
            read(service);
            read(phase);
            require(n >= step * 2 && !(n % step) && n <= remaining && service <= 1 && phase < 128);
            remaining -= n;
            auto &route = routes.emplace_back();
            route.phase = phase;
            route.service = service;
            auto &points = route.points;
            points.resize(n);
            for (auto &p : points) {
                read(p.p);
                require(valid(p.p));
            }
            float distance = 0;
            for (unsigned i = 0; i < n; ++i) {
                auto &q = points[i];
                F back = q.p - points[(i + n - 1) % n].p;
                F front = points[(i + 1) % n].p - q.p;
                F tangent = back + front;
                float norm = glm::length(F2(tangent.x, tangent.z));
                float stride = glm::length(front);
                require(norm > .05f && stride < 5.f && glm::dot(back, front) > 0);
                q.axis = tangent / norm;
                q.distance = distance;
                q.brake = std::clamp((glm::length(back) - stride) * 10.f, 0.f, 1.f);
                distance += stride;
            }
            route.length = distance;
        }
        if (!controls.empty())
            regulate(controls);
        for (unsigned id = 0; id < total; ++id) {
            const auto &route = routes[id];
            const auto &points = route.points;
            // The former service loop crosses the pedestrian promenade of
            // the Jardin Nelson-Mandela. Omit the entire loop from the shared
            // drawing/contact index, preserving IKT/IKJ IDs for nearby streets.
            if (!perth && route.service && std::any_of(points.begin(), points.end(), [](const auto &q) {
                    F2 d = F2(q.p.x, q.p.z) - F2(4119.34f, -619.73f);
                    return glm::dot(d, d) < 36.f;
                }))
                continue;
            unsigned n = unsigned(points.size());
            for (unsigned i = 0; i < n; i += step) {
                Slot s{{}, id, i / step};
                // Include the Bezier control polygon so a curve crossing a
                // cell edge is still found by a narrow local contact query.
                unsigned lookBack = route.rules.empty() ? 0u : step;
                for (unsigned j = 0; j <= step + lookBack; ++j) {
                    unsigned k = (i + n - lookBack + j) % n;
                    F p = points[k].p;
                    F arm = (points[(k + 1) % n].p - points[k ? k - 1 : n - 1].p) / 6.f;
                    s.bounds.add(p);
                    if (j > 0)
                        s.bounds.add(p - arm);
                    if (j < step + lookBack)
                        s.bounds.add(p + arm);
                }
                insert(s);
            }
        }
        fixed.reserve(parked);
        for (unsigned i = 0; i < parked; ++i) {
            F p, axis;
            read(p);
            read(axis);
            require(valid(p) && std::abs(glm::length(F2(axis.x, axis.z)) - 1.f) < .001f &&
                    std::abs(axis.y) < .2f);
            fixed.push_back({p, axis, 0, 0, int((i * 7) % 12), true});
            insert({{p, p}, stationary, i});
        }
        require(in.peek() == std::char_traits<char>::eof());
    }
    const std::vector<traffic::Site> &junctions() const { return sites; }
    void localSites(F eye, float radius, auto visit) const {
        float reach = radius + 50.f;
        F lo = eye - F(reach), hi = eye + F(reach);
        for (int z = row(lo); z <= row(hi); ++z)
            for (int x = col(lo); x <= col(hi); ++x)
                for (auto id : junctionCells[z * side + x]) {
                    const auto &site = sites[id];
                    F d = site.a.center - eye;
                    if (glm::dot(d, d) <= reach * reach)
                        visit(site);
                }
    }
    void crossings(F eye, double seconds, float radius, auto callback) const {
        localSites(eye, radius, [&](const traffic::Site &site) {
            if (site.pedestrian())
                site.walker(seconds, [&](paris_walk::Place p, double walk, unsigned seed, bool covered) {
                    F delta = p.point - eye;
                    if (glm::dot(delta, delta) > radius * radius)
                        return;
                    // Look at approaching drivers and acknowledge a stop.
                    // Query around the walker, independent of the camera.
                    auto &pose = p.manner;
                    pose.phone = false;
                    pose.gesture = 0.f;
                    float gaze = 0.f, weight = 0.f;
                    double age = traffic::wrap(seconds - site.crossingStart);
                    float wave = float(sm(.1, .6, age) * (1. - sm(.8, 1.65, age)));
                    visit(p.point, seconds, 15.f, [&](const Pose &car, float d2) {
                        if (car.route != site.a.route && (!site.paired() || car.route != site.b.route))
                            return;
                        F toCar = car.position - p.point;
                        float approaching = -glm::dot(toCar, car.axis);
                        float attention = float(sm(-1., 2., approaching) * (1. - sm(5., 15., sqrtf(d2))));
                        float side = glm::dot(toCar, glm::cross(p.forward, F(0, 1, 0)));
                        gaze += attention * std::clamp(side * .42f, -1.05f, 1.05f);
                        weight += attention;
                        pose.gesture = std::max(pose.gesture, wave * pose.moving * attention * car.brake);
                    });
                    pose.gaze = pose.gaze * std::max(0.f, 1.f - weight) + gaze / std::max(1.f, weight);
                    callback(p, walk, seed, covered);
                });
        });
    }
    ActorHit signalContact(V point, V radius) const {
        ActorHit hit;
        localSites(F(point), float(radius.x), [&](const traffic::Site &s) {
            s.signs([&](const traffic::Approach &lane) {
                if (hit.cause)
                    return;
                V forward(lane.forward);
                glm::dmat3 basis(glm::cross(forward, up), up, forward);
                ActorProbe probe{glm::transpose(basis) * (point - V(lane.post)), radius};
                if (probe.capsule(V(0), 2.6 * up, .057) ||
                    probe.box(2.62 * up, s.lights() ? V(.20, .54, .17) : V(.36, .34, .045)))
                    hit = {"Impact avec un panneau ou un feu", basis * probe.normal};
            });
        });
        return hit;
    }
    bool paris() const { return !perth; }
    size_t moving() const { return slots.size() - fixed.size(); }
    size_t parked() const { return fixed.size(); }
    size_t circuits() const { return routes.size(); }
    template <class Visitor> void visit(F eye, double seconds, float radius, Visitor callback) const {
        query(eye, radius, [&](const Slot &s) {
            const Pose p = pose(s, seconds);
            F delta = p.position - eye;
            float d2 = glm::dot(delta, delta);
            if (d2 <= radius * radius)
                callback(p, d2);
            return false;
        });
    }
    // A footpath uses the same spatial index and closed clock as a road,
    // with an independent stride phase that follows distance, even in turns.
    template <class Visitor> void pedestrians(F eye, double seconds, float radius, Visitor callback) const {
        constexpr double rate = 1. / 3.;
        query(eye, radius, [&](const Slot &s) {
            if (s.route == stationary)
                return false;
            V velocity(0);
            Stride stride{};
            const Pose p = pose(s, seconds * rate, &velocity, &stride);
            F delta = p.position - eye;
            if (glm::dot(delta, delta) <= radius * radius)
                callback(p.position, p.axis, rate * glm::length(velocity) * stride.rate, stride.distance,
                         stride.seed, stride.rate, stride.destination);
            return false;
        });
    }
    // Approximate straight portions with longer segments. Keep the actual
    // wheel paths through corners so the two ribbons join even on hairpins.
    template <class Visitor> void tracks(F eye, float radius, Visitor segment) const {
        query(eye, radius, [&](const Slot &s) {
            if (s.route == stationary)
                return false;
            const auto &path = routes[s.route].points;
            auto at = [&](unsigned j) -> const Point & { return path[(s.index * step + j) % path.size()]; };
            auto wheel = [](const Point &p, float offset) {
                return p.p + F(p.axis.z * offset, -.8f, -p.axis.x * offset);
            };
            for (unsigned i = 0; i < step;) {
                unsigned end = i + 1;
                while (end < step && end < i + 4) {
                    const auto &p = at(end + 1);
                    F d = p.p - at(i).p;
                    if (glm::dot(d, d) > 36.f || glm::dot(at(i).axis, p.axis) < .9994f ||
                        std::abs(d.y - d.x * at(i).axis.x * at(i).axis.y -
                                 d.z * at(i).axis.z * at(i).axis.y) > .07f)
                        break;
                    ++end;
                }
                for (float offset : {-.79f, .79f})
                    segment(wheel(at(i), offset), wheel(at(end), offset));
                i = end;
            }
            return false;
        });
    }
    ActorHit vehicleContact(V p, double seconds, V radius) const {
        ActorHit hit;
        query(F(p), 3.f + 2.f * float(radius.x), [&](const Slot &s) {
            V velocity(0);
            const Pose q = pose(s, seconds, &velocity);
            if (!Car::touchesPose(p, radius.x, &hit.normal, {q.position, q.axis, 0.}, false, q.tall(),
                                  radius.y, &hit.depth))
                return false;
            hit.cause = q.parked ? "Impact avec une voiture garée" : "Impact avec un véhicule";
            hit.velocity = velocity;
            return true;
        });
        return hit;
    }
    bool hit(V p, double seconds, double radius, V *normal = nullptr) const {
        auto contact = vehicleContact(p, seconds, V(radius));
        if (contact.cause && normal)
            *normal = contact.normal;
        return contact.cause != nullptr;
    }
};
inline const ParisTraffic &parisTraffic() {
    static const ParisTraffic city(resource("assets/paris/traffic.ikt"), false,
                                   resource("assets/paris/junctions.ikj"));
    return city;
}
inline const ParisTraffic &perthTraffic() {
    static const ParisTraffic city(resource("assets/perth/traffic.ikt"), true,
                                   resource("assets/perth/junctions.ikj"));
    return city;
}
// The same closed circuits run in both renderers, including the static
// scenery profiles. Only barges still use the packaged IKS motion records.
inline const ParisTraffic &roadTraffic(bool paris) {
    return paris ? parisTraffic() : perthTraffic();
}
inline ActorHit vehicleAt(V p, V radius, double seconds, bool paris) {
    auto hit = roadTraffic(paris).vehicleContact(p, seconds, radius);
    if (hit.cause || !paris)
        return hit;
    return perthMap(true).metro.vehicleContact(p, seconds, radius, true);
}
} // namespace ik
