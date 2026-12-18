// Offscreen game footage only. The flight recorder is also the clock for slow motion and sound.
#include "ui.hpp"
#include "sound.hpp"
#include "flight_paris.hpp"
#include <iostream>

namespace ik::cine {
constexpr int hz = 480, duration = 120, audioHz = 48000;
static_assert(step == 1. / hz);
enum Shot {
    Valley,
    Gates,
    Roll,
    Skyline,
    Street,
    Roof,
    River,
    Quay,
    Fountains,
    Louvre,
    Cathedral,
    Bridge,
    Arch,
    Tower,
    Wall,
    Replay,
    Ring,
    Dive
};
struct Cut {
    int start;
    Shot shot;
    const char *name;
    int paris = -1;
};
constexpr Cut cuts[]{{0, Valley, "Val d’Or • Mode Angle au-dessus du lac"},
                     {5, Gates, "Val d’Or • Slalom GPS, poursuite et FPV"},
                     {16, Roll, "Val d’Or • Tonneau Acro et ralenti"},
                     {22, Skyline, "Perth • Swan River et centre-ville"},
                     {26, Street, "Perth • Vol urbain en FPV"},
                     {30, Roof, "Perth • Toucher sur un toit et redécollage"},
                     {38, River, "Perth • Elizabeth Quay en maintien d’altitude"},
                     {44, Quay, "Perth • Sport sous la passerelle"},
                     {54, Fountains, "Paris • Du Trocadéro à la tour Eiffel", 1},
                     {62, Louvre, "Paris • Pyramide du Louvre en GPS", 2},
                     {70, Cathedral, "Paris • Notre-Dame", 4},
                     {78, Bridge, "Paris • Sport sous le pont d’Iéna", 0},
                     {86, Arch, "Paris • À travers l’Arc de triomphe", 3},
                     {94, Tower, "Paris • Descente le long de la tour Eiffel", 5},
                     {102, Wall, "Paris • Impact en FPV"},
                     {106, Replay, "Paris • Le même choc au ralenti"},
                     {110, Ring, "Val d’Or • Anneau et chute dans le lac"},
                     {114, Dive, "Paris • Plongeon dans la Seine"}};
constexpr int end(size_t i) {
    return i + 1 < std::size(cuts) ? cuts[i + 1].start : duration;
}

struct Take {
    Cut cut;
    Flight f;
    Log log;
    double preroll = 0, fastest = 0;
    bool roof = false, inverted = false;
    void air(V p, Mode mode = GPS, double yaw = 0) {
        f.grounded = false;
        f.started = true;
        f.resting = Site::None;
        f.a.p = p;
        f.a.q = glm::angleAxis(yaw, up);
        f.select(mode);
        f.a.rpm = f.c.maxRPM * sqrt(f.c.totalMass() * gravity / (4 * f.c.maxN));
        f.rpm.fill(f.a.rpm);
    }
    void aim(V p, V dir, double speed) {
        air(p, SPORT, atan2(-dir.x, -dir.z));
        f.a.v = dir * speed;
        f.a.rpm = 13400.;
        f.rpm.fill(f.a.rpm);
    }
    void setup() {
        f.env.breeze = false;
        f.freeFly = f.unlimited = cut.shot != Gates;
        if (cut.paris >= 0)
            return parisStart(f, cut.paris);
        if (cut.shot >= Skyline && cut.shot <= Quay)
            f.launchPerth();
        switch (cut.shot) {
        case Valley:
            air({-1., 8.5, -30}, ANGLE);
            f.a.v = ahead * 2.;
            preroll = 2.;
            break;
        case Gates:
            f.select(GPS);
            preroll = 4.;
            break;
        case Roll:
            air({-1, 18, -34}, ACRO);
            f.a.v = {0, 0, -6};
            break;
        case Skyline:
            air({170, 124, 111}, GPS, .24);
            preroll = 2.;
            break;
        case Street:
            air({869, 13, -451}, GPS, 1.20);
            preroll = 1.25;
            break;
        case Roof: {
            auto site = perthMap().below({24.862, 400, -153.873}, 500);
            if (site.kind != Site::Roof)
                throw std::runtime_error("Toit introuvable");
            air(site.point + 2.55 * up, GPS, .18);
            break;
        }
        case River:
            air({74, 2.7, -10}, ALT);
            f.a.v = ahead * 3.5;
            preroll = 1.;
            break;
        case Quay:
            air({74, 2.7, 99}, SPORT);
            preroll = 2.3;
            break;
        case Wall:
        case Replay: {
            f.launchParis();
            V dir = glm::normalize(V(56.5, 0., 39.2));
            aim(V(-463., 15.2, 793.) - 72. * dir, dir, 15.);
            break;
        }
        case Ring:
            aim({sqrt(hoop * hoop - 4.), 5., 1.}, ahead, 14.);
            break;
        case Dive:
            f.launchParis();
            aim(ienaPier - 160. * upstream - 17.5 * acrossIena + 40. * up, upstream, 19.);
            break;
        default:
            throw std::runtime_error("Plan inconnu");
        }
    }
    Sticks control(double t) const {
        if (cut.paris >= 0)
            return parisInput(f, cut.paris, t);
        switch (cut.shot) {
        case Valley:
            return {.006, 0, .085 * sin((t - 1.6) * 1.5), .09};
        case Gates:
            return f.tutor();
        case Roll:
            return t < 1. ? Sticks{.035, 0, 0, 0} : t < 1.96 ? Sticks{0, 0, .70, 0} : Sticks{.185, 0, 0, 0};
        case Skyline:
            return {.1, 0, -.96, .29};
        case Street:
            return {0, 0, 0, .65};
        case Roof:
            return {t < 5.6 ? -.21 : .84, 0, 0, 0};
        case River:
            return {0, 0, 0, .11};
        case Dive:
            return {-1, 0, 0, 1};
        default:
            return {0, 0, 0, 1};
        }
    }
    double position(double s) const {
        // Score accents at 104.25, 108.25, 112.25 and 118.25 s.
        const double x = s - 2.25;
        switch (cut.shot) {
        case Roll:
            return s < 3 ? s : .72 + .5 * (s - 3);
        case Wall:
            return log.duration() + x * (x < 0 ? 1. : .77);
        case Replay:
            return log.duration() + x * .44;
        case Ring:
            return log.duration() + x * (x < 0 ? .5 : 1.);
        case Dive:
            return log.duration() + (s - 4.25);
        default:
            return preroll + s;
        }
    }
    explicit Take(size_t i) : cut(cuts[i]) {
        setup();
        const int seconds = end(i) - cut.start;
        const int ticks = int(std::lround((cut.shot >= Wall   ? 9.
                                           : cut.shot == Roll ? 3.
                                                              : seconds + preroll) *
                                          hz));
        log.push(f, {}, true);
        for (int k = 0; k < ticks && !f.done && !f.crashed; ++k) {
            Sticks u = control(k * step);
            f.tick(u);
            // Keep the full pause on the roof. Flight time itself stops when grounded.
            Flight stamp = f;
            stamp.flying = log.frames.front().t + (k + 1) * step;
            log.push(stamp, u, true);
            roof |= f.grounded && f.resting == Site::Roof;
            inverted |= (f.a.q * up).y < -.95;
            fastest = max(fastest, 3.6 * horiz(f.a.v));
        }
        std::cerr << cut.start << " s • " << cut.name << " • " << fastest << " km/h";
        if (f.crashed)
            std::cerr << " • " << f.cause << " t=" << log.duration() << " • " << f.a.p.x << ", " << f.a.p.y
                      << ", " << f.a.p.z;
        if (log.impact.water.valid())
            std::cerr << " + eau " << log.impact.waterAt;
        std::cerr << "\n";
        if (f.done || f.crashed != (cut.shot >= Wall) || (cut.shot == Gates && f.passed < 2) ||
            (cut.shot == Roll && !inverted) || (cut.shot == Roof && (!roof || f.grounded)) ||
            (cut.shot == Dive && !log.water.valid()) || (cut.shot == Ring && !log.impact.water.valid()) ||
            ((cut.shot == Wall || cut.shot == Replay) && !log.impact.valid()) ||
            (cut.shot == Quay && fastest < 75.))
            throw std::runtime_error(std::string("Vol inattendu • ") + cut.name + " " + f.cause);
        for (int k = 0; k < seconds * 60; ++k) {
            double t = position(k / 60.);
            if (!(t >= 0 && t <= log.replayLength() + 1e-6))
                throw std::runtime_error(fmt("Hors journal %.3f de %.3f s", t, log.replayLength()));
        }
    }
};

struct View {
    int camera = 1, light = 1;
    F2 look{0};
    Photo photo;
    View(const Take &take, const Flight &f, double s) {
        auto &p = photo;
        const auto shot = take.cut.shot;
        if (take.cut.paris >= 0) {
            look = parisLook(f, take.cut.paris, s);
            light = shot == Arch || shot == Tower ? 2 : 1;
            return;
        }
        switch (shot) {
        case Valley:
            camera = 3;
            p.composition = 1;
            p.angle = float(.39 - .117 * s);
            p.distance = float(.57 + .14 * s + .044 * s * s);
            p.elevation = float(-.033 + .042 * s);
            break;
        case Gates:
            camera = s < 2.45 ? 0 : s < 8.93 ? 1 : 2;
            break;
        case Roll:
            if (s >= 3) {
                camera = 3;
                p.composition = 1;
                p.angle = float(.49 - .22 * (s - 3));
                p.distance = .92;
                p.elevation = .11;
            }
            break;
        case Skyline:
            camera = 3;
            p.composition = 2;
            p.angle = float(-.132 + .055 * s);
            p.elevation = float(.21 - .024 * s);
            p.distance = 3.f;
            break;
        case Street:
            look.y = float(-.46 + .039 * s);
            break;
        case Roof:
            camera = s < 1.65 ? 0 : s < 3.66 ? 4 : 3;
            p.composition = 1;
            p.angle = float(-.16 - .32 * (s - 3.66));
            p.distance = float(.67 + .34 * sm(4., 7.8, s));
            p.elevation = float(.165 - .035 * (s - 3.66));
            break;
        case River:
            look.y = -.112f;
            break;
        case Quay:
            camera = s < 3.95 ? 0 : 1;
            light = 2;
            break;
        case Replay:
        case Ring:
            camera = 0;
            break;
        case Dive:
            look.y = float(-.08 - .31 * sm(.2, 3.8, s));
            break;
        default:
            break;
        }
    }
};

void shoot(std::string mode) {
    const bool check = mode == "--verifier", radeon = mode == "--radeon", test = mode == "--controle";
    const int w = radeon ? 1920 : test ? 480 : 1280, h = w * 9 / 16, fps = radeon ? 60 : test ? 2 : 30;
    Offscreen off;
    Renderer r;
    Sound sound;
    std::ofstream info, audio, chapters;
    if (!check) {
        off.init(w, h);
        std::string device = reinterpret_cast<const char *>(glGetString(GL_RENDERER));
        std::cerr << "OpenGL • " << device << "\n";
        if (radeon &&
            (device.find("Radeon") == std::string::npos || device.find("780M") == std::string::npos))
            throw std::runtime_error("La Radeon 780M n’est pas le moteur OpenGL actif. Export annulé.");
        r.init();
        r.profile(test ? 0 : 2, 100);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        info.open("rendu.txt");
        info << "OpenGL = " << device << "\nImage = " << w << " x " << h << "\nFPS export = " << fps
             << "\nDurée = " << duration << " s\nPhysique = 480 Hz\n";
        chapters.open("chapitres.ffmeta");
        chapters << ";FFMETADATA1\n";
        audio.open("vent.f32", std::ios::binary);
    }
    std::vector<unsigned char> data(3 * w * h);
    constexpr int soundHz = 60;
    std::array<float, 2 * audioHz / soundHz> pcm;
    std::array<bool, modeCount> modesSeen{};
    for (size_t i = 0; i < std::size(cuts); ++i) {
        Take take(i);
        auto &log = take.log;
        auto cut = cuts[i];
        if (!check) {
            chapters << "[CHAPTER]\nTIMEBASE=1/1000\nSTART=" << 1000 * cut.start << "\nEND=" << 1000 * end(i)
                     << "\ntitle=" << cut.name << "\n";
            info << cut.start << " s • " << cut.name << " • vitesse horizontale maximale " << take.fastest
                 << " km/h\n";
        }
        for (int k = 0; k < (end(i) - cut.start) * soundHz; ++k) {
            double s = k / double(soundHz), t = cut.start + s;
            log.play = take.position(s);
            auto f = log.at(take.f);
            modesSeen[f.mode] = true;
            View v(take, f, s);
            if (cut.paris >= 0 && (std::abs(v.look.x) > .84 || std::abs(v.look.y) > .51))
                throw std::runtime_error("Angle de tête hors des limites FPV");
            if ((cut.shot == Dive && s == 4.25 && !log.immersion()) ||
                ((cut.shot == Wall || cut.shot == Replay || cut.shot == Ring) && s == 2.25 &&
                 !log.collision()))
                throw std::runtime_error("Contact désynchronisé");
            if (!std::isfinite(glm::length(f.a.p) + glm::length(f.a.q) + glm::length(v.look)))
                throw std::runtime_error("Position ou orientation invalide");
            if (check)
                continue;
            auto hit = log.collision();
            auto wet = log.immersion();
            if (k % (soundHz / fps) == 0) {
                r.cityLight = v.light;
                r.cam.photo = v.photo;
                r.dawn = cut.shot == Ring ? .75f : .12f;
                // A replay shares its original lighting, traffic and water clock.
                int origin = cut.shot == Replay ? cuts[i - 1].start : cut.start;
                r.render(w, h, f, float(origin + log.play), 0, v.camera, v.look, wet, hit);
                glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, data.data());
                if (glGetError() != GL_NO_ERROR ||
                    std::fwrite(data.data(), 1, data.size(), stdout) != data.size())
                    throw std::runtime_error("Erreur pendant la capture OpenGL");
            }
            // Sound follows the same local clock even for a slow motion replay.
            const double rate = (take.position(s + .001) - log.play) * 1000.;
            sound.follow(wet, rate);
            sound.followImpact(hit, rate);
            double volume = (wet || hit      ? .59
                             : v.camera == 1 ? .255
                                             : .19) *
                            sm(0, .35, t) * (1 - sm(119.1, 120., t));
            sound.synth(pcm.data(), audioHz / soundHz, f, !hit && !wet, v.camera == 1, volume, 0);
            audio.write(reinterpret_cast<char *>(pcm.data()), sizeof(pcm));
            if (k % soundHz == 0)
                std::cerr << "\rIKAROS • " << int(t) << " / " << duration << " s   " << std::flush;
        }
        if (!check)
            std::cerr << '\n';
    }
    if (std::find(modesSeen.begin(), modesSeen.end(), false) != modesSeen.end())
        throw std::runtime_error("Mode de pilotage absent du montage");
    if (!check && (!info.flush() || !chapters.flush() || !audio.flush() || std::fflush(stdout) != 0))
        throw std::runtime_error("Export incomplet");
    std::cerr << "IKAROS • " << std::size(cuts) << " séquences contrôlées • " << duration << " s\n";
}
} // namespace ik::cine

int main(int argc, char **argv) {
    std::cout.rdbuf(std::cerr.rdbuf());
    try {
        std::string arg = argc == 2 ? argv[1] : "";
        if (arg != "--radeon" && arg != "--apercu" && arg != "--controle" && arg != "--verifier")
            throw std::runtime_error("Utiliser ./tour.sh");
        ik::cine::shoot(arg);
    } catch (const std::exception &e) {
        std::cerr << "IKAROS • " << e.what() << "\n";
        return 1;
    }
}
