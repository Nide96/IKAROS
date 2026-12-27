// Fixed-step flight and UI checks without a window or a graphics driver.
#include "gpu/iena_inspection.hpp"
#include "gpu/hud.hpp"
#include <iostream>

using namespace ik;
using ik::gpu::Pilot;
using ik::iena::Step;

static void check(bool result, const char *why) {
    if (!result)
        throw std::runtime_error(why);
}
static void tap(Pilot &p, SDL_Keycode key) {
    SDL_Event e{};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = key;
    p.event(e);
}

static void checkGuideLayout(const Pilot &p) {
    using namespace ik::gpu;
    HudLayout h;
    h.rasterize();
    h.fromLauncher = true;
    h.guideVP = p.vpReverse(960.f / 540.f);
    auto visible = [&](int view = 1, bool demo = false, bool pause = false) {
        h.layout(p.f, 960, 540, 1, 0, demo, pause, false, 0, false, true, true, true, 1, 0, view);
        bool frame = false;
        for (const auto &v : h.vertices) {
            check(v.position.x >= 0 && v.position.y >= 0 && v.position.x <= h.extent.x &&
                      v.position.y <= h.extent.y, "Guide outside viewport");
            // Amber brackets projected left of the reticle, clear of the HUD panels.
            frame |= v.tint == HudLayout::orange && v.position.x < h.extent.x * .5f - 30.f &&
                     std::abs(v.position.y - h.extent.y * .5f) < 120.f;
        }
        return frame;
    };
    check(visible(), "No arch marker in FPV");
    check(!visible(2) && !visible(4) && !visible(1, true) && !visible(1, false, true),
          "Unexpected marker on cinema, top view, demo or pause");
    h.ienaGuide = false;
    check(!visible(), "Marker remained when hidden");
    h.ienaGuide = true;
    h.mappedRadio = true;
    check(!visible(), "Keyboard prompt on a mapped radio");
    h.mappedRadio = false;
    h.armStatus = "Locked";
    check(!visible(), "Guide concealed the arming status");
    h.armStatus = nullptr;
    h.radioNotice = "Controller disconnected";
    check(!visible(), "Guide concealed a controller notice");
}

int main() try {
    Pilot p(true, 0, false, false, true, false, true);
    auto &f = p.f;
    auto cue = [&]() { return iena::cue(f, false, false); };
    check(cue().step == Step::Takeoff && p.ienaGuide, "No GPS takeoff hint at Iena");
    tap(p, SDLK_G);
    check(!p.ienaGuide && p.hud, "Hiding the guide hid the entire HUD");
    tap(p, SDLK_G);
    check(p.ienaGuide, "Cannot restore the guide");
    bool under = false;
    inspectIena(p, [&](std::string_view view) {
        if (view == "freinage")
            check(cue().step == Step::Brake, "No brake prompt at 2 m");
        if (view == "arche") {
            checkGuideLayout(p);
            check(cue().step == Step::Approach && glm::dot(cue().target - ienaPier, acrossIena) < 0.,
                  "Bridge cue must point left of the pier");
        }
        if (view == "sortie")
            under = cue().step == Step::Clear;
    });
    std::cout << "Iena GPS  " << f.flying << " s, " << f.beacon << " beacons, " << f.cause << '\n';
    check(under && cue().step == Step::Invite && !f.rush.active && f.mode == GPS,
          "No optional Sport invitation");
    for (bool lang : {false, true}) {
        english = lang;
        check(std::string_view(cue().action).find("F4") != std::string_view::npos, "Keyboard binding");
        check(std::string_view(iena::cue(f, true, true).action).find("LB + X") != std::string_view::npos,
              "Xbox binding");
        check(std::string_view(iena::cue(f, true, false).action).find("L1 + ") != std::string_view::npos,
              "DualSense binding");
    }
    english = false;
    f.flying += 12.1;
    check(!cue(), "Invitation must expire");
    tap(p, SDLK_F4);
    check(f.rush.active && f.rush.course == trialAt(0, 0) && !cue(), "Iena trial handoff");
    tap(p, SDLK_F4);
    check(!f.rush.active && cue().step == Step::Takeoff, "Free GPS restart at Iena");
    f.started = true;
    f.grounded = false;
    f.a.p = ienaPier - 15. * upstream + 3.8 * acrossIena + 1.8 * up;
    f.iena.sample(f.a.p - 2. * upstream, f.a.p, 4.);
    check(cue().step == Step::Clear && glm::dot(cue().target - ienaPier, acrossIena) > 0.,
          "Hold the right opening even near the pier at low altitude");
    p.startFree(0, GPS);
    tap(p, SDLK_B);
    check(!cue(), "Guide during Sport");
    p.startFree(1, GPS);
    check(!cue(), "Iena guide at an unrelated site");
    // A beginner can also fly either opening without chasing lap beacons.
    // Drive only the two sticks, keeping the initial heading over the river.
    for (int side : {-1, 1}) {
        p.startFree(0, GPS);
        f.env.breeze = false;
        for (int i = 0; i < 480 * 30 && !f.crashed && f.iena.clearedAt < 0.; i += 8) {
            const double offset = side * IenaCrossing::halfSpan - glm::dot(f.a.p - ienaPier, acrossIena);
            const double climb = clamp((2.5 - f.a.p.y) * .5, -.27, .45);
            const bool go = f.iena.braked;
            p.advanceSticks({climb, 0., go ? clamp(offset * .8, -3., 3.) / f.c.speed : 0.,
                             go ? 4. / f.c.speed : 0.}, 8);
            if (f.iena.entrance)
                check(side * glm::dot(cue().target - ienaPier, acrossIena) > 0., "Switched arch mid-flight");
        }
        check(!f.crashed && cue().step == Step::Invite, "Free approach missed the arch");
    }
    for (double side : {-15.58, 15.58, 0., 34.}) {
        for (double h : {2.4, 17.}) {
            IenaCrossing crossing;
            auto at = [&](double u) { return ienaPier + side * acrossIena + u * upstream + h * up; };
            for (int i = -29; i <= 30; ++i)
                crossing.sample(at(i - 1), at(i), 5.);
            check((crossing.clearedAt >= 0.) == (abs(side) == 15.58 && h == 2.4),
                  "Pier, overflight or wrong arch detected");
        }
    }
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
