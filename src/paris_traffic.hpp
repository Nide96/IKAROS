#pragma once
#include "perth.hpp"
#include <fstream>

namespace ik {
// IKT1 stores closed, quarter-second trajectories. Every 32 samples another
// vehicle follows with the same timing. The offline solver assigns a phase
// per junction circuit, so camera culling never changes right of way.
class ParisTraffic {
  public:
    struct Pose {
        F position, axis;
        float wheel, brake;
        int variant;
        bool parked;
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
        double distance;
    };
    Pose pose(const Slot &s, double seconds, V *velocity = nullptr, Stride *stride = nullptr) const {
        if (s.route == stationary)
            return fixed[s.index];
        const Route &r = routes[s.route];
        const unsigned n = unsigned(r.points.size());
        const double time = std::max(0., seconds) * 4. + .25 * r.phase;
        const auto whole = uint64_t(time / step);
        const double u = time - double(whole) * step;
        const unsigned i = s.index * step + unsigned(u);
        const float f = float(u - unsigned(u));
        const auto &a = r.points[i], &b = r.points[(i + 1) % n];
        if (velocity)
            *velocity = 4. * V(b.p - a.p);
        F axis = glm::mix(a.axis, b.axis, f);
        axis /= glm::length(F2(axis.x, axis.z));
        // Keep the livery and odometer attached to the driver when crossing
        // a slot boundary or the seam of a circuit.
        const unsigned count = n / step;
        const unsigned driver = (s.index + count - unsigned(whole % count)) % count;
        const double travel = double((whole + driver) / count) * r.length +
                              glm::mix(a.distance, i + 1 == n ? r.length : b.distance, f);
        const unsigned key = s.route * 617u + driver * 179u;
        if (stride)
            *stride = {key, travel};
        int model = r.service || (key % 11 == 0) ? 14 + int(key % 3) : int((key ^ (key >> 6)) % 12);
        return {glm::mix(a.p, b.p, f),         axis,  float(std::fmod(travel / .32, 2 * pi)),
                glm::mix(a.brake, b.brake, f), model, false};
    }

  public:
    explicit ParisTraffic(const std::filesystem::path &file, bool australian = false) : perth(australian) {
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
            for (unsigned i = 0; i < n; i += step) {
                Slot s{{}, id, i / step};
                for (unsigned j = 0; j <= step; ++j)
                    s.bounds.add(points[(i + j) % n].p);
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
                callback(p.position, p.axis, rate * glm::length(velocity), stride.distance, stride.seed);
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
    static const ParisTraffic city(resource("assets/paris/traffic.ikt"));
    return city;
}
inline const ParisTraffic &perthTraffic() {
    static const ParisTraffic city(resource("assets/perth/traffic.ikt"), true);
    return city;
}
// Both the flying aircraft and its unpowered tumble use the same local
// traffic query. The network replaces road vehicles but keeps Seine boats.
inline ActorHit vehicleAt(V p, V radius, double seconds, bool paris, bool network) {
    if (!paris || network) {
        auto car = (paris ? parisTraffic() : perthTraffic()).vehicleContact(p, seconds, radius);
        if (car.cause)
            return car;
    }
    return perthMap(paris).metro.vehicleContact(p, seconds, radius, paris && network);
}
} // namespace ik
