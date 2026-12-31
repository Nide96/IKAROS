#include "application.hpp"
#include "passport_guide.hpp"
#include "street_guide.hpp"
#include "hardware.hpp"
#include <epoxy/gl.h>
#include <iomanip>
#include <iostream>
using namespace ik::menu;
int main(int argc, char **argv) try {
    // Read-only package and migration check, before initializing SDL.
    if (argc == 2 && std::string_view(argv[1]) == "--passport-status") {
        const auto p = ik::passport::load();
        std::cout << p.title() << " | " << p.completed << '/' << p.total << " | " << p.rank << " | "
                  << p.gold << ' ' << p.silver << ' ' << p.bronze << '\n' << std::setprecision(17);
        for (int id = 0; id < int(p.trials.size()); ++id) {
            ik::trial::Personal record;
            record.load(id);
            std::cout << ik::cityTrials[id].key << ' ' << p.trials[id].seconds << ' '
                      << int(p.trials[id].medal) << ' ' << record.best.frames.size() << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--decouverte-test") {
        ik::study::requireRehearsal();
        return passport_guide::run(false, true);
    }
    if (argc == 2 && std::string_view(argv[1]) == "--passeport-test")
        return passport_guide::run(false);
    if (argc == 2 && std::string_view(argv[1]) == "--passeport-manette")
        return passport_guide::run(true);
    if (argc == 2 && std::string_view(argv[1]) == "--ma-rue-manette")
        return runStreetGuide(false);
    if (argc == 2 && std::string_view(argv[1]) == "--ma-rue-suite")
        return runStreetGuide(true);
    bool deck = false, checkDisplay = false, passport = false;
    std::string_view preset;
    for (int i = 1; i < argc; ++i) {
        const std::string_view flag(argv[i]);
        if (flag == "--passeport")
            passport = true;
        else if (flag == "--deck")
            deck = true;
        else if (flag == "--verrieres" || flag == "--ventre" || flag == "--sentier" || flag == "--tuileries" ||
                 flag == "--cathedrale" ||
                 flag == "--paris-mystere" || flag == "--navigation" || flag == "--ma-rue" || flag == "--heure-bleue" ||
                 flag == "--saint-lazare" || flag == "--derniere-rame" || flag == "--last-train") {
            if (!preset.empty())
                throw std::invalid_argument("--verrieres | --ventre | --sentier | --tuileries | --cathedrale | --navigation | --heure-bleue | --saint-lazare | --derniere-rame | --last-train | --ma-rue | --paris-mystere");
            preset = flag == "--paris-mystere" ? "mystery"
                     : flag == "--ma-rue" ? "street"
                     : flag == "--saint-lazare" ? "train"
                     : flag == "--derniere-rame" || flag == "--last-train" ? "metro"
                     : flag == "--heure-bleue" ? "blue-hour"
                     : flag == "--navigation" ? "navigation"
                     : flag == "--cathedrale" ? "cathedrale-sport-v1"
                     : flag == "--tuileries"  ? "tuileries-sport-v1"
                     : flag == "--sentier"    ? "sentier-sport-v1"
                     : flag == "--ventre"     ? "ventre-sport-v1"
                                              : "verrieres-sport-v1";
        } else if (flag == "--check-display")
            checkDisplay = true;
        else {
            std::cout << "IKAROS 0.70.0-rc.1 • ./jouer.sh [--menu] [--deck] [--verrieres | --ventre | --sentier | --tuileries | --cathedrale | --navigation | --heure-bleue | --saint-lazare | --derniere-rame | --last-train | --ma-rue | --paris-mystere | --passeport]\n"
                         "FR / EN   L  •  Onglets / Tabs   Tab  •  Décoller / Fly   Space\n"
                         "Vol libre / Free flight   M   Carte des départs / Launch map   C   Paris / Perth\n"
                         "Accueil / Home   I / Carré / Square / X   Iéna   •   U   Tunnel des Tuileries / Tuileries Tunnel\n"
                         "Accueil / Home   M / L3   Suivre la ligne 2 / Follow line 2   •   Dernière rame / Last train\n"
                         "Accueil / Home   V / R3   Vol libre / Free flight   •   C   Chrono   •   T   Train   •   P   Plan\n"
                         "K   Passeport / Passport   •   D   Défis photo / Photo challenges   •   J   Paris Mystère   •   H   L’heure bleue\n"
                         "Paris Vulkan   J   Paris Mystère / Paris Mystery   •   M   Carnet / Journal\n"
                         "Paris Vulkan   U   Ma rue / My street    •    N   Rechercher / Search\n"
                         "Paris Vulkan   H   L’heure bleue / Blue Hour   •   H   Vol libre / Free flight\n"
                         "Paris Vulkan   T / R3   Saint-Lazare   •   T / R3   Vol libre / Free flight\n"
                         "Paris   N   Destination   •   Entrée / Enter   •   Suppr / Del\n"
                         "Aperçu FPV / FPV preview   P   Pause, reprendre, revoir / Pause, resume, replay\n"
                         "Auto   Vulkan → OpenGL (hors missions / except missions)  •  Profils / Presets   1-4\n"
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
    bool preview = preset == "mystery" || preset == "street" || preset == "navigation" || preset == "blue-hour" ||
                   preset == "train" || preset == "metro";
    if (preset == "street") {
        // Without the editor, keep the saved plan for P. V and C are explicit
        // alternatives and must not persist a forced Vulkan preference.
        if (vulkanBuild(dir))
            selectStreet(config);
    } else if (preset == "mystery")
        selectParisMission(config, Settings::parisMystery);
    else if (preset == "metro")
        selectParisMission(config, Settings::lastTrain);
    else if (preset == "train")
        selectTrainFollow(config);
    else if (preset == "blue-hour")
        selectBlueHour(config);
    else if (preset == "navigation")
        selectNavigation(config);
    else if (!preset.empty())
        selectCircuit(config, preset);
    if (argc==1 && SDL_getenv("IKAROS_PROLOGUE_CHECK") && cinema::diagnostic()) {
        Window app(config,vulkanBuild(dir),deckHost);
        app.showHome();
        app.paint();
        if (!app.texture) return 1;
        cinema::trace(app.renderer,"menu");
        return 0;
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
    bool firstVisit = true;
    int returnHome = -1;
    for (;;) {
        int action;
        {
            Window app(config, vulkanBuild(dir), deckHost);
            app.m.switchTab(tab);
            app.m.fromHome = true;
            if (returnHome >= 0) {
                app.showHome();
                app.m.home = returnHome;
                returnHome = -1;
            } else if (firstVisit && preset.empty()) {
                app.showHome();
                if (!fs::exists(Settings::file))
                    app.m.home = Model::Discover;
                if (passport)
                    app.key(SDLK_K);
            } else if (config.activity == Settings::parisMystery && tab == FlightPlan && app.m.available)
                app.m.missionMap = true;
            firstVisit = false;
            if (preview && preset == "street" && app.m.available)
                app.m.startStreet(true);
            const bool exclusive = app.m.home != Model::Discover && app.m.home != Model::Tunnel &&
                                   (config.mission() || config.streetLaunch() || (preview && preset == "street"));
            if (exclusive && (outcome == Outcome::Failed || !app.m.available) && !app.m.passportPage)
                app.offerOpenGL();
            else if (outcome == Outcome::Recovered)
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
                // Trying a preset must not replace the saved plan on exit.
                if (preview && action != Launch)
                    break;
                if (config.save()) {
                    preview = false;
                    break;
                }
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
            if (action == Launch) {
                if (app.m.intro != Settings::None) {
                    returnHome = app.m.home;
                    // The personal plan is already saved. Only the launch
                    // surface and the child use the temporary first flight.
                    auto flight = app.m.introPlan();
                    app.m.s = flight;
                    outcome = runGame(dir, flight, deck, action, &app);
                    config = Settings::load();
                } else
                    outcome = runGame(dir, config, deck, action, &app);
            }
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
