// Fixed-step flight and UI checks without a window or a graphics driver.
#include "gpu/iena_inspection.hpp"
#include "gpu/hud.hpp"
#include <iostream>

using namespace ik;
using ik::gpu::Pilot;
using ik::iena::Motion;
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
                      v.position.y <= h.extent.y,
                  "Guide outside viewport");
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
    h.armStatus = "Armed";
    check(visible(), "No arch marker with a mapped radio in flight");
    h.radioNotice = "Centre both sticks";
    check(!visible(), "A mapped radio notice must take precedence");
    h.radioNotice = nullptr;
    h.mappedRadio = false;
    h.armStatus = "Locked";
    check(!visible(), "Guide concealed the arming status");
    h.armStatus = nullptr;
    h.radioNotice = "Controller disconnected";
    check(!visible(), "Guide concealed a controller notice");
}

// A novice reacts to a single cue every 200 ms, without a route, auto-pilot,
// or any access to a waypoint. The second pilot chooses the other opening.
static void followPrompts(Pilot &p, bool chooseRight) {
    p.startFree(0, GPS);
    auto &f = p.f;
    f.env.breeze = false;
    bool sawBrake = false, sawApproach = false, sawExit = false;
    bool steeringRight = chooseRight;
    for (int i = 0; i < 180 && !f.crashed; ++i) {
        const auto c = iena::cue(f, chooseRight, false);
        check(c && *c.title && *c.action && *c.feedback && *c.hide, "Incomplete flight card");
        check(c.progress >= 0 && c.progress <= 4, "Progress outside the four steps");
        if (c.step == Step::Invite) {
            check(c.progress == 4 && sawBrake && sawApproach && sawExit, "Incomplete guided flight");
            check(!f.rush.active && f.mode == GPS, "Trial launched without pilot input");
            return;
        }
        sawBrake |= c.step == Step::Brake && c.progress > 1.f && c.progress < 2.f;
        sawApproach |= c.step == Step::Approach && c.progress > 2.f && c.progress < 3.f;
        if (c.step == Step::Clear) {
            check(f.iena.entrance == (chooseRight ? 1 : -1), "Wrong arch");
            sawExit |= c.progress > 3.f && c.progress < 4.f;
        }
        Sticks u;
        const double amount = chooseRight ? .5 : .74;
        switch (c.motion) {
        case Motion::Climb:
            u.gas = .54;
            break;
        case Motion::Descend:
            u.gas = -.54;
            break;
        case Motion::Hover:
            break;
        case Motion::TurnLeft:
            u.yaw = -.53;
            break;
        case Motion::TurnRight:
            u.yaw = .53;
            break;
        case Motion::SlideLeft:
            u.roll = steeringRight ? amount : -amount;
            break;
        case Motion::SlideRight:
            steeringRight = false;
            u.roll = amount;
            break;
        case Motion::Forward:
            u.pitch = amount;
            break;
        default:
            throw std::runtime_error("No usable flight instruction");
        }
        p.advanceSticks(u, 96);
    }
    throw std::runtime_error("Following the prompts did not clear the arch");
}

static void checkCorrections(Pilot &p) {
    p.startFree(0, GPS);
    auto &f = p.f;
    auto cue = [&]() { return iena::cue(f, false, false); };
    check(!iena::cue(f, true, true, true), "Do not replace radio controls on the ground");
    f.started = true;
    f.grounded = false;
    f.flying = 22.;
    f.a.p.y = 1.75;
    check(cue().step == Step::Takeoff && cue().progress > 0 && cue().progress < 1,
          "The guide skipped a slow takeoff");
    f.a.p.y = 2.4;
    f.iena.lifted = true;
    check(cue().step == Step::Brake, "The guide skipped a slow hover");
    f.iena.braked = true;
    check(cue().motion == Motion::SlideLeft, "The launch pad faces the pier, not the opening");
    check(std::string_view(iena::cue(f, true, false, true).action) == "Décale-toi à gauche",
          "A mapped radio was assumed to use a specific layout");
    const auto heading = f.a.q;
    f.a.q = glm::angleAxis(-1., up) * heading;
    check(cue().motion == Motion::TurnLeft, "No turn back toward the bridge");
    for (bool azerty : {false, true})
        check(*iena::cue(f, false, false, false, azerty).action == (azerty ? 'A' : 'Q'), "Yaw key");
    f.a.q = glm::angleAxis(1., up) * heading;
    check(cue().motion == Motion::TurnRight, "Wrong turn back toward the bridge");
    f.a.q = heading;
    f.a.p = ienaPier - 23. * upstream + 2.4 * up;
    f.a.v = 7. * upstream;
    check(cue().motion == Motion::Hover, "No warning before the pier");
    f.a.v = V(0);
    f.a.p += 8. * acrossIena;
    check(cue().motion == Motion::SlideRight, "No guidance for the right arch");
    f.a.p.y = 5.;
    check(cue().motion == Motion::Descend, "Too high");
    f.a.p.y = 1.;
    check(cue().motion == Motion::Climb, "Too low");
    f.a.p += 10. * upstream;
    f.a.p.y = 9.;
    check(cue().step == Step::Retry && *cue().action == 'R', "Do not guide back into the bridge");
    tap(p, SDLK_R);
    check(cue().step == Step::Takeoff && cue().progress == 0, "Retry did not reset the guide");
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
        check(std::string_view(cue().feedback) == (lang ? "4 gates" : "4 portes"), "Trial preview");
        check(std::string_view(cue().action).find("F4") != std::string_view::npos, "Keyboard binding");
        for (bool xbox : {false, true}) {
            const auto card = iena::cue(f, true, xbox);
            check(std::string_view(card.action).find("F4") != std::string_view::npos && *card.hide == 'G',
                  "The keyboard is still active when a gamepad is connected");
        }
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
    checkCorrections(p);
    for (bool right : {false, true})
        followPrompts(p, right);
    // A beginner can also fly either opening without chasing lap beacons.
    // Drive only the two sticks, keeping the initial heading over the river.
    for (int side : {-1, 1}) {
        p.startFree(0, GPS);
        f.env.breeze = false;
        for (int i = 0; i < 480 * 30 && !f.crashed && f.iena.clearedAt < 0.; i += 8) {
            const double offset = side * IenaCrossing::halfSpan - glm::dot(f.a.p - ienaPier, acrossIena);
            const double climb = clamp((2.5 - f.a.p.y) * .5, -.27, .45);
            const bool go = f.iena.braked;
            p.advanceSticks(
                {climb, 0., go ? clamp(offset * .8, -3., 3.) / f.c.speed : 0., go ? 4. / f.c.speed : 0.}, 8);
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
