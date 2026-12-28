#pragma once
#include "gpu/profile_route.hpp"
#include "mystery.hpp"
#include "rivoli.hpp"
#include <fstream>
#include <iomanip>
#include <filesystem>
#include <sstream>

// Riverbank inspection path for both graphics APIs. No hardware polling or player profiles.
namespace ik::ponts {
inline void ensure(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
inline void isolated() {
    namespace fs = std::filesystem;
    const auto here = fs::current_path();
    const auto *dir = std::getenv("IKAROS_PONTS");
    ensure(dir && here == fs::path(dir) && here.parent_path().filename() == "build" &&
               here.filename().string().starts_with("ponts-") &&
               fs::is_regular_file("local/benchmark-gpu.txt") && fs::is_empty("runs") &&
               fs::is_empty("captures"),
           "Profil isolé du relais requis.");
}
struct View {
    Pose pose;
    double seconds;
};
struct Angle {
    const char *label;
    V eye, look, displacement;
};
// Survey camera moves at fixed simulation time. Never use wall time for animation.
constexpr std::array<Angle, 11> stations{{
    {"invalides", {1635, 8.35, -704.2}, {1665.4, 2.7, -685}, {16, -2, -1}},
    {"terrasse", {1650.5, 4.0, -682.9}, {1657.0, 3.98, -674.3}, {5.4, 0, 0}},
    {"peniche", {1674.8, 4.0, -684.4}, {1668.7, 3.23, -693.4}, {-4.9, .26, -1.7}},
    {"glissant", {2455.5, 4.15, -512.55}, {2462.2, 2.9, -506.0}, {1.4, 0, .65}},
    {"colverts", {89.45, .93, -330.22}, {86.9, .09, -332.62}, {-.31, 0, -.17}},
    {"bernaches", {1829.48, 1.04, -711.05}, {1830.72, .20, -707.5}, {.22, 0, .24}},
    {"royal", {2952.501, 3.05, -401.655}, {2964.904, 3.05, -395.162}, {24, .17, 12.58}},
    {"carrousel", {3159.697, 3.70, -320.403}, {3172.844, 3.70, -315.590}, {25, .1, 9.15}},
    {"arts", {3514.036, 3.87, -222.371}, {3527.385, 3.87, -218.154}, {17, -.03, 5.37}},
    {"tuileries", {2850.259, 5.96, -482.168}, {2865.396, 5.44, -474.431}, {49.96, -1.67, 25.56}},
    {"amont", {1863.41, 5.05, -691.6}, {1888.4, 3.45, -704.26}, {17, 1.87, -.85}},
}};
// Near-ground junctions, foliage and crowds, plus a relief control.
constexpr Angle patrimoine[] = {
#include "patrimoine.inc"
};
constexpr Angle parisVisuel[] = {
    {"arc", {512.8,53.,-1822.9}, {392.22,56,-1881.311}, {-37,1,-17.9}},
    {"dussoubs", {4297,11.50,-868.65}, {4311.5,7.90,-865.25}, {10.5,-1.47,1.98}},
    {"sortie", {4413.8,9.12,-836.31}, {4426.85,7.60,-832.7}, {11.6,.18,3.2}},
    {"saint-denis", {4428.75,10.15,-824.75}, {4425.2,7.15,-832.9}, {.83,.15,-6.8}},
    {"sebastopol", {4404,11.92,-542.86}, {4428,7.75,-534.14}, {23.,.28,8.5}},
    {"boulevard", {4433.2,14.4,-557.95}, {4422,7.45,-536.1}, {-7.6,-1.7,19.7}},
    {"saint-martin", {4516.5,11.55,-502.66}, {4538.55,7.75,-495.3}, {19.44,.15,6.83}},
    {"parvis", {4543.,13.2,-493.16}, {4531.65,7.8,-490.75}, {-6.0,-.8,-2.14}},
    {"palestro", {4475,9.40,-819.11}, {4489.8,8.0,-813.5}, {6.,.14,2.46}},
    {"tronc", {4536.68,9.43,-495.35}, {4540.07,8.85,-491.91}, {2.86,-.25,1.53}},
    {"feuillage", {2906.798,13.351,-636.982}, {2945,14,-646}, {19.,.3,-2.}},
    {"passants", {4299.,9.48,-578.35}, {4306.,9.28,-575.76}, {4.96,-.13,1.64}},
    {"terrasse", {4340.7,9.52,-564.8}, {4344.1,8.94,-559.46}, {6.,-.08,2.07}},
    {"halles", {4013,10.1,-679.2}, {4040,9.,-668.2}, {16,.08,6.54}},
    patrimoine[11],
    {"arbustes", {4334.1169,8.53,477.3995}, {4333.8272,8.01,479.5913}, {1.9881,-.21,.8236}},
};
constexpr Angle centre[] = {
    {"eustache", {4013, 10.1, -679.2}, {4040, 9.0, -668.2}, {16, .08, 6.54}},
    {"montorgueil", {4105, 12.35, -646.6}, {4125, 10.0, -636.8}, {12, -.77, 5.75}},
    {"canopee", {4164, 11.2, -626.0}, {4183, 9.45, -619.3}, {14, -.25, 4.93}},
    {"lescot", {4278, 10.25, -586.9}, {4252, 9.0, -595.57}, {-17.6, .54, -6.03}},
    {"saint-denis", {4301, 10.45, -578.5}, {4322, 8.86, -571.35}, {15.1, -.65, 5.3}},
    {"sebastopol", {4413.7, 10.37, -539.5}, {4394, 9.01, -546.36}, {-14, -.35, -4.92}},
    {"quincampoix", {4440.2, 10.8, -529.95}, {4466, 9.04, -521.13}, {18, .07, 6.23}},
    {"beaubourg", {4561, 10.87, -488.45}, {4593, 9.95, -476.6}, {15.9, .18, 5.51}},
    {"dauphine", {3605.55,10.64,260.97}, {3598.84,10.55,257.93}, {-2.6,-.03,-1.17}},
    {"nevers", {3662.9,10.2,123.29}, {3670.1,10.15,119.16}, {2.86,0,-1.62}},
    {"commerce", {3606.33,10.48,486.25}, {3597.82,10.41,488.53}, {-3.75,0,1.01}},
    {"place-dauphine", {3842., 9.5, 77.3}, {3861., 7., 104.}, {5., .3, 7.}},
    {"parvis", {4266., 12.2, 403.}, {4332., 23., 437.}, {14., 1., 7.}},
    {"barbes", {4224,40,-2915}, {4231,34,-2923}, {3.8,0,-1.7}},
    {"sacre-coeur", {3928,104,-3213}, {3923,111,-3260}, {-2,0,-6}},
    {"funiculaire", {3892.6,72,-3098.5}, {3890,78,-3130}, {-.45,2.4,-7}},
    {"rue-seine", {3417.92,7.39,-17.48}, {3415.64,7.51,-24.89}, {-.77,.04,-2.71}},
    {"odeon", {3573.20,20.25,788.94}, {3573.47,23.18,817.06}, {.07,.51,7.50}},
    {"presbytere", {4315.,22.,509.}, {4347.,13.,484.}, {13.,1.,6.}},
    {"abbesses", {3556.6,57.95,-3084.5}, {3551.15,57.6,-3076.21}, {-1.85,-.06,2.7}},
    {"foyatier", {3880.35,62.2,-3084.4}, {3879.7,66.1,-3097.5}, {-.34,1.95,-5.27}},
    {"pilon", {3470.18,46.18,-2993.68}, {3463.22,45.95,-2996.46}, {-3.4,-.07,-1.38}},
    {"tribunal", {4148.,69.,181.}, {4162.,46.,158.}, {4.,-4.,4.}},
};
constexpr Angle crossings[] = {
#include "quais_traversees.inc"
};
constexpr Angle ouvrages[] = {
#include "quais_ouvrages.inc"
};
constexpr Angle porches[] = {
#include "quais_porches.inc"
};
inline View sample(const Angle &s, int i, int total) {
    const double t = double(i) / (total - 1);
    Pose a{};
    const V axis = glm::normalize(s.look - s.eye);
    a.p = s.eye + s.displacement * t;
    a.v = s.displacement * (60. / (total - 1));
    a.rpm = 10800.;
    a.q = glm::angleAxis(atan2(-axis.x, -axis.z), up) * glm::angleAxis(asin(axis.y) - .113, right);
    return {a, 10. + i / 60.};
}
// Screenshot readback does not need keyboard input. Timing always needs
// the original foreground, fullscreen and visibility checks on every frame.
inline bool visible(SDL_Window *w, bool inspection = false) {
    SDL_Event e{};
    while (SDL_PollEvent(&e))
        if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
            (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE))
            throw std::runtime_error("Contrôle des quais interrompu.");
    int width = 0, height = 0;
    SDL_GetWindowSizeInPixels(w, &width, &height);
    const auto flags = SDL_GetWindowFlags(w);
    return width == 1920 && height == 1200 && (flags & SDL_WINDOW_FULLSCREEN) &&
           !(flags & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN)) &&
           (inspection || (SDL_GetKeyboardFocus() == w && !(flags & SDL_WINDOW_OCCLUDED)));
}
inline std::string surfaceState(SDL_Window *w) {
    int width = 0, height = 0;
    SDL_GetWindowSizeInPixels(w, &width, &height);
    const auto flags = SDL_GetWindowFlags(w);
    return std::to_string(width) + "x" + std::to_string(height) +
        ((flags & SDL_WINDOW_FULLSCREEN) ? " fullscreen" : " tiled") +
        (SDL_GetKeyboardFocus() == w ? " focused" : " unfocused") +
        ((flags & SDL_WINDOW_OCCLUDED) ? " occluded" : "") +
        ((flags & SDL_WINDOW_HIDDEN) ? " hidden" : "") +
        ((flags & SDL_WINDOW_MINIMIZED) ? " minimized" : "");
}
struct Output {
    F dir;
    int render, mirror;
};
template <class Present, class Sync, class Settle>
void run(SDL_Window *window, Present present, Sync sync, Settle settle) {

    const bool visuel = std::getenv("IKAROS_PARIS_VISUEL") != nullptr;
    const bool rambuteau = std::getenv("IKAROS_RAMBUTEAU") != nullptr;
    const bool local = std::getenv("IKAROS_PORCHES") != nullptr;
    const bool rail = std::getenv("IKAROS_OUVRAGES") != nullptr;
    const bool passages = visuel || rail || local || std::getenv("IKAROS_TRAVERSEES") != nullptr;
    const auto *views = visuel ? parisVisuel : rail ? ouvrages : local ? porches : passages ? crossings : rambuteau ? centre : stations.data();
    const unsigned count = visuel ? std::size(parisVisuel) : rail ? std::size(ouvrages) : local ? std::size(porches) : passages ? std::size(crossings) : rambuteau ? std::size(centre) : stations.size();
    std::ofstream timings("runs/ponts.csv"), attitude("runs/vue.csv");
    ensure(timings && attitude, "Impossible de créer les journaux.");
    constexpr auto header = "site,pass,frame,ms,render,reflection\n";
    timings << header << std::setprecision(10);
    attitude << "frame,t,x,y,z,nose_y,dir_x,dir_y,dir_z\n" << std::setprecision(12);
    SDL_RaiseWindow(window);
    SDL_HideCursor();
    // Loading the map and raising the window can queue another Wayland resize.
    // Wait for the drawable before asking the renderer for a strict test frame.
    const auto deadline = SDL_GetTicks() + 30000;
    settle();
    while (!visible(window, passages)) {
        if (SDL_GetTicks() >= deadline)
            throw std::runtime_error("Plein écran 1920 × 1200 indisponible • " + surfaceState(window));
        if (!(SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED))
            settle();
        SDL_Delay(40);
    }
    if (visuel) {
        SDL_RaiseWindow(window);
        SDL_SyncWindow(window);
        const auto until=SDL_GetTicks()+3000;
        while (!visible(window) && SDL_GetTicks()<until) { settle(); SDL_Delay(32); }
    }
    bool inspection = passages;
    std::string diagnostic;
    struct InterruptedTiming {};
    const auto focus = [&] {
        if (!visible(window, inspection || rail || visuel))
            throw std::runtime_error("Fenêtre interrompue ou redimensionnée • " + surfaceState(window));
        if ((inspection || rail || visuel) && diagnostic.empty() &&
            (SDL_GetKeyboardFocus() != window || (SDL_GetWindowFlags(window) & SDL_WINDOW_OCCLUDED)))
            diagnostic = surfaceState(window);
        if (!inspection && !diagnostic.empty())
            throw InterruptedTiming{};
    };
    const auto warm = [&](const View &v, bool gps) {
        for (int i = 0; i < 32; ++i) {
            focus();
            present(v, gps, std::string{}, 0);
        }
        sync();
    };
    for (unsigned site = 0; site < count; ++site) {
        warm(sample(views[site], 0, 96), false);
        for (int i = 0; i < 96; ++i) {
            focus();
            auto v = sample(views[site], i, 96);
            std::string label;
            if (i == 0 || (i >= 44 && i < 50) || i == 95)
                label = std::string(views[site].label) + "-" + std::to_string(i);
            const auto c = present(v, false, label, 0);
            const auto &p = v.pose.p;
            attitude << site * 96 + i << ',' << v.seconds << ',' << p.x << ',' << p.y << ',' << p.z << ','
                     << (v.pose.q * ahead).y << ',' << c.dir.x << ',' << c.dir.y << ',' << c.dir.z << '\n';
        }
    }
    sync();
    // A diagnostic from a secondary screen cannot be confused with a benchmark.
    focus();
    const auto imagesOnly = [&] {
        ensure(timings.flush().good() && attitude.flush().good(), "Journal incomplet.");
        std::cout << "Protocol = " << (visuel ? "rasant-images-v1" : rail ? "ouvrages-images-v2" : local ? "porches-images-v3" : "traversees-images-v1") << "\nSurface = " << diagnostic
                  << "\nResolution = 1920x1200\nFrames = " << count * 96
                  << "\nEntry = 0\nTimed = 0\n" << std::flush;
    };
    if (visuel && !diagnostic.empty()) {
        // Only the timed sequence requires continuous foreground focus.
        SDL_RaiseWindow(window);
        const auto until = SDL_GetTicks()+5000;
        while (!visible(window) && SDL_GetTicks()<until) { settle(); SDL_Delay(40); }
        if (visible(window)) diagnostic.clear();
    }
    if (!diagnostic.empty())
        return imagesOnly();
    inspection = false;
    try {
        // Readbacks and the first 32 frames after a cut never enter a timed interval.
        for (unsigned site = 0; site < count; ++site) {
            warm(sample(views[site], 0, 180), false);
            auto last = SDL_GetTicksNS();
            for (int i = 0; i < 180; ++i) {
                focus();
                auto c = present(sample(views[site], i, 180), false, std::string{}, last);
                if (i == 179)
                    sync();
                const auto now = SDL_GetTicksNS();
                timings << site << ",0," << i << ',' << double(now - last) * 1.e-6 << ',' << c.render << ','
                        << c.mirror << '\n';
                last = now;
            }
        }
        if (rail || visuel)
            focus();
    } catch (const InterruptedTiming &) {
        // Keep only the fully captured inspection. Discard every partial lap.
        timings.close();
        timings.open("runs/ponts.csv", std::ios::trunc);
        timings << header;
        return imagesOnly();
    }
    ensure(timings.flush().good() && attitude.flush().good(), "Journal incomplet.");
    std::cout << "Protocol = " << (visuel ? "rasant-v1" : rail ? "ouvrages-v2" : local ? "porches-v3" : passages ? "traversees-v1" : rambuteau ? "rambuteau-v2" : "quais-v1")
              << "\nResolution = 1920x1200\nFrames = " << count * 96
              << "\nEntry = 0\nTimed = " << count * 180 << "\n" << std::flush;
}
} // namespace ik::ponts
