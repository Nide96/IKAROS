// CPU sight lines for the untimed street views, independent of SDL.
#include "impact.hpp"
#include "gpu/street_views.hpp"

using namespace ik;
namespace sv = ik::gpu::street;
static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void visible(const sv::View &v, int frame, F p) {
    const bool paris = v.pass != sv::Pass::Perth;
    const V eye(v.camera(frame));
    const auto &map = perthMap(paris);
    const V front = glm::normalize(V(v.target) - eye);
    const V side = glm::normalize(glm::cross(front, up));
    const V vertical = glm::cross(side, front);
    for (double y : {.92, 1.53}) {
        V target = V(p) + up * y;
        V ray = target - eye;
        const double half = glm::dot(ray, front) * tan(glm::radians(.5 * v.fov));
        check(abs(glm::dot(ray, vertical)) < .97 * half && abs(glm::dot(ray, side)) < 1.56 * half,
              "Actor outside the native image");
        check(!map.intersects(eye, target, V(.025)), "Wall across the sight line");
        for (int j = 0; j < 20; ++j) {
            V q = eye + ray * (j / 20.);
            check(!furniture::blocked(paris, q, .025), "Street furniture across the sight line");
            if (paris)
                check(!rail::contact(q, V(.025), v.start + frame / 60.).cause, "Train obscures the exit");
        }
    }
}

static void checkPath(const sv::View &v) {
    const bool paris = v.pass != sv::Pass::Perth;
    std::cout << v.name << " " << std::flush;
    const auto &map = perthMap(paris);
    auto eye = V(v.camera(0)), end = V(v.camera(v.frames - 1));
    check(!map.intersects(eye, end, V(.21)), "Camera intersects the map");
    for (int i = 0; i < v.frames; i += 5) {
        auto pos = V(v.camera(i));
        check(!furniture::blocked(paris, pos, .20), "Camera in street furniture");
        check(!streetContact(pos, V(.14), v.start + i / 60., paris, true, false, v.weather).cause,
              "Camera inside an actor");
    }
}

int main() {
    setenv("IKAROS_TRAFFIC", "peak", 1);
    for (const auto &v : sv::corridors) {
        checkPath(v);
        const bool paris = v.pass != sv::Pass::Perth;
        const auto &net = roadTraffic(paris);
        auto &plan = net.linked();
        check(plan.peak(), "No peak timetable for the camera");
        const auto &first = net.junctions()[plan.original], &last = net.junctions().back();
        for (int frame : {v.capture, v.drink}) {
            double t = v.start + frame / 60.;
            if (v.travel == F(0)) {
                check(last.a.aspect(t, true) ==
                          (frame == v.capture ? traffic::Aspect::Red : traffic::Aspect::Green),
                      "Missing stop or departure in the wide shot");
                for (auto *s : {&first, &last})
                    s->walker(t, [&](const auto &p, double, unsigned, bool) { visible(v, frame, p.point); });
            } else {
                const auto &s = paris ? first : last;
                check(s.walkSignal(t), "No protected crossing on camera");
                s.walker(t, [&](const auto &p, double, unsigned, bool) { visible(v, frame, p.point); });
                if (paris) {
                    bool found = false;
                    plan.bicycle(v.camera(frame), t, 60.f, [&](F p, auto...) {
                        visible(v, frame, p);
                        found = true;
                    });
                    check(found, "Cyclist missing from the low pass");
                }
            }
        }
        std::cout << "two captures\n";
    }
    for (const auto &v : sv::views) {
        checkPath(v);
        const bool paris = v.pass != sv::Pass::Perth;
        int count = 0;
        const double t = v.start + v.capture / 60.;
        const std::string_view name(v.name);
        if (name == "gare-est") {
            for (const auto &g : voyageurs::groups()) {
                if (g.seed != 69793)
                    continue;
                auto p = voyageurs::sample(g, 0, t, g.line->motion(t));
                check(!p.aboard && p.body.speed > 1., "No passenger walking towards the exit");
                visible(v, v.capture, p.body.point);
                ++count;
            }
        } else if (name == "retrouvailles" || name == "murray") {
            const unsigned course = paris ? 2 : 15;
            city_walks::visit(paris, v.eye, t, 14.f, v.weather, 1, false, {},
                              [&](const auto &, const city_walks::Person &p) {
                                  if (p.role == city_walks::Role::Rest || (p.order && p.seed != 380335))
                                      return;
                                  visible(v, v.capture, p.place.point);
                                  if (p.seed == 380335)
                                      check(p.place.passing > .95f, "Delivery not in the passing lane");
                                  if (paris && p.role == city_walks::Role::Guide)
                                      check(!p.place.speed, "The guide did not wait");
                                  ++count;
                              },
                              {course, course + 1});
            check(count == (paris ? 3 : 5), "Incomplete party in the camera");
        } else {
            for (int frame : {v.approach, v.capture, v.drink}) {
                if (frame < 0)
                    continue;
                const auto row = paris ? cafe::coeur : cafe::quay;
                const double stamp = v.start + frame / 60.;
                auto visitor = cafe::arrive(paris, stamp, v.weather, 1, false, row->axis);
                auto &m = visitor.body.manner;
                cafe::conversation(m, row[2 * visitor.option], visitor.option, stamp, visitor.conversation);
                if (frame == v.drink || name == "quay-cafe")
                    check(m.sip > .94f, "Missed the cup gesture");
                else if (frame == v.approach)
                    check(!m.sit, "Chair already occupied");
                else
                    check(m.sit > 0.f && m.sit < 1.f, "Missed the chair transfer");
                visible(v, frame, visitor.body.point);
                ++count;
            }
        }
        check(count > 0, "Inspection view without subject");
        std::cout << count << '\n';
    }
}
