#pragma once
#include "gpu/profile_route.hpp"
#include "mystery.hpp"
#include "rivoli.hpp"
#include <fstream>
#include <iomanip>

// Repeatable render-only flybys. Keep the existing 30 s demos and the GPS
// measurements unchanged. Camera cuts and readbacks are outside timed loops.
namespace ik::gpu::qualification {
inline Pose camera(int site, double t) {
    if (site == 1)
        return profiles::at(profiles::Section::Seine, 3. * t);
    Pose pose{};
    pose.rpm = 10800;
    V front;
    if (site == 0) {
        pose.p = Rivoli::origin + Rivoli::axis * (10. + t * 108.);
        pose.v = Rivoli::axis * 21.6;
        front = Rivoli::axis;
    } else {
        const auto &place = mystery::places.at(site == 2 ? 7 : site == 3 ? 13 : 14);
        const V axis = glm::normalize(place.target - place.eye);
        V travel = (site == 2 ? 78. : site == 3 ? 11. : 9.) * axis;
        pose.p = place.eye + travel * (t - .5);
        pose.v = travel / 5.;
        front = axis;
    }
    pose.q = glm::angleAxis(atan2(-front.x, -front.z), up) *
             glm::angleAxis(asin(front.y) - .113, right);
    return pose;
}
template <class Game, class Active>
void run(Game &g, const std::string &id, Active &active) {
    auto &p = g.pilot;
    auto &r = g.draw;
    LaunchSettings settings;
    settings.engine = LaunchSettings::vulkan;
    settings.vkQuality = LaunchSettings::Balanced;
    settings.camera = 1;
    settings.weather = settings.hud = settings.christmas = 0;
    settings.light = 1;
    p.configure(settings);
    p.paused = false;
    p.f.streetOffset = 0.;
    const auto sample = [&](int site, int i, bool reverse = false) {
        if (!active())
            throw std::runtime_error("Fenêtre inactive durant le parcours Équilibré");
        const double t = double(i) / 299.;
        p.observePose(camera(site, reverse ? 1. - t : t), 12. + double(i) / 60.);
    };
    const auto prime = [&](int site, bool reverse = false) {
        r.budget = Budget::preset(Budget::Balanced);
        for (int j = 0; j < 32; ++j) {
            sample(site, 0, reverse);
            if (!g.frame(true))
                throw std::runtime_error("Préparation du parcours Équilibré interrompue");
        }
        requireGPU(SDL_WaitForGPUIdle(g.d.dev), "Préparation du parcours Équilibré");
    };
    std::ofstream csv(id + "-balanced.csv");
    csv << "site,pass,frame,ms,render,reflection\n" << std::setprecision(9);
    for (int lap = 0; lap < 3; ++lap) {
        for (int site = 0; site < 4; ++site) {
            prime(site);
            auto last = SDL_GetTicksNS();
            for (int i = 0; i < 300; ++i) {
                sample(site, i);
                if (!g.frame(true, {}, false, last) || g.limiterNs || p.paused || !p.traffic ||
                    p.weather || p.lighting != 1 || r.budget.profile != Budget::Balanced ||
                    !r.taa || !r.medium || r.samples != SDL_GPU_SAMPLECOUNT_4 || g.maxFps)
                    throw std::runtime_error("Profil Équilibré ou rendu invalide");
                const auto now = SDL_GetTicksNS();
                csv << site << ',' << lap << ',' << i << ',' << double(now - last) * 1.e-6
                    << ',' << r.renderPercent() << ',' << r.reflectionPercent() << '\n';
                last = now;
            }
        }
    }
    // Untimed luminance readback: 720 × 225 samples from the lower centre
    // of a 1920 × 1200 frame. Both travel directions, same camera heading.
    std::ofstream motion(id + "-motion.y8", std::ios::binary);
    std::vector<Uint8> pixels;
    for (int site : {3, 4}) {
        for (bool reverse : {false, true}) {
            prime(site, reverse);
            for (int i = 0; i < 300; ++i) {
                sample(site, i, reverse);
                if (!g.frame(true, {}, false, 0, &pixels) || pixels.size() != 720 * 225)
                    throw std::runtime_error("Échantillon de mouvement invalide");
                motion.write(reinterpret_cast<const char *>(pixels.data()), pixels.size());
            }
        }
    }
    if (!csv.flush() || !motion.flush())
        throw std::runtime_error("Écriture incomplète du contrôle Équilibré");
}
} // namespace ik::gpu::qualification
