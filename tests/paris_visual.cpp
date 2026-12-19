// Offscreen visual regression tool. Use the same binary settings, camera,
// wall clock and traffic for both runs. No flight logs or user settings written.
#include "screens.hpp"
using namespace ik;
int main(int argc, char **argv) {
    std::string mode = argc > 1 ? argv[1] : "tour";
    int w = argc > 2 ? std::clamp(std::atoi(argv[2]), 480, 2560) : 960, h = w * 9 / 16;
    int quality = argc > 3 ? std::clamp(std::atoi(argv[3]), 0, 2) : 2;
    std::filesystem::create_directories("captures");
    Offscreen off;
    off.init(w, h);
    Session g;
    g.init();
    g.r.profile(quality, 100);
    g.reset(true, false, -1, true, true);
    g.camera = 1;
    g.hud = false;
    g.f.grounded = false;
    g.f.started = true;
    auto shot = [&](const std::string &name, double t = 5.) {
        g.timer = g.f.flying = t;
        g.draw(w, h);
        capture(w, h, "captures/" + name + ".png");
        if (glGetError() != GL_NO_ERROR)
            throw std::runtime_error("OpenGL / " + name);
        std::cout << name << std::endl;
    };
    auto view = [&](V eye, V target, int light = 1) {
        g.r.cityLight = light;
        V front = glm::normalize(target - eye);
        g.f.a.p = eye;
        g.f.a.q = glm::angleAxis(atan2(-front.x, -front.z), up) * glm::angleAxis(asin(front.y) - .113, right);
    };
    if (mode == "tour") {
        for (unsigned i = 0; i < parisSites.size(); ++i) {
            g.f.launchParis(i);
            g.f.started = true;
            g.f.grounded = false;
            auto p = g.f.a.p;
            auto target = parisSites[i].target;
            double lift = i < 16 ? 25. : 9.;
            if (i == 5)
                view({1673, 83, 21}, {1659, 40, 179});
            else if (i == 14)
                view({3918, 151, -3150}, {3923, 122, -3298});
            else
                view(p + lift * up, target + up * std::max(0., p.y * .45 - target.y + 7.));
            shot(fmt("site-%02u", i + 1));
        }
    } else if (mode == "roofs") {
        // Fixed poses on the same vertical line, 3/30/100 m above Rivoli.
        view({2848, 9.57, -865}, {2813, 17, -897});
        shot("rivoli-03");
        view({2848, 36.57, -865}, {2813, 27, -897});
        shot("rivoli-30");
        view({2848, 106.57, -865}, {2865, 24, -983});
        shot("rivoli-100");
        view({3745, 57, -434}, {3691, 25, -510});
        shot("louvre-ouest");
        view({4128, 54, -223}, {4196, 24, -196}, 2);
        shot("chatelet-bleu");
        view({2912, 55, -945}, {3240, 32, -640});
        shot("tuileries");
        view({2882, 32, -1122}, {2908.925, 26, -1158.165});
        shot("vendome");
    } else if (mode == "stability") {
        // Fine lateral translations at a fixed orientation. An identical
        // repeated pose is the control for time-independent flicker.
        auto probe = [&](const std::string &tag, V origin, V target) {
            V side = glm::normalize(glm::cross(target - origin, up));
            for (int i = 0; i < 5; ++i) {
                V off = (i - 2) * .02 * side;
                view(origin + off, target + off);
                shot(tag + "-" + std::to_string(i));
            }
            shot(tag + "-hold");
        };
        probe("rivoli", {2848, 17, -866}, {2813, 17, -897});
        probe("chatelet", {4163, 18, -209}, {4196, 21, -196});
        probe("louvre", {3127, 54, -585}, {3374, 19, -436});
        probe("seine", {-58, 46, -101}, {262, 97, -228});
        probe("toits", {513, 66, 182}, {249, 97, -181});
    } else if (mode == "details" || mode == "bridge") {
        view({3723, 32, -8}, {3771, 8, 9});
        shot("dauphine");
        if (mode == "bridge")
            return 0;
        view({1673, 83, 21}, {1659, 40, 179});
        shot("invalides");
        view({3109, 30, -1553}, {3099, 18, -1593});
        shot("garnier");
        view({3923, 105, -3229}, {3926, 102, -3255});
        shot("montmartre");
        view({4606.8, 20, -1368.2}, {4616.8, 20, -1402.2});
        shot("saint-denis");
        view({2318, 19, -824}, {2305, 11, -803});
        shot("guerite");
    } else if (mode == "grenelle") {
        // Two hovering FPV views, then the same crossing at blue hour.
        g.f.select(SPORT);
        g.f.a.p = {-519.552, 33.854, 753.788};
        g.f.a.q = glm::normalize(Q(-.4743357, -.0028464, .8803312, -.0038073));
        shot("nikko", 102.24);
        g.f.a.p = {-721.987, 32.788, 687.176};
        g.f.a.q = glm::normalize(Q(-.4434098, -.0050889, .8963016, -.0023075));
        shot("grenelle", 134.2);
        g.r.cityLight = 2;
        shot("grenelle-bleu", 134.2);
        view({-570, 60, 675}, {-456, 54, 733});
        shot("totem", 100.);
        view({-585, 11., 863}, {-542, 14., 902});
        shot("linois", 135.);
        view({-537, 120., 730}, {-544, 22., 900});
        shot("dalle", 95.);
    } else if (mode == "landmarks" || mode == "water") {
        // Representative FPV position on the right bank of the Seine.
        g.f.a.p = {140.703, 30.438, -437.11};
        g.f.a.q = glm::normalize(Q(.665116929, -.008446564, .746691239, .000565864));
        shot("varsovie");
        view({90, 37, -387}, {-48, 16, -536});
        shot("canons");
        view({23, 15, -468}, {-49, 16, -537});
        shot("gerbes", 4.);
        shot("gerbes-2", 4.25);
        view({58, 29, -437}, {-63, 18, -552}, 2);
        shot("bleu");
        view({-84, 53, -555}, {337, 116, -156});
        shot("chaillot");
        if (mode == "landmarks") {
            view({2374, 45, -854}, {2284, 17, -955});
            shot("concorde");
            view({2848, 17, -866}, {2813, 17, -897});
            shot("rivoli");
            view({3318, 15, -468}, {3374, 18, -435}, 2);
            shot("pyramide");
        }
    } else
        throw std::runtime_error(
            "tour | landmarks | details | bridge | water | stability | grenelle | roofs");
}
