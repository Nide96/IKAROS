#include "gpu/blue_session.hpp"
#include <iostream>

using namespace ik;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
struct Hover {
    Flight f;
    blue::Mission m;
    F look = F(glm::normalize((eiffel - blue::zone) * V(1., 0., 1.) + 18.25 * up)), vertical = F(up);
    float aspect = 1.6f;
    Hover() {
        m.active = true;
        f.paris = true;
        f.grounded = false;
        f.a.p = blue::zone;
    }
    void step(double dt = 1. / 60.) {
        f.flying += dt;
        m.sample(f, F(f.a.p), look, vertical, 46.f, aspect);
    }
    void wait(int n = 180) {
        step(0);
        for (int i = 0; i < n; ++i)
            step();
    }
};
void score() {
    Hover h;
    h.wait(179);
    require(!h.m.ready(), "Exposure before three seconds");
    for (int i = 0; i < 100; ++i)
        h.step(0);
    require(!h.m.ready(), "Pause earns stability");
    h.step();
    require(h.m.ready() && h.m.score.total() == 100, "Perfect reference shot");
    require(h.m.bounds.w < 1 && h.m.bounds.y > -1 && h.m.score.visibility == 10,
            "Tower outline and visibility");
    h.step(5.);
    require(!h.m.ready() && !h.m.stable, "Discontinuous time");
    h.wait();
    h.f.a.v = V(.65, 0, 0);
    h.step();
    require(!h.m.ready() && h.m.score.stability == 0, "Translation resets the hold");
    h.f.a.v = V(0);
    h.wait();
    h.f.w = V(0, glm::radians(4.), 0);
    h.step();
    require(!h.m.ready() && !h.m.still, "Fast yaw");
    h.f.w = V(0);
    h.f.flying = 0;
    h.step();
    require(!h.m.ready() && !h.m.stable, "Restart resets hold");
    h.f.a.v = V(.3, 0, 0);
    h.wait();
    require(h.m.ready() && h.m.score.stability > 0 && h.m.score.stability < 25, "Slow drift is graded");
    h.f.a.p.y += 26.;
    h.step();
    require(!h.m.ready() && !h.m.inZone && h.m.altitudeError > 25, "Above the zone");
    h.f.a.p = blue::zone + 46. * upstream;
    h.step();
    require(!h.m.inZone && !h.m.ready(), "Outside cylinder");
    h.f.a.p = blue::zone + 23. * upstream;
    h.step();
    require(h.m.inZone && h.m.score.distance < 15, "Position score");
    h.f.a.p = blue::zone;
    h.vertical = F(upstream) * .1f + F(up);
    h.step();
    require(h.m.score.horizon < 15, "Tilt penalty");
    h.vertical = F(up);
    h.look = glm::normalize(h.look + .16f * F(upstream));
    h.step();
    require(h.m.framed && h.m.score.composition < 35, "Off-centre framing");
    h.look = -h.look;
    h.step();
    require(!h.m.ready() && !h.m.framed && h.m.score.composition == 0, "Tower behind camera");
    h.look = -h.look;
    h.aspect = .2f;
    h.step();
    require(!h.m.framed, "Cropped tower");
    h.aspect = 1.6f;
    h.wait();
    h.f.crashed = true;
    h.step();
    require(!h.m.ready() && !h.m.score.total(), "Crash");
}
void manualFlight() {
    // Two full-scale inputs only, as on a keyboard. Leave the launch heading
    // untouched and release both controls before the centre to allow braking.
    Flight f;
    f.launchCity(true, 1);
    f.env.breeze = false;
    f.unlimited = true;
    f.select(GPS);
    blue::Mission m;
    m.active = true;
    for (int i = 0; i < 36 * 60; ++i) {
        const auto delta = blue::zone - f.a.p;
        const double forward = glm::dot(delta, Flight::flatForward(f.a.q));
        const Sticks input{delta.y > 5. ? 1. : 0., 0., 0., f.a.p.y > 70. && forward > 12. ? 1. : 0.};
        for (int tick = 0; tick < 8; ++tick)
            f.tick(input);
        require(!f.crashed, "Manual approach from Trocadero");
        const F dir = glm::normalize(F(Flight::flatForward(f.a.q)) + F(up) * std::tan(glm::radians(2.f)));
        m.sample(f, F(f.a.p), dir, F(f.a.q * up), 46, 1.6f);
    }
    require(m.ready() && m.score.total() >= 90, "Simple manual approach should earn gold");
}
void feedback() {
    gpu::PhotoSession session;
    session.start(true);
    auto &m = session.mission;
    for (bool en : {false, true}) {
        english = en;
        auto checkMedal = [&](int total, std::string_view expected) {
            m.score = {total - 59, 19, 15, 15, 10};
            require(session.medal() == expected, "Medal threshold");
        };
        checkMedal(59, tr("À REFAIRE", "TRY AGAIN"));
        checkMedal(60, "BRONZE");
        checkMedal(74, "BRONZE");
        checkMedal(75, tr("ARGENT", "SILVER"));
        checkMedal(89, tr("ARGENT", "SILVER"));
        checkMedal(90, tr("OR", "GOLD"));
        Hover h;
        const V towards = glm::normalize((eiffel - blue::zone) * V(1., 0., 1.));
        h.f.a.p = blue::zone + 43. * towards + 25. * up;
        h.step();
        require(h.m.inZone && !h.m.framed && h.m.bounds.y < -1 &&
                    std::string_view(h.m.tip()).starts_with(tr("Descends", "Descend")),
                "Clipped feet require descending, not a yaw correction");
        h.f.a.p = blue::zone;
        const F left = F(glm::cross(up, towards));
        for (float sign : {-1.f, 1.f}) {
            h.look = sign * left;
            h.step();
            const auto direction = sign > 0 ? tr("droite", "right") : tr("gauche", "left");
            require(!h.m.framed && std::string_view(h.m.tip()).find(direction) != std::string_view::npos,
                    "Off-screen tower direction");
            h.look = glm::normalize(F(towards) + .035f * F(up) + .12f * sign * left);
            h.wait();
            m = h.m;
            require(m.ready() && std::string_view(session.feedback()).find(direction) != std::string_view::npos,
                    "Result should explain the yaw correction");
        }
    }
    english = false;
    session.request = session.result = session.error = true;
    session.start(true);
    require(session.active() && !session.request && !session.result && !session.error && !m.ready() &&
                m.score.total() == 0,
            "Restart clears the shot and its result");
}
void sight() {
    std::array<QuayVertex, 3> wall{};
    wall[0].p = {-1, -1, 2};
    wall[1].p = {1, -1, 2};
    wall[2].p = {0, 1, 2};
    require(blue::Sight{V(0), V(0, 0, 3)}.blocked(wall), "Obstruction ignored");
    require(!blue::Sight{V(0), V(0, 0, 1)}.blocked(wall), "Obstacle behind subject");
    require(!blue::Sight{V(2, 0, 0), V(0, 0, 3)}.blocked(wall), "Clear line of sight");
}
} // namespace
int main() try {
    score();
    manualFlight();
    feedback();
    sight();
    std::cout << "Blue hour: verified the Paris shot, timing, five criteria and occlusion\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
