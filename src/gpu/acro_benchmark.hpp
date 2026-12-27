#pragma once
#include "acro_course.hpp"
#include <iomanip>

namespace ik::gpu {
// Same drawing and budget as the Vulkan benchmark. Simulate
// exactly eight steps per image to compare like-for-like flight samples,
// including on Standard where the rendering is uncapped.
template <class Game> void benchmarkAcro(Game &game, const std::string &stamp, const char *version) {
    using namespace acro_course;
    auto &pilot = game.pilot;
    auto &draw = game.draw;
    auto &display = game.d;
    const auto map = pilot.alpine() ? Map::Lake : pilot.f.paris ? Map::Paris : Map::Perth;
    if (!draw.taa || draw.samples != SDL_GPU_SAMPLECOUNT_4 || !pilot.traffic || pilot.demo)
        throw std::runtime_error("Configuration Acro incorrecte");
    const auto id = std::string(display.offscreen ? "acrotexture-" : "acro-") + label(map) + "-" + stamp;
    pilot.weather = 0;
    pilot.lighting = 1;
    pilot.selectCamera(1);
    struct Row {
        int pass, phase;
        Move move;
        Snapshot flight;
        double interval, simulation;
        int detail, scale, reflection;
        double record, wait, acquire, lookY;
        unsigned uploads, blocks;
        float sweep;
    };
    std::vector<Row> rows;
    rows.reserve(4800);
    auto active = [&] {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE))
                throw std::runtime_error("Essai Acro annulé");
        return display.offscreen || (SDL_GetKeyboardFocus() == display.window &&
                                     !(SDL_GetWindowFlags(display.window) & SDL_WINDOW_MINIMIZED));
    };
    auto prepare = [&](int phase, Move move) {
        const auto deadline = SDL_GetTicks() + 30000;
        while (!active()) {
            if (SDL_GetTicks() >= deadline)
                throw std::runtime_error("Fenêtre Acro inactive pendant 30 s, essai non mesuré");
            SDL_Delay(80);
        }
        pilot.f = begin(map, move, phase);
        pilot.lookDown(false);
        draw.budget.resetHistory();
        // Break temporal history at a cut, then seed the next segment.
        for (int i = 0; i < 5; ++i) {
            draw.taa = i != 0;
            if (!game.frame(true))
                throw std::runtime_error("Surface de chauffe indisponible");
        }
        requireGPU(SDL_WaitForGPUIdle(display.dev), "Chauffe Acro");
    };
    // Visit each camera direction before timing, including the inverted view.
    for (auto move : moves) {
        prepare(5, move);
        State run;
        for (int n = 0; n < frames(move); ++n) {
            run.advance(pilot.f, move);
            if (n % 12 == 0) {
                pilot.lookDown(false);
                if (!game.frame(true))
                    throw std::runtime_error("Surface Acro indisponible");
            }
        }
    }
    int pass = 0, restarts = 0;
    auto timed = [&](int phase, Move move) {
        const size_t first = rows.size();
        for (;;) {
            prepare(phase, move);
            State run;
            auto prev = SDL_GetTicksNS();
            for (int n = 0; n < frames(move) && active(); ++n) {
                auto start = SDL_GetTicksNS();
                run.advance(pilot.f, move);
                auto done = SDL_GetTicksNS();
                pilot.lookDown(false);
                const int tier = draw.medium ? draw.budget.level : 2;
                if (!game.frame(true, {}, false, prev))
                    break;
                auto end = SDL_GetTicksNS();
                rows.push_back({pass, phase, move, Snapshot(pilot.f, run), double(end - prev) * 1e-6,
                                double(done - start) * 1e-6, tier, draw.renderPercent(),
                                draw.reflectionPercent(), game.lastCosts.record, game.lastCosts.wait,
                                game.lastCosts.acquire, pilot.dir.y, draw.tiles.uploaded,
                                draw.tiles.directBlocks, draw.budget.sweep});
                prev = end;
            }
            requireGPU(SDL_WaitForGPUIdle(display.dev), "Fin de la figure Acro");
            const auto finish = SDL_GetTicksNS();
            if (rows.size() - first == size_t(frames(move)) && active()) {
                rows.back().interval += double(finish - prev) * 1e-6;
                break;
            }
            // A backgrounded flight cannot contribute partially to a score.
            rows.erase(rows.begin() + first, rows.end());
            if (++restarts > 8)
                throw std::runtime_error("Trop d’interruptions de l’essai Acro");
        }
    };
    for (int phase : phases) {
        ++pass;
        for (auto move : moves)
            timed(phase, move);
    }
    // Same phase 4 state and camera in both arms. These extra flips are
    // separate from the paired physics runs and from the headline FPS.
    const bool diagnostic = map == Map::Paris && draw.medium;
    if (diagnostic) {
        for (bool adaptive : {false, true, true, false}) {
            ++pass;
            draw.adaptivePitch = adaptive;
            timed(4, Move::Flip);
        }
        draw.adaptivePitch = true;
    }
    // Evidence only. No PNG transfer or disk access in the timed segments.
    prepare(5, Move::Slalom);
    State shot;
    for (int i = 0; i < 19; ++i) {
        shot.advance(pilot.f, Move::Slalom);
        pilot.lookDown(false);
        if (!game.frame(true, i == 18 ? "captures/" + id + ".png" : std::string{}))
            throw std::runtime_error("Capture Acro indisponible");
    }
    display.verify(true);
    const auto path = "runs/" + id;
    std::ofstream csv(path + ".csv"), report(path + ".txt");
    csv << "pass,phase,move," << Snapshot::fields
        << ",ms,physics_ms,quality,scale_pct,reflection_pct,"
           "record_ms,wait_ms,acquire_ms,dir_y,uploads,blocks,sweep\n"
        << std::fixed << std::setprecision(7);
    for (const auto &row : rows) {
        csv << row.pass << ',' << row.phase << ',' << name(row.move) << ',';
        row.flight.write(csv);
        csv << ',' << row.interval << ',' << row.simulation << ',' << row.detail << ',' << row.scale << ','
            << row.reflection << ',' << row.record << ',' << row.wait << ',' << row.acquire << ','
            << row.lookY << ',' << row.uploads << ',' << row.blocks << ',' << row.sweep << '\n';
    }
    report << "IKAROS = " << version << "\nAPI = vulkan\nRenderer = " << display.renderer
           << "\nDriver = " << display.driver << "\nVideo driver = " << display.video
           << "\nMap = " << label(map) << "\nProfile = " << (draw.medium ? "medium" : "standard")
           << "\nFrame cap = " << (draw.medium ? 60 : 0)
           << (display.offscreen ? "\nWindow = none\nPresent = offscreen"
                                 : "\nWindow = 1920 x 1200\nPresent = immediate")
           << "\nTarget = 1920 x 1200\nMSAA = 4\nTemporal AA = on"
           << "\nProtocol = acro-v3\nPhases = 4554\nCamera = fpv\nTicks per frame = " << ticks
           << "\nFlip control = " << (diagnostic ? "off/on/on/off" : "none") << "\nFrames = " << rows.size()
           << "\nRestarts = " << restarts << "\n";
    if (!csv.flush() || !report.flush())
        throw std::runtime_error("Écriture Acro impossible");
    std::cout << "Rapport • " << path << ".txt" << std::endl;
}
} // namespace ik::gpu
