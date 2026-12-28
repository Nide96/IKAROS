#pragma once
#include "perth.hpp"
#include "traffic_corridor.hpp"
#include "deuche_route.hpp"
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
        bool deuche = false;
        unsigned driver = ~0u;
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
        bool delivery = false, precinct = false;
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
    unsigned calibratedApproaches = 0;
    std::array<std::vector<unsigned>, side * side> junctionCells;
    std::vector<Slot> slots;
    unsigned spareSlots = 0;
    deuche::Tour tour;
    traffic::Corridor corridor;
    Bounds corridorBounds;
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
    // Keep the original short slots for wheel tracks. In the linked block
    // a driver can wait much longer than eight seconds, so cull the block
    // once and resolve each of its drivers exactly once, in both solvers.
    bool vehicles(F eye, double seconds, float radius, auto visit) const {
        if (corridor.active() && corridorBounds.overlaps({eye - F(radius), eye + F(radius)}))
            for (unsigned i = 0; i < corridor.drivers(); ++i)
                if (visit(Slot{corridorBounds, corridor.route, i}))
                    return true;
        return query(eye, radius, [&](const Slot &s) {
            if (s.route != stationary && s.route == corridor.route)
                return false;
            // Thin the fleet by permanent driver identity, never by distance
            // or street segment. Keep all swept slots for contact queries:
            // the van crosses each seam on the original SUMO clock.
            if (s.route != stationary && routes[s.route].delivery) {
                const auto &r = routes[s.route];
                auto cycle = uint64_t((std::max(0., seconds) * 4. + .25 * r.phase) / step);
                if (s.index != cycle % (r.points.size() / step))
                    return false;
            }
            return visit(s);
        });
    }
    Pose pose(const Slot &s, double seconds, V *velocity = nullptr, Stride *stride = nullptr) const {
        if (s.route == stationary)
            return fixed[s.index];
        const Route &r = routes[s.route];
        const unsigned n = unsigned(r.points.size());
        const double time = std::max(0., seconds) * 4. + .25 * r.phase;
        const auto whole = uint64_t(time / step);
        const unsigned count = n / step;
        const bool linked = s.route == corridor.route && !stride;
        const unsigned driver = linked ? s.index : (s.index + count - unsigned(whole % count)) % count;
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
        double lap = double((whole + driver) / count);
        if (linked) {
            const auto clock = corridor.driver(driver, seconds);
            station = clock.station;
            lap = clock.lap;
            motion.rate = clock.rate;
            motion.brake = clock.brake;
            if (clock.rate < .9 && corridor.drivers() > 1) {
                // Driver IDs keep their cyclic order on the single lane.
                const unsigned leader = (driver + corridor.drivers() - 1) % corridor.drivers();
                double headway = traffic::wrap(corridor.driver(leader, seconds).station - station, n * .25);
                motion.following = headway < 2.8;
            }
        } else if (!r.rules.empty()) {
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
                lap -= 1.;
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
        const double travel = lap * r.length +
                              glm::mix(a.distance, i + 1 == n ? r.length : b.distance, f);
        if (stride) {
            stride->seed = key;
            stride->distance = travel;
        }
        int model = r.service || (key % 11 == 0) ? 14 + int(key % 3) : int((key ^ (key >> 6)) % 12);
        if (r.delivery)
            model = 15; // one delivery van instead of a taxi/shuttle convoy
        // The archived turn cue assumes cruising speed. Suppress it when
        // pulling away from a stop, where the car is still accelerating.
        float curve = glm::mix(a.brake, b.brake, f);
        float brake = std::max(motion.brake, curve * float(sm(.40, .96, motion.rate)));
        return {position,        axis,    float(traffic::wrap(travel / .32, 2 * pi)),
                brake,           model,   false,
                s.route,         station, motion.rate,
                motion.following, false, driver};
    }

    void regulate(const std::filesystem::path &path, const traffic::sumo::Cache &profiles) {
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
        unsigned controlled = 0;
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
            if (!yield) {
                ++controlled;
                r.rules.back().profile = profiles.get(lane.route, lane.stop, sites.size(),
                                                      wrap(lane.release - lane.arrival, interval));
                calibratedApproaches += bool(r.rules.back().profile);
            }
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
                // No vehicle can claim priority from a pedestrianised loop.
                // Preserve the junction ID for the archived signal profiles.
                if (!routes[a.route].precinct && !routes[b.route].precinct) {
                    a.gap = std::clamp(3.75 - headway, 0., 2.5);
                    install(a, true);
                }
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
            // Retain pedestrian crossings, archived SUMO profile indices
            // and IDs even when a former vehicle circuit is now pedestrian.
            // At Réaumur only the former market approach is pedestrian.
            // Retain the cross street's lights, braking and signal contacts.
            site.closedA = routes[a.route].precinct;
            site.closedB = site.paired() && routes[b.route].precinct;
            site.footOnly = site.closedA && (!site.paired() || site.closedB);
            junctionCells[row(a.center) * side + col(a.center)].push_back(id);
            sites.push_back(site);
        }
        require((in >> std::ws).eof());
        // Never mix two braking models in a partially installed network.
        if (calibratedApproaches != controlled || controlled != profiles.size()) {
            for (auto &route : routes)
                for (auto &rule : route.rules)
                    rule.profile.reset();
            calibratedApproaches = 0;
        }
    }

    void connect(const traffic::sumo::Cache &profiles, const std::filesystem::path &controls,
                 traffic::Flow flow) {
        traffic::Corridor plan;
        if (!calibratedApproaches || !plan.load(profiles, controls, perth, flow) ||
            plan.route >= routes.size() || plan.original >= sites.size())
            return;
        const auto &old = sites[plan.original];
        if (old.rule != traffic::Rule::Pelican || old.a.route != plan.route ||
            (old.paired() && old.b.route != plan.route))
            return;
        for (const auto &s : sites)
            if (s.id != plan.original && (s.a.route == plan.route || s.b.route == plan.route))
                return;
        const auto &points = routes[plan.route].points;
        traffic::Site first, second;
        first.id = plan.original;
        second.id = unsigned(sites.size());
        if (!plan.crossing(first, 0, points) || !plan.crossing(second, 1, points))
            return;
        // Assign the new index only after checking BOTH sides of the link.
        std::erase(junctionCells[row(old.a.center) * side + col(old.a.center)], plan.original);
        for (const auto &s : {first, second})
            junctionCells[row(s.a.center) * side + col(s.a.center)].push_back(s.id);
        sites[first.id] = std::move(first);
        sites.push_back(std::move(second));
        for (const auto &p : points)
            corridorBounds.add(p.p);
        // Expand by a spline control arm beyond the sampled route.
        corridorBounds.lo -= F(2.f);
        corridorBounds.hi += F(2.f);
        plan.deliveryOnly = routes[plan.route].delivery;
        corridor = std::move(plan);
    }

  public:
    explicit ParisTraffic(const std::filesystem::path &file, bool australian = false,
                          const std::filesystem::path &controls = {},
                          const std::filesystem::path &tourFile = {}, uint64_t session = 0,
                          traffic::Flow flow = traffic::Flow::Peak)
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
            if (!perth) {
                champs::alignLanes(points, [](Point &p) -> F & { return p.p; });
                // Identify the complete loops by their surveyed origin and
                // length, not by their order in a particular IKT export.
                const auto starts = [&](float x, float z, unsigned slots) {
                    F2 d = F2(points.front().p.x, points.front().p.z) - F2(x, z);
                    return n == slots * step && glm::dot(d, d) < 1.f;
                };
                // The service loop at Debelleyme uses the pedestrian link
                // from Poitou to Vieille-du-Temple. Keep its walker and SUMO
                // reference, but no circulating drivers or vehicle contacts.
                route.precinct = (!service && (starts(4212.01f, -3.94f, 4) ||       // Palmier
                                               starts(4226.40f, -1191.73f, 6))) ||  // Nil, Damiette, Forges
                                 (service && (starts(5376.58f, -443.92f, 7) ||     // Debelleyme
                                              starts(4390.67f, -446.83f, 8) ||    // Rambuteau, Saint-Denis to Sébastopol
                                              starts(4313.40f, -627.72f, 4) ||    // Rambuteau, Lescot
                                              starts(4115.06f, -1340.19f, 15) ||   // Poissonnière
                                              starts(3712.71f, -848.24f, 26) ||    // Montmartre, Aboukir
                                              starts(4171.80f, -806.00f, 4)));     // Montorgueil, Mauconseil
                route.delivery = service && (starts(4320.68f, -265.15f, 5) || // Saint-Denis
                                             starts(4315.84f, -635.77f, 3));  // North of Rambuteau, outside the footway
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
        if (!controls.empty()) {
            traffic::sumo::Cache profiles;
            profiles.load(controls.parent_path() / "queues.ikq", file, controls);
            regulate(controls, profiles);
            connect(profiles,controls,flow);
        }
        for (unsigned id = 0; id < total; ++id) {
            const auto &route = routes[id];
            const auto &points = route.points;
            if (route.precinct)
                continue;
            if (route.delivery && id != corridor.route)
                spareSlots += unsigned(points.size()) / step - 1;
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
            // Rue de Bretagne: no parking on the north side of the
            // two-way section. Free the delivery space at the market too.
            // Match surveyed positions so other IKT exports and vehicle
            // liveries retain their identities. Both solvers use this list.
            if (!perth && p.x > 5140.f && p.x < 5310.f && p.z < -641.f && p.z > -814.f) {
                constexpr F2 removed[] = {{5147.02f, -812.65f}, {5163.21f, -794.94f},
                                          {5183.76f, -772.02f}, {5199.66f, -754.05f},
                                          {5215.57f, -736.08f}, {5309.21f, -642.16f}};
                if (std::any_of(std::begin(removed), std::end(removed), [&](F2 target) {
                        F2 delta = F2(p.x, p.z) - target;
                        return glm::dot(delta, delta) < .04f;
                    }))
                    continue;
            }
            insert({{p, p}, stationary, unsigned(fixed.size())});
            fixed.push_back({p, axis, 0, 0, int((i * 7) % 12), true});
        }
        require(in.peek() == std::char_traits<char>::eof());
        if (!perth && !tourFile.empty())
            tour = deuche::Tour(tourFile, session);
    }
    const std::vector<traffic::Site> &junctions() const { return sites; }
    unsigned sumoApproaches() const { return calibratedApproaches; }
    const traffic::Corridor &linked() const { return corridor; }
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
                    if (!site.path || !p.yielding) {
                        pose.phone = false;
                        pose.gesture = 0.f;
                    }
                    float gaze = 0.f, weight = 0.f;
                    double age =
                        site.path ? site.trip(seconds).age : traffic::wrap(seconds - site.crossingStart);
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
                    probe.box(2.62 * up, s.lights() ? V(.20, .54, .17) : V(.36, .34, .045)) ||
                    (s.path && probe.box(1.83 * up, V(.10,.185,.145))))
                    hit = {"Impact avec un panneau ou un feu", basis * probe.normal};
            });
        });
        return hit;
    }
    bool paris() const { return !perth; }
    size_t moving() const {
        size_t local = corridor.active() ? routes[corridor.route].points.size() / step : 0;
        return slots.size() - fixed.size() - spareSlots + tour.active() - local + corridor.drivers();
    }
    // Number of seconds between free-flow arrivals for a local road.
    unsigned headway(unsigned route) const {
        const auto &r = routes.at(route);
        return r.precinct ? 0u : r.delivery ? unsigned(r.points.size()) / 4u : step / 4u;
    }
    size_t parked() const { return fixed.size(); }
    size_t circuits() const { return routes.size() + tour.active(); }
    const deuche::Tour &excursion() const { return tour; }
    // Keep Pose::wheel and every physics sample in radians. A few complete
    // turns of the *display* angle carry steering and turn signals without
    // changing the 32-byte instance, braking, motion tags or distant fade.
    // The rear and front tyres still roll through exactly the same distance.
    float wheelPose(const Pose &p, float distance2, double seconds) const {
        if (p.parked || distance2 > 80.f * 80.f || p.route >= circuits())
            return p.wheel;
        auto turn = [](F a, F b) { return a.z * b.x - a.x * b.z; };
        float angle, bend;
        if (p.deuche) {
            F previous = tour.heading(p.station - 1.2);
            angle = turn(previous, tour.heading(p.station + 1.2));
            bend = turn(previous, tour.heading(p.station + std::max(3., p.rate * 12.)));
        } else {
            const auto &points = routes[p.route].points;
            const unsigned n = unsigned(points.size());
            double station = 4. * p.station;
            unsigned i = unsigned(station);
            float u = float(station - i);
            auto heading = [&](unsigned k) {
                return glm::mix(points[k % n].axis, points[(k + 1) % n].axis, u);
            };
            // Wheelbase times signed curvature in the vehicle frame. Clamp to
            // 0.12 rad to keep both tyre shoulders inside the swept body box.
            F previous = heading(i + n - 1), next = heading(i + 1);
            float span = glm::mix(glm::distance(points[(i + n - 1) % n].p, points[(i + 1) % n].p),
                                  glm::distance(points[i % n].p, points[(i + 2) % n].p), u);
            angle = 2.58f * turn(previous, next) / std::max(.1f, span);
            // Look ahead 1.5 s on the planned path, including while queued.
            // The clock is independent of frame rate, camera and draw order.
            bend = turn(previous, heading(i + 6));
        }
        int steer = int(std::round(std::clamp(angle, -.12f, .12f) * 100.f));
        int flash = std::abs(bend) > .34f && traffic::wrap(seconds * 1.4 + p.route * .273, 1.) < .48
                        ? (bend < 0.f ? 1 : 2)
                        : 0;
        if (steer == 0 && flash == 0)
            return p.wheel;
        // Reserve turns 0 and 1 for unencoded rolls including 2 pi rounded.
        int code = 14 + steer + 25 * flash;
        // Leave headroom on either side of integer multiples of 2 pi.
        return float(2. * pi * code + std::clamp(double(p.wheel), .00005, 2. * pi - .00005));
    }
    template <class Visitor> void visit(F eye, double seconds, float radius, Visitor callback) const {
        if (tour.active()) {
            auto car = tour.pose(seconds);
            F d = car.position - eye;
            float d2 = glm::dot(d, d);
            if (d2 <= radius * radius) {
                Pose p{car.position, car.axis, float(traffic::wrap(car.distance / .317, 2 * pi)), car.brake,
                       deuche::Tour::livery, false, unsigned(routes.size()), car.distance, car.speed / 8., false, true};
                callback(p, d2);
            }
        }
        vehicles(eye, seconds, radius, [&](const Slot &s) {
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
        if (tour.active()) {
            auto car = tour.pose(seconds);
            if (Car::touchesPose(p, radius.x, &hit.normal, {car.position, car.axis, 0.}, false, false,
                                 radius.y, &hit.depth, true)) {
                hit.cause = "Impact avec un véhicule";
                hit.velocity = car.velocity;
                return hit;
            }
        }
        vehicles(F(p), seconds, 3.f + 2.f * float(radius.x), [&](const Slot &s) {
            V velocity(0);
            const Pose q = pose(s, seconds, &velocity);
            if (!Car::touchesPose(p, radius.x, &hit.normal, {q.position, q.axis, 0.}, false, q.tall(),
                                  radius.y, &hit.depth, q.deuche))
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
// One immutable city per process. Free flights initialise it before the
// render workers. Benchmarks, test probes and authored flights use phase zero.
inline const ParisTraffic &parisTraffic(uint64_t session = 0) {
    static const ParisTraffic city(resource("assets/paris/traffic.ikt"), false,
                                   resource("assets/paris/junctions.ikj"),
                                   resource("assets/paris/deuche.ikv"), session, traffic::requestedFlow());
    return city;
}
inline const ParisTraffic &perthTraffic() {
    static const ParisTraffic city(resource("assets/perth/traffic.ikt"), true,
                                   resource("assets/perth/junctions.ikj"), {}, 0, traffic::requestedFlow());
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
