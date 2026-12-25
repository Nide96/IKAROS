#pragma once
#include "gpu/budget.hpp"
#include "gpu/profile_route.hpp"
#include "gpu/profile_counters.hpp"
#include "rivoli.hpp"
#include <iomanip>

// Matched visible camera passes. 180 poses sampled at 1/60 s of simulation
// time each, irrespective of how quickly they are actually presented.
// Input/physics are deliberately excluded. All images and luminance probes
// are taken after the last timed interval, never inside a measurement.
namespace ik::gpu::profiles {
struct Pair {
    Budget::Profile lower, upper;
    const char *baseline, *target;
    int version;
};
inline constexpr Pair balanced150{Budget::Balanced, Budget::Extreme150, "balanced", "extreme", 3};
inline constexpr Pair extreme125_150{Budget::Extreme125, Budget::Extreme150, "extreme125", "extreme", 4};
inline constexpr Pair extreme110_125{Budget::Extreme110, Budget::Extreme125, "extreme110", "extreme125", 5};
template <class Game>
void measureWater(Game &g, Section section, int hz, const std::string &profile, std::ostream &water,
                  const auto &ready, const auto &focus) {
    auto &p = g.pilot;
    auto a = at(section, .82);
    a.v = V(0);
    p.observePose(a, 12.);
    p.dir = glm::normalize(F(p.dir.x, -.14f, p.dir.z));
    ready(20);
    std::vector<Uint8> older, previous, current;
    for (int j = 0; j <= hz; ++j) {
        focus();
        p.f.flying = 12. + double(j) / hz;
        if (!g.frame(true, {}, false, 0, &current) || current.empty())
            throw std::runtime_error("Échantillon d’eau absent");
        if (j >= 2) {
            uint64_t delta = 0, second = 0, jumps = 0;
            for (size_t i = 0; i < current.size(); ++i) {
                const int dd = std::abs(int(current[i]) - 2 * int(previous[i]) + int(older[i]));
                delta += std::abs(int(current[i]) - int(previous[i]));
                second += dd;
                jumps += dd > 16;
            }
            water << profile << ',' << j << ',' << current.size() << ',' << double(delta) / current.size()
                  << ',' << double(second) / current.size() << ',' << jumps << '\n';
        }
        older.swap(previous);
        previous.swap(current);
    }
}
template <class Game> void compare(Game &g, const std::string &stamp, const Pair &pair) {
    const auto &[lower, upper, baseline, targetLabel, protocol] = pair;
    auto &d = g.d;
    auto &r = g.draw;
    auto &p = g.pilot;
    if (!r.medium || !r.taa || r.samples != SDL_GPU_SAMPLECOUNT_4 || !p.traffic || p.demo || d.offscreen)
        throw std::runtime_error("Comparatif impossible avec cette configuration");
    const auto section = p.alpine() ? Section::Chalet : p.f.paris ? Section::Seine : Section::Quay;
    const auto id = std::string("profils-") + name(section) + "-" + stamp;
    const auto out = "runs/" + id;
    const auto img = "captures/" + id + "-";
    std::filesystem::create_directories("runs");
    std::filesystem::create_directories("captures");
    auto active = [&] {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE))
                throw std::runtime_error("Comparaison annulée");
        auto flags = SDL_GetWindowFlags(d.window);
        return (flags & SDL_WINDOW_FULLSCREEN) &&
               !(flags & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN | SDL_WINDOW_OCCLUDED)) &&
               SDL_GetKeyboardFocus() == d.window;
    };
    auto focus = [&] {
        if (!active())
            throw std::runtime_error("Comparaison interrompue • fenêtre inactive");
    };
    auto ready = [&](int count) {
        for (int i = 0; i < count; ++i) {
            focus();
            if (!g.frame(true))
                throw std::runtime_error("Préparation du comparatif interrompue");
        }
        requireGPU(SDL_WaitForGPUIdle(d.dev), "Préparation du comparatif");
    };
    auto pose = [&](Section s, double seconds, bool roll) {
        p.observePose(at(s, seconds, roll), seconds + 12.);
    };
    auto setup = [&](bool cinema, int weather, int cam, Section s) {
        r.budget = Budget::preset(cinema ? upper : lower);
        p.weather = p.f.actorWeather = weather == 1 ? 1 : 0;
        p.lighting = p.f.actorLight = weather == 2 ? 2 : 1;
        p.f.streetOffset = 0.;
        p.hud = false;
        p.selectCamera(cam);
        pose(s, 0., false);
        if (p.viewId() != (cam == 3 ? 4 : cam))
            throw std::runtime_error("Caméra de référence absente");
    };
    setup(false, 0, 1, section);
    if (!active()) {
        SDL_RaiseWindow(d.window);
        const auto limit = SDL_GetTicks() + 40000;
        while (!active()) {
            if (SDL_GetTicks() >= limit)
                throw std::runtime_error("Premier plan indisponible");
            if (!(SDL_GetWindowFlags(d.window) & SDL_WINDOW_MINIMIZED))
                g.frame(true);
            SDL_Delay(20);
        }
    }
    ready(78);
    struct Row {
        Section course;
        const char *profile;
        int weather, cam, frame, scene, mirror;
        std::array<unsigned, 4> extent;
        unsigned shadow;
        F eye, dir, vertical;
        double ms, work, acquire;
        unsigned walkers, cars;
    };
    std::vector<Row> data;
    std::ostringstream counters;
    counters << "section,profile,weather,camera,elapsed_ns,gfx_ns\n";
    constexpr int hz = 60;
    data.reserve(26 * 3 * hz);
    for (auto s : {section, Section::Butte}) {
        if (s == Section::Butte && section != Section::Seine)
            continue;
        for (int weather = 0; weather < (s == Section::Butte ? 1 : 3); ++weather) {
            for (int cam : {1, 0, 2, 3}) {
                if (s == Section::Butte && cam != 1)
                    continue;
                // Reverse A/B ordering for alternate cameras and conditions.
                for (int trial = 0; trial < 2; ++trial) {
                    bool cinematic = (trial + weather + cam + 1) % 2 != 0;
                    setup(cinematic, weather, cam, s);
                    ready(s == Section::Butte ? 78 : 18);
                    const bool roll = cam == 1 && weather == 2;
                    const auto before = Counters::snapshot();
                    const Uint64 begin = SDL_GetTicksNS();
                    Uint64 prev = begin;
                    for (int i = 0; i < 3 * hz; ++i) {
                        focus();
                        pose(s, double(i) / hz, roll);
                        if (!g.frame(true, {}, false, prev))
                            throw std::runtime_error("Surface de présentation perdue");
                        auto now = SDL_GetTicksNS();
                        if (g.limiterNs)
                            throw std::runtime_error("Limiteur actif pendant le comparatif");
                        const auto &a = r.activity();
                        data.push_back({s, cinematic ? targetLabel : baseline, weather, cam, i,
                                        r.renderPercent(), r.reflectionPercent(), r.activeExtents(),
                                        r.activeShadowSide(), p.eye, p.dir, p.vertical,
                                        double(now - prev) * 1.e-6, r.budget.lastMs, g.lastCosts.acquire,
                                        unsigned(a.walkers), unsigned(a.cars)});
                        prev = now;
                    }
                    auto busy = Counters::snapshot().elapsed(before);
                    counters << name(s) << ',' << (cinematic ? targetLabel : baseline) << ',' << weather
                             << ',' << cam << ',' << prev - begin << ',';
                    if (busy && *busy <= prev - begin)
                        counters << *busy;
                    counters << '\n';
                    focus();
                }
            }
        }
    }
    auto take = [&](const std::string &label, int warm = 12) {
        ready(warm);
        if (!g.frame(true, img + label + ".png"))
            throw std::runtime_error("Capture manquante");
    };
    std::ofstream water(out + "-eau.csv");
    water << "profile,frame,pixels,delta,second,jumps16\n";
    for (bool cinema : {false, true}) {
        std::string profile = cinema ? targetLabel : baseline;
        auto prefix = profile + "-";
        for (int w = 0; w < 3; ++w) {
            setup(cinema, w, 1, section);
            pose(section, section == Section::Seine ? .08 : section == Section::Chalet ? 1.05 : .75, false);
            take(prefix + (w == 0 ? "clair" : w == 1 ? "pluie" : "bleu"), w == 0 ? 72 : 18);
            if (w == 2) {
                pose(section, 1.5, true);
                take(prefix + "inverse");
            }
        }
        // Fixed viewpoint. Only time, moving actors and waves change.
        setup(cinema, 0, 1, section);
        measureWater(g, section, hz, profile, water, ready, focus);
    }
    water.close();
    if (section == Section::Seine) {
        auto look = [&](F eye, F target, float angle, const std::string &label, int light, int warm = 42) {
            const bool paired = label == "parvis" || label == "panorama" || label == "tertre" ||
                                label == "catherine" || label == "peintres" || label == "terrasse" ||
                                label == "sacre" || label == "rivoli" || label == "eiffel" ||
                                label == "maine";
            for (bool film : {false, true}) {
                if (!film && !paired)
                    continue;
                setup(film, light, 1, Section::Butte);
                p.f.a.p = V(eye);
                p.f.a.v = V(0);
                p.eye = eye;
                p.dir = glm::normalize(target - eye);
                p.vertical = U;
                p.fov = angle;
                const std::string prefix = lower == Budget::Balanced ? "fpv-" : std::string(baseline) + "-";
                take(film ? label : prefix + label, warm);
            }
        };
        // Human height on the actual parvis, then a short rise to
        // clear the trees for the western prospect and the two lenses.
        F parvis(3930.28f, 97.624f, -3222.11f), above = parvis + F(0, 24, 0);
        look(parvis, {3150, 24, 160}, 55, "parvis", 0, 95);
        look(above, {2600, 55, -240}, 58, "panorama", 0);
        look(above, {2600, 55, -240}, 58, "panorama-bleu", 2);
        for (int w : {0, 2}) {
            look(above, {337.05f, 169, -156.18f}, 9, w ? "eiffel-bleu" : "eiffel", w);
            look(above, {2338, 129, 1657}, 7, w ? "maine-bleu" : "maine", w);
        }
        look({3350, 118, -850}, {337, 166, -156}, 15, "eiffel-3km", 0);
        look({2250, 117, -1410}, {2338, 134, 1657}, 12, "maine-3km", 0);
        look({1560, 76, -650}, {337, 166, -156}, 25, "eiffel-proche", 0);
        look({3020, 66, 535}, {2338, 134, 1657}, 21, "maine-proche", 0);
        look({3757.87f, 100.45f, -3267.57f}, {3746, 102.6f, -3284}, 63, "tertre", 0, 90);
        look({3754, 100.5f, -3284.6f}, {3770, 100.42f, -3286.1f}, 60, "terrasse", 0);
        look({3753.16f, 100.7f, -3285.77f}, {3760.6f, 101.62f, -3293.1f}, 59, "catherine", 0);
        look({3758.09f, 100.40f, -3261.33f}, {3751.85f, 99.8f, -3265.99f}, 69, "peintres", 0);
        look({3919, 102, -3203}, {3923, 121, -3298}, 65, "sacre", 0);
        look(F(Rivoli::ring(0)), F(Rivoli::ring(1) + Rivoli::side * 4.), 68, "rivoli", 0, 100);
    }
    focus();
    requireGPU(SDL_WaitForGPUIdle(d.dev), "Dernière présentation");
    d.verify(true);
    std::ofstream csv(out + ".csv");
    csv << "section,profile,weather,camera,frame,scale,mirror,width,height,mirror_w,mirror_h,shadow,eye_x,"
           "eye_y,eye_z,dir_x,dir_y,dir_z,"
           "up_x,up_y,up_z,ms,work,acquire,walkers,cars\n"
        << std::fixed << std::setprecision(7);
    for (const auto &row : data) {
        csv << name(row.course) << ',' << row.profile << ',' << row.weather << ',' << row.cam << ','
            << row.frame << ',' << row.scene << ',' << row.mirror;
        for (unsigned dimension : row.extent)
            csv << ',' << dimension;
        csv << ',' << row.shadow;
        for (auto v : {row.eye, row.dir, row.vertical})
            csv << ',' << v.x << ',' << v.y << ',' << v.z;
        csv << ',' << row.ms << ',' << row.work << ',' << row.acquire << ',' << row.walkers << ',' << row.cars
            << '\n';
    }
    csv.close();
    std::ofstream queue(out + "-charge.csv");
    queue << counters.str();
    queue.close();
    std::ofstream txt(out + ".txt");
    txt << "IKAROS = profils-" << protocol << "\nAPI = vulkan\nRenderer = " << d.renderer << "\nDriver = " << d.driver
        << "\nPresent = immediate\nLimiter ns = " << g.limiterNs << "\nSampling Hz = " << hz
        << "\nVideo driver = " << d.video
        << "\nViewport = 1920x1200\nFullscreen = 1\nTAA = 1\nMSAA = 4"
           "\nTraffic = 1\nFrames = "
        << data.size() << "\n";
    txt.close();
    if (!water || !csv || !txt || !queue)
        throw std::runtime_error("Écriture incomplète du comparatif");
    std::cout << "Rapport • " << out << ".txt\n";
}
} // namespace ik::gpu::profiles
