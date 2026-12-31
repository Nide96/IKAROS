#include "train_route.hpp"
#include "rail_render.hpp"
#include <iostream>

using namespace ik;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
struct View {
    F eye, dir, vertical;
    float fov;
    explicit View(const Flight &f) { train::aim(f, eye, dir, vertical, fov); }
    void sample(train::Mission &m, const Flight &f) const { m.sample(f, eye, dir, vertical, fov, 1.6f); }
};

void verifyCab(const Flight &f, const View &view) {
    const auto &s = train::line();
    const auto now = s.motion(f.streetTime());
    const auto car = s.car(now.start, 0);
    const auto q = rail::profile(s.stock);
    require(car.cab && now.head == 1 && car.sign == -1, "Wrong end of the departing train");
    struct Instance {
        glm::vec4 pivot, axis;
    };
    Mesh extras;
    std::array<std::vector<Instance>, 2 * rail::models> groups;
    rail::draw(extras, view.eye, view.dir, f.streetTime(), 2, groups.data());
    const auto &batch = groups[6 * int(s.stock) + 3];
    const auto pose = std::find_if(batch.begin(), batch.end(),
                                   [&](const auto &v) { return glm::length(V(v.pivot) - car.pivot) < .001; });
    require(pose != batch.end(), "Rear cab missing from the near rendering batch");
    const V rear = V(pose->pivot) + V(pose->axis) * q.end() + 2.1 * up;
    require(glm::length(rear - train::tail(now)) < .001, "Rendered and tracked cabs disagree");
    const auto hit = rail::contact(car.at(q.width + .025, 1.57, 0.), V(.093, .054, .093), f.streetTime());
    require(hit.cause && glm::length(hit.velocity - s.direction * now.speed) < .04,
            "Train contact speed and target speed disagree");
}

Flight begin() {
    Flight f;
    std::ifstream cfg("flight.cfg");
    require(cfg && f.c.load(cfg), "Missing flight.cfg");
    f.launchParis(train::site);
    train::launch(f);
    require(f.mode == SPORT && !f.grounded && f.liveTraffic && !f.streetTime(), "Invalid mission launch");
    return f;
}

