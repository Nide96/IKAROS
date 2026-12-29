#pragma once
#include "gpu/endurance_flight.hpp"
#include "gpu/quais_inspection.hpp"
#include "gpu/flight_recording.hpp"
#include "gpu/flight_stability.hpp"
#include "gpu/frame_trace.hpp"
#include "gpu/profile_benchmark.hpp"
#include <iostream>

namespace ik::gpu::long_flight {
struct Row {
    FrameTrace span;
    int tick, scale, mirror;
    std::array<unsigned, 4> extent;
    unsigned shadow, uploaded, walkers, cars, trains;
    V pos;
    double upY, speed;
    Uint64 duration;
};

inline void saveRows(const std::string &out, const endurance::Route &route, const std::vector<Row> &rows) {
    std::ofstream csv(out + ".csv"), details(out + "-trace.csv");
    FrameTrace::header(details);
    csv << "frame,tick,ns,x,y,z,up,speed,scale,mirror,width,height,mirror_w,mirror_h,shadow,uploaded,walkers,"
           "cars,trains\n"
        << std::fixed << std::setprecision(7);
    size_t i = 0;
    for (const auto &row : rows) {
        row.span.write(details, route.name, i);
        csv << i++ << ',' << row.tick << ',' << row.duration << ',' << row.pos.x << ',' << row.pos.y << ','
            << row.pos.z << ',' << row.upY << ',' << row.speed << ',' << row.scale << ',' << row.mirror;
        for (auto extent : row.extent)
            csv << ',' << extent;
        csv << ',' << row.shadow << ',' << row.uploaded << ',' << row.walkers << ',' << row.cars << ','
            << row.trains << '\n';
    }
    details.close();
    csv.close();
    if (!csv || !details)
        throw std::runtime_error("Trace du vol incomplète");
}

// All transfers, PNGs, motion analysis and trial demonstrations are excluded
// from the timed pass. Resimulate the flight, including the 480 Hz contacts.
template <class Game>
void inspect(Game &g, const endurance::Route &r, const std::string &out, const std::string &pictures,
             const auto &focus, const auto &ready) {
    using namespace endurance;
    auto &p = g.pilot;
    auto photo = [&](const std::string &name, int warm, bool hud) {
        ready(warm);
        if (!g.frame(true, pictures + name + ".png", hud))
            throw std::runtime_error("Capture de contrôle interrompue");
    };
    Runner replay(p, r);
    constexpr int start[]{14, 5, 9, 7, 6};
    replay.advance(p, 480 * start[r.site]);
    photo("fpv", 36, true);
    std::ofstream stabilityLog(out + "-mouvement.csv");
    stabilityLog << "tick,points,jumps16,residual,detail,travel\n" << std::setprecision(12);
    std::array<stability::Frame, 3> frames;
    for (int i = 0; i < 32; ++i) {
        focus();
        replay.advance(p, replay.tick + 8);
        auto &c = frames[i % 3];
        if (!g.frame(true, {}, false, 0, nullptr, nullptr, &c) || c.width != 2112 || c.height != 1320)
            throw std::runtime_error("Historique du vol indisponible à 110 %");
        if (i < 2)
            continue;
        const auto m =
            stability::compare(frames[(i + 1) % 3], frames[(i + 2) % 3], c, 4, 4, c.width - 4, c.height - 4);
        stabilityLog << replay.tick - 8 << ',' << m.samples << ',' << m.tails << ',' << m.residual << ','
                     << m.detail << ',' << m.travel << '\n';
    }
    stabilityLog.close();
    if (!stabilityLog)
        throw std::runtime_error("Relevé de mouvement incomplet");
    replay.advance(p, int(480 * (r.roll + .46)));
    photo("tonneau", 20, false);
    replay.advance(p, int(480 * (r.flip + .46)));
    photo("flip", 20, false);
    if (r.site == Iena || r.site == Quay || r.site == Chalet) {
        const auto section = r.site == Iena   ? profiles::Section::Seine
                             : r.site == Quay ? profiles::Section::Quay
                                              : profiles::Section::Chalet;
        p.startFree(0, GPS);
        p.weather = p.f.actorWeather = 0;
        p.lighting = p.f.actorLight = 1;
        p.f.streetOffset = 0.;
        p.hud = false;
        p.selectCamera(1);
        std::ofstream water(out + "-eau.csv");
        water << "profile,frame,pixels,delta,second,jumps16\n";
        profiles::measureWater(g, section, 60, "extreme110", water, ready, focus);
        water.close();
        if (!water)
            throw std::runtime_error("Relevé des reflets incomplet");
    }
    for (int id : trialsFor(r.site)) {
        race(p, id, [&](int state) {
            photo(std::string(cityTrials[id].key) + "-" + std::to_string(state), state ? 12 : 54, true);
        });
    }
}
// Explicit visual workload only. Do not select this mode on a failed
// fullscreen request. No wall times, throughput or presentation statistics.
template <class Game> void review(Game &g, const endurance::Route &r, const std::string &stamp) {
    auto &p = g.pilot;
    auto &d = g.d;
    auto &draw = g.draw;
    if (!d.offscreen || d.window || d.color != SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM || !draw.medium ||
        !draw.taa || draw.samples != SDL_GPU_SAMPLECOUNT_4 || !p.traffic || p.demo ||
        draw.budget.profile != Budget::Extreme110)
        throw std::runtime_error("Paramètres du contrôle hors écran incorrects");
    const auto id = std::string("inspection-") + r.name + "-" + stamp;
    const auto out = "runs/" + id, pictures = "captures/" + id + "-";
    std::filesystem::create_directories("runs");
    std::filesystem::create_directories("captures");
    auto ready = [&](int n) {
        while (n-- > 0)
            if (!g.frame(true))
                throw std::runtime_error("Préparation du contrôle interrompue");
    };
    auto checkTarget = [&] {
        if (draw.activeExtents() != std::array<unsigned, 4>{2112, 1320, 2112, 1320} ||
            draw.renderPercent() != 110 || draw.reflectionPercent() != 110 || draw.activeShadowSide() != 3072)
            throw std::runtime_error("Résolution du contrôle modifiée");
    };
    constexpr int hz = FlightMovie::inspectionHz;
    static_assert(480 % hz == 0);
    constexpr int stride = 480 / hz;
    Runner run(p, r);
    ready(48);
    checkTarget();
    {
        FlightMovie movie(id);
        FlightCapture capture(d.dev, d.color, movie);
        movie.start(true);
        std::ofstream poses(out + ".csv");
        poses << "frame,tick,x,y,z,up,speed,walkers,cars,trains\n" << std::fixed << std::setprecision(7);
        for (int i = 0; i < endurance::ticks / stride; ++i) {
            run.advance(p, i * stride);
            if (!g.frame(true, {}, false, 0, nullptr, &capture))
                throw std::runtime_error("Contrôle visuel interrompu");
            checkTarget();
            const auto stats = draw.activity();
            const auto &a = p.f.a;
            poses << i << ',' << run.tick << ',' << a.p.x << ',' << a.p.y << ',' << a.p.z << ','
                  << (a.q * up).y << ',' << glm::length(a.v) << ',' << stats.walkers << ',' << stats.cars
                  << ',' << stats.trains << '\n';
        }
        run.advance(p, endurance::ticks);
        poses.close();
        if (!poses || run.inverted[0] < 30 || run.inverted[1] < 30 || p.viewId() != 1)
            throw std::runtime_error("Trajectoire Acro incomplète");
        movie.close();
    }
    inspect(g, r, out, pictures, [] {}, ready);
    if (r.site == endurance::Iena) {
        bankPhotos(g, pictures, ready);
        p.startTrial(trialAt(0, 60), 0, false);
        ready(45);
        FlightMovie tunnelFilm("inspection-tuileries-" + stamp);
        FlightCapture readback(d.dev, d.color, tunnelFilm);
        tunnelFilm.start(true);
        static_assert(stride == 16);
        auto filmFrame = [&] {
            if (!g.frame(true, {}, true, 0, nullptr, &readback))
                throw std::runtime_error("Inspection du tunnel interrompue");
            checkTarget();
        };
        for (int i = 0; i < 120 * hz && !p.trialFinished(); ++i) {
            filmFrame();
            for (int j = 0; j < 2 && !p.trialFinished(); ++j)
                p.advanceTrial(referenceCircuit(p.f, .94), 8);
        }
        if (!p.f.done || !p.f.rush.complete() || p.f.crashed || p.f.drillMiss || !p.race.assisted ||
            p.race.saved || p.race.record || p.race.userFlight() || p.race.medal != Medal::None)
            throw std::runtime_error("Traversée des Tuileries incomplète");
        for (int i = 0; i < 45; ++i)
            filmFrame();
        tunnelFilm.close();
    }
    d.verify(true);
    std::ofstream txt(out + ".txt");
    txt << "IKAROS = inspection-1\nAPI = vulkan\nRenderer = " << d.renderer << "\nDriver = " << d.driver
        << "\nVideo driver = " << d.video
        << "\nPresent = offscreen\nViewport = 1920x1200"
           "\nInternal = 2112x1320\nMirror = 2112x1320\nShadow = 3072\nFullscreen = 0"
           "\nTAA = 1\nMSAA = 4\nTraffic = 1\nMode = ACRO\nPhysics Hz = 480\nWind = 1\nRoute = "
        << r.name << "\nVideo Hz = " << hz << "\nFrames = " << endurance::ticks / stride
        << "\nTicks = " << run.tick << "\nLight = " << r.light << "\nWeather = " << r.weather
        << "\nDistance m = " << std::setprecision(10) << run.metres
        << "\nLocal light zones = " << draw.localZones() << "\nLocal light bytes = " << draw.localBytes()
        << '\n';
    txt.close();
    if (!txt)
        throw std::runtime_error("Rapport du contrôle incomplet");
    std::cout << "Rapport • " << out << ".txt\n";
}

template <class Game> void benchmark(Game &g, const endurance::Route &r, const std::string &stamp) {
    auto &p = g.pilot;
    auto &d = g.d;
    auto &draw = g.draw;
    if (!draw.medium || !draw.taa || draw.samples != SDL_GPU_SAMPLECOUNT_4 || !p.traffic || p.demo ||
        draw.budget.profile != Budget::Extreme110 || d.offscreen)
        throw std::runtime_error("Paramètres du vol prolongé incorrects");
    const auto id = std::string("endurance-") + r.name + "-" + stamp;
    const auto out = "runs/" + id, pictures = "captures/" + id + "-";
    std::filesystem::create_directories("runs");
    std::filesystem::create_directories("captures");
    auto active = [&] {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE))
                throw std::runtime_error("Vol annulé");
        auto flags = SDL_GetWindowFlags(d.window);
        return (flags & SDL_WINDOW_FULLSCREEN) &&
               !(flags & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN | SDL_WINDOW_OCCLUDED)) &&
               SDL_GetKeyboardFocus() == d.window;
    };
    auto focus = [&] {
        if (!active())
            throw std::runtime_error("Vol interrompu • fenêtre inactive");
    };
    auto ready = [&](int n) {
        for (int i = 0; i < n; ++i) {
            focus();
            if (!g.frame(true, {}, true))
                throw std::runtime_error("Préparation du vol interrompue");
        }
        requireGPU(SDL_WaitForGPUIdle(d.dev), "Préparation du vol");
    };
    Runner run(p, r);
    // Expensive map creation may leave a pending resize in the event queue.
    d.settleScreen();
    if (!active()) {
        SDL_RaiseWindow(d.window);
        const auto limit = SDL_GetTicks() + 40000;
        while (!active()) {
            if (SDL_GetTicks() >= limit)
                throw std::runtime_error("Premier plan indisponible");
            if (!(SDL_GetWindowFlags(d.window) & SDL_WINDOW_MINIMIZED))
                d.settleScreen();
            SDL_Delay(20);
        }
    }
    std::vector<Row> rows;
    rows.reserve(14400);
    ready(78);
    d.verify(true);
    std::cout << "FPV • " << r.name << " • 120 s • 480 Hz • Extrême 110 %" << std::endl;
    const auto before = profiles::Counters::snapshot();
    const Uint64 begin = SDL_GetTicksNS();
    Uint64 previous = begin;
    while (run.tick < endurance::ticks) {
        Row row{};
        row.span.begin();
        focus();
        row.span.mark(FrameTrace::Events);
        // No artificial delay, frame count target or omitted ticks. The final
        // frame presents t=120 s, even if its predecessor crossed the deadline.
        const auto elapsed = std::min<Uint64>(previous - begin, Uint64(endurance::duration) * 1'000'000'000);
        run.advance(p, int(elapsed * 480 / 1'000'000'000));
        row.span.mark(FrameTrace::Route);
        if (!g.frame(true, {}, true, previous, nullptr, nullptr, nullptr, &row.span))
            throw std::runtime_error("Présentation interrompue");
        row.span.end(draw.mirrorRows, draw.tiles.nearUpdated);
        auto activity = draw.activity();
        row.tick = run.tick;
        row.scale = draw.renderPercent();
        row.mirror = draw.reflectionPercent();
        row.extent = draw.activeExtents();
        row.shadow = draw.activeShadowSide();
        row.uploaded = draw.tiles.uploaded;
        row.walkers = activity.walkers;
        row.cars = activity.cars;
        row.trains = activity.trains;
        row.pos = p.f.a.p;
        row.upY = (p.f.a.q * up).y;
        row.speed = glm::length(p.f.a.v);
        const auto now = SDL_GetTicksNS();
        row.duration = now - previous;
        previous = now;
        rows.push_back(row);
    }
    const auto busy = profiles::Counters::snapshot().elapsed(before);
    focus();
    d.verify(true);
    if (g.limiterNs || run.inverted[0] < 30 || run.inverted[1] < 30 || !p.hud || p.viewId() != 1)
        throw std::runtime_error("Vol Acro non conforme");
    std::cout << "Vol terminé • " << r.name << " • " << rows.size() << " images • "
              << (1.e9 * rows.size() / (previous - begin)) << " i/s" << std::endl;
    saveRows(out, r, rows);
    inspect(g, r, out, pictures, focus, ready);
    focus();
    d.verify(true);
    std::ofstream txt(out + ".txt");
    txt << "IKAROS = endurance-1\nAPI = vulkan\nRenderer = " << d.renderer << "\nDriver = " << d.driver
        << "\nVideo driver = " << d.video << "\nPresent = immediate\nLimiter ns = " << g.limiterNs
        << "\nViewport = 1920x1200\nFullscreen = 1\nTAA = 1\nMSAA = 4\nTraffic = 1\nHUD = 1"
           "\nMode = ACRO\nPhysics Hz = 480\nWind = 1\nRoute = "
        << r.name << "\nFrames = " << rows.size() << "\nTicks = " << run.tick << "\nLight = " << r.light
        << "\nWeather = " << r.weather << "\nDuration ns = " << previous - begin
        << "\nDistance m = " << std::setprecision(10) << run.metres << "\nRoll ticks = " << run.inverted[0]
        << "\nFlip ticks = " << run.inverted[1] << "\nLocal light zones = " << draw.localZones()
        << "\nLocal light bytes = " << draw.localBytes() << '\n';
    if (busy && *busy <= previous - begin)
        txt << "GFX ns = " << *busy << '\n';
    txt.close();
    if (!txt)
        throw std::runtime_error("Rapport du vol incomplet");
    std::cout << "Rapport • " << out << ".txt\n";
}
} // namespace ik::gpu::long_flight
