#include "freestyle.hpp"
#include "camera.hpp"
using namespace ik;
using namespace ik::freestyle;
static void check(bool valid, const char *message) {
    if (!valid)
        throw std::runtime_error(message);
}
struct Checks {
    int crossing = 0;
    bool inverted = false, split = false, down = false, over = false, matty = false, dive = false,
         street = false;
    double last = -1;
    void observe(const Sample &r) {
        const auto &f = r.flight;
        const Frame m(f.paris);
        const auto p = m.local(f.a.p - m.origin), v = m.local(f.a.v), nose = m.local(f.a.q * ahead);
        const double vertical = (f.a.q * up).y;
        const std::string_view kind = r.move;
        if (kind == "split-s") {
            inverted |= vertical < -.92 && nose.z < -.9;
            split |= inverted && nose.y < -.93 && v.y < 0.;
        }
        if (kind == "matty-flip") {
            down |= nose.y < -.9;
            over |= down && vertical < -.93;
            matty |= over && nose.y > .9;
        }
        if (last * p.z < 0) {
            const auto deck = perthMap(f.paris).below(f.a.p + (60. - p.y) * up, 70.);
            check(deck && deck.point.y > 4. && deck.point.y < 18. && std::abs(p.x) < 1., "Bridge alignment");
            const bool under = p.y < deck.point.y - 1 && p.y > 1.8 && p.y < 4.;
            switch (++crossing) {
            case 1:
                check(split && under && v.z > 12 && nose.z > .8, "Split-S exit");
                break;
            case 2:
                check(p.y > 35 && vertical < -.8 && v.z < -12, "Inverted loop over bridge");
                break;
            case 3:
                check(under && v.z > 12 && nose.z > .8, "Power loop exit");
                break;
            case 4:
                check(p.y > 18 && nose.z < -.8 && v.z < -8, "Matty approach");
                break;
            case 5:
                check(matty && under && v.z > 10 && nose.z < -.85, "Backward Matty exit");
                break;
            case 6:
                check(!f.paris && under && v.z < -12, "Quay exit");
                break;
            default:
                throw std::runtime_error("Unexpected crossing");
            }
        }
        last = p.z;
        if (kind == "dive") {
            dive |= lens(f).y < -.97 && v.y < -19.;
            if (dive && p.y < 17 && v.y < 0) {
                const auto roof = [&](double dx) {
                    auto hit = perthMap(f.paris).below(f.a.p + m.side * dx + 160. * up, 180.);
                    return hit ? hit.point.y : 0.;
                };
                const double margin = f.paris ? 12. : 28.;
                street |= roof(-margin) > p.y + 2 && roof(margin) > p.y + 2 && roof(0) < p.y - 1;
            }
        }
    }
};
int main(int argc, char **argv) try {
    if (argc != 1 && (argc != 3 || std::string_view(argv[1]) != "--trace"))
        return 2;
    auto samples = Course().run();
    check(samples.size() == 158 * 60 && samples.front().flight.paris && !samples.back().flight.paris,
          "Flight length");
    check(perthMap(true).sky == perthMap(false).sky, "Sky texture mismatch");
    Checks cities[2];
    CameraRig camera;
    int changes = 0;
    for (size_t i = 0; i < samples.size(); i++) {
        const auto &r = samples[i];
        const auto &f = r.flight;
        camera.place(f.a, float(f.streetTime()), 1.f, false, 1, F2(0), {}, true, f.mode, f.paris, {}, f.acro);
        check(camera.fpv && camera.fov == 83 && glm::distance(V(camera.dir), lens(f)) < 1.e-5 &&
                  glm::distance(V(camera.eye), f.a.p) < .11,
              "Onboard FPV lens");
        check(f.c.acroLift && f.c.acroWash && f.c.acroRoll && f.c.acroDrive && f.c.acroPid &&
                  f.acroAirActive(),
              "Acro phase 5");
        check(std::abs(f.flying - (i + 1) / 60.) < 1.e-6 && std::abs(glm::length(f.a.q) - 1) < 1.e-5,
              "Clock or attitude");
        if (i) {
            const auto &before = samples[i - 1].flight;
            check(std::abs(glm::dot(before.a.q, f.a.q)) > .99, "Attitude discontinuity");
            check(glm::length(before.a.v - f.a.v) < 1.6, "Velocity discontinuity");
            if (before.paris != f.paris) {
                ++changes;
                check(lens(before).y > .995 && lens(f).y > .995 && std::abs(before.a.p.y - f.a.p.y) < .3,
                      "Sky transition");
            } else
                check(glm::distance(before.a.p, f.a.p) < .8, "Position discontinuity");
        }
        cities[f.paris].observe(r);
    }
    check(changes == 1 && cities[1].crossing == 5 && cities[0].crossing == 6, "Missing bridge crossings");
    check(cities[1].street && cities[0].street, "Missing city dives");
    if (argc == 3 && std::string_view(argv[1]) == "--trace") {
        std::ofstream out(argv[2]);
        out << Sample::fields << '\n' << std::fixed << std::setprecision(7);
        for (size_t i = 0; i < samples.size(); ++i) {
            samples[i].write(out, i);
            out << '\n';
        }
        check(bool(out.flush()), "Trace write failed");
    }
    std::cout << "Freestyle CPU • " << samples.size() << " frames • Paris / Perth • 11 crossings, 2 dives\n";
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
