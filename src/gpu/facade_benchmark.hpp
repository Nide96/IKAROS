#pragma once
#include "gpu/facades_058.hpp"
#include "gpu/flight_memory.hpp"

namespace ik::gpu::facade_benchmark {
using facades_058::framesPerView;
using facades_058::plan;
using facades_inspection::Camera;
using facades_inspection::coordinates;
using facades_inspection::Wall;

inline constexpr int passFrames = 120, leadFrames = 12;

// Only the witnesses, report prefix and accepted page counts vary between
// comparisons. Keep a single implementation of timing, pacing and capture.
struct Series {
    const Wall (&walls)[12];
    const char *prefix;
    std::uint32_t before, after;
};

// Refuse a mislabelled single run even if invoked outside the relay.
// The relay additionally verifies the resource and executable manifests.
inline void checkVariant(const Series &series, bool after) {
    std::ifstream in(resource("assets/paris/modenatures.ikd"), std::ios::binary);
    char magic[4]{};
    std::uint32_t count = 0;
    if (!in.read(magic, 4) || std::string_view(magic, 4) != "IKA1" ||
        !in.read(reinterpret_cast<char *>(&count), sizeof count) || count != (after ? series.after : series.before))
        throw std::runtime_error(
            "Comparatif de façades • archive de façades incompatible avec la variante demandée");
}

// A sideways flight begins exactly at the detail shot. Accelerate over
// leadFrames, then keep velocity constant through all 120 timed frames.
// A fixed simulation clock guarantees identical traffic and poses in A/B.
// It imposes no pacing on the renderer.
struct Pass {
    Camera start;
    V step;
    static constexpr double hz = 48.;

