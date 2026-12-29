#pragma once
#include "gpu/facades_inspection.hpp"
#include <algorithm>
#include <fstream>

namespace ik::gpu::facades_058 {
using facades_inspection::Camera;
using facades_inspection::Wall;

inline constexpr Wall sample[] = {
#include "vues_058.inc"
};
inline constexpr int framesPerView = 40, endOfMove = framesPerView - 8;
static_assert(std::size(sample) == 12);

// A direct invocation outside the relay must never label the installed
// 500-front archive as the baseline. The relay also checks both manifests.
inline void checkVariant(bool after) {
    std::ifstream in(resource("assets/paris/modenatures.ikd"), std::ios::binary);
    char magic[4]{};
    std::uint32_t count = 0;
    if (!in.read(magic, 4) || std::string_view(magic, 4) != "IKA1" ||
        !in.read(reinterpret_cast<char *>(&count), sizeof count) || count != (after ? 1050u : 50u))
        throw std::runtime_error("Comparatif 0.58 • archive de façades incompatible avec la variante demandée");
}

struct Track {
    Camera finalPose;
    V offset;

    Camera at(int frame) const {
        if (frame >= endOfMove)
            return finalPose;
        const double u = 1. - std::max(0, frame) / double(endOfMove);
        Camera camera = finalPose;
        camera.eye += offset * (u * u * (3. - 2. * u));
        return camera;
    }
};

// Probe only the street, leaving the last 1.35 m to the mouldings being
// compared. The camera and travel direction depend on the base street layout.
inline Track plan(const Wall &wall, bool detail) {
    const V origin(wall.x, wall.top, wall.z), end(wall.endX, wall.top, wall.endZ);
    if (wall.bays < 1 || wall.height <= 0. || wall.floors <= wall.first || glm::length(end - origin) < .1)
        throw std::runtime_error("Dimensions de façade invalides");
    const V axis = glm::normalize(end - origin), out = glm::cross(axis, up);
    const double level = detail ? std::min(3.25, wall.floors - .75) : .5 * (wall.first + wall.floors);
    const V target = glm::mix(origin, end, detail ? wall.focusBay / wall.bays : .5)
                     - (wall.floors - level) * wall.height * up;
    const double span = detail ? 1.93 * wall.height
                               : 1.06 * std::max((wall.floors - wall.first) * wall.height,
                                                 glm::length(end - origin) / 1.6);
    const auto &map = perthMap(true);
    // Let wider streets accommodate taller elevations without an extreme lens.
    for (double range = detail ? 4.1 : std::clamp(.65 * span, 10.5, 16.);
         range >= (detail ? 2.5 : 5.); range -= .25) {
        const V step = out - axis * (detail ? .39 : 0.);
        const V eye = target + step * range;
        const double fov = glm::degrees(2. * std::atan(.5 * span / glm::length(target - eye)));
        if (fov > 102. || map.intersects(eye, eye, V(.25)))
            continue;
        const auto obstructed = [&](V at) {
            const V stop = glm::mix(target, at, 1.35 / range);
            return map.intersects(at, stop, V(.08));
        };
        if (obstructed(eye))
            continue;
        const Camera finalPose{eye, target, fov};
        if (!detail)
            return {finalPose, V(0.)};
        for (double travel : {.58, -.58, .30, -.30}) {
            const V offset = axis * travel;
            if (map.intersects(eye, eye + offset, V(.25)))
                continue;
            bool clear = true;
            for (int i = 1; i <= 4 && clear; ++i)
                clear = !obstructed(eye + offset * (i / 4.));
            if (clear)
                return {finalPose, offset};
        }
    }
    throw std::runtime_error("Cadrage obstrué • " + std::string(wall.street) +
                             " à x=" + std::to_string(wall.x) + (detail ? " (détail)" : " (ensemble)"));
}

inline void checkPoses() {
    std::cout << "wall,view,x,y,z,tx,ty,tz,fov\n";
    for (unsigned i = 0; i < std::size(sample); ++i)
        for (bool detail : {false, true}) {
            const auto track = plan(sample[i], detail);
            std::cout << i + 1 << (detail ? ",detail," : ",ensemble,");
            facades_inspection::coordinates(std::cout, track.finalPose);
        }
}

template <class Game> void run(Game &g, const std::string &stamp, bool after) {
    auto &d = g.d;
    auto &p = g.pilot;
    auto &draw = g.draw;
    // Display::init(true, ...) already checked Vulkan hardware, the local
    // model pin, RADV and the Wayland swapchain. Verify again before reporting.
    if (!d.window || d.offscreen || !draw.medium || !draw.taa || draw.samples != SDL_GPU_SAMPLECOUNT_4 ||
        draw.budget.profile != Budget::Extreme110 || !p.traffic || p.demo || !p.f.paris ||
        d.renderer.find("AMD Radeon 780M Graphics") == std::string::npos)
        throw std::runtime_error("Comparatif réservé à Paris sur Radeon 780M en plein écran, Extrême 110 %");
    const std::string variant = after ? "apres" : "avant";
    const auto id = "paris058-" + variant + "-" + stamp, out = "runs/" + id;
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
    for (unsigned i = 0; i < std::size(sample); ++i) {
        const auto &wall = sample[i];
        for (bool detail : {false, true}) {
            const auto track = plan(wall, detail);
            const auto aim = [&](int frame) {
                const auto c = track.at(frame);
                const V dir = glm::normalize(c.target - c.eye);
                Pose pose{};
                pose.p = c.eye;
                pose.rpm = 10800.;
                pose.q = glm::angleAxis(std::atan2(-dir.x, -dir.z), up);
                p.observePose(pose, 12. + frame / 30.);
                p.eye = F(c.eye);
                p.dir = F(dir);
                p.vertical = F(up);
                p.fov = float(c.fov);
                return c;
            };
            const auto label = std::string(after ? "APRÈS" : "AVANT") + "   /   " +
                               wall.street + (detail ? "   /   Détail" : "");
            draw.tourTitle(label.c_str(), int(i + 1), int(std::size(sample)), false);
            events();
            aim(-12);
            g.prepareScene();
            for (int j = -12; j < 0; ++j) {
                aim(j);
                render();
            }
            requireGPU(SDL_WaitForGPUIdle(d.dev), "Préparation des façades");
            // Fence each frame. Keep the 30 Hz pacing and PNG readback
            // outside the measured interval, independent of simulation time.
            const auto shown = SDL_GetTicksNS();
            for (int j = 0; j < framesPerView; ++j) {
                events();
                const auto c = aim(j);
                const auto start = SDL_GetTicksNS();
                render(start);
                const auto stop = SDL_GetTicksNS();
                csv << i + 1 << (detail ? ",detail," : ",ensemble,") << j << ',' << stop - start << ',';
                facades_inspection::coordinates(csv, c);
                ++frames;
                const auto next = shown + (j + 1) * 1000000000ULL / 30;
                if (stop < next)
                    SDL_DelayPrecise(next - stop);
            }
            draw.tourTitle(nullptr, 0, 0, false);
            const auto path = "captures/" + id + (i < 9 ? "-0" : "-") + std::to_string(i + 1)
                              + (detail ? "-detail" : "");
            for (int j = 0; j < (detail ? 3 : 1); ++j) {
                events();
                aim(framesPerView + j);
                render(0, path + (j ? "-" + std::to_string(j) : "") + ".png");
                ++captures;
            }
        }
    }
    d.verify(true);
    std::ofstream report(out + ".txt");
    report << "IKAROS = paris058-1\nAPI = vulkan\nRenderer = " << d.renderer << "\nDriver = " << d.driver
           << "\nVideo driver = " << d.video << "\nPresent = immediate\nFullscreen = 1\nInternal = 2112x1320"
              "\nViewport = 1920x1200\nTAA = 1\nMSAA = 4\nTraffic = 1\nVariant = "
           << variant << "\nWalls = " << std::size(sample) << "\nFrames = " << frames
           << "\nCaptures = " << captures << '\n';
    if (!csv.flush() || !report.flush())
        throw std::runtime_error("Écriture du comparatif impossible");
    std::cout << "Rapport • " << out << ".txt" << std::endl;
}
} // namespace ik::gpu::facades_058
