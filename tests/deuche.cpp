// Geometry, continuous road occupancy and independent full-lap checks.
// No renderer, GPU device or performance measurement is involved.
#include "deuche.hpp"
#include "paris_traffic.hpp"
#include <iostream>

using namespace ik;
static void check(bool valid, const char *reason) {
    if (!valid)
        throw std::runtime_error(reason);
}

static void model(bool near) {
    auto mesh = deuche::car(near);
    F lo(5), hi(-5);
    int wheels[2][2]{}, lamps = 0, glass = 0;
    for (const auto &v : mesh.v) {
        check(std::isfinite(glm::length(v.p)) && std::isfinite(glm::length(v.c)), "Invalid car vertex");
        check(std::abs(glm::length(v.n) - 1.f) < .001f, "Invalid car normal");
        lo = glm::min(lo, v.p);
        hi = glm::max(hi, v.p);
        if (v.mat == 6.25f || v.mat == 7.25f) {
            int front = v.mat == 6.25f;
            float radius = glm::length(F2(v.p.z - (front ? 1.2f : -1.2f), v.p.y + .47f));
            check(radius <= .318f, "Wheel outside the rolling radius");
            wheels[front][v.p.x > 0] += radius > .31f;
        }
        lamps += v.mat == 2 && v.p.z > 1.65f;
        glass += v.mat >= 1 && v.mat < 1.5f;
    }
    for (size_t j = 0; j < mesh.idx.size(); j += 3) {
        auto &a = mesh.v.at(mesh.idx[j]);
        auto b = mesh.v.at(mesh.idx[j + 1]);
        auto c = mesh.v.at(mesh.idx[j + 2]);
        check(glm::dot(glm::cross(b.p - a.p, c.p - a.p), a.n) > 0, "Inverted surface");
    }
    std::cout << (near ? "Near " : "Far ") << mesh.idx.size() / 3 << " triangles • height " << hi.y - lo.y
              << " width " << hi.x - lo.x << " length " << hi.z - lo.z << "\n";
    if (near)
        for (auto &row : wheels)
            for (int count : row)
                check(count >= 12, "Missing wheel");
    check(lo.y >= -.79f && hi.y <= .81f && lo.z >= -1.92f && hi.z <= 1.92f && lo.x >= -.75f && hi.x <= .75f,
          "Car outside contact dimensions");
    check(lamps > 5 && glass > 50, "Missing headlamps or glazing");
}
static double clearance(F d, F t, F u, double l = 2.24, double w = .99) {
    F x = t * F(1, 0, 1), y = u * F(1, 0, 1);
    auto side = [](F a) { return F(a.z, 0, -a.x); };
    auto gap = [&](F axis) {
        return std::abs(glm::dot(d, axis)) - 1.92 * std::abs(glm::dot(x, axis)) -
               .75 * std::abs(glm::dot(side(x), axis)) - l * std::abs(glm::dot(y, axis)) -
               w * std::abs(glm::dot(side(y), axis));
    };
    return std::max({gap(x), gap(side(x)), gap(y), gap(side(y))});
}

