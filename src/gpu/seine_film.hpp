#pragma once
#include "gpu/budget.hpp"
#include "quais_margelles.hpp"
#include "gpu/flight_recording.hpp"
#include "gpu/seine_pass.hpp"

// Cinematic review of the playable materials. All positions are in the
// game's metric frame. Warm both TAA and scene residency before every cut.
namespace ik::gpu::seine_film {
struct Camera {
    V eye, look;
    float fov;
    V aircraft{}; // Nonzero altitude selects an independent external camera.
};
struct Take {
    const char *name;
    int light, frames;
    Camera (*at)(double);
};
constexpr int hz = 60, preroll = 36;
#ifdef IKAROS_BERGES_FILM
#include "gpu/berges_poses.inc"
#else
inline constexpr V bridgeAxis(.86317, 0., .50491);
inline constexpr V spanAxis(-bridgeAxis.z, 0., bridgeAxis.x);
inline constexpr V middle = V(3741.008, 0., 53.030) + 1.5 * 13.525 * spanAxis;
inline constexpr Take takes[] = {
    {"suffren", 1, 270,
     [](double s) -> Camera {
         V eye = V(251.64, 1.35, -394.604) + V(1.46, .10, .45) * (s - 2.);
         return {eye, eye + V(3.91 - .41 * s, -.56 + .24 * s, 15.), 61};
     }},
    {"iena", 1, 300,
     [](double s) -> Camera {
         V eye = seine_pass::arch + (9.8 * s - 32.) * upstream + (1.42 - .13 * s) * up +
                 (.7 * s - 1.6) * acrossIena;
         return {eye, eye + 26. * upstream + (.45 + .22 * s) * up, 70};
     }},
    {"petit-pont", 1, 210,
     [](double s) -> Camera {
         V eye = V(4008., 1.29, 340.) + V(10.55, .28, 6.63) * s;
         return {eye, eye + V(31., -.6 + .17 * s, 18.5 - s), 63};
     }},
    {"pont-neuf", 2, 330,
     [](double s) -> Camera {
         V eye = middle + (8.55 * s - 28.) * bridgeAxis + (1.44 + .16 * s) * up + (1.21 - .47 * s) * spanAxis;
         return {eye, eye + 18. * bridgeAxis + (1.2 + 1.76 * sin(.62 * s)) * up + (.43 * s - 1.2) * spanAxis,
                 76};
     }},
    {"ponton", 2, 240,
     [](double s) -> Camera {
         V eye = V(125.83, 2.4, -261.415) + V(1.74, -.14, -.74) * (s - 2.);
         return {eye, eye + V(15., -.6 + .28 * s, 1.7 * s - 4.9), 60};
     }},
    {"tour", 2, 390,
     [](double s) -> Camera {
         // Ease back towards the channel. The pontoon must stay separated
         // from the bottom of the frame even once the antenna is visible.
         const double t = (s - 4.2) / 2.3;
         const double travel = s < 4.2 ? s : s >= 6.5 ? 5.35 : s - 2.3 * t*t*t * (1. - .5*t);
         const double u = sm(-.55, 4.35, s);
         V eye = seinePad - (16. + 4.5 * travel) * upstream + (5. - 1.65 * travel) * acrossIena +
                 (.8 + 4.4 * sm(0., 6.5, s)) * up;
         return {eye, eiffel + (5. + 80. * u) * up + 22. * (1. - u) * upstream, 75};
     }},
};

#endif
inline void check() {
    const auto &map = perthMap(true);
    int issues = 0;
    for (auto &take : takes) {
        V prev = take.at(-preroll / double(hz)).eye;
        for (int i = -preroll; i < take.frames; ++i) {
            const auto cam = take.at(i / double(hz));
            const bool external = cam.aircraft.y > 0.;
            if ((external && (glm::distance(cam.eye, cam.aircraft) < .3 ||
                              map.below(cam.aircraft, cam.aircraft.y) ||
                              map.intersects(cam.aircraft, cam.aircraft, V(.16)))) ||
                !(cam.eye.y > .40 && glm::distance(cam.eye, cam.look) > 1. &&
                  parisBoundary(cam.eye).gap > 1.) ||
                map.intersects(prev, cam.eye, V(.26))) {
                if (issues < 10)
                    std::cerr << take.name << " : contact " << i << " (" << cam.eye.x << ", " << cam.eye.y
                              << ", " << cam.eye.z << ")\n";
                ++issues;
            }
            prev = cam.eye;
        }
    }
    if (issues)
        throw std::runtime_error(std::to_string(issues) + " poses du film à corriger");
}

template <class Game> void record(Game &g, const std::string &stamp) {
    auto &d = g.d;
    auto &p = g.pilot;
    if (!d.offscreen || d.window || d.renderer.find("AMD Radeon 780M Graphics") == std::string::npos ||
        d.color != SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM || !p.f.paris || !p.traffic)
        throw std::runtime_error("Le film de la Seine requiert la 780M hors écran");
    check();
    const auto name = "rives-seine-" + stamp;
    FlightMovie movie(name);
    FlightCapture capture(d.dev, d.color, movie);
#ifdef IKAROS_BERGES_FILM
    std::ofstream poses("runs/berges-" + stamp + ".csv");
    poses << "plan,light,frame,x,y,z,tx,ty,tz,fov,time,px,py,pz,vx,vy,vz,rpm\n" << std::setprecision(12);
    movie.start(true);
#else
    movie.start(true, takes[0].frames + takes[1].frames + takes[2].frames);
#endif
    p.startFree(0, GPS);
    p.selectCamera(1);
    p.hud = false;
    p.f.streetOffset = 0.;
    p.f.actorWeather = p.weather = 0;
    p.f.env.breeze = p.christmas = false;
    unsigned submitted = 0;
    for (auto &take : takes) {
        p.f.actorLight = p.lighting = take.light;
        const bool external = take.at(0.).aircraft.y > 0.;
        p.selectCamera(external ? 0 : 1);
        for (int i = -preroll; i < take.frames; ++i) {
            SDL_Event event;
            while (SDL_PollEvent(&event))
                if (event.type == SDL_EVENT_QUIT ||
                    (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE))
                    throw std::runtime_error("Tournage interrompu");
            const auto cam = take.at(i / double(hz));
            const auto dir = glm::normalize(cam.look - cam.eye);
            Pose a{};
            a.p = cam.eye;
            a.v = (take.at((i + 1.) / hz).eye - take.at((i - 1.) / hz).eye) * (hz * .5);
            a.q = glm::angleAxis(std::atan2(-dir.x, -dir.z), up);
            a.rpm = 10800.;
            if (external) {
                a.p = cam.aircraft;
                a.v = (take.at((i + 1.) / hz).aircraft - take.at((i - 1.) / hz).aircraft) * (hz * .5);
                a.q = glm::angleAxis(std::atan2(-upstream.x, -upstream.z), up);
                a.rpm = p.f.c.maxRPM * std::sqrt(gravity * p.f.c.totalMass() / (4. * p.f.c.maxN));
                p.f.wind = V(0);
            }
            p.observePose(a, 8. + i / double(hz));
            p.eye = F(cam.eye);
            p.dir = F(dir);
            p.vertical = F(up);
            p.fov = cam.fov;
            if (i >= 0)
                ++submitted;
            std::string still;
#ifdef IKAROS_BERGES_FILM
            // Four consecutive, lossless readbacks at the end of pre-roll.
            // None overlaps a recorded frame or the timed part of the flight.
            if (i >= -4) {
                if (i < 0)
                    still = "captures/berges-" + stamp + "-" + take.name + "-" + std::to_string(i + 4) + ".png";
                poses << take.name << ',' << take.light << ',' << i << ',' << cam.eye.x << ',' << cam.eye.y
                      << ',' << cam.eye.z << ',' << cam.look.x << ',' << cam.look.y << ',' << cam.look.z
                      << ',' << cam.fov << ',' << p.f.flying << ',' << a.p.x << ',' << a.p.y << ',' << a.p.z
                      << ',' << a.v.x << ',' << a.v.y << ',' << a.v.z << ',' << a.rpm << '\n';
            }
#endif
            if (!g.frame(true, still, false, 0, nullptr, i < 0 ? nullptr : &capture) ||
                g.draw.activeExtents() != std::array<unsigned, 4>{2112, 1320, 2112, 1320} ||
                (external && (!p.external() || !(g.draw.washIntensity() > 0.f))) ||
                capture.submitted != submitted)
                throw std::runtime_error("Image manquante ou résolution incorrecte");
        }
    }
    movie.close();
#ifdef IKAROS_BERGES_FILM
    if (!poses.flush())
        throw std::runtime_error("Écriture incomplète des poses de berge");
#endif
    std::cout << name << " • " << d.renderer << " • " << submitted << " images à 60 Hz\n";
}
} // namespace ik::gpu::seine_film
