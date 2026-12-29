#pragma once
#include "gpu/pilot.hpp"
#include "gpu/renderer.hpp"
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>

namespace ik::gpu::facades_inspection {
// In QUARTER order (tools/paris_modenatures.py). The framing uses the base
// wall, not the relief being compared. Bay coordinates start at the left jamb.
struct Wall {
    const char *street;
    double x, z, endX, endZ, top, height;
    int bays, floors, first;
    double focusBay;
};
inline constexpr Wall walls[] = {
    {"Montorgueil", 4147.9, -730.705, 4150.7, -744.205, 26.574, 3.84087, 5, 5, 2, 2.5},
    {"Montorgueil", 4173.1, -795.305, 4170.3, -783.505, 30.539, 3.32906, 4, 7, 2, 2.5},
    {"Montmartre", 4060.9, -816.205, 4058., -824.405, 27.6, 4.08411, 3, 5, 1, 1.5},
    {"Montmartre", 4058., -824.405, 4054.7, -833.905, 26.354, 3.22634, 3, 6, 1, 2.35},
    {"Rambuteau", 4154.1, -634.905, 4164.584, -631.146, 26.981, 2.9664, 3, 6, 1, 2.35},
    {"Rambuteau", 4164.584, -631.146, 4174.182, -627.706, 29.172, 3.4046, 3, 6, 1, 2.35},
    {"Rambuteau", 4174.182, -627.706, 4186.613, -623.249, 28.486, 3.2674, 4, 6, 1, 2.5},
    {"Rambuteau", 4451., -534.505, 4474.8, -526.105, 24.943, 2.67615, 8, 6, 1, 4.5},
};

struct Camera {
    V eye, target;
    double fov;
};
inline Camera compose(const Wall &wall, bool detail) {
    const V origin(wall.x, wall.top, wall.z), end(wall.endX, wall.top, wall.endZ);
    const V axis = glm::normalize(end - origin), out = glm::cross(axis, up);
    const double level = detail ? 3.25 : .5 * (wall.first + wall.floors);
    const V target = glm::mix(origin, end, detail ? wall.focusBay / wall.bays : .5)
                     - (wall.floors - level) * wall.height * up;
    const double span = detail ? 1.93 * wall.height
                               : 1.06 * std::max((wall.floors - wall.first) * wall.height,
                                                 glm::length(end - origin) / 1.6);
    // Keep a clear sight line in narrow streets. End the probe before the
    // balconies so that changes to shutters cannot steer the camera.
    const auto &map = perthMap(true);
    for (double range = detail ? 4.1 : 10.5; range >= (detail ? 2.5 : 5.); range -= .25) {
        const V step = out - axis * (detail ? .39 : 0.);
        const V eye = target + step * range;
        if (map.intersects(eye, eye, V(.25)) || map.intersects(eye, target + step * 1.35, V(.08)))
            continue;
        const double fov = glm::degrees(2. * std::atan(.5 * span / glm::length(target - eye)));
        if (fov <= 102.)
            return {eye, target, fov};
    }
    throw std::runtime_error("Cadrage obstrué rue " + std::string(wall.street) +
                             " à x=" + std::to_string(wall.x) + (detail ? " (détail)" : " (ensemble)"));
}

inline void coordinates(std::ostream &out, const Camera &c) {
    out << std::fixed << std::setprecision(7) << c.eye.x << ',' << c.eye.y << ',' << c.eye.z << ','
        << c.target.x << ',' << c.target.y << ',' << c.target.z << ',' << c.fov << '\n';
}
inline void checkPoses() {
    std::cout << "wall,view,x,y,z,tx,ty,tz,fov\n";
    for (unsigned i = 0; i < std::size(walls); ++i)
        for (bool detail : {false, true}) {
            const Camera c = compose(walls[i], detail);
            std::cout << i + 1 << (detail ? ",detail," : ",ensemble,");
            coordinates(std::cout, c);
        }
}

template <class Game> void run(Game &g, const std::string &stamp, bool after) {
    auto &d = g.d;
    auto &p = g.pilot;
    auto &draw = g.draw;
    // Display::init(true, ...) already verified the physical Vulkan device,
    // the local model pin, RADV and the Wayland swapchain.
    if (!d.window || d.offscreen || !draw.medium || !draw.taa || draw.samples != SDL_GPU_SAMPLECOUNT_4 ||
        draw.budget.profile != Budget::Extreme110 || !p.traffic || p.demo || !p.f.paris)
        throw std::runtime_error("Comparatif réservé à Paris en plein écran, Extrême 110 %");
    const std::string variant = after ? "apres" : "avant";
    const auto id = "facades-" + variant + "-" + stamp, out = "runs/" + id;
    std::ofstream csv(out + ".csv");
    csv << "wall,view,frame,ns,x,y,z,tx,ty,tz,fov\n";
    const auto events = [&] {
        SDL_Event event;
        while (SDL_PollEvent(&event))
            if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE))
                throw std::runtime_error("Comparatif interrompu");
        const auto flags = SDL_GetWindowFlags(d.window);
        if (!(flags & SDL_WINDOW_FULLSCREEN) || (flags & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED)))
            throw std::runtime_error("Comparatif interrompu, plein écran requis");
    };
    const auto render = [&](Uint64 start = 0, const std::string &shot = {}) {
        if (!g.frame(true, shot, false, start) || draw.renderPercent() != 110 ||
            draw.reflectionPercent() != 110 || draw.activeShadowSide() != 3072 ||
            draw.activeExtents() != std::array<unsigned, 4>{2112, 1320, 2112, 1320})
            throw std::runtime_error("Image manquante ou cible Extrême 110 % modifiée");
    };
    p.startFree(0, GPS);
    p.f.streetOffset = 0.;
    p.f.actorWeather = p.weather = 0;
    p.f.actorLight = p.lighting = 1;
    p.f.env.breeze = p.christmas = false;
    p.selectCamera(1);
    p.hud = false;
    SDL_HideCursor();
    unsigned frames = 0, captures = 0;
    for (unsigned i = 0; i < std::size(walls); ++i) {
        for (bool detail : {false, true}) {
            const auto &wall = walls[i];
            const auto c = compose(wall, detail);
            const auto target = glm::normalize(c.target - c.eye);
            Pose pose{};
            pose.p = c.eye;
            pose.rpm = 10800.;
            pose.q = glm::angleAxis(std::atan2(-target.x, -target.z), up);
            // Lock optical axis, lens and world time across installations.
            const auto aim = [&](int sample) {
                p.observePose(pose, 12. + sample / 30.);
                p.eye = F(c.eye);
                p.dir = F(target);
                p.vertical = F(up);
                p.fov = float(c.fov);
            };
            const auto label = std::string(after ? "APRÈS" : "AVANT") + "   /   Rue " +
                               wall.street + (detail ? "   /   Détail" : "");
            draw.tourTitle(label.c_str(), int(i + 1), int(std::size(walls)), false);
            events();
            aim(-12);
            g.prepareScene();
            for (int j = -12; j < 0; ++j) {
                aim(j);
                render();
            }
            requireGPU(SDL_WaitForGPUIdle(d.dev), "Préparation des façades");
            // Fence each frame. Keep the two-second viewing interval independent
            // of the frame timings, and keep readback outside the timed section.
            const auto shown = SDL_GetTicksNS();
            for (int j = 0; j < 60; ++j) {
                events();
                aim(j);
                const auto start = SDL_GetTicksNS();
                render(start);
                const auto stop = SDL_GetTicksNS();
                csv << i + 1 << (detail ? ",detail," : ",ensemble,") << j << ',' << stop - start << ',';
                coordinates(csv, c);
                ++frames;
                const auto next = shown + (j + 1) * 1000000000ULL / 30;
                if (stop < next)
                    SDL_DelayPrecise(next - stop);
            }
            draw.tourTitle(nullptr, 0, 0, false);
            const auto path = "captures/" + id + "-0" + std::to_string(i + 1) + (detail ? "-detail" : "");
            for (int j = 0; j < (detail ? 3 : 1); ++j) {
                events();
                aim(60 + j);
                render(0, path + (j ? "-" + std::to_string(j) : "") + ".png");
                ++captures;
            }
        }
    }
    d.verify(true);
    std::ofstream report(out + ".txt");
    report << "IKAROS = facades-1\nAPI = vulkan\nRenderer = " << d.renderer << "\nDriver = " << d.driver
           << "\nVideo driver = " << d.video << "\nPresent = immediate\nFullscreen = 1\nInternal = 2112x1320"
              "\nViewport = 1920x1200\nTAA = 1\nMSAA = 4\nTraffic = 1\nVariant = "
           << variant << "\nWalls = " << std::size(walls) << "\nFrames = " << frames
           << "\nCaptures = " << captures << '\n';
    if (!csv.flush() || !report.flush())
        throw std::runtime_error("Écriture du comparatif impossible");
    std::cout << "Rapport • " << out << ".txt" << std::endl;
}
} // namespace ik::gpu::facades_inspection
