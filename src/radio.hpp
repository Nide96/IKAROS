#pragma once
#include "gamepad_identity.hpp"
#include "sim.hpp"
#include <SDL3/SDL.h>
#include <string_view>
namespace ik {
using Axes = std::array<double, 4>;
struct Calibration {
    Axes center{}, lo{-1, -1, -1, -1}, hi{1, 1, 1, 1};
    double dead = .075, expo = .31, gain = 1;
    bool valid() const {
        for (int i = 0; i < 4; i++)
            if (!(abs(center[i]) < .28 && lo[i] >= -1.01 && hi[i] <= 1.01 && center[i] - lo[i] > .57 &&
                  hi[i] - center[i] > .57))
                return false;
        return dead >= .01 && dead <= .3 && expo >= 0 && expo <= .9 && gain >= .35 && gain <= 1.4;
    }
    double value(double v, int i, int curve = -1) const {
        double a = v - center[i], b = a > 0 ? hi[i] - center[i] : center[i] - lo[i];
        double x = sat((abs(a) / max(.01, b) - dead) / (1. - dead));
        const double e = curve < 0 ? expo : curve * .01;
        return std::copysign(sat(AcroProfile::curve(x, e) * gain), a);
    }
    Sticks process(const Axes &axes) const {
        return {-value(axes[1], 1), value(axes[0], 0), value(axes[2], 2), -value(axes[3], 3)};
    }
    Sticks acroSticks(const Axes &axes, const AcroProfile &a) const {
        return {-value(axes[1], 1), value(axes[0], 0, a.expo[2]),
                value(axes[2], 2, a.expo[0]), -value(axes[3], 3, a.expo[1])};
    }
    void read(const std::string &path) {
        std::ifstream in(path);
        Calibration r;
        for (auto a : {&r.center, &r.lo, &r.hi})
            for (double &n : *a)
                in >> n;
        if (in >> r.dead >> r.expo >> r.gain && r.valid())
            *this = r;
    }
    bool save(const std::string &path) const {
        if (!valid())
            return false;
        std::ofstream out(path);
        out << std::setprecision(12);
        for (auto a : {&center, &lo, &hi}) {
            for (auto n : *a)
                out << n << " ";
            out << "\n";
        }
        out << dead << " " << expo << " " << gain << "\n";
        return bool(out.flush());
    }
};
struct Radio {
    SDL_Gamepad *dev = nullptr;
    Calibration cal, trial;
    AcroProfile keyboardAcro, padAcro;
    AcroProfile &acro() { return dev ? padAcro : keyboardAcro; }
    std::string acroPath() const {
        return dev ? path + ".acro" : "local/acro-clavier.cfg";
    }
    void readAcro() {
        acro() = {};
        AcroProfile p;
        std::ifstream in(acroPath());
        std::string tag;
        if (!(in >> tag >> p.tilt >> p.fov >> p.throttle) || tag != "IKA1")
            return;
        for (int i = 0; i < 3; ++i)
            if (!(in >> p.rate[i] >> p.expo[i] >> p.inverted[i]))
                return;
        if (p.valid() && !(in >> tag))
            acro() = p;
    }
    bool saveAcro() {
        const auto &p = acro();
        if (!p.valid())
            return false;
        auto file = acroPath(), temp = file + ".tmp";
        std::ofstream out(temp);
        out << "IKA1 " << p.tilt << " " << p.fov << " " << p.throttle << "\n";
        for (int i = 0; i < 3; ++i)
            out << p.rate[i] << " " << p.expo[i] << " " << p.inverted[i] << "\n";
        out.close();
        std::error_code ec;
        if (out)
            std::filesystem::rename(temp, file, ec);
        if (out && !ec)
            return true;
        std::filesystem::remove(temp, ec);
        return false;
    }
    std::string name = "Clavier", link = "", path, feedback;
    bool enableRumble = true;
    bool deckHost = false, deckPad = false;
    bool sony = false, xbox = false, gyro = false, touch = false, led = false, rumble = false,
         adaptive = false, needCentre = false, activeTouch = false;
    Axes raw{};
    Sticks keyboard{};
    F2 head{0};
    float gx = 0, gy = 0, tx = 0, ty = 0;
    int stage = 0, samples = 0, power = -1, lastPressure = 0;
    double nextScan = 0, lastFX = -1;
    std::string labels(std::string_view prompt) const {
        std::string result(prompt);
        if (!xbox)
            return result;
        // Only translate controller prompts, never keyboard shortcuts or free-form text.
        static constexpr std::pair<std::string_view, std::string_view> buttons[]{
            {"Croix", "A"},        {"Rond", "B"}, {"Carré", "X"},      {"Triangle", "Y"},
            {"L1", "LB"},          {"R1", "RB"},  {"L2", "LT"},        {"R2", "RT"},
            {"L3", "LS"},          {"R3", "RS"},  {"Options", "Menu"}, {"Create", "Affichage"},
            {"Pavé tactile", "RB"}};
        for (auto [old, label] : buttons)
            for (size_t pos = 0; (pos = result.find(old, pos)) != std::string::npos; pos += label.size())
                result.replace(pos, old.size(), label);
        return result;
    }
    double trigger(SDL_GamepadAxis a) const {
        return dev ? max(0., SDL_GetGamepadAxis(dev, a) / 32767.) : 0.;
    }
    bool button(SDL_GamepadButton b) const { return dev && SDL_GetGamepadButton(dev, b); }
    bool resistance(int amount) {
        if (!sony || !dev)
            return false;
        // DualSense output payload documented by SDL testcontroller.c, 0x0C selects triggers only.
        std::array<Uint8, 47> msg{};
        msg[0] = 12;
        for (int slot : {10, 21}) {
            msg[slot] = amount ? 1 : 5;
            msg[slot + 2] = Uint8(clamp(amount, 0, 85));
        }
        bool ok = SDL_SendGamepadEffect(dev, msg.data(), int(msg.size()));
        if (ok)
            lastPressure = amount;
        else {
            adaptive = false;
            feedback = "Gâchettes indisponibles";
        }
        return ok;
    }
    void close() {
        if (dev) {
            if (lastPressure)
                resistance(0);
            if (rumble)
                SDL_RumbleGamepad(dev, 0, 0, 0);
            if (led)
                SDL_SetGamepadLED(dev, 64, 78, 150);
            SDL_CloseGamepad(dev);
        }
        dev = nullptr;
        name = "Clavier";
        link = "";
        raw = {};
        path.clear();
        padAcro = {};
        power = -1;
        lastFX = -1;
        gx = gy = tx = ty = 0;
        head = F2(0);
        stage = 0;
        lastPressure = 0;
        feedback.clear();
        deckPad = xbox = sony = gyro = touch = led = rumble = adaptive = activeTouch = needCentre = false;
    }
    void scan() {
        if (dev && SDL_GamepadConnected(dev))
            return;
        close();
        int count = 0;
        auto ids = SDL_GetGamepads(&count);
        for (int i = 0; i < count && !dev; i++)
            open(ids[i]);
        SDL_free(ids);
    }
    bool open(SDL_JoystickID id) {
        if (dev)
            return SDL_GetGamepadID(dev) == id;
        dev = SDL_OpenGamepad(id);
        if (!dev)
            return false;
        const auto identity = identifyGamepad(dev, deckHost);
        sony = identity.dualSense;
        deckPad = identity.deckPad;
        xbox = identity.xbox;
        name = sony ? "DualSense" : (SDL_GetGamepadName(dev) ? SDL_GetGamepadName(dev) : "Manette");
        auto con = SDL_GetGamepadConnectionState(dev);
        link = con == SDL_JOYSTICK_CONNECTION_WIRED      ? "USB"
               : con == SDL_JOYSTICK_CONNECTION_WIRELESS ? "Sans fil"
                                                         : "SDL3";
        auto props = SDL_GetGamepadProperties(dev);
        led = SDL_GetBooleanProperty(props, SDL_PROP_GAMEPAD_CAP_RGB_LED_BOOLEAN, false);
        rumble = SDL_GetBooleanProperty(props, SDL_PROP_GAMEPAD_CAP_RUMBLE_BOOLEAN, false);
        gyro = SDL_GamepadHasSensor(dev, SDL_SENSOR_GYRO) &&
               SDL_SetGamepadSensorEnabled(dev, SDL_SENSOR_GYRO, true);
        touch = SDL_GetNumGamepadTouchpads(dev) > 0;
        char guid[40]{};
        SDL_GUIDToString(SDL_GetJoystickGUID(SDL_GetGamepadJoystick(dev)), guid, sizeof(guid));
        path = std::string("local/") + guid + ".cfg";
        cal = Calibration{};
        cal.read(path);
        readAcro();
        needCentre = true;
        std::cout << "SDL3 " << name << (deckPad ? " [Steam Deck]" : xbox ? " [Xbox expérimental]" : "") << " / " << link
                  << " • gyro=" << gyro << " touch=" << touch << " rumble=" << rumble << " RGB=" << led
                  << std::endl;
        return true;
    }
    void begin() {
        trial = cal;
        trial.center = {};
        stage = 1;
        samples = 0;
        feedback = "Relâche les deux sticks";
    }
    void confirm() {
        if (!dev)
            return;
        if (stage == 0) {
            begin();
            return;
        }
        if (stage == 1 && samples >= 24) {
            for (int i = 0; i < 4; i++)
                trial.center[i] /= samples;
            trial.lo = trial.hi = trial.center;
            stage = 2;
            feedback = "Deux tours complets avec chaque stick, puis valide";
        } else if (stage == 2) {
            if (!trial.valid()) {
                feedback = "Amplitude incomplète. Atteins les quatre butées.";
                return;
            }
            if (trial.save(path)) {
                cal = trial;
                stage = 0;
                feedback = "Calibration enregistrée";
                needCentre = true;
            } else
                feedback = "Échec d'écriture du profil";
        }
    }
    void update(double dt, double now) {
        if (now > nextScan) {
            scan();
            nextScan = now + 1.;
        }
        if (!dev)
            return;
        for (int i = 0; i < 4; i++)
            raw[i] = clamp(SDL_GetGamepadAxis(dev, SDL_GamepadAxis(i)) / 32767., -1., 1.);
        if (stage == 1) {
            if (std::any_of(raw.begin(), raw.end(), [](double v) { return abs(v) > .25; })) {
                samples = 0;
                trial.center = {};
            } else if (samples < 80) {
                for (int i = 0; i < 4; i++)
                    trial.center[i] += raw[i];
                ++samples;
            }
        } else if (stage == 2)
            for (int i = 0; i < 4; i++) {
                trial.lo[i] = min(trial.lo[i], raw[i]);
                trial.hi[i] = max(trial.hi[i], raw[i]);
            }
        SDL_GetGamepadPowerInfo(dev, &power);
        if (gyro) {
            float s[3]{};
            if (SDL_GetGamepadSensorData(dev, SDL_SENSOR_GYRO, s, 3)) {
                gx = s[0];
                gy = s[1];
            }
        }
        activeTouch = false;
        if (touch) {
            float pressure;
            SDL_GetGamepadTouchpadFinger(dev, 0, 0, &activeTouch, &tx, &ty, &pressure);
        }
        if (activeTouch)
            head = F2((.5f - tx) * 1.62f, (.5f - ty) * .97f);
        else if (!xbox && gyro && button(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER))
            head = glm::clamp(head + F2(gy, gx) * float(dt), F2(-.84, -.51), F2(.84, .51));
        else
            head *= expf(-9.f * dt);
        auto u = cal.process(raw);
        if (abs(u.gas) + abs(u.yaw) + abs(u.roll) + abs(u.pitch) < .065 &&
            (!xbox ||
             (trigger(SDL_GAMEPAD_AXIS_LEFT_TRIGGER) < .05 && trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) < .05)))
            needCentre = false;
    }
    Sticks sticks(double dt, Mode mode, bool customAcro = true, const AcroProfile *resolved = nullptr) {
        const bool *k = SDL_GetKeyboardState(nullptr);
        double smooth = 1 - exp(-dt * 11);
        auto key = [&](double &old, double value) {
            old += smooth * (value - old);
            if (!value && abs(old) < .008)
                old = 0;
        };
        bool precision = k[SDL_SCANCODE_LSHIFT] || button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
        double gain = mode == SPORT ? (precision ? .18 : 1.)
                                    : (precision ? .35 : 1.) * (mode == GPS    ? .74
                                                                : mode == ACRO ? .28
                                                                               : .49);
        key(keyboard.gas, (k[SDL_SCANCODE_SPACE] - (k[SDL_SCANCODE_LCTRL] || k[SDL_SCANCODE_RCTRL])) *
                              (precision            ? .21
                               : mode == SPORT      ? 1.
                               : altitudeHold(mode) ? .54
                                                    : .27));
        key(keyboard.roll,
            ((k[SDL_SCANCODE_D] || k[SDL_SCANCODE_RIGHT]) - (k[SDL_SCANCODE_A] || k[SDL_SCANCODE_LEFT])) *
                gain);
        key(keyboard.pitch,
            ((k[SDL_SCANCODE_W] || k[SDL_SCANCODE_UP]) - (k[SDL_SCANCODE_S] || k[SDL_SCANCODE_DOWN])) * gain);
        key(keyboard.yaw, (k[SDL_SCANCODE_E] - k[SDL_SCANCODE_Q]) * (precision ? .2 : .53));
        bool acroMode = mode == ACRO && customAcro;
        const auto &profile = resolved ? *resolved : acro();
        Sticks u{};
        if (dev && !needCentre)
            u = acroMode ? cal.acroSticks(raw, profile) : cal.process(raw);
        double brake = trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
        if (mode == GPS || mode == SPORT) {
            u.roll *= 1. - brake;
            u.pitch *= 1. - brake;
        }
        if (!needCentre && altitudeHold(mode) && abs(u.gas) < .025)
            u.gas = -.255 * trigger(SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
        if (precision) {
            u.gas *= .48;
            u.yaw *= .42;
            u.roll *= mode == SPORT ? .22 : .42;
            u.pitch *= mode == SPORT ? .22 : .42;
        }
        auto merge = [](double &v, double k) {
            if (abs(k) > abs(v))
                v = k;
        };
        merge(u.gas, keyboard.gas);
        auto keyAxis = [&](double x, int axis) {
            int amount = acroMode && !dev ? profile.expo[axis] : -1;
            return amount < 0 ? x : x * (1. - amount * .01 * (1. - x * x));
        };
        merge(u.pitch, keyAxis(keyboard.pitch, 1));
        merge(u.roll, keyAxis(keyboard.roll, 0));
        merge(u.yaw, keyAxis(keyboard.yaw, 2));
        return u;
    }
    struct Feedback {
        Uint16 low = 0, high = 0;
        F color{0};
        int resistance = 0;
        bool warning = false;
    };
    static Feedback mix(const Flight &f, bool running, double now, bool crash = false,
                        double immersion = -1) {
        Feedback e;
        double fraction = f.battery();
        double power[4]{};
        for (int i = 0; i < 4; i++)
            power[i] = running ? sat(f.rpm[i] / f.c.maxRPM) : 0;
        // Deux canaux SDL. Les quatre régimes contribuent séparément.
        double left = .58 * power[0] + .42 * power[3];
        double right = .58 * power[1] + .42 * power[2];
        double wake = running ? sat(f.propwash + abs(f.wind.y) * .45) : 0;
        double vibration = .5 + .5 * sin(now * 32.);
        double surface = f.perth ? 0. : max(0., height(f.a.p.x, f.a.p.z));
        if (f.perth)
            surface = f.groundBelow(max(2., -f.a.v.y + .5)).point.y;
        else
            for (auto p : {start, finish})
                if (horiz(f.a.p - p) < pad + 1)
                    surface = p.y;
        e.warning = running && !f.grounded && f.a.v.y < -1.65 &&
                    (f.a.p.y - foot - surface) < max(1.7, -f.a.v.y * .94);
        double pulse = e.warning && std::fmod(now, .28) < .125 ? 1 : 0;
        if (left + right > .001) {
            double rush = f.mode == SPORT ? sm(7, 22, horiz(f.a.v)) : 0.;
            e.low =
                Uint16(7400 * left + 2300 * right + 12500 * wake * vibration + 18000 * pulse + 2000 * rush);
            e.high = Uint16(11800 * right + 2100 * left + 9300 * wake * (1 - vibration) + 26000 * pulse +
                            3000 * rush);
        }
        if (f.inWater() && (crash || (immersion >= 0 && immersion < .65))) {
            double strength = sat(std::hypot(f.landing, .31 * horiz(f.a.v)) / 7.6 + .06);
            double age = max(0., immersion);
            e.low = Uint16((12500 + 47800 * strength) * exp(-age * 8.6));
            e.high = Uint16((7200 + 29000 * strength) * (.59 + .41 * cos(age * 69.)) * exp(-age * 5.7));
        } else if (crash && f.impactRpm >= 0) {
            V relative = f.a.v - f.impactVelocity;
            double strike = sat(abs(glm::dot(f.impactNormal, relative)) / 15.);
            double rub = sat(glm::length(glm::cross(f.impactNormal, relative)) / 16.);
            double scale = f.cause == "Sapin" ? .48 : 1.;
            e.low = Uint16(scale * (8600 + 47500 * strike));
            e.high = Uint16(scale * (6200 + 29600 * strike + 23000 * rub));
        } else if (crash) {
            e.low = 53000;
            e.high = 40000;
        }
        e.color = F(float(sat((1. - fraction) * 1.95)), float(sat(fraction * 1.6)), 0.04);
        if (fraction > .25) {
            constexpr F colors[] = {
                {0, .9, .61}, {.14, .42, 1}, {1, .44, .07}, {.8, .08, .56}, {1, .17, .025}};
            static_assert(std::size(colors) == modeCount);
            e.color = glm::mix(e.color, colors[f.mode],
                               float((f.mode == SPORT ? .74 : .12) + .26 * pow(max(0., sin(now * 1.65)), 6)));
        }
        e.color *= 175.f;
        if (crash || f.crashed || pulse)
            e.color = F(235, 8, 2);
        e.resistance = running ? clamp(int(14 + (left + right) * 37 + wake * 11 + pulse * 10), 0, 85) : 0;
        return e;
    }
    void effects(const Flight &f, bool running, double now, bool crash = false, double immersion = -1) {
        if (!dev || (now - lastFX < .04 && !crash))
            return;
        lastFX = now;
        auto fx = mix(f, running, now, crash, immersion);
        if (enableRumble && rumble && (fx.low || fx.high))
            rumble = SDL_RumbleGamepad(dev, fx.low, fx.high, crash && !f.inWater() ? 320 : 80);
        if (led)
            led = SDL_SetGamepadLED(dev, Uint8(fx.color.x), Uint8(fx.color.y), Uint8(fx.color.z));
        int target = adaptive ? fx.resistance : 0;
        if (lastPressure != target && (!target || abs(lastPressure - target) > 6))
            resistance(target);
    }
};
} // namespace ik
