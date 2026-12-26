#include "application.hpp"
#include "hardware.hpp"
#include <epoxy/gl.h>
using namespace ik::menu;
int main(int argc, char **argv) try {
    bool deck = false, checkDisplay = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view flag(argv[i]);
        if (flag == "--deck")
            deck = true;
        else if (flag == "--check-display")
            checkDisplay = true;
        else {
            std::cout << "IKAROS 0.40.0 • ./jouer.sh [--menu] [--deck]\n"
                         "FR / EN   L  •  Onglets / Tabs   Tab  •  Décoller / Fly   Space\n"
                         "Vol libre / Free flight   M   Carte des départs / Launch map   C   Paris / Perth\n"
                         "Aperçu FPV / FPV preview   P   Pause, reprendre, revoir / Pause, resume, replay\n"
                         "Auto   Vulkan → OpenGL  •  Profils / Presets   1-4\n"
                         "./jouer.sh --menu --check-display   •   Test écran / Display test\n"
                         "./jouer.sh --opengl | --vulkan [--help]\n";
            return flag == "--help" ? 0 : 2;
        }
    }
    const char *base = SDL_GetBasePath();
    if (!base)
        throw std::runtime_error(SDL_GetError());
    const fs::path dir(base);
    const bool deckHost = deck || ik::onSteamDeck();
    Settings config = Settings::load();
    if (!fs::exists(Settings::file)) {
        if (deckHost) {
            config.fullscreen = 1;
            config.renderer = config.engine = Settings::gl;
        } else if (SDL_getenv("HYPRLAND_INSTANCE_SIGNATURE"))
            config.fullscreen = 1;
    }
    if (checkDisplay) {
        Window app(config, vulkanBuild(dir), deckHost);
        // Present real menu frames, without handing off to either game or saving
        // preferences. A Wayland compositor can change the size after the first commit.
        app.paint();
        const auto until = SDL_GetTicks() + 700;
        while (SDL_GetTicks() < until) {
            SDL_Event e{};
            if (SDL_WaitEventTimeout(&e, 20)) {
                if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
                    return 1;
                if (e.type == SDL_EVENT_WINDOW_RESIZED || e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED ||
                    e.type == SDL_EVENT_WINDOW_EXPOSED || e.type == SDL_EVENT_RENDER_DEVICE_RESET)
                    app.event(e);
            }
            if (app.dirty)
                app.paint();
        }
        if (!app.texture)
            throw std::runtime_error("SDL · no frame");
        std::string_view backend = SDL_GetRendererName(app.renderer);
        std::cout << "IKAROS • menu • " << SDL_GetCurrentVideoDriver() << " • " << backend << " • "
                  << app.texture->w << " × " << app.texture->h;
        if (backend.starts_with("opengl") && SDL_GL_GetCurrentContext()) {
            if (auto *gpu = glGetString(GL_RENDERER))
                std::cout << " • " << gpu;
        }
#if SDL_VERSION_ATLEAST(3, 4, 0)
        if (backend == "gpu") {
            if (auto *dev = SDL_GetGPURendererDevice(app.renderer))
                std::cout << " • "
                          << SDL_GetStringProperty(SDL_GetGPUDeviceProperties(dev),
                                                   SDL_PROP_GPU_DEVICE_NAME_STRING, "?");
        }
#endif
        std::cout << std::endl;
        return 0;
    }
    int tab = FlightPlan;
    Outcome outcome = Outcome::Normal;
    for (;;) {
        int action;
        {
            Window app(config, vulkanBuild(dir), deckHost);
            app.m.switchTab(tab);
            if (outcome == Outcome::Recovered)
                app.notice = ik::tr("Vol sous OpenGL après échec Vulkan. Auto conservé.",
                                    "OpenGL took over after Vulkan failed. Auto is still on.");
            else if (outcome == Outcome::BothFailed)
                app.notice = ik::tr("Les deux moteurs ont échoué. Vérifie les pilotes.",
                                    "Both renderers failed. Check your drivers and game files.");
            else if (outcome == Outcome::Failed)
                app.notice = ik::tr("Échec du lancement. Essaie l’autre moteur.",
                                    "Launch failed. Check your driver or try the other renderer.");
            for (;;) {
                action = app.run();
                config = app.m.s;
                tab = app.m.tab;
                if (config.save())
                    break;
                std::cerr << "IKAROS • " << Settings::file << '\n';
                if (action == Leave)
                    return 1;
                app.result = Stay;
                app.notice =
                    ik::tr("Impossible d’enregistrer local/launcher.cfg. Vérifie les droits du dossier.",
                           "Cannot save local/launcher.cfg. Check directory permissions.");
                app.dirty = true;
            }
            if (action == Leave)
                return 0;
            if (action == Launch)
                outcome = runGame(dir, config, deck, action, &app);
        }
        if (action == Launch)
            tab = FlightPlan;
        else
            outcome = runGame(dir, config, deck, action);
    }
} catch (const std::exception &e) {
    std::cerr << "IKAROS • " << e.what() << '\n';
    return 1;
}
