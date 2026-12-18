// Standalone film export. This target never opens the desktop or a pilot's saved profile.
#include "screens.hpp"
#include <iostream>

namespace ik {
namespace challenge {
constexpr int duration = 26;
constexpr int hz = 480;
static_assert(step == 1. / hz);
constexpr int cutSport = 10, cutSky = 21;

struct Take {
    Flight f;
    int start = -1;
    int tick = 0;
    void begin(int at) {
        start = at;
        tick = 0;
        f = Flight{};
        f.launchPerth();
        f.env.breeze = false;
        if (at == 4)
            return; // Real take-off and the first turn of the GPS demonstration.
        f.grounded = false;
        f.started = true;
        f.resting = Site::None;
        f.rpm.fill(f.c.maxRPM * sqrt(f.c.totalMass() * gravity / (4 * f.c.maxN)));
        if (at == 0)
            f.a.p = {74, 2.7, -13};
        else if (at == cutSport)
            f.a.p = {74, 2.7, 99};
        else {
            f.a.p = {160, 114, 110};
            f.a.q = glm::angleAxis(.18, up);
        }
        f.select(at == cutSport ? SPORT : GPS);
    }
    void advance(int frameTick) {
        int at = frameTick < 4 * hz          ? 0
                 : frameTick < cutSport * hz ? 4
                 : frameTick < cutSky * hz   ? cutSport
                                             : cutSky;
        if (at != start)
            begin(at);
        int preroll = start == 4 ? hz * 10 : start == cutSport ? 3 * hz / 4 : hz * 2;
        int target = frameTick - start * hz + preroll;
        // Only the starting conditions change between takes. Within a shot all
        // motion is simulated by the normal four-channel flight controller.
        while (tick < target) {
            Sticks u = start == 4          ? f.tutor()
                       : start == cutSport ? Sticks{0, 0, 0, 1}
                       : start == 0        ? Sticks{0, 0, 0, .42}
                                           : Sticks{.32, 0, -.89, .2};
            f.tick(u);
            ++tick;
            if (f.crashed || f.done || f.grounded)
                throw std::runtime_error("Vol interrompu " + f.cause);
        }
    }
};

// A soft lower gradient keeps the titles readable over specular highlights.
void shade(UI &ui, float strength) {
    auto add = [&](float x, float y, float a) { ui.v.push_back({{x, y}, {-1, -1}, fade(dark, a)}); };
    float top = ui.h * .54f;
    add(0, top, 0);
    add(ui.w, top, 0);
    add(ui.w, ui.h, strength);
    add(0, top, 0);
    add(ui.w, ui.h, strength);
    add(0, ui.h, strength);
}

void overlay(UI &u, const Flight &f, double t, bool radeon, int camera) {
    float x = 66, h = u.h;
    if (t < 4) {
        float a = sm(.04, .55, t) * (1 - sm(3.43, 3.98, t));
        shade(u, .86f * a);
        float y = h - 100 + 14 * (1 - a);
        u.label("ASTRA 6.3    /    CHALLENGE 04", x, y - 86, 18, fade(aqua, a), 2, 2);
        u.label("IKAROS", x - 4, y, 86, fade(white, a), 1, 6);
        u.box(x, y + 30, 52 * a, 3, fade(gold, a));
        u.label("PERTH    /    AUSTRALIE", x + 72, y + 37, 16, fade(white, a), 1, 2.4);
    } else if (t < cutSky) {
        bool sport = f.mode == SPORT;
        float a =
            sport ? sm(10.03, 10.38, t) * (1 - sm(19.95, 20.8, t)) : sm(4., 4.45, t) * (1 - sm(9.4, 9.98, t));
        C accent = sport ? gold : aqua;
        float y = h - 56;
        shade(u, a * .56f);
        u.box(x, y - 72, 3, 73, fade(accent, a));
        u.label(sport ? (camera == 1 ? "SPORT    /    FPV" : "SPORT    /    POURSUITE")
                      : "GPS    /    VOL ASSISTÉ",
                x + 18, y - 58, 16, fade(accent, a), 1, 1.5);
        auto metric = [&](double value, float xx, const char *unit) {
            std::string number = fmt("%.1f", value);
            std::replace(number.begin(), number.end(), '.', ',');
            float width = u.label(number, xx, y - 2, 41, fade(white, a), 2);
            u.label(unit, xx + width + 9, y - 3, 18, fade(white, a), 0);
        };
        metric(horiz(f.a.v) * 3.6, x + 17, "km/h");
        u.box(x + 200, y - 35, 1, 39, fade(white, .45f * a));
        metric(f.a.p.y, x + 223, "m");
    } else {
        float a = sm(cutSky + .08, cutSky + .64, t);
        shade(u, a * .94f);
        u.symbol(x + 27, h - 130, 54, fade(white, a));
        u.label("IKAROS", x + 75, h - 114, 43, fade(white, a), 1, 4.2);
        u.label("0.7.0", x + 289, h - 116, 19, fade(aqua, a), 2, 1.3);
        u.label(radeon ? "C++20    /    OpenGL    /    Linux    /    Radeon 780M"
                       : "C++20    /    OpenGL    /    Linux",
                x, h - 73, 19, fade(white, a), 1, 1.35);
        u.label("Perth Synthetic Reality   •   © OpenStreetMap contributors (ODbL)   •   Voirie adaptée © "
                "City of Perth (CC BY 4.0)",
                x, h - 33, 14, fade(dim, a), 0, .15);
    }
    float veil = 1. - sm(-.04, .34, t) + sm(duration - .68, duration - .04, t);
    if (veil > 0)
        u.box(0, 0, u.w, u.h, fade(C(.003, .008, .014, 1), veil));
}

} // namespace challenge
} // namespace ik
#include "showcase.hpp"
namespace ik {
namespace challenge {
void shoot(bool radeon, bool proofs, bool extended) {
    const int seconds = extended ? tourDuration : duration;
    const int w = radeon ? 1920 : 1280, h = w * 9 / 16, fps = radeon ? 60 : 30;
    Offscreen off;
    off.init(w, h);
    std::string device = reinterpret_cast<const char *>(glGetString(GL_RENDERER));
    std::cerr << "OpenGL • " << device << "\n";
    if (radeon && (device.find("Radeon") == std::string::npos || device.find("780M") == std::string::npos))
        throw std::runtime_error("La Radeon 780M n’est pas le moteur OpenGL actif. Export Radeon annulé.");
    std::ofstream info("rendu.txt");
    info << "OpenGL = " << device << "\nImage = " << w << " x " << h << "\nFPS export = " << fps
         << "\nDurée = " << seconds << " s\nPhysique = 480 Hz\n";
    Session session;
    auto &r = session.r;
    auto &ui = session.ui;
    r.init();
    r.profile(2, 100);
    ui.init();
    Showcase tour(session);
    Take take;
    std::vector<unsigned char> data(3 * w * h);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    std::vector<float> pcm(2 * 48000 / fps);
    std::ofstream audio;
    if (!proofs)
        audio.open("vent.f32", std::ios::binary);
    double top = 0;
    for (int k = 0; k < seconds * fps; ++k) {
        const int stride = extended && (k < 53 * fps || k >= 64 * fps) ? fps : fps / 2;
        if (proofs && k % stride != 0 && k != seconds * fps - 1)
            continue;
        double t = double(k) / fps;
        int camera = 0;
        if (extended) {
            tour.render(w, h, t, radeon);
            top = max(top, 3.6 * horiz(session.f.a.v));
        } else {
            take.advance(k * (hz / fps));
            const auto &f = take.f;
            top = max(top, 3.6 * horiz(f.a.v));
            F2 head(0);
            r.cityLight = t < cutSport ? 1 : 2;
            if (t < 4) {
                camera = 3;
                auto &p = r.cam.photo;
                p.angle = float(-.64 + .196 * t);
                p.distance = float(.64 + .17 * t + .027 * t * t);
                p.elevation = float(-.093 + .044 * t);
            } else if (t < cutSport)
                camera = 1;
            else if (t < cutSky)
                camera = t < 15.5 ? 0 : 1;
            else {
                camera = 3;
                auto &p = r.cam.photo;
                p.composition = 2;
                p.angle = .035f - .018f * float(t - cutSky);
                p.elevation = .125f + .016f * float(t - cutSky);
                p.distance = 3.f;
            }
            r.render(w, h, f, float(t), 0, camera, head);
            ui.begin(w, h);
            overlay(ui, f, t, radeon, camera);
            ui.end();
        }
        if (glGetError() != GL_NO_ERROR)
            throw std::runtime_error("Erreur OpenGL durant la prise de vue");
        if (proofs) {
            capture(w, h, fmt("plan-%04d.png", k));
            continue;
        }
        glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, data.data());
        if (glGetError() != GL_NO_ERROR || std::fwrite(data.data(), 1, data.size(), stdout) != data.size())
            throw std::runtime_error("Lecture de la trame vidéo");
        if (extended)
            tour.audio(pcm.data(), int(pcm.size() / 2), t);
        else {
            const double volume =
                (camera == 3 ? .27 : .43) * sm(0, .47, t) * (1 - sm(seconds - 1.6, seconds - .08, t));
            session.sound.synth(pcm.data(), int(pcm.size() / 2), take.f, true, camera == 1, volume, 0);
        }
        audio.write(reinterpret_cast<char *>(pcm.data()), pcm.size() * sizeof(float));
        if (!audio)
            throw std::runtime_error("Écriture du son");
        if (k % fps == 0)
            std::cerr << "IKAROS • " << k / fps << " / " << seconds << " s\n";
    }
    if (extended)
        tour.verify(info);
    info << "Vitesse horizontale maximale = " << top << " km/h\n";
    if (top < 75. || top > 76. || !info.flush() || (!proofs && (!audio.flush() || std::fflush(stdout) != 0)))
        throw std::runtime_error("Export incomplet");
}
} // namespace challenge
} // namespace ik

int main(int argc, char **argv) {
    // Leave stdout exclusively for the RGB stream piped to FFmpeg.
    std::cout.rdbuf(std::cerr.rdbuf());
    try {
        std::string arg = argc == 2 ? argv[1] : "";
        const bool extended = arg.starts_with("--long-");
        if (extended)
            arg.erase(2, 5);
        if (arg != "--radeon" && arg != "--apercu" && arg != "--plans")
            throw std::runtime_error("Utiliser le lanceur challenge.sh");
        ik::challenge::shoot(arg == "--radeon", arg == "--plans", extended);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "IKAROS • " << e.what() << "\n";
        return 1;
    }
}