static void checkLap(const ParisTraffic &net, int hz) {
    const auto &trip = net.excursion();
    check(trip.active() && !perthTraffic().excursion().active(), "Missing Paris tour or duplicated in Perth");
    const double period = trip.duration();
    check(period == 1280 && trip.length() >= 9000, "Short or out-of-phase tour");
    const int steps = int(period * hz);
    double closest = 100., closestT = 0, walk = 100., path = 0., speed = 0., acceleration = 0.;
    int red = 0, stopped = 0, signals = 0;
    auto last = trip.pose(0.);
    for (int tick = 1; tick <= steps; tick++) {
        const double t = double(tick) / hz;
        const auto car = trip.pose(t);
        const auto p = car.position;
        check(std::abs(glm::length(F2(car.axis.x, car.axis.z)) - 1.f) < .0001f, "Invalid heading");
        double ds = glm::distance(p, last.position);
        path += ds;
        speed = std::max(speed, car.speed);
        acceleration = std::max(acceleration, hz * std::abs(car.speed - last.speed));
        check(ds < 10.1 / hz + .001 && glm::dot(last.axis, car.axis) > .99f, "Discontinuous motion");
        if (car.speed == 0.) {
            check(car.brake == 1.f, "Stopped without brakes");
            ++stopped;
        }
        int unique = 0;
        net.visit(p, t, 6.6f, [&](const ParisTraffic::Pose &q, float d2) {
            if (q.deuche) {
                check(q.variant == deuche::Tour::livery && d2 == 0.f, "Missing car at the expected point");
                ++unique;
                return;
            }
            if (std::abs(p.y - q.position.y) > 1.9f)
                return;
            double m = clearance(q.position - p, car.axis, q.axis);
            if (m < closest) {
                closest = m;
                closestT = t;
            }
        });
        check(unique == 1, "Duplicated or missing car");
        net.localSites(p, 5.f, [&](const traffic::Site &site) {
            if (site.pedestrian())
                site.walker(t, [&](const paris_walk::Place &w, double, unsigned, bool) {
                    if (std::abs(w.point.y + .8f - p.y) < 1.9f)
                        walk = std::min(walk, clearance(p - w.point, car.axis, car.axis, .36, .36));
                });
            if (site.lights())
                site.signs([&](const traffic::Approach &a) {
                    F d = p - a.center;
                    double before = glm::dot(last.position - a.center, a.forward);
                    if (before <= .25 && glm::dot(d, a.forward) > .25f &&
                        glm::dot(car.axis, a.forward) > .80f &&
                        std::abs(d.x * a.forward.z - d.z * a.forward.x) < 1.96f && std::abs(d.y) < 2.) {
                        ++signals;
                        red += a.aspect(t, site.pedestrian()) == traffic::Aspect::Red;
                    }
                });
        });
        if (tick % hz == 0) {
            auto h = net.vehicleContact(V(p), t, V(.04));
            check(h.cause && glm::distance(h.velocity, car.velocity) < .00001, "Wrong 2 CV contact velocity");
            check(!net.hit(V(p) + 1.2 * up, t, .08), "Phantom obstruction above the car");
        }
        last = car;
    }
    std::cout << steps << " poses over " << period << " s • " << path << " m, " << stopped / double(hz)
              << " s stopped • max " << speed << " m/s, " << acceleration << " m/s2 • minimum separation "
              << closest << " m at " << closestT << " s • walker " << walk << " m • " << signals
              << " lights, " << red << " red\n";
    check(closest > 0 && walk > 0 && !red, "Traffic conflict");
    check(signals && stopped > hz && speed <= 10. && acceleration < 2.001, "Unrealistic clock");
    for (double t : {0., .125, 4., 64., period - 64., period - .001}) {
        auto a = trip.pose(t), b = trip.pose(t + period);
        check(glm::distance(a.position, b.position) < .001f && glm::dot(a.axis, b.axis) > .999f &&
                  glm::distance(a.velocity, b.velocity) < .0001,
              "Jump at the end of the tour");
        check(std::abs(b.distance - a.distance - trip.length()) < .001, "Resetting odometer");
    }
}
int main(int argc, char **argv) {
    std::cout << std::unitbuf;
    model(false);
    model(true);
    const bool sweep = argc > 1 && std::string_view(argv[1]) == "--sweep";
    const auto &normal = parisTraffic();
    checkLap(normal, sweep ? 480 : 60);
    std::vector<F> starts{normal.excursion().pose(0).position};
    for (unsigned i = 1; i < 10; ++i) {
        const ParisTraffic session("assets/paris/traffic.ikt", false, "assets/paris/junctions.ikj",
                                   "assets/paris/deuche.ikv", i);
        auto start = session.excursion().pose(0.).position;
        check(start == normal.excursion().pose(128. * i).position, "Shift was not a complete traffic period");
        for (F other : starts)
            check(glm::distance(start, other) > 20.f, "Repeated starting point");
        starts.push_back(start);
        if (sweep)
            checkLap(session, 480);
    }
}
