#pragma once
#include "canvas.hpp"
#include "model.hpp"
#include "startup_progress.hpp"
#ifdef __linux__
#include <sys/mman.h>
#endif

namespace ik::menu {
// One private channel per process, including Auto's OpenGL retry. Keep normal
// stdout/stderr intact and leave the launcher environment and command line alone.
struct StartupChannel {
    bool enabled = false;
#ifdef __linux__
    int fd = -1;
    StartupChannel() = default;
    StartupChannel(const StartupChannel &) = delete;
    ~StartupChannel() {
        if (fd >= 0)
            close(fd);
    }

    bool prepare(SDL_Environment *environment) {
        fd = memfd_create("ikaros-startup", MFD_CLOEXEC | MFD_ALLOW_SEALING);
        constexpr auto tag = sizeof startup::signature;
        return fd >= 0 && !ftruncate(fd, tag + startup::count) &&
               pwrite(fd, startup::signature, tag, 0) == tag && !fcntl(fd, F_ADD_SEALS, startup::seals) &&
               SDL_SetEnvironmentVariable(environment, startup::variable, std::to_string(fd).c_str(), true);
    }
#endif
    SDL_Process *spawn(const char **args, bool show) {
        // A fresh environment copies libc, not SDL's launcher-only choices.
        // Transfer these two keys even on the OpenGL retry and when disabled.
        auto *env = SDL_CreateEnvironment(true);
        if (!env)
            return nullptr;
        bool copied = true;
        for (auto *key : {"IKAROS_RC_NX", "IKAROS_RC_N3"}) {
            if (const char *value = SDL_getenv(key))
                copied &= SDL_SetEnvironmentVariable(env, key, value, true);
            else if (SDL_GetEnvironmentVariable(env, key))
                copied &= SDL_UnsetEnvironmentVariable(env, key);
        }
#ifdef __linux__
        const bool progress = show && prepare(env);
#else
        const bool progress = false;
        (void)show;
#endif
        auto props = SDL_CreateProperties();
        const bool ready = copied && props &&
                           SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, args) &&
                           SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ENVIRONMENT_POINTER, env);
        auto *game = ready ? SDL_CreateProcessWithProperties(props) : nullptr;
        if (props)
            SDL_DestroyProperties(props);
        SDL_DestroyEnvironment(env);
        enabled = progress && game;
        return game;
    }
    // Work may finish in parallel. Ignore stale stages and only repaint the
    // latest milestone when several arrive in a single event loop iteration.
    bool update(startup::Stage &stage) {
#ifdef __linux__
        std::array<startup::Stage, startup::count> steps{};
        if (pread(fd, steps.data(), steps.size(), sizeof startup::signature) == ssize_t(steps.size()))
            for (int i = int(startup::Stage::Ready); i > int(stage); --i)
                if (steps[i] == startup::Stage(i)) {
                    stage = steps[i];
                    return true;
                }
        return false;
#else
        (void)stage;
        return false;
#endif
    }
};

struct StartupView {
    startup::Stage stage = startup::Stage::Launch;
    bool vulkan = false, retry = false;
    std::unique_ptr<Canvas> surface{};
    std::vector<Color> strip{};

    void backdrop(Canvas &c, Settings s) const {
        s.engine = vulkan ? Settings::vulkan : Settings::gl;
        auto x = c.margin, edge = c.w - x, y = c.top;
        c.image(s.map, {c.w * .19f, 0, c.w * .81f, c.h}, true);
        c.emblem(x + 22, y + 53);
        c.label("IKAROS", x + 62, y + 61, 24, text, Bold, 0, 4);
        std::string render = vulkan ? "Vulkan" : "OpenGL";
        render += "    /    ";
        render += qualityName(s);
        c.label(render, edge, y + 60, 17, text, Mono, 1);
        c.rule(x, y + 92, edge - x);
        c.label(tr("PRÉPARATION DU VOL", "FLIGHT PREPARATION"), x, y + 271, 16, mint, Mono, 0, 2.2f);
        c.label(city(s.map), x - 5, y + 378, 98, text, Bold, 0, -3);
        c.box({x, y + 419, 8, 8}, amber, 1, 4);
        c.label(departureName(s),
                x + 21, y + 430, 20, text, Mono, 0, 1, 534);
        if (retry)
            c.label(
                tr("Vulkan indisponible. Reprise avec OpenGL.", "Vulkan unavailable. Switching to OpenGL."),
                x, y + 482, 19, amber, Bold);
        c.label(activity(s.activity), x, y + 741, 17, muted, Regular);
    }

    // One view per immutable flight plan. Only the progress strip changes
    // between steps. Refit the photograph if the compositor resizes us.
    Canvas &frame(Artwork &art, int width, int height, const Settings &s) {
        using startup::Stage;
        if (!surface || surface->width != width || surface->height != height) {
            surface = std::make_unique<Canvas>(art, width, height);
            backdrop(*surface, s);
            strip.clear();
        }
        Canvas &c = *surface;
        auto x = c.margin, edge = c.w - x, y = c.top;
        auto start = c.pixels.begin() + c.px(y + 615) * width;
        if (strip.empty())
            strip.assign(start, c.pixels.begin() + c.px(y + 709) * width);
        else
            std::copy(strip.begin(), strip.end(), start);
        const char *names[]{tr("Ouverture du jeu", "Starting the game"),
                            tr("Initialisation du moteur graphique", "Starting the renderer"),
                            tr("Chargement de la carte", "Loading the map"),
                            tr("Préparation du rendu", "Preparing graphics"),
                            tr("Textures et éclairage", "Textures and lighting"),
                            tr("Mise en place du décor", "Preparing the scenery"),
                            tr("Calcul de la première image", "Rendering the first frame"),
                            tr("Prêt au décollage", "Ready for takeoff")};
        constexpr int count = int(Stage::Ready);
        static_assert(std::size(names) == count + 1);
        const int step = int(stage);
        c.label(names[step], x, y + 661, 25, text, Bold);
        c.label(std::to_string(step * 100 / count) + tr(" %", "%"), edge, y + 661, 25, mint, Mono, 1);
        c.box({x, y + 686, edge - x, 7}, text, .16f, 3);
        if (step)
            c.box({x, y + 686, (edge - x) * step / count, 7}, mint, 1, 3);
        return c;
    }
};
} // namespace ik::menu
