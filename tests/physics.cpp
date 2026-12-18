#include "sim.hpp"
using namespace ik;
int main() {
    int fails = 0;
    auto check = [&](bool ok, const char *msg) {
        std::cout << (ok ? "PASS " : "FAIL ") << msg << "\n";
        if (!ok)
            ++fails;
    };
    bool clear = true;
    for (int z = 0; z >= -102; --z)
        for (int x = -9; x <= 9; ++x)
            if (height(x, z) >= 0)
                clear = false;
    check(clear && !trees().empty() && glm::length(World{false}.wind(start, 1)) == 0,
          "lake / trees / calm weather");
    Params cfg;
    std::istringstream bad("mass=1\narm=-1\n");
    check(!cfg.load(bad) && cfg.mass == .665, "config rollback");
    Flight drop;
    drop.c.drag = V(0);
    drop.env.breeze = false;
    drop.grounded = false;
    drop.a.p.y = 80;
    drop.mah = drop.c.capacity;
    for (int i = 0; i < 480; i++)
        drop.tick({});
    check(abs(drop.a.p.y - (80 - gravity * .5)) < .12, "free fall with linear drag");
    Flight hover;
    hover.env.breeze = false;
    for (int i = 0; i < 480 * 21; i++)
        hover.tick({i < 480 ? .8 : 0});
    std::cout << "hover " << hover.a.p.y << " m, vy=" << hover.a.v.y << " m/s, F=" << hover.force << " N\n";
    check(!hover.grounded && abs(hover.a.v.y) < .01 && abs(hover.force - hover.c.mass * gravity) < .01,
          "stationary flight");
    check(hover.volts < 25.2 && hover.mah > 0 && hover.amps > 0, "battery draw");
    check(abs(hover.rpm[0] - hover.rpm[3]) < .001, "motor symmetry");
    for (int m = 0; m < modeCount; m++) {
        Flight f;
        f.env.breeze = false;
        f.a.p.y = 22;
        f.grounded = false;
        f.select(Mode(m));
        // Check the initial response before Sport starts levelling the roll.
        for (int i = 0; i < (m == SPORT ? 60 : 120); i++)
            f.tick({.02, .1, .2, .3});
        check(f.w.x < 0 && f.w.y < 0 && f.w.z < 0 && abs(glm::length(f.a.q) - 1) < 1e-10, modes[m]);
    }
    Flight rim;
    rim.a.p = gate[0] + right * hoop;
    rim.contact(rim.a.p + V(0, 0, .4));
    check(rim.crashed, "rim strike");
    rim.reset();
    check(!rim.crashed && rim.grounded && rim.passed == 0, "reset");
    Flight skip;
    skip.a.p = gate[1];
    skip.contact(skip.a.p + V(0, 0, .2));
    check(skip.passed == 0, "gate order");
    Flight hard;
    hard.a.p = finish;
    hard.a.v.y = -3;
    hard.contact(finish + .1 * up);
    check(hard.crashed, "hard touchdown");
    for (double wind : {0., 1.25, 3.8})
        for (double dt : {step, step * .5}) {
            Flight f;
            f.env.windSpeed = wind;
            double heading = 1;
            for (int i = 0; i < 45 / dt && !f.crashed && !f.done; i++) {
                f.tick(f.tutor(), dt);
                heading = min(heading, glm::dot(ahead, Flight::flatForward(f.a.q)));
            }
            std::cout << "wind=" << wind << " hz=" << 1 / dt << " t=" << f.t << " gates=" << f.passed
                      << " x=" << f.a.p.x << " y=" << f.a.p.y << " z=" << f.a.p.z
                      << " touchdown=" << f.landing << " score=" << f.score() << " " << f.cause << "\n";
            check(heading > .96, "camera points down course");
            check(f.done && f.passed == 3 && f.grounded && f.score() > 800, "takeoff / 3 gates / touchdown");
        }
    return fails > 0;
}
