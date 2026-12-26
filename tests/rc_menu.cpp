#include "menu/application.hpp"

using namespace ik::menu;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

// Use the launcher's event path and a virtual SDL controller. No real window,
// controller, 3D renderer or user profile is needed to exercise the wizard.
static void exercise(Window &app) {
    auto &m = app.m;
    auto &r = m.radio;
    Uint64 now = SDL_GetTicks();
    auto pump = [&] {
        SDL_UpdateJoysticks();
        SDL_Event e{};
        while (SDL_PollEvent(&e))
            app.event(e);
        app.animate(now += 30);
    };
    auto hit = [&](Target target, int index) {
        app.paint();
        auto item = std::find_if(app.hits.begin(), app.hits.end(),
                                 [&](auto &h) { return h.kind == target && h.index == index; });
        check(item != app.hits.end(), "Missing radio target");
        SDL_Event event{};
        event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        event.button.button = SDL_BUTTON_LEFT;
        event.button.x = (item->rect.x + item->rect.w / 2) / app.ux;
        event.button.y = (item->rect.y + item->rect.h / 2) / app.uy;
        app.event(event);
    };
    auto focus = [&](Action action) { return m.row >= 0 && m.rows.at(m.row).action == action; };
    auto actionRow = [&](Action action) {
        const auto row = std::find_if(m.rows.begin(), m.rows.end(),
                                      [action](auto &v) { return v.action == action && v.enabled; });
        check(row != m.rows.end(), "Missing radio action");
        return int(row - m.rows.begin());
    };
    SDL_VirtualJoystickDesc pad;
    SDL_INIT_INTERFACE(&pad);
    pad.name = "IKAROS Virtual Radio Menu";
    pad.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    pad.naxes = 6;
    pad.nbuttons = 16;
    hit(SetTab, RadioTab);
    check(m.tab == RadioTab && r.index == -1 && r.active, "Radio tab starts on Auto");
    const auto id = SDL_AttachVirtualJoystick(&pad);
    auto *js = SDL_OpenJoystick(id);
    check(id && js, "Virtual radio");
    pump();
    check(app.controller && !r.list.empty(), "Hotplug while the tab is visible");
    app.key(SDLK_DOWN);
    check(focus(RadioDevice), "Keyboard reaches the selector");
    for (size_t i = 0; i < r.list.size(); ++i) {
        app.key(SDLK_RIGHT);
        if (r.index >= 0 && r.list[r.index].id == id)
            break;
    }
    check(r.available() && r.list[r.index].id == id && r.layout == 2, "Select a specific pad");
    app.pad(SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    for (int layout : {3, 4, 1, 2}) {
        app.pad(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
        check(r.layout == layout, "Four layouts");
    }
    app.key(SDLK_DOWN);
    app.key(SDLK_DOWN);
    app.key(SDLK_RIGHT);
    check(r.dead == 6, "Adjust dead zone");
    app.key(SDLK_DOWN);
    check(focus(RadioLearn), "Skip disabled actions");
    app.key(SDLK_RETURN);
    app.key(SDLK_SPACE);
    check(app.result == Stay && r.step == 0, "Never launch from the wizard");
    app.key(SDLK_RETURN);
    app.key(SDLK_RETURN);
    check(r.step == 1, "Reject no movement");
    app.key(SDLK_LEFT);
    check(r.step == 1, "Arrows do not confirm a wizard step");
    for (int i = 0; i < 4; ++i) {
        for (int sign : {1, -1}) {
            // Deliberately invert the last axis.
            check(SDL_SetJoystickVirtualAxis(js, i, (i == 1 ? -1 : 1) * sign * 30000), "Move stick");
            pump();
            check(focus(RadioLearn) && r.motion() > .8, "Sticks do not move menu focus");
            app.key(SDLK_RETURN);
        }
        check(SDL_SetJoystickVirtualAxis(js, i, 0), "Center stick");
        pump();
    }
    check(r.step == -1 && r.mapped && r.inverted(3) && focus(RadioSave), "Ready to save");
    check(!fs::exists(ik::rc::selector), "No implicit save");
    app.key(SDLK_RETURN);
    check(r.active && !ik::rc::selected().empty(), "Save profile");
    check(SDL_SetJoystickVirtualAxis(js, 3, 15000), "Live pitch");
    pump();
    check(r.liveInput() && std::abs(r.raw[3] + .5) < .01, "Physical stick after inversion");
    check(r.connection() == "Virtuelle", "Detected virtual connection");
    hit(RowBody, actionRow(RadioSwitches));
    check(m.switchPage && focus(RadioArm), "Open switch settings");
    auto button = [&](SDL_GamepadButton id, bool down) {
        check(SDL_SetJoystickVirtualButton(js, id, down), "Switch motion");
        pump();
    };
    button(SDL_GAMEPAD_BUTTON_SOUTH, true);
    check(r.listening == 0 && m.editingRadio() && !r.bound(0), "Do not learn the initiating button");
    button(SDL_GAMEPAD_BUTTON_SOUTH, false);
    app.key(SDLK_SPACE);
    check(app.result == Stay, "No launch while assigning");
    button(SDL_GAMEPAD_BUTTON_START, true);
    check(r.bound(0) && r.listening < 0 && r.pressed(0) && app.result == Stay,
          "Capture Start instead of launching");
    button(SDL_GAMEPAD_BUTTON_START, false);
    check(!r.pressed(0), "Live button release");
    app.key(SDLK_DOWN);
    check(focus(RadioMode), "Focus mode switch");
    app.key(SDLK_RETURN);
    check(SDL_SetJoystickVirtualAxis(js, 0, 32000), "Flight axis movement");
    pump();
    check(!r.bound(1) && r.listening == 1, "Reserved stick cannot navigate or bind");
    check(SDL_SetJoystickVirtualAxis(js, 0, 0), "Stick release");
    pump();
    check(SDL_SetJoystickVirtualAxis(js, 5, 31000), "Auxiliary axis");
    pump();
    check(r.bound(1) && r.pressed(1) && r.listening < 0, "Capture auxiliary switch");
    app.key(SDLK_DOWN);
    app.key(SDLK_RETURN);
    check(focus(RadioReset) && r.listening == 2, "Focus reset switch");
    app.key(SDLK_ESCAPE);
    check(m.switchPage && r.bound(0) && r.bound(1) && !r.bound(2) && r.listening < 0, "Cancel listening");
    app.key(SDLK_RETURN);
    // A short tap can complete before the next 25 ms monitor tick.
    for (bool down : {true, false}) {
        check(SDL_SetJoystickVirtualButton(js, SDL_GAMEPAD_BUTTON_EAST, down), "Tap reset");
        SDL_UpdateJoysticks();
    }
    pump();
    check(m.switchPage && r.bound(2) && !r.pressed(2), "Capture a short Back tap without navigating");
    hit(RowBody, actionRow(RadioSave));
    check(r.active, "Save all switches");
    button(SDL_GAMEPAD_BUTTON_START, true);
    button(SDL_GAMEPAD_BUTTON_START, false);
    check(app.result == Stay, "Assigned Start no longer launches during switch tests");
    hit(SetTab, FlightPlan);
    button(SDL_GAMEPAD_BUTTON_START, true);
    button(SDL_GAMEPAD_BUTTON_START, false);
    button(SDL_GAMEPAD_BUTTON_EAST, true);
    button(SDL_GAMEPAD_BUTTON_EAST, false);
    check(app.result == Stay && m.tab == FlightPlan, "Flight switches do not launch or quit from other tabs");
    hit(SetTab, RadioTab);
    hit(RowBody, actionRow(RadioSwitches));
    hit(ClearSwitch, actionRow(RadioArm));
    check(!r.bound(0) && r.bound(1) && r.bound(2) && !r.active, "Clear just one assignment");
    app.key(SDLK_DOWN);
    app.key(SDLK_DELETE);
    check(!r.bound(1) && r.bound(2), "Clear by keyboard");
    app.key(SDLK_ESCAPE);
    check(!m.switchPage && focus(RadioSwitches) && !r.active, "Back retains unsaved edits");
    app.key(SDLK_ESCAPE);
    check(r.active && r.bound(0) && r.bound(1) && r.bound(2), "Discard restores saved switches");
    app.key(SDLK_L);
    check(r.connection() == "Virtual", "Connection follows launcher language");
    hit(Increase, 2);
    check(r.lowThrottle && !r.mapped && !r.active, "Throttle rest requires calibration");
    app.key(SDLK_ESCAPE);
    check(!r.lowThrottle && r.mapped && r.active && r.dead == 6, "Cancel restores saved settings");
    const auto twin = SDL_AttachVirtualJoystick(&pad);
    check(twin != 0, "Attach indistinguishable pad");
    pump();
    check(!r.available() && !r.active && !m.editingRadio(), "No guesses between identical devices");
    app.key(SDLK_ESCAPE);
    check(m.tab == FlightPlan, "Ambiguous radio cannot trap keyboard focus");
    check(SDL_DetachVirtualJoystick(twin), "Detach duplicate");
    pump();
    m.switchTab(RadioTab);
    check(r.available() && r.active && r.mapped, "Reload saved radio");
    hit(RowBody, actionRow(RadioSwitches));
    app.key(SDLK_RETURN);
    SDL_CloseJoystick(js);
    check(SDL_DetachVirtualJoystick(id), "Detach saved radio");
    pump();
    check(r.missing && !r.available() && !m.switchPage && r.listening < 0, "Removed while listening");
    check(focus(RadioDevice), "Focus returns to the device selector");
    app.key(SDLK_LEFT);
    app.key(SDLK_DOWN);
    check(!r.missing && r.index == -1 && focus(RadioSave), "Return to Auto by keyboard");
    app.key(SDLK_RETURN);
    check(r.active && ik::rc::selected().empty() && app.result == Stay, "Save Auto without launching");
    hit(SetTab, FlightPlan);
    const auto replacement = SDL_AttachVirtualJoystick(&pad);
    js = SDL_OpenJoystick(replacement);
    check(js, "Reconnect gamepad in Auto");
    pump();
    button(SDL_GAMEPAD_BUTTON_START, true);
    check(app.result == Launch, "Auto restores Start");
    SDL_CloseJoystick(js);
    check(SDL_DetachVirtualJoystick(replacement), "Detach Auto gamepad");
}

int main() try {
    check(SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy", SDL_HINT_OVERRIDE), "Dummy video");
    check(SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "software", SDL_HINT_OVERRIDE), "CPU menu");
    Window app({}, true);
    const auto previous = fs::current_path();
    auto name = (fs::temp_directory_path() / "ikaros-rc-menu-XXXXXX").string();
    check(mkdtemp(name.data()), "Temporary profile directory");
    fs::current_path(name);
    exercise(app);
    fs::current_path(previous);
    fs::remove_all(name);
    std::cout << "Radio menu, calibration, save and hotplug OK\n";
} catch (const std::exception &error) {
    std::cerr << "Radio menu: " << error.what() << '\n';
    return 1;
}