void reference() {
    Flight f = begin();
    const V start = f.a.p;
    train::Mission m;
    for (int i = 0; i <= train::frames; ++i) {
        if (i) {
            const auto u = train::input(f);
            require(std::max({abs(u.gas), abs(u.yaw), abs(u.roll), abs(u.pitch)}) <= 1., "Impossible input");
            for (int j = 0; j < 8; ++j)
                f.tick(u);
        }
        const View view(f);
        view.sample(m, f);
        require(!f.grounded && !f.crashed && !f.inWater(), "Reference flight hit an obstacle");
        require(m.done == (i == train::frames), "Wrong end time");
        if (i == train::frames - 1) {
            using Stop = train::Mission::Stop;
            for (auto reason : {Stop::Train, Stop::Obstacle, Stop::Landing, Stop::Unavailable}) {
                auto copy = m;
                auto last = f;
                last.grounded = reason == Stop::Landing;
                last.liveTraffic = reason != Stop::Unavailable;
                last.crashed = reason == Stop::Obstacle || reason == Stop::Train;
                last.cause = reason == Stop::Train ? "Impact avec un train" : "Collision";
                view.sample(copy, last);
                require(copy.done && copy.stop == reason && copy.interrupted() && copy.score.total() >= 90 &&
                            std::string_view(copy.medal()) != "OR" &&
                            std::string_view(copy.medal()) != "GOLD",
                        "Late stop granted a medal");
                view.sample(copy, f);
                require(copy.stop == reason && copy.interrupted(), "Interrupted result changed");
            }
        }
        require(m.framed && m.visible && std::abs(m.distance - train::gap) < .15, "Reference lost the cab");
        require(train::clearView(V(view.eye), train::tail(train::line().motion(f.streetTime()))),
                "Sight obstructed between samples");
        if (!(i % 30))
            verifyCab(f, view);
        if (i <= int(train::delay * 60))
            require(!m.score.total() && m.tracked < 1.e-8 && m.speed < 1.e-8, "Points before departure");
        if (i == 600) {
            const double before = m.tracked;
            for (int n = 0; n < 180; ++n)
                view.sample(m, f);
            require(m.tracked == before, "Pause earns points");
        }
    }
    require(std::abs(m.tracked - 25.) < 1.e-7 && m.score.tracking == 40 && m.score.composition == 25 &&
                m.score.distance == 20 && m.score.smoothness == 15 && m.score.total() == 100,
            "Reference score");
    require(std::abs(horiz(f.a.p - start) - 189.) < .1 && std::abs(m.speed - 10.5) < .001,
            "Reference train did not reach cruising speed");
    f.crashed = true;
    View(f).sample(m, f);
    require(m.score.total() == 100 && m.done, "Final score changed after completion");
    std::cout << m.tracked << " s, " << m.score.total() << "/100, " << m.medal() << '\n';
}
void elevatedReference() {
    Flight f = begin();
    train::launch(f, true);
    train::Mission m;
    m.elevated = true;
    const auto &s = train::line(true);
    const V start = f.a.p;
    require(s.travel() > 720. && s.travel() < 740. && m.take() > 80., "Wrong M2 route");
    View(f).sample(m, f);
    require(m.visible && !m.elapsed && !m.tracked, "M2 starts outside the frame");
    auto lost = m;
    auto stopped = m;
    auto impact = f;
    impact.crashed = true;
    impact.cause = "Impact avec une rame de métro";
    View(impact).sample(stopped, impact);
    require(stopped.stop == train::Mission::Stop::Train && stopped.interrupted(),
            "M2 impact classified as scenery");
    while (!m.done && f.flying < 90.) {
        const auto u = train::elevatedInput(f);
        require(std::max({abs(u.gas), abs(u.yaw), abs(u.roll), abs(u.pitch)}) <= 1., "Impossible M2 input");
        for (int j = 0; j < 8 && f.flying < m.endTime() - 1.e-8; ++j)
            f.tick(u);
        View(f).sample(m, f);
        View take(f);
        if (m.elapsed >= 43. && m.elapsed < 45.)
            take.dir = -take.dir;
        take.sample(lost, f);
        if (m.interrupted())
            std::cerr << "M2 " << f.flying << " s " << f.cause << '\n';
        require(!m.interrupted(), "M2 reference stopped early");
        if (m.elapsed < train::delay)
            require(!m.score.total(), "Points at platform");
    }
    require(lost.done && !lost.interrupted() && std::abs(m.tracked - lost.tracked - 2.) < .02 &&
                lost.score.distance == 10 && lost.score.tracking == 39,
            "M2 lost sight or continuity score");
    std::cout << "M2 " << s.travel() << " m, " << m.tracked << " / " << m.take() << " s, " << m.score.total()
              << "/100, " << m.medal() << std::endl;
    require(m.done && m.visible && m.speed < .01 && horiz(f.a.p - start) > 720. &&
                m.tracked > .99 * m.take() && m.score.total() >= 90,
            "M2 tracking failed");
}
void failures() {
    Flight f = begin();
    train::Mission hover, backwards;
    for (int i = 0; i <= train::frames; ++i) {
        if (i)
            for (int j = 0; j < 8; ++j)
                f.tick({});
        View view(f);
        view.sample(hover, f);
        view.dir = -view.dir;
        view.sample(backwards, f);
    }
    require(hover.done && !hover.visible && hover.score.total() < 60 && !f.crashed, "Hover earned a medal");
    require(backwards.done && !backwards.tracked && !backwards.score.total(), "Points with camera reversed");
    std::cout << "Hover " << hover.score.total() << "/100\n";
    for (int kind = 0; kind < 3; ++kind) {
        f = begin();
        train::Mission failed;
        f.grounded = kind == 0;
        f.crashed = kind == 1;
        f.liveTraffic = kind != 2;
        View(f).sample(failed, f);
        require(failed.done && !failed.visible && !failed.score.total(), "Invalid flight still tracking");
    }
}
} // namespace

int main() {
    reference();
    failures();
    elevatedReference();
}