    Camera at(int frame) const {
        const double t = frame + leadFrames;
        const double distance = frame < 0 ? t * t / (2. * leadFrames) : frame + .5 * leadFrames;
        return {start.eye + step * distance, start.target + step * distance, start.fov};
    }
    V velocity(int frame) const { return step * (hz * std::clamp(1. + double(frame) / leadFrames, 0., 1.)); }
};

inline Pass flyBy(const Wall &wall, const Camera &start) {
    const auto &map = perthMap(true);
    const V axis = glm::normalize(V(wall.endX - wall.x, 0., wall.endZ - wall.z));
    const double range = glm::dot(start.eye - start.target, glm::cross(axis, up));
    for (double travel : {8., 6., 4., 3., 2.})
        for (double sign : {1., -1.}) {
            Pass pass{start, axis * (sign * travel / (passFrames - 1))};
            if (map.intersects(start.eye, pass.at(passFrames - 1).eye, V(.25)))
                continue;
            bool clear = true;
            // Keep the entire swept drone volume clear and check the view
            // every 25 cm. Allow for balconies at the wall as in plan().
            for (int j = 0; j <= 4 * travel && clear; ++j) {
                const auto c = pass.at(int(std::lround((passFrames - 1) * j / (4. * travel))));
                const V stop = glm::mix(c.target, c.eye, 1.35 / range);
                clear = !map.intersects(c.eye, stop, V(.08));
            }
            if (clear)
                return pass;
        }
    throw std::runtime_error("Travelling obstrué • " + std::string(wall.street));
}

inline void checkPoses(const Series &series) {
    const auto &sample = series.walls;
    std::cout << "wall,view,x,y,z,tx,ty,tz,fov\n";
    for (unsigned i = 0; i < std::size(sample); ++i)
        for (bool detail : {false, true}) {
            const auto track = plan(sample[i], detail);
            if (detail)
                flyBy(sample[i], track.finalPose);
            std::cout << i + 1 << (detail ? ",detail," : ",ensemble,");
            coordinates(std::cout, track.finalPose);
        }
}

template <class Game> void run(const Series &series, Game &g, const std::string &stamp, bool after,
                               FlightMemory *memory = nullptr) {
    const auto &sample = series.walls;
    auto &d = g.d;
    auto &p = g.pilot;
    auto &draw = g.draw;
    // Display::init(true, ...) checked the active hardware and swapchain.
    if (!d.window || d.offscreen || !draw.medium || !draw.taa || draw.samples != SDL_GPU_SAMPLECOUNT_4 ||
        draw.budget.profile != Budget::Extreme110 || !p.traffic || p.demo || !p.f.paris ||
        d.renderer.find("AMD Radeon 780M Graphics") == std::string::npos)
        throw std::runtime_error("Comparatif réservé à Paris sur Radeon 780M en plein écran, Extrême 110 %");
    const std::string variant = after ? "apres" : "avant";
    const auto id = std::string(series.prefix) + "-" + variant + "-" + stamp, out = "runs/" + id;
    std::ofstream csv(out + ".csv"), flight(out + "-vol.csv");
    for (auto *file : {&csv, &flight})
        if (!(*file << "wall,view,frame,ns,x,y,z,tx,ty,tz,fov\n"))
            throw std::runtime_error("Création des relevés de vol impossible");
    const auto events = [&] {
        SDL_Event event;
        while (SDL_PollEvent(&event))
            if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE))
                throw std::runtime_error("Comparatif interrompu");
        const auto flags = SDL_GetWindowFlags(d.window);
        if (!(flags & SDL_WINDOW_FULLSCREEN) ||
            (flags & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED)))
            throw std::runtime_error("Comparatif interrompu, plein écran visible requis");
    };
    const auto render = [&](Uint64 start = 0, const std::string &shot = {}) {
        if (!g.frame(true, shot, false, start) || draw.renderPercent() != 110 ||
            draw.reflectionPercent() != 110 || draw.activeShadowSide() != 3072 ||
            draw.budget.profile != Budget::Extreme110 || draw.budget.level != 2 || g.limiterNs || g.maxFps ||
            draw.activeExtents() != std::array<unsigned, 4>{2112, 1320, 2112, 1320})
            throw std::runtime_error("Image manquante, limiteur actif ou profil Extrême 110 % modifié");
    };
    const auto aim = [&](const Camera &c, double time, V velocity = V(0.)) {
        const V dir = glm::normalize(c.target - c.eye);
        Pose pose{};
        pose.p = c.eye;
        pose.v = velocity;
        pose.rpm = 10800.;
        pose.q = glm::angleAxis(std::atan2(-dir.x, -dir.z), up);
        p.observePose(pose, time);
        p.eye = F(c.eye);
        p.dir = F(dir);
        p.vertical = F(up);
        p.fov = float(c.fov);
    };
    p.startFree(0, GPS);
    p.f.streetOffset = 0.;
    p.f.actorWeather = p.weather = 0;
    p.f.actorLight = p.lighting = 1;
    p.f.env.breeze = p.christmas = false;
    p.selectCamera(1);
    p.hud = false;
    SDL_HideCursor();
    unsigned frames = 0, captures = 0, flightFrames = 0;
    for (unsigned i = 0; i < std::size(sample); ++i) {
        const auto &wall = sample[i];
        const auto title = std::string(after ? "APRÈS" : "AVANT") + "   /   " + wall.street;
        const auto mark = [&](FlightMemory::Phase phase) {
            if (memory)
                memory->mark(i + 1, phase);
        };
        for (bool detail : {false, true}) {
            mark(detail ? FlightMemory::detail : FlightMemory::overview);
            const auto track = plan(wall, detail);
            const auto label = title + (detail ? "   /   Détail" : "");
            draw.tourTitle(label.c_str(), int(i + 1), int(std::size(sample)), false);
            events();
            aim(track.at(-12), 12. - 12. / 30.);
            g.prepareScene();
            for (int j = -12; j < 0; ++j) {
                aim(track.at(j), 12. + j / 30.);
                render();
            }
            requireGPU(SDL_WaitForGPUIdle(d.dev), "Préparation des façades");
            // Retain the 0.58 paced protocol, separate from the flight CSV.
            const auto shown = SDL_GetTicksNS();
            for (int j = 0; j < framesPerView; ++j) {
                events();
                const auto c = track.at(j);
                aim(c, 12. + j / 30.);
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
            mark(FlightMemory::capture);
            const auto path =
                "captures/" + id + (i < 9 ? "-0" : "-") + std::to_string(i + 1) + (detail ? "-detail" : "");
            for (int j = 0; j < (detail ? 3 : 1); ++j) {
                events();
                aim(track.finalPose, 12. + (framesPerView + j) / 30.);
                render(0, path + (j ? "-" + std::to_string(j) : "") + ".png");
                ++captures;
            }
            if (!detail)
                continue;

            // Uncapped, fenced, one interval per frame including event
            // handling, simulation pose, camera, swapchain, draw and wait.
            // Buffer the results so disk I/O never competes with the run.
            mark(FlightMemory::preparing);
            const auto pass = flyBy(wall, track.finalPose);
            const auto name = title + "   /   Vol sans limiteur";
            draw.tourTitle(name.c_str(), int(i + 1), int(std::size(sample)), false);
            std::array<Uint64, passFrames> intervals{};
            Uint64 previous = SDL_GetTicksNS();
            for (int j = -leadFrames; j < passFrames; ++j) {
                if (j == 0)
                    mark(FlightMemory::flight);
                events();
                aim(pass.at(j), 12. + (framesPerView + 2) / 30. + (j + leadFrames + 1) / Pass::hz,
                    pass.velocity(j));
                render(previous);
                const auto now = SDL_GetTicksNS();
                if (j >= 0)
                    intervals[j] = now - previous;
                previous = now;
            }
            draw.tourTitle(nullptr, 0, 0, false);
            mark(FlightMemory::preparing);
            for (int j = 0; j < passFrames; ++j) {
                flight << i + 1 << ",vol," << j << ',' << intervals[j] << ',';
                coordinates(flight, pass.at(j));
                ++flightFrames;
            }
        }
    }
    events();
    d.verify(true);
    if (memory)
        memory->finish(out + "-memoire.csv");
    std::ofstream report(out + ".txt");
    report << "IKAROS = " << series.prefix << "-1\nAPI = vulkan\nRenderer = " << d.renderer << "\nDriver = " << d.driver
           << "\nVideo driver = " << d.video
           << "\nPresent = immediate\nFullscreen = 1\nInternal = 2112x1320"
              "\nViewport = 1920x1200\nTAA = 1\nMSAA = 4\nTraffic = 1\nVariant = "
           << variant << "\nWalls = " << std::size(sample) << "\nFrames = " << frames
           << "\nCaptures = " << captures << "\nFlightFrames = " << flightFrames << "\nFlightHz = 0\n";
    if (!csv.flush() || !flight.flush() || !report.flush())
        throw std::runtime_error("Écriture du comparatif impossible");
    std::cout << "Rapport • " << out << ".txt" << std::endl;
}
} // namespace ik::gpu::facade_benchmark
