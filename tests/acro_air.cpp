#include "sim.hpp"

using namespace ik;
static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static Flight flying() {
    Flight f;
    f.select(ACRO);
    f.freeFly = f.unlimited = f.started = true;
    f.grounded = false;
    f.env.breeze = false;
    f.a.p = {0, 80, -110};
    f.a.rpm = f.c.maxRPM * sqrt(f.c.totalMass() * gravity / (4. * f.c.maxN));
    f.rpm.fill(f.a.rpm);
    return f;
}

static void scope() {
    Params p;
    std::istringstream off("acro_aero = 0\n"), invalid("mass = .8\nacro_aero = 2\n");
    check(p.acroAero && p.load(off) && !p.acroAero, "Acro config");
    check(!p.load(invalid) && !p.acroAero && p.mass == .665, "Config rollback");
    for (Mode mode : {GPS, ALT, SPORT, ANGLE, ACRO}) {
        Flight a = flying();
        a.select(mode);
        if (mode == ACRO)
            a.unlimited = false; // a school exercise can also have freeFly
        Flight b = a;
        b.c.acroAero = false;
        check(!a.acroAirActive(), "Flight mode gate");
        for (int i = 0; i < 960; ++i) {
            Sticks input{.03, .15, .12 * sin(.02 * i), .06 * cos(.025 * i)};
            a.tick(input);
            b.tick(input);
            check(!a.crashed && a.a.p == b.a.p && a.a.v == b.a.v && a.a.q == b.a.q && a.w == b.w &&
                      a.rpm == b.rpm && a.thrust == b.thrust,
                  "Unexpected change outside free Acro");
        }
    }
    auto f = flying();
    check(f.acroAirActive(), "Free Acro inactive");
    f.rush.active = true;
    check(!f.acroAirActive(), "Rivoli");
    f.rush.active = false;
    f.select(GPS);
    check(!f.acroAirActive(), "Return to assisted flight");
}

static void drag() {
    const Params c;
    const std::array<double, 4> full{1, 1, 1, 1};
    auto hubLoad = [&](V air, V omega) { return acro_air::planar(air, omega, c.arm, c.drag, full, 1.); };
    auto spin = hubLoad(V(0), up);
    check(spin.moment.y < 0 && glm::length(spin.force) < 1.e-12, "Dissipative yaw");
    auto cruise = hubLoad(10. * ahead, V(0));
    auto idle = acro_air::planar(10. * ahead, V(0), c.arm, c.drag, {}, 1.);
    check(cruise.force.z > idle.force.z && idle.force.z > 0 && glm::length(cruise.moment) < 1.e-12,
          "Drag increases with RPM");
    for (int i = 0; i < 4096; ++i) {
        auto val = [i](int j) { return unit(10 * i + j); };
        V v = (V(val(0), val(1), val(2)) - .5) * 120.;
        V w = (V(val(3), val(4), val(5)) - .5) * 35.;
        std::array<double, 4> speeds{val(6), val(7), val(8), val(9)};
        auto load = acro_air::planar(v, w, c.arm, c.drag, speeds, .4);
        const double power = glm::dot(load.force, v) + glm::dot(load.moment, w);
        check(std::isfinite(power) && power <= 1.e-12 && load.force.y == 0., "Drag creates power");
    }
    Flight a = flying(), b = a;
    a.c.acroDrive = false; // Isolate phase 1 drag from phase 3 translational lift.
    a.a.v = b.a.v = {4, 0, -13};
    b.c.acroAero = false;
    for (int i = 0; i < 480; ++i) {
        a.tick({});
        b.tick({});
    }
    check(a.a.v.x < b.a.v.x && a.a.v.z < b.a.v.z && a.a.v.y == b.a.v.y, "Coasting regression");
    check(abs(a.a.v.x - 2.639) < .01 && abs(a.a.p.z + 121.454) < .01, "Reference profile");
}

static void ground() {
    Flight f = flying();
    check(f.rotorGround(start + .1 * up, up) > 1., "Lac pad");
    check(f.rotorGround(start + .1 * up, -up) == 1., "Inverted");
    check(f.rotorGround(start + .1 * up, right) == 1., "Sideways");
    check(f.rotorGround(start + .4 * up, up) == 1., "Out of range");
    check(f.rotorGround({0, .1, -60}, up) > 1., "Lake surface");
    V edge = start + (pad + .02) * right + .10 * up;
    check(f.rotorGround(edge, up) == 1. && f.rotorGround(edge, glm::normalize(right + up)) > 1.,
          "Wash projection at pad edge");
    for (double bank : {-.36, .36}) {
        auto g = f;
        g.a.p = start + .15 * up;
        g.a.q = glm::angleAxis(bank, ahead);
        g.dynamics({}, step);
        check(bank * g.bodyTorque.z > 0 && abs(g.bodyTorque.x) < 1.e-10, "Asymmetric pad lift");
    }
    for (bool paris : {false, true}) {
        f.launchCity(paris);
        const auto origin = f.port() + .10 * up;
        check(f.rotorGround(origin, up) > 1. && f.rotorGround(origin, -up) == 1., "Urban platform");
    }
}

int main() {
    scope();
    drag();
    ground();
    std::cout << "Acro air: configuration, scope, power, coasting, four hubs and three maps OK\n";
}
