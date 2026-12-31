// CPU integration test. Use the same contacts, spawn and stick inputs as an interactive flight.
#include "street_launch.hpp"
#include <iomanip>
#include <iostream>
using namespace ik;
V spot(double u, double v, double y) {
    constexpr double a = .646, b = .763;
    double norm = std::hypot(a, b);
    return V(6078.3 + (-u * a - v * b) / norm, y, 1401.69 + (u * b - v * a) / norm);
}
int gates() {
    const auto &map = perthMap(true);
    int clear = 0, poses = 0, errors = 0, hits = 0;
    auto segment = [&](V a, V b, int steps) {
        for (int t = 1; t <= steps; t++) {
            V p = a + (b - a) * double(t - 1) / double(steps);
            V q = a + (b - a) * double(t) / double(steps);
            ++poses;
            if (map.intersects(p, q, V(.26)))
                return true;
        }
        return false;
    };
    for (double u : {-69.86, -39.42, -8.90}) {
        int passed = 0;
        for (double x : {-2., -1., 0., 1., 2.})
            for (double y : {12.96, 13.43, 13.88, 14.4, 14.9})
                for (int sign : {1, -1}) {
                    double begin = sign > 0 ? 17. : -28.;
                    double end = sign > 0 ? -28. : 17.;
                    if (segment(spot(u + x, begin, y), spot(u + x, end, y), 180)) {
                        std::cerr << "Heurt imprévu u=" << u + x << " y=" << y << " sens=" << sign << "\n";
                        ++errors;
                    } else
                        ++passed;
                }
        for (double side : {-1., 1.}) {
            if (!segment(spot(u, -6, 14), spot(u + side * 3.4, -6, 14), 34)) {
                std::cerr << "Jambage traversable à tort, u=" << u << "\n";
                ++errors;
            } else
                ++hits;
        }
        if (!segment(spot(u, -6, 14), spot(u, -6, 16.3), 23)) {
            std::cerr << "Plafond traversable u=" << u << "\n";
            ++errors;
        } else
            ++hits;
        if (!segment(spot(u, -6, 14), spot(u, -6, 11.98), 21)) {
            std::cerr << "Sol traversable u=" << u << "\n";
            ++errors;
        } else
            ++hits;
        std::cout << "Couloir u=" << u << " m • " << passed << "/50 traversées libres de 45 m\n";
        clear += passed;
    }
    std::cout << "Carte assemblée • enveloppe 0,26 m par axe • 5 écarts latéraux × 5 hauteurs × 2 sens × 3 "
                 "portes\n";
    std::cout << clear << " passages • " << hits << " contacts témoins • " << poses << " segments • "
              << errors << " erreurs\n";
    return errors ? 1 : 0;
}

int flightChecks() {
    const V origin(6078.3, 0., 1401.69), rightward = glm::normalize(V(-.646, 0., .763)),
                                         outward = glm::normalize(V(-.763, 0., -.646));
    int errors = 0;
    for (double u : {-69.86, -39.42, -8.90})
        for (Mode mode : {GPS, SPORT}) {
            Flight f;
            std::ifstream config("flight.cfg");
            if (!f.c.load(config))
                return 3;
            bool ok = false;
            for (double dist :
                 {17., 16., 15., 14., 13., 12., 18., 19., 21., 22., 23., 24., 25., 26., 28., 30.}) {
                V p = origin + u * rightward + dist * outward;
                street_launch::Request r{p.x, p.z, 2.25, glm::degrees(std::atan2(.763, -.646))};
                auto status = street_launch::launch(f, r);
                if (!status.ok) {
                    if (mode == GPS)
                        std::cerr << "u=" << u << " dist=" << dist << " " << status.reason() << "\n";
                    continue;
                }
                ok = true;
                std::cout << std::fixed << std::setprecision(3) << modes[mode] << " u=" << u << " launch=("
                          << r.x << "," << r.z << ") h=" << r.height << " cap=" << r.heading
                          << " départ v=" << dist;
                break;
            }
            if (!ok) {
                std::cout << modes[mode] << " u=" << u << " départ indisponible\n";
                ++errors;
                continue;
            }
            f.env.breeze = false;
            f.select(mode);
            double lo = f.a.p.y, hi = lo, margin = 0, retrace = 1e3;
            auto y = [&]() { return glm::dot(f.a.p - origin, outward); };
            auto x = [&]() { return glm::dot(f.a.p - origin, rightward) - u; };
            int phase = 0;
            for (int i = 0; i < 32. / step && !f.crashed && !f.grounded; i++) {
                double speed = mode == GPS ? .82 : .4;
                if (phase == 0 && y() < -28.) {
                    phase = 1;
                }
                if (phase == 1 && y() > 16.)
                    break;
                f.tick(Sticks{0, 0, 0, phase == 1 ? -speed : speed});
                lo = std::min(lo, f.a.p.y);
                hi = std::max(hi, f.a.p.y);
                margin = std::max(margin, std::abs(x()));
                retrace = std::min(retrace, y());
            }
            std::cout << " y=[" << lo << ", " << hi << "] écart latéral max " << margin << " vitesse max "
                      << f.maxSpeed << " m/s v min=" << retrace << " v fin=" << y() << " durée " << f.flying
                      << " s, trafic " << f.liveTraffic;
            if (f.crashed || f.grounded || !f.liveTraffic || y() <= 16. || !phase || margin > .25) {
                ++errors;
                std::cout << " ERREUR • " << f.cause;
            } else
                std::cout << " OK";
            std::cout << std::endl;
        }
    return errors ? 1 : 0;
}

int main() {
    return gates() || flightChecks();
}
