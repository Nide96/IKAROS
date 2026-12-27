#include "mystery.hpp"
#include "street_launch.hpp"
#include <iostream>

using namespace ik;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}

void check(int id) {
    const auto &p = mystery::places.at(id);
    Flight f;
    f.launchParis(p.site);
    const auto &map = perthMap(true);
    std::cout << id + 1 << " " << p.name() << std::flush;
    if (id == 1) {
        // Put the centre probe *behind* the pyramid, keeping the same optical
        // axis and camera. Simply checking coordinates would incorrectly pass.
        auto hidden = p;
        hidden.face = 1.1;
        require(!mystery::detail::clearSamples(p.eye, hidden), "Occluded centre accepted");
    }
    require(f.mode == GPS && f.grounded && glm::distance(f.a.p, p.eye) > p.radius, "Start in photo zone");
    require(!map.intersects(f.a.p + .3 * up, f.a.p + 1.2 * up, f.actorRadius()) &&
                street_launch::detail::actorsClear(f, f.a.p + 1.2 * up), "Unsafe takeoff");
    require(parisBoundary(p.eye).gap > p.radius && !map.intersects(p.eye - .1 * up, p.eye + .1 * up, f.actorRadius()),
            "Reference inside obstacle");
    f.a.p = p.eye;
    const V direction = p.target - p.eye;
    f.a.q = glm::angleAxis(std::atan2(-direction.x, -direction.z), up);
    f.grounded = false;
    f.started = f.unlimited = true;
    f.resting = Site::None;
    f.select(GPS);
    f.a.rpm = f.c.maxRPM * std::sqrt(f.c.totalMass() * gravity / (4. * f.c.maxN));
    f.rpm.fill(f.a.rpm);
    F eye, dir, vertical;
    float fov;
    mystery::aim(f, id, eye, dir, vertical, fov);
    require(glm::length(V(dir) - glm::normalize(direction)) < .00001 && fov == p.fov, "Camera mismatch");
    mystery::Mission m;
    for (int level = 0; level < 3; ++level) {
        m.start(id, level);
        for (double remaining : {125., 75., 25., 1., 60., 125.}) {
            f.a.p = p.eye + up * (std::max(12., 1.5 * p.radius) + remaining);
            m.sample(f, F(f.a.p), dir, vertical, fov, 1.6f);
            require(!m.inZone && std::abs(m.gap - remaining) < .002 &&
                        m.proximityVisible() == (level < 2 && remaining < 100.) &&
                        std::abs(m.proximity() - std::max(0., 1. - remaining / 100.)) < 1e-4,
                    "Photo area approach and retreat");
        }
    }
    f.a.p = p.eye;
    auto sample = [&]() { m.sample(f, eye, dir, vertical, fov, 1.6f); };
    auto wait = [&]() {
        sample();
        for (int i = 0; i < 120; ++i) {
            require(m.ready() && m.stable < mystery::hold, "Early shot or bonus");
            f.flying += 1. / 60.;
            sample();
        }
    };
    for (int level = 0; level < 3; ++level) {
        m.start(id, level);
        wait();
        require(m.proximityVisible() && m.proximity() == 1. && m.gap == 0., "Missing arrival cue");
        std::cout << " " << m.score.total() << std::flush;
        require(m.ready() && m.score.total() == 100 && m.effectiveLevel() == level, "Reference shot");
        for (int i = 0; i < level; ++i)
            require(m.hint() && m.effectiveLevel() == level - i - 1, "Hint sequence");
        require(!m.hint() && !m.effectiveLevel() && m.score.total() == 100, "Hint altered photo quality");
        f.flying += 2.;
        sample();
        require(m.ready() && m.stable == 0. && m.score.stability == 0, "Missing samples rewarded");
        for (int i = 0; i < 150; ++i)
            sample();
        require(m.stable == 0., "Pause rewarded");
        f.a.v = V(.7, 0, 0);
        sample();
        require(!m.still && m.ready() && !m.score.stability, "Moving shot not graded");
        f.a.v = V(0);
        f.w = V(0., glm::radians(4.), 0.);
        sample();
        require(!m.still && m.ready() && !m.score.stability, "Turning shot not graded");
        f.w = V(0);
        m.sample(f, eye, -dir, vertical, fov, 1.6f);
        require(!m.framed && !m.ready(), "Subject behind camera");
        f.a.p = p.eye + (std::max(12., 1.5 * p.radius) + 1.) * up;
        m.sample(f, F(f.a.p), dir, vertical, fov, 1.6f);
        require(!m.inZone && !m.ready(), "Wrong location");
        f.a.p = p.eye;
        f.crashed = true;
        sample();
        require(!m.ready() && !m.score.total(), "Crash accepted");
        f.crashed = false;
    }
    m.start(id, 2);
    const F right = glm::normalize(glm::cross(dir, vertical));
    m.sample(f, eye, glm::normalize(dir + .08f * right), vertical, fov, 1.6f);
    require(m.framed && m.score.composition > 0 && m.score.composition < 30, "Off-centre grading");
    m.sample(f, eye, dir, vertical + .1f * right, fov, 1.6f);
    require(m.score.horizon < 10 && m.score.horizon > 0, "Roll grading");
    f.a.p = p.eye + .1 * p.radius * V(dir);
    m.sample(f, F(f.a.p), dir, vertical, fov, 1.6f);
    require(m.score.angle < 25 && m.score.angle > 0, "Distance grading");
    f.a.p = p.eye;
    m.start(id, 1);
    f.a.v = V(.25, 0., 0.);
    wait();
    require(m.ready() && m.score.stability > 0 && m.score.stability < 20, "Drift grading");
    f.a.v = V(0);
    if (id == 14) {
        const auto entrance = parisSites[passage_site::grandCerf].target;
        const auto aisle = glm::normalize(p.eye - entrance);
        const auto cross = glm::normalize(glm::cross(aisle, up));
        auto streetPhoto = [&](V position, V aimAt) {
            f.a.p = position;
            const auto v = aimAt - position;
            f.a.q = glm::angleAxis(std::atan2(-v.x, -v.z), up);
            mystery::aim(f, id, eye, dir, vertical, fov);
            m.start(id, 0);
            m.sample(f, eye, dir, vertical, fov, 1.6f, true);
            return m.ready();
        };
        require(!streetPhoto(entrance - 34. * aisle, entrance) && m.proximityVisible() &&
                    std::abs(m.gap - 20.) < .002 && glm::distance(m.waypoint, entrance) < 6.,
                "Street approach should guide towards Dussoubs");
        // At street level the arch fills roughly a quarter of the frame.
        const V street = entrance - 7.6 * aisle + .4 * cross + .8 * up;
        require(streetPhoto(street, entrance) && m.entrance && m.score.angle < 25,
                "Dussoubs facade outside photo zone");
        std::cout << " facade " << m.score.total() << std::flush;
        require(!streetPhoto(street, street - aisle) && m.proximityVisible() && m.proximity() == 1.,
                "Wrong direction at portal should show arrival without validating");
        require(!streetPhoto(street + 10. * up, entrance), "Rooftop registered as portal");
        require(!streetPhoto(entrance + 8. * aisle + 6. * cross, p.eye), "Adjacent shop in photo zone");
        for (int step = -10; step <= 28; ++step) {
            const V pos = entrance + double(step) * aisle;
            if (!streetPhoto(pos, pos + aisle))
                throw std::runtime_error("Blind spot at entrance " + std::to_string(step));
        }
        f.a.p = p.eye - 8. * glm::normalize(direction);
        f.a.q = glm::angleAxis(std::atan2(-direction.x, -direction.z) + glm::radians(20.), up);
        mystery::aim(f, id, eye, dir, vertical, fov);
        f.a.v = V(1., 0., 0.);
        m.start(id, 0);
        m.sample(f, eye, dir, vertical, fov, 1.6f, true);
        std::cout << " instant " << m.score.total() << std::flush;
        require(m.ready() && !m.still && !m.score.stability && m.score.composition < 30 &&
                m.score.angle < 25 && m.score.total() > 0 && m.score.total() < 80, "Grand-Cerf instant shot");
        f.a.p = p.eye;
        f.a.q = glm::angleAxis(std::atan2(-direction.x, -direction.z), up);
        f.a.v = V(0);
        mystery::aim(f, id, eye, dir, vertical, fov);
    }
    // A stationary virtual camera cannot expose collisions. Exercise a
    // real physics hover through the full hold, including moving actors.
    f.flying = 0.;
    m.start(id, 2);
    sample();
    for (int frame = 0; frame < 125; ++frame) {
        for (int tick = 0; tick < 8; ++tick)
            f.tick({});
        mystery::aim(f, id, eye, dir, vertical, fov);
        sample();
    }
    std::cout << " hover " << m.score.total() << " drift " << glm::distance(f.a.p, p.eye) << std::endl;
    require(!f.grounded && !f.crashed && m.ready() && m.score.total() >= 85, "Cannot hold position");
}
} // namespace

int main() {
    static_assert(mystery::places.size() == 50);
    for (bool language : {true, false}) {
        english = language;
        for (const auto &p : mystery::places) {
            require(*p.name() && *p.title() && *p.clue() && *p.area(), "Missing translation");
            for (const auto &q : mystery::places)
                require(&p == &q || (std::string_view(p.title()) != q.title() &&
                                     std::string_view(p.name()) != q.name()), "Duplicate mystery");
        }
    }
    for (int i = 0; i < int(mystery::places.size()); ++i)
        check(i);
}
