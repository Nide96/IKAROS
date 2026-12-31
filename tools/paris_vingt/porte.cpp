// CPU integration test. Use the same contacts, spawn and stick inputs as an interactive flight.
#include "street_launch.hpp"
#include <iomanip>
#include <iostream>
using namespace ik;
const V origin(7296.08,0.,-291.98);
const V outward=glm::normalize(V(-.885,0.,.465)), rightward(outward.z,0.,-outward.x);
V spot(double u, double v, double y) {
    return origin + rightward*u + outward*v + V(0.,y,0.);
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
    for (double u : {-1.65,-.8,0.,.8,1.65})
        for (double y : {30.32,31.,31.5,32.4,33.2}) {
            V a=spot(u,12.5,y), b=spot(u,-3.9,y);
            for (int d=0; d<2; ++d) {
                if (segment(a,b,85)) ++errors; else ++clear;
                std::swap(a,b);
            }
        }
    for (double u : {-.67,0.,.67}) {
        V a=spot(u,-3.9,31.75), b=spot(u,-115.,37.97);
        if(segment(a,b,560) || segment(b,a,560)) ++errors; else clear+=2;
    }
    for(double u : {-3.48,3.48}) {
        if(segment(spot(u,2.,31.7),spot(u,-2.,31.7),40)) ++hits;else ++errors;
    }
    std::cout<<clear<<" passages • "<<hits<<" contacts témoins • "<<poses<<" segments • "<<errors<<" erreurs\n";
    return errors ? 1 : 0;
}
int flightChecks() {
    int errors = 0;
    for (double u : {-.6,0.,.6})
        for (Mode mode : {GPS, SPORT}) {
            Flight f;
            std::ifstream config("flight.cfg");
            if (!f.c.load(config))
                return 3;
            bool ok = false;
            for (double dist :
                 {17., 16., 15., 14., 13., 12., 18., 19., 21., 22., 23., 24., 25., 26., 28., 30.}) {
                V p = origin + u * rightward + dist * outward;
                street_launch::Request r{p.x, p.z, 2.84, glm::degrees(std::atan2(.885, .465))};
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
                double speed = mode == GPS ? .49 : .24;
                if (phase == 0 && y() < -6.) {
                    phase = 1;
                }
                if (phase == 1 && y() > 9.)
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
            if (f.crashed || f.grounded || !f.liveTraffic || y() <= 9. || !phase || margin > .25) {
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
