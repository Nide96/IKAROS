#include "gpu/renderer.hpp"
#include "gpu/acro_benchmark.hpp"
#include "gpu/freestyle.hpp"
#include "hardware.hpp"
#include "launch_settings.hpp"
#include <charconv>
#include <numeric>
#include <iomanip>
#include <optional>
#include <memory>

namespace ik::gpu {
constexpr auto version = "0.20.0-rc.1";
constexpr auto usage = R"(IKAROS 0.20.0-rc.1 • SDL GPU / Vulkan
./jouer.sh --sdl-gpu [--paris [1..19] | --perth [1..6] | --lac [1..2] | --rivoli] [--demo] [--medium | --noel | --eco] [--taa]
  --rivoli                 démo de 30 s en boucle, Entrée pour piloter au départ 17
  --demo                   tour automatique, Entrée pour décoller soi-même
  --freestyle [--record]   vol FPV Paris → Perth, plein écran 780M, Échap pour quitter
  --medium                 scène dynamique, limite de 60 FPS, météo variable, filtre temporel
  --noel                   heure bleue, neige à Paris et au lac, été à Perth, profil Moyen
  --eco                    désactiver le MSAA
  --taa                    filtre temporel (T pour basculer en vol)
  --benchmark-acro-{alpine,perth,paris} --medium | --taa    essai FPV des phases 4 et 5
  --offscreen              après le profil Acro, rendu Vulkan sans présentation
  --benchmark-rivoli       mesure sur Radeon 780M sous Wayland
  --benchmark-paris        mesure sur la Seine, même configuration
  --benchmark-perth --medium     Elizabeth Quay et Swan River
  --benchmark-alpine --medium    lac alpin et parcours
F  modes   B  Sport   N  départ   R  repartir   L  lumière
C  caméra (poursuite / FPV / cinéma)   V  vue verticale / retour
F5  météo   F6  illuminations de Noël (Moyen et Standard)
Maj + M  musique (L1 + R3 / LB + RS)   Maj + N  piste suivante (L1 + L3 / LB + LS)
P  pause   H  HUD   M  muet   F9  FPS   F11  plein écran   F12  capture   Échap  quitter
)";
constexpr auto englishUsage = R"(IKAROS 0.20.0-rc.1 • SDL GPU / Vulkan
./jouer.sh --sdl-gpu [--paris [1..19] | --perth [1..6] | --lac [1..2] | --rivoli] [--demo] [--medium | --noel | --eco] [--taa]
  --rivoli                 30 s demo loop, press Enter to fly from site 17
  --demo                   automatic tour, press Enter to fly manually
  --medium                 dynamic scene, 60 FPS cap, changing weather, temporal AA
  --noel                   blue hour, snow in Paris and at the lake, summer in Perth, Medium
  --eco                    disable MSAA
  --taa                    temporal AA (press T to toggle during flight)
  --benchmark-acro-{alpine,perth,paris} --medium | --taa    phase 4 and 5 FPV test
  --freestyle [--record]   fullscreen 780M FPV flight from Paris to Perth, Esc to exit
  --offscreen              after the Acro profile, render to a Vulkan texture without presentation
  --benchmark-rivoli       Radeon 780M benchmark under Wayland
  --benchmark-paris        Seine benchmark with the same settings
  --benchmark-perth --medium     Elizabeth Quay and the Swan River
  --benchmark-alpine --medium    alpine lake and course
F  modes   B  Sport   N  site   R  restart   L  lighting
C  camera (chase / FPV / cinema)   V  top-down / return
F5  weather   F6  Christmas lights (Medium and Standard)
Shift + M  music (L1 + R3 / LB + RS)   Shift + N  next track (L1 + L3 / LB + LS)
P  pause   H  HUD   M  mute   F9  FPS   F11  fullscreen   F12  screenshot   Esc  exit
)";
struct Options {
    bool medium = false, taa = false, paris = true, rivoli = false, demo = false, bench = false, eco = false;
    bool noel = false, alpine = false, acroBench = false, offscreen = false;
    bool freestyle = false, record = false;
    int site = 0;
    std::optional<LaunchSettings> configured;
    // Keep the original fixed benchmark comparable. A normal Standard
    // flight gets the same living world as Medium, without its 60 Hz cap.
    bool dynamicWorld() const {
        return configured ? configured->dynamicWorld() : acroBench || medium || (!bench && !eco);
    }
    Options(int argc, char **argv) {
        if ((argc == 2 || argc == 3) && std::string_view(argv[1]) == "--freestyle") {
            if (argc == 3 && std::string_view(argv[2]) != "--record")
                throw std::invalid_argument(usage);
            record = argc == 3;
            freestyle = bench = medium = taa = true;
            return;
        }
        if (argc == 2 && std::string_view(argv[1]) == "--configured") {
            const auto &s = configured.emplace(LaunchSettings::load());
            english = s.language == 1;
            if (!s.engine)
                throw std::runtime_error(tr("Configuration Vulkan invalide", "Invalid Vulkan configuration"));
            paris = s.map == 0;
            alpine = s.map == 2;
            rivoli = paris && s.activity == 2;
            demo = s.activity == 1 || rivoli;
            site = s.departure();
            medium = s.vkQuality == 1;
            eco = s.vkQuality == 0;
            taa = s.taa;
            return;
        }
        if ((argc == 3 || argc == 4) && std::string_view(argv[1]).starts_with("--benchmark-acro-")) {
            if (argc == 4 && std::string_view(argv[3]) != "--offscreen")
                throw std::invalid_argument(usage);
            offscreen = argc == 4;
            const std::string_view route(argv[1]), profile(argv[2]);
            alpine = route == "--benchmark-acro-alpine";
            paris = route == "--benchmark-acro-paris";
            medium = profile == "--medium";
            if ((!alpine && !paris && route != "--benchmark-acro-perth") || (!medium && profile != "--taa"))
                throw std::invalid_argument(usage);
            acroBench = bench = taa = true;
            return;
        }
        bool chosen = false;
        for (int i = 1; i < argc; ++i) {
            std::string_view a(argv[i]);
            if (a == "--demo") {
                demo = true;
                continue;
            }
            if (a == "--taa" || a == "--medium" || a == "--noel") {
                noel |= a == "--noel";
                medium |= a == "--medium" || noel;
                taa = true;
                continue;
            }
            if (a == "--eco") {
                eco = true;
                continue;
            }
            if (chosen)
                throw std::invalid_argument(usage);
            chosen = true;
            if (a == "--rivoli" || a == "--benchmark-rivoli" || a == "--benchmark-paris" ||
                a == "--benchmark-perth" || a == "--benchmark-alpine") {
                alpine = a == "--benchmark-alpine";
                paris = !alpine && a != "--benchmark-perth";
                rivoli = a == "--rivoli" || a == "--benchmark-rivoli";
                demo = true;
                bench = a != "--rivoli";
                site = rivoli ? 16 : 0;
            } else if (a == "--perth" || a == "--paris" || a == "--lac" || a == "--alpine") {
                alpine = a == "--lac" || a == "--alpine";
                paris = a == "--paris";
                if (i + 1 < argc && argv[i + 1][0] != '-') {
                    std::string_view value(argv[++i]);
                    auto [ptr, ec] = std::from_chars(value.begin(), value.end(), site);
                    if (ec != std::errc{} || ptr != value.end() || site <= 0 ||
                        site > int(alpine  ? alpineSites.size()
                                   : paris ? parisSites.size()
                                           : perthSites.size()))
                        throw std::invalid_argument(usage);
                    --site;
                }
            } else
                throw std::invalid_argument(usage);
        }
        if ((medium && eco) || (noel && bench) || (bench && !paris && !medium) ||
            (bench && argc != 2 && !(argc == 3 && taa)))
            throw std::invalid_argument(usage);
    }
};

inline std::string stamp() {
    return std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(
                              std::chrono::system_clock::now().time_since_epoch())
                              .count());
}

struct Display {
    SDL_Window *window = nullptr;
    SDL_GPUDevice *dev = nullptr;
    SDL_GPUTexture *offscreen = nullptr;
    static constexpr Uint32 testWidth = 1920, testHeight = 1200;
    bool claimed = false;
    SDL_GPUTextureFormat color{};
    std::string renderer, driver, video;
    void verify(bool bench) {
        auto props =
            requireGPU(SDL_GetGPUDeviceProperties(dev), tr("Identité du périphérique", "GPU identification"));
        std::string device = SDL_GetStringProperty(props, SDL_PROP_GPU_DEVICE_NAME_STRING, "");
        std::string vendor = SDL_GetStringProperty(props, SDL_PROP_GPU_DEVICE_DRIVER_NAME_STRING, "");
        const auto *name = SDL_GetGPUDeviceDriver(dev);
        if (!name || std::string_view(name) != "vulkan" || device.empty() || softwareRenderer(device) ||
            softwareRenderer(vendor))
            throw std::runtime_error(tr("Vulkan matériel requis • ", "Hardware Vulkan required • ") + device +
                                     " / " + vendor);
        if (!renderer.empty() && (device != renderer || vendor != driver))
            throw std::runtime_error(
                tr("Le périphérique actif a changé pendant le test", "GPU changed during the test"));
        renderer = device;
        driver = vendor;
        video = SDL_GetCurrentVideoDriver();
        std::cout << tr("Contrôle Vulkan • ", "Vulkan check • ") << video << " • " << renderer << " • "
                  << driver << std::endl;
        std::ifstream pin("local/benchmark-gpu.txt");
        std::string model;
        if (std::filesystem::exists("local/benchmark-gpu.txt") &&
            (!std::getline(pin, model) || model.empty()))
            throw std::runtime_error(
                tr("Fichier local/benchmark-gpu.txt invalide", "Invalid local/benchmark-gpu.txt file"));
        if (!benchmarkRendererAllowed(renderer, model))
            throw std::runtime_error(tr("Périphérique attendu • ", "Expected GPU • ") + model +
                                     tr(" • Vulkan a sélectionné ", " • Vulkan selected ") + renderer);
        if (bench &&
            (video != "wayland" || !radeon780MRenderer(renderer) ||
             (SDL_strcasecmp(driver.c_str(), "radv") && SDL_strcasecmp(driver.c_str(), "Mesa RADV"))))
            throw std::runtime_error("Mesure réservée à la Radeon 780M / RADV sous Wayland");
    }

    void init(bool bench, bool medium, bool fullscreen, bool renderOnly) {
        SDL_SetAppMetadata("IKAROS", nullptr, "io.github.Nide96.IKAROS");
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5, "1");
        SDL_SetHint(SDL_HINT_JOYSTICK_ENHANCED_REPORTS, "auto");
        requireGPU(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS), tr("SDL vidéo", "SDL video"));
        if (!bench) {
            if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD))
                std::cerr << SDL_GetError() << "\n";
            if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
                std::cerr << SDL_GetError() << "\n";
        }
        auto props =
            requireGPU(SDL_CreateProperties(), tr("Création du périphérique", "Creating GPU device"));
        SDL_SetStringProperty(props, SDL_PROP_GPU_DEVICE_CREATE_NAME_STRING, "vulkan");
        SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_SPIRV_BOOLEAN, true);
        SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_VULKAN_REQUIRE_HARDWARE_ACCELERATION_BOOLEAN,
                               true);
        SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_DEBUGMODE_BOOLEAN,
                               !bench && SDL_GetHintBoolean("IKAROS_GPU_DEBUG", false));
        dev = SDL_CreateGPUDeviceWithProperties(props);
        SDL_DestroyProperties(props);
        requireGPU(dev, tr("Création du périphérique SDL GPU / Vulkan", "Creating SDL GPU / Vulkan device"));
        verify(bench);
        if (renderOnly) {
            // Explicit Acro laboratory only. Same Vulkan device checks as
            // fullscreen. A missing window can never trigger this implicitly.
            SDL_GPUTextureCreateInfo ci{};
            ci.type = SDL_GPU_TEXTURETYPE_2D;
            ci.format = color = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
            ci.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
            ci.width = testWidth;
            ci.height = testHeight;
            ci.layer_count_or_depth = ci.num_levels = 1;
            offscreen = requireGPU(SDL_CreateGPUTexture(dev, &ci), "Cible de mesure hors écran");
            return;
        }
        SDL_Rect area{0, 0, 1680, 1050};
        SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &area);
        int width = std::clamp(int(std::min(area.w * .83, area.h * 1.38)), 800, 1600);
        window = requireGPU(
            SDL_CreateWindow("IKAROS • SDL GPU / Vulkan", width, width * 5 / 8,
                             SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_VULKAN |
                                 (fullscreen ? SDL_WINDOW_FULLSCREEN : 0)),
            tr("Fenêtre Vulkan", "Vulkan window"));
        SDL_SetWindowMinimumSize(window, 800, 500);
        claimed = requireGPU(SDL_ClaimWindowForGPUDevice(dev, window),
                             tr("Présentation Vulkan", "Vulkan presentation"));
        if (bench) {
            requireGPU(SDL_SetGPUSwapchainParameters(dev, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR,
                                                     SDL_GPU_PRESENTMODE_IMMEDIATE),
                       "Présentation immédiate");
        }
        if (medium && !bench && SDL_WindowSupportsGPUPresentMode(dev, window, SDL_GPU_PRESENTMODE_MAILBOX))
            requireGPU(SDL_SetGPUSwapchainParameters(dev, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR,
                                                     SDL_GPU_PRESENTMODE_MAILBOX),
                       tr("Présentation adaptative", "Adaptive presentation"));
        color = SDL_GetGPUSwapchainTextureFormat(dev, window);
        if (color != SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM && color != SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM)
            throw std::runtime_error(
                tr("Surface de présentation SDR non disponible", "SDR presentation surface unavailable"));
        if (bench) {
            // Wayland maps a surface on its first commit. A tiling compositor can
            // still assign the initial tiled extent before accepting fullscreen.
            const auto deadline = SDL_GetTicks() + 7000;
            Uint32 w = 0, h = 0;
            for (int i = 0;; ++i) {
                SDL_Event e;
                while (SDL_PollEvent(&e))
                    if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                        (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE))
                        throw std::runtime_error("Test annulé");
                auto *cmd = requireGPU(SDL_AcquireGPUCommandBuffer(dev), "Ouverture de la surface");
                SDL_GPUTexture *swap = nullptr;
                requireGPU(SDL_WaitAndAcquireGPUSwapchainTexture(cmd, window, &swap, &w, &h),
                           "Surface Wayland");
                if (swap) {
                    SDL_GPUColorTargetInfo clear{};
                    clear.texture = swap;
                    clear.clear_color = {.024f, .05f, .064f, 1};
                    clear.load_op = SDL_GPU_LOADOP_CLEAR;
                    clear.store_op = SDL_GPU_STOREOP_STORE;
                    auto *pass = requireGPU(SDL_BeginGPURenderPass(cmd, &clear, 1, nullptr), "Accueil");
                    SDL_EndGPURenderPass(pass);
                }
                requireGPU(SDL_SubmitGPUCommandBuffer(cmd), "Ouverture de la fenêtre");
                if (i == 0 || i == 10) {
                    requireGPU(SDL_SetWindowFullscreen(window, true), "Plein écran");
                    // A second output can own the initial surface. Request the
                    // already active 16:10 desktop, never switch display modes.
                    // The acquired swapchain extent remains authoritative.
                    if (i == 10 && (w != 1920 || h != 1200)) {
                        int count = 0;
                        auto *ids = SDL_GetDisplays(&count);
                        for (int j = 0; ids && j < count; ++j) {
                            const auto *mode = SDL_GetCurrentDisplayMode(ids[j]);
                            if (mode && std::lround(mode->w * mode->pixel_density) == 1920 &&
                                std::lround(mode->h * mode->pixel_density) == 1200) {
                                const int center = SDL_WINDOWPOS_CENTERED_DISPLAY(ids[j]);
                                SDL_SetWindowPosition(window, center, center);
                                break;
                            }
                        }
                        SDL_free(ids);
                    }
                    SDL_SyncWindow(window);
                } else if (swap && w == 1920 && h == 1200 &&
                           (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN))
                    break;
                if (SDL_GetTicks() > deadline)
                    throw std::runtime_error("Plein écran Wayland 1920 × 1200 indisponible, reçu " +
                                             std::to_string(w) + " × " + std::to_string(h));
                SDL_Delay(16);
            }
        }
    }
    ~Display() {
        if (offscreen)
            SDL_ReleaseGPUTexture(dev, offscreen);
        if (claimed)
            SDL_ReleaseWindowFromGPUDevice(dev, window);
        if (window)
            SDL_DestroyWindow(window);
        if (dev)
            SDL_DestroyGPUDevice(dev);
        SDL_Quit();
    }
};

struct Game {
    Display &d;
    Pilot pilot;
    Renderer draw;
    struct Timings {
        double record, wait, acquire;
    } lastCosts{};
    bool showFps = false;
    float fps = 0;
    Game(Display &display, const Options &options)
        : d(display),
          pilot(options.paris, options.site, options.demo, options.rivoli, options.dynamicWorld(), options.alpine),
          draw(d.dev, options.paris, d.color, options.eco, options.alpine) {
        draw.taa = options.taa;
        draw.medium = options.medium;
        HudLayout::fromLauncher = options.configured.has_value();
        if (options.configured) {
            const auto &s = *options.configured;
            pilot.configure(s);
            showFps = s.fps;
        } else if (options.noel) {
            pilot.lighting = 2;
            pilot.weather = options.paris || options.alpine ? 2 : 0;
        } else if (options.medium)
            pilot.weather = 3;
        if (options.bench && !draw.treeCompute())
            throw std::runtime_error("Le test nécessite la sélection GPU des arbres");
        draw.init();
        std::cout << "IKAROS " << version << " • SDL GPU / Vulkan • MSAA " << (1u << draw.samples) << "×"
                  << (draw.medium ? tr(" • Moyen dynamique • 60 FPS", " • Dynamic Medium • 60 FPS")
                                  : pilot.traffic ? " • Standard" : "")
                  << std::endl;
    }

    // Only screenshots and the untimed water check read back. The
    // swapchain is write-only, so use a separate colour target.
    void capture(SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *swap, Uint32 w, Uint32 h, const std::string &file,
                 bool clean, std::vector<Uint8> *water) {
        SDL_GPUTextureCreateInfo ci{};
        ci.type = SDL_GPU_TEXTURETYPE_2D;
        ci.format = d.color;
        ci.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
        ci.width = w;
        ci.height = h;
        ci.layer_count_or_depth = ci.num_levels = 1;
        auto *shot = requireGPU(SDL_CreateGPUTexture(d.dev, &ci), tr("Image témoin", "Screenshot target"));
        Transfer download(d.dev, size_t(w) * h * 4);
        draw.draw(cmd, shot, w, h, pilot, clean, showFps, fps);
        SDL_GPUBlitInfo blit{};
        blit.source = {shot, 0, 0, 0, 0, w, h};
        blit.destination = {swap, 0, 0, 0, 0, w, h};
        blit.load_op = SDL_GPU_LOADOP_DONT_CARE;
        SDL_BlitGPUTexture(cmd, &blit);
        SDL_GPUTextureRegion from{shot, 0, 0, 0, 0, 0, w, h, 1};
        SDL_GPUTextureTransferInfo to{download.buffer, 0, w, h};
        auto *copy = requireGPU(SDL_BeginGPUCopyPass(cmd), tr("Lecture de la capture", "Reading screenshot"));
        SDL_DownloadFromGPUTexture(copy, &from, &to);
        SDL_EndGPUCopyPass(copy);
        auto *fence = requireGPU(SDL_SubmitGPUCommandBufferAndAcquireFence(cmd),
                                 tr("Envoi de la capture", "Submitting screenshot"));
        bool ready = SDL_WaitForGPUFences(d.dev, true, &fence, 1);
        SDL_ReleaseGPUFence(d.dev, fence);
        SDL_ReleaseGPUTexture(d.dev, shot);
        requireGPU(ready, tr("Lecture de la capture", "Reading screenshot"));
        auto *bytes = requireGPU(SDL_MapGPUTransferBuffer(d.dev, download.buffer, false),
                                 tr("Pixels de la capture", "Screenshot pixels"));
        if (water) {
            const auto *pixels = static_cast<const Uint8 *>(bytes);
            const int r = d.color == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM ? 2 : 0;
            water->clear();
            for (unsigned y = h / 2; y < 7 * h / 8; y += 2)
                for (unsigned x = w / 8; x < 7 * w / 8; x += 2) {
                    const Uint8 *p = pixels + 4 * (y * w + x);
                    water->push_back(Uint8((54 * p[r] + 183 * p[1] + 19 * p[2 - r]) >> 8));
                }
            SDL_UnmapGPUTransferBuffer(d.dev, download.buffer);
            return;
        }
        // Some pipelines use alpha for motion rejection or coverage. PNGs
        // represent the opaque image seen on the SDR swapchain.
        for (size_t i = 3; i < size_t(w) * h * 4; i += 4)
            static_cast<Uint8 *>(bytes)[i] = 255;
        png_image img{};
        img.version = PNG_IMAGE_VERSION;
        img.width = w;
        img.height = h;
        img.format = d.color == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM ? PNG_FORMAT_BGRA : PNG_FORMAT_RGBA;
        bool written = png_image_write_to_file(&img, file.c_str(), false, bytes, 0, nullptr);
        SDL_UnmapGPUTransferBuffer(d.dev, download.buffer);
        png_image_free(&img);
        if (!written)
            throw std::runtime_error(tr("Impossible d’écrire ", "Could not write ") + file);
        std::cout << tr("Capture • ", "Screenshot • ") << file << std::endl;
    }
    bool frame(bool bench, const std::string &shot = {}, bool withHud = false, Uint64 start = 0,
               std::vector<Uint8> *water = nullptr, FlightCapture *record = nullptr) {
        auto *cmd = requireGPU(SDL_AcquireGPUCommandBuffer(d.dev), tr("Commandes Vulkan", "Vulkan commands"));
        SDL_GPUTexture *swap = d.offscreen;
        Uint32 w = Display::testWidth, h = Display::testHeight;
        Uint64 acquireTime = 0;
        if (!d.offscreen) {
            const auto waiting = SDL_GetTicksNS();
            requireGPU(SDL_WaitAndAcquireGPUSwapchainTexture(cmd, d.window, &swap, &w, &h),
                       tr("Surface de présentation", "Presentation surface"));
            acquireTime = SDL_GetTicksNS() - waiting;
        }
        if (!swap || !w || !h) {
            requireGPU(SDL_SubmitGPUCommandBuffer(cmd), "Suspension");
            return false;
        }
        if (bench && (w != 1920 || h != 1200)) {
            SDL_SubmitGPUCommandBuffer(cmd);
            throw std::runtime_error("Le test demande 1920 × 1200, reçu " + std::to_string(w) + " × " +
                                     std::to_string(h));
        }
        if (!shot.empty() || water)
            capture(cmd, swap, w, h, shot, bench && !withHud, water);
        else {
            draw.draw(cmd, record ? record->image : swap, w, h, pilot, bench, showFps, fps);
            if (record)
                record->copy(cmd, swap);
            if ((draw.medium && start) || d.offscreen) {
                // Finish one image before sampling input again. Keep the display
                // wait in the frame interval but out of the adaptation signal.
                auto *fence = requireGPU(SDL_SubmitGPUCommandBufferAndAcquireFence(cmd),
                                         tr("Image Vulkan", "Vulkan frame"));
                const auto issued = SDL_GetTicksNS();
                const bool ready = SDL_WaitForGPUFences(d.dev, true, &fence, 1);
                SDL_ReleaseGPUFence(d.dev, fence);
                requireGPU(ready, tr("Fin du rendu", "Waiting for rendering"));
                if (record)
                    record->send();
                const auto rendered = SDL_GetTicksNS();
                // Host intervals only. Queue execution can overlap recording.
                lastCosts = {double(issued - start - acquireTime) * 1.e-6,
                             double(rendered - issued) * 1.e-6, double(acquireTime) * 1.e-6};
                if (!draw.medium || !start)
                    return true;
                if (!pilot.paused && rendered >= start + acquireTime)
                    draw.budget.observe(double(rendered - start - acquireTime) * 1.e-6);
                if (auto ns = Budget::delay(start, rendered))
                    SDL_DelayPrecise(ns);
            } else {
                requireGPU(SDL_SubmitGPUCommandBuffer(cmd), tr("Image Vulkan", "Vulkan frame"));
                if (bench && start)
                    lastCosts = {double(SDL_GetTicksNS() - start - acquireTime) * 1.e-6, 0.,
                                 double(acquireTime) * 1.e-6};
            }
        }
        return true;
    }
    void play(bool &starting) {
        if (!HudLayout::fromLauncher)
            std::cout << tr(usage, englishUsage);
        Uint64 prev = SDL_GetTicksNS();
        double period = 0;
        int n = 0;
        std::string file;
        while (!pilot.quit) {
            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                    if (e.key.key == SDLK_T) {
                        draw.taa = !draw.taa;
                        SDL_SetWindowTitle(d.window, draw.taa ? "IKAROS • SDL GPU / Vulkan • TAA"
                                                              : "IKAROS • SDL GPU / Vulkan");
                    }
                    if (e.key.key == SDLK_F11)
                        SDL_SetWindowFullscreen(d.window,
                                                !(SDL_GetWindowFlags(d.window) & SDL_WINDOW_FULLSCREEN));
                    if (e.key.key == SDLK_F9)
                        showFps = !showFps;
                    if (e.key.key == SDLK_F12)
                        file = "captures/sdlgpu-vol-" + stamp() + ".png";
                }
                pilot.event(e);
            }
            if (pilot.quit)
                break;
            Uint64 now = SDL_GetTicksNS();
            double dt = double(now - prev) * 1.e-9;
            prev = now;
            pilot.advance(dt);
            if (frame(false, file, false, now)) {
                starting = false;
                file.clear();
                period += dt;
                ++n;
                if (period > .45) {
                    fps = float(n / period);
                    period = 0;
                    n = 0;
                }
            } else
                SDL_Delay(20);
        }
    }

    // Matched animation times at a fixed camera, outside every timed interval.
    // The second difference rejects constant motion and isolates rapid changes.
    void waterStability(const std::string &id) {
        std::ofstream out("runs/reflets-" + id + ".csv");
        out << "taa,frame,samples,mean_abs_delta,mean_abs_second_delta,second_delta_over_16\n";
        const double start = pilot.f.flying;
        std::vector<Uint8> a, b, now;
        for (bool filter : {false, true}) {
            draw.taa = filter;
            for (int i = 0; i < 30; ++i) {
                pilot.f.flying = start + i / 60.;
                if (!frame(true, {}, false, 0, &now) || now.empty())
                    throw std::runtime_error("Lecture de la surface indisponible");
                if (i >= 6) {
                    uint64_t delta = 0, second = 0, jumps = 0;
                    for (size_t j = 0; j < now.size(); ++j) {
                        delta += std::abs(int(now[j]) - b[j]);
                        const int d = std::abs(int(now[j]) - 2 * b[j] + a[j]);
                        second += d;
                        jumps += d > 16;
                    }
                    out << filter << ',' << i << ',' << now.size() << ',' << double(delta) / now.size()
                        << ',' << double(second) / now.size() << ',' << jumps << '\n';
                }
                a.swap(b);
                b.swap(now);
            }
        }
        pilot.f.flying = start;
        draw.taa = false;
        if (!out.flush())
            throw std::runtime_error("Écriture du contrôle des reflets impossible");
    }

    // Separate from the 30 s route, including TAA counters and adaptive cost.
    // First isolate the rotor contribution on a locked camera, then descend
    // in FPV with the entire lower part of the frame occupied by water.
    void checkWater(const std::string &id, bool withTaa, const auto &active) {
        const auto previous = draw.budget;
        pilot.weather = 0;
        pilot.lighting = 1;
        pilot.route(11.);
        auto &f = pilot.f;
        const V at(f.a.p.x, 0., f.a.p.z);
        const double hover = f.c.maxRPM * std::sqrt(gravity * f.c.totalMass() / (4. * f.c.maxN));
        const auto motors = [&](double rpm) { f.rpm.fill(f.a.rpm = rpm); };
        const auto still = [&](const char *name) {
            if (!frame(true, "captures/" + id + name + ".png"))
                throw std::runtime_error("Vue de l’eau indisponible");
        };
        draw.taa = false;
        f.wind = V(0);
        f.a = {};
        f.a.p = at + .55 * up;
        pilot.eye = F(at) + F(0, 1.16, 1.87);
        pilot.dir = glm::normalize(F(0, -.48, -1));
        pilot.vertical = F(up);
        pilot.fov = 58.f;
        motors(0.);
        still("-eau-calme");
        waterStability(id);
        motors(hover);
        still("-eau");
        f.a.p.y = 1.15;
        pilot.lookDown(true);
        still("-eau-verticale");
        pilot.lookDown(false);
        pilot.vertical = F(up);
        draw.taa = withTaa;
        struct Point {
            double height, intensity, ms, work;
        };
        std::array<Point, 150> points{};
        auto pose = [&](double t) {
            f.flying = 11. + t;
            f.a.p = at + (3.6 - 3.28 * sm(0., 1.8, t)) * up + t * ahead;
            f.a.v = ahead;
            pilot.eye = F(f.a.p) + .101f * F(ahead) + .012f * F(up);
            pilot.dir = glm::normalize(F(0, -.38, -1));
            pilot.fov = 79.f;
        };
        for (;;) {
            while (!active())
                SDL_Delay(80);
            pose(0.);
            for (int i = 0; i < 8; ++i)
                if (!frame(true))
                    throw std::runtime_error("Survol de l’eau indisponible");
            requireGPU(SDL_WaitForGPUIdle(d.dev), "Préparation du survol");
            draw.budget = {};
            Uint64 prev = SDL_GetTicksNS();
            size_t i = 0;
            while (i < points.size() && active()) {
                pose(double(i) / 60.);
                if (!frame(true, {}, false, prev))
                    break;
                const Uint64 now = SDL_GetTicksNS();
                points[i++] = {f.a.p.y, draw.washIntensity(), (now - prev) * 1.e-6, draw.budget.lastMs};
                prev = now;
            }
            if (i == points.size())
                break;
        }
        if (points.front().intensity != 0. || points.back().intensity < .5)
            throw std::runtime_error("Souffle des hélices incohérent pendant la descente");
        still("-eau-fpv");
        draw.budget = previous;
        draw.taa = false;
        std::ofstream csv("runs/eau-" + id + ".csv");
        csv << std::setprecision(12) << "frame,height_m,intensity,ms,work_ms\n";
        size_t i = 0;
        for (auto &p : points)
            csv << i++ << ',' << p.height << ',' << p.intensity << ',' << p.ms << ',' << p.work << '\n';
        if (!csv.flush())
            throw std::runtime_error("Écriture du survol impossible");
    }

    // Sample all four views over the same five seconds of flight. Keep the
    // switch, warm-up, screenshots and measurements out of the FPV results.
    void checkCameras(const std::string &id, bool withTaa, const auto &active) {
        const auto budget = draw.budget;
        const double t = pilot.alpine() ? 6. : pilot.rivoli() ? 10. : pilot.f.paris ? 22. : 8.;
        pilot.lighting = 1;
        pilot.weather = 0;
        draw.taa = withTaa;
        std::ofstream out("runs/cameras-" + id + ".csv");
        out << std::setprecision(10) << "camera,frame,ms,work_ms,scale_pct,quality,reflection_pct\n";
        struct Sample {
            double ms, work;
            int scale, quality, reflection;
        };
        constexpr const char *names[]{"poursuite", "fpv", "cinema", "verticale"};
        for (int view : {1, 0, 2, LaunchSettings::topDown}) {
            const char *name = names[view];
            std::array<Sample, 300> samples;
            for (;;) {
                while (!active())
                    SDL_Delay(80);
                pilot.route(t);
                pilot.selectCamera(view);
                for (int i = 0; i < 10; ++i) {
                    pilot.route(t + i / 60.);
                    if (!frame(true))
                        throw std::runtime_error("Préparation de la caméra indisponible");
                }
                requireGPU(SDL_WaitForGPUIdle(d.dev), "Préparation des caméras");
                draw.budget = {};
                Uint64 prev = SDL_GetTicksNS();
                size_t i = 0;
                while (i < samples.size() && active()) {
                    pilot.route(t + (i + 10) / 60.);
                    const int quality = draw.budget.level;
                    if (!frame(true, {}, false, prev))
                        break;
                    Uint64 now = SDL_GetTicksNS();
                    samples[i++] = {(now - prev) * 1.e-6, draw.budget.lastMs,
                                    draw.renderPercent(), quality, draw.reflectionPercent()};
                    prev = now;
                }
                if (i == samples.size())
                    break;
            }
            if (pilot.viewId() != (view == LaunchSettings::topDown ? 4 : view) ||
                ((view == 0 || view == 2) && !pilot.external()) ||
                !frame(true, "captures/" + id + "-" + name + ".png", true))
                throw std::runtime_error("Caméra de contrôle indisponible");
            for (size_t i = 0; i < samples.size(); ++i)
                out << name << ',' << i << ',' << samples[i].ms << ',' << samples[i].work << ','
                    << samples[i].scale << ',' << samples[i].quality << ',' << samples[i].reflection << '\n';
        }
        pilot.selectCamera(1);
        // Exercise the fallback even on a fast device. This fixed-pose check
        // is deliberately outside both the timed lap and the camera CSV.
        pilot.route(t);
        draw.budget = {};
        for (int stage : {1, 2, 0}) {
            draw.budget.resolution.stage = stage;
            const auto suffix = stage == 1 ? "-reflet90" : stage == 2 ? "-scene90" : "-scene100";
            if (!frame(true) || !frame(true, "captures/" + id + suffix + ".png", true) ||
                draw.renderPercent() != (stage == 2 ? 90 : 100) ||
                draw.reflectionPercent() != (stage ? 90 : 100))
                throw std::runtime_error("Contrôle des résolutions indisponible");
        }
        draw.budget = budget;
        draw.taa = false;
        if (!out.flush())
            throw std::runtime_error("Écriture des mesures des caméras impossible");
    }

    void benchmark() {
        const bool paris = pilot.f.paris, alpine = pilot.alpine(), perth = !paris && !alpine;
        const char *route = alpine ? "alpine-" : perth ? "perth-" : pilot.rivoli() ? "rivoli-" : "paris-";
        std::string id = std::string("sdlgpu-") + route + stamp();
        if (draw.samples != SDL_GPU_SAMPLECOUNT_4)
            throw std::runtime_error("MSAA 4× indisponible");
        std::vector<double> times;
        times.reserve(8000);
        struct Sample {
            double work;
            int tier;
            F2 sky;
            Renderer::TileStats tiles;
            Timings costs;
            int scale, reflection;
            unsigned cars, vans, festive, walkers, birds, boats;
        };
        std::vector<Sample> samples;
        samples.reserve(2000);
        auto active = [&] {
            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                    (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE))
                    throw std::runtime_error("Test annulé, aucun rapport incomplet enregistré");
            }
            return SDL_GetKeyboardFocus() == d.window &&
                   !(SDL_GetWindowFlags(d.window) & SDL_WINDOW_MINIMIZED);
        };
        auto warm = [&](double t, const std::string &file = {}, bool hud = false) {
            pilot.route(t);
            if (!frame(true, file, hud))
                throw std::runtime_error("Surface de mesure indisponible");
        };
        const bool withTaa = draw.taa;
        uint64_t beforeTemporal = 0;
        // Fixed weather on the two reference shots, independently of the timed forecast.
        pilot.weather = pilot.rivoli() || perth ? 1 : 2;
        warm(pilot.rivoli() ? 12. : 5., "captures/" + id + "-meteo.png", true);
        pilot.weather = 0;
        warm(pilot.rivoli() ? 7. : 24., "captures/" + id + ".png");
        pilot.weather = draw.medium ? 3 : 0;
        for (;;) {
            while (!active())
                SDL_Delay(80);
            for (double t : {0., 7., 16., 24.})
                warm(t);
            if (perth)
                warm(28.);
            warm(0.);
            requireGPU(SDL_WaitForGPUIdle(d.dev), "Fin de la chauffe");
            draw.budget = {};
            times.clear();
            samples.clear();
            beforeTemporal = draw.temporalCount();
            Uint64 start = SDL_GetTicksNS(), prev = start;
            while (prev - start < 30000000000ull && active()) {
                pilot.route(double(prev - start) * 1.e-9);
                int tier = draw.budget.level;
                if (!frame(true, {}, false, prev))
                    break;
                if (draw.medium) {
                    const auto activity = draw.activity();
                    samples.push_back({draw.budget.lastMs, tier, draw.climate, draw.tiles, lastCosts,
                                       draw.renderPercent(), draw.reflectionPercent(), activity.cars,
                                       activity.vans, activity.festive, activity.walkers, activity.birds,
                                       activity.boats});
                }
                auto now = SDL_GetTicksNS();
                times.push_back(double(now - prev) * 1.e-6);
                prev = now;
            }
            // Account for work still in flight at the end of the sequence.
            requireGPU(SDL_WaitForGPUIdle(d.dev), "Fin du trajet");
            if (prev - start >= 30000000000ull) {
                times.back() += double(SDL_GetTicksNS() - prev) * 1.e-6;
                break;
            }
        }
        // Isolate a matched pair from a moving camera trajectory after the
        // final interval. Reset history, even when timing with TAA enabled.
        const auto count = draw.temporalCount() - beforeTemporal;
        pilot.weather = 0;
        draw.taa = false;
        const double pose = pilot.rivoli() ? 11. : 23.;
        const std::string path = "captures/" + id;
        warm(pose, path + "-brut.png");
        draw.taa = true;
        const auto sampled = draw.temporalCount();
        for (int i = 8; i >= 0; --i)
            warm(pose - i / 60., i == 0 ? path + "-taa.png" : std::string{});
        draw.taa = false;
        const auto temporalSample = draw.temporalCount() - sampled;
        if (temporalSample != 8)
            throw std::runtime_error("Historique temporel incomplet");
        if (draw.medium) {
            // Reference views are outside the timed interval. For the two new
            // maps include a close pass at water level and a landmark at dusk.
            auto detail = [&](F eye, F target, float fov, const std::string &name) {
                pilot.route(0.);
                pilot.eye = eye;
                pilot.dir = glm::normalize(target - eye);
                pilot.vertical = F(0, 1, 0);
                pilot.fov = fov;
                if (!frame(true, path + name + ".png"))
                    throw std::runtime_error("Capture de détail indisponible");
            };
            pilot.lighting = 2;
            pilot.weather = 1;
            warm(pilot.rivoli() ? 17.45 : 23., path + "-bleu.png");
            if (perth)
                warm(27.5, path + "-rue.png");
            pilot.lighting = 1;
            pilot.weather = 0;
            if (perth) {
                detail({-12, 6, 8}, {20, 2, -26}, 51.f, "-vie");
                detail({5, 6, -113}, {18, 4, -123}, 58.f, "-quai");
                // Look along the closest active lane in each outlying district.
                // Sample after timing so a teleport cannot inflate route costs.
                for (size_t site = 1; site < perthSites.size(); ++site) {
                    F origin(perthSites[site].probe);
                    origin.y = 0;
                    ParisTraffic::Pose nearest{};
                    float best = 400.f * 400.f;
                    perthTraffic().visit(origin, 0., 400.f, [&](const auto &car, float d2) {
                        if (!car.parked && d2 < best) {
                            nearest = car;
                            best = d2;
                        }
                    });
                    if (best < 400.f * 400.f) {
                        const F eye = nearest.position - nearest.axis * 12.f + F(0, 7, 0);
                        detail(eye, nearest.position + nearest.axis * 4.f, 63.f,
                               "-quartier-" + std::to_string(site + 1));
                    }
                }
            } else if (alpine) {
                detail({-13, 2.4, -47}, {-19, .45, -54}, 46.f, "-vie");
                warm(1., path + "-anneau.png");
            } else
                warm(pilot.rivoli() ? 18.4 : 11., path + "-vie.png");
            pilot.lighting = 2;
            pilot.weather = perth ? 0 : 2;
            if (perth)
                detail({69, 7.6, -63}, {73, 6.7, -84}, 57.f, "-noel");
            else {
                warm(pilot.rivoli() ? 12.8 : alpine ? 7.30 : 23., path + "-noel.png");
                if (alpine)
                    detail({8, 4, -72}, {27, 5, -87}, 57.f, "-chalet");
            }
            if (paris && !pilot.rivoli()) {
                // A separate snow pass at blue hour. Never add these intervals
                // to the established daylight route or its TAA counters.
                const auto daylightBudget = draw.budget;
                struct FlightSample {
                    const char *place;
                    unsigned frame, triangles;
                    int tier;
                    double interval, work;
                };
                std::vector<FlightSample> flights;
                flights.reserve(780);
                draw.taa = withTaa;
                auto flyby = [&](const char *name, F eye, F target, float fov) {
                    const F side = glm::normalize(glm::cross(target - eye, U));
                    auto poseAt = [&](float t) {
                        pilot.eye = eye + (t - 2.f) * 2.4f * side;
                        pilot.dir = glm::normalize(target - pilot.eye);
                        pilot.vertical = glm::normalize(U - pilot.dir * glm::dot(U, pilot.dir));
                        pilot.fov = fov;
                        pilot.f.flying = 21. + t;
                    };
                    // Weather, cars and pedestrians are animated throughout.
                    auto from = flights.size();
                    do {
                        while (!active())
                            SDL_Delay(80);
                        flights.resize(from);
                        poseAt(0.f);
                        for (int i = 0; i < 6; ++i)
                            if (!frame(true))
                                throw std::runtime_error("Vue de contrôle indisponible");
                        requireGPU(SDL_WaitForGPUIdle(d.dev), "Préparation de la vue de contrôle");
                        draw.budget = {};
                        Uint64 begin = SDL_GetTicksNS(), prev = begin;
                        while (prev - begin < 4000000000ull && active()) {
                            poseAt(float(double(prev - begin) * 1.e-9));
                            const int tier = draw.budget.level;
                            if (!frame(true, {}, false, prev))
                                break;
                            const Uint64 now = SDL_GetTicksNS();
                            flights.push_back({name, unsigned(flights.size() - from), draw.activity().festive,
                                               tier, double(now - prev) * 1.e-6, draw.budget.lastMs});
                            prev = now;
                        }
                        if (prev - begin >= 4000000000ull)
                            break;
                    } while (true);
                    poseAt(2.f);
                    if (!frame(true, path + "-" + name + ".png"))
                        throw std::runtime_error("Capture de contrôle indisponible");
                };
                auto writeFlights = [&](const char *prefix) {
                    std::ofstream extra("runs/" + std::string(prefix) + id + ".csv");
                    extra << "site,frame,ms,work_ms,quality,holiday_triangles\n" << std::setprecision(12);
                    for (auto s : flights)
                        extra << s.place << ',' << s.frame << ',' << s.interval << ',' << s.work << ','
                              << s.tier << ',' << s.triangles << '\n';
                    if (!extra.flush())
                        throw std::runtime_error("Écriture des vols de contrôle impossible");
                    flights.clear();
                };
                flyby("montmartre", {3926, 105, -3190}, {3927, 123, -3255}, 61.f);
                flyby("bastille", {5762, 25, 488}, {5820, 35, 463}, 65.f);
                flyby("illuminations", {3144, 12, -1381}, {3153, 13, -1401}, 72.f);
                writeFlights("noel-");
                // Match the exact path in leaf and bare, with a second
                // longer perspective for the rows along the avenue.
                pilot.lighting = 1;
                auto garden = [&](const char *name) {
                    flyby(name, {2897, 10, -805}, {2878, 10, -793}, 55.f);
                };
                garden("tuileries-neige");
                pilot.weather = 0;
                garden("tuileries");
                flyby("champs", {535, 35, -1815}, {392, 45, -1881}, 56.f);
                writeFlights("arbres-");
                draw.taa = false;
                draw.budget = daylightBudget;
            }
            if (!pilot.rivoli())
                checkWater(id, withTaa, active);
            checkCameras(id, withTaa, active);
        }
        d.verify(true);
        std::vector<double> sorted = times;
        std::sort(sorted.begin(), sorted.end());
        auto tail = (times.size() + 99) / 100;
        double total = std::accumulate(times.begin(), times.end(), 0.);
        double slow = std::accumulate(sorted.end() - tail, sorted.end(), 0.);
        std::string out = "runs/" + id;
        std::ofstream csv(out + ".csv");
        csv << std::setprecision(12) << "frame,ms";
        if (draw.medium)
            csv << ",work_ms,quality,rain,snow,tiles_uploaded,tiles_reused,tiles_staged"
                   ",record_ms,wait_ms,acquire_ms,scale_pct,reflection_pct,blocks_direct,blocks_staged"
                   ",shadow_staged,shadow_reused,cars_near,vans_near,holiday_triangles";
        if (draw.medium && !paris)
            csv << ",walkers,birds,boats";
        csv << '\n';
        for (size_t i = 0; i < times.size(); ++i) {
            csv << i << ',' << times[i];
            if (draw.medium) {
                const auto &s = samples.at(i);
                csv << ',' << s.work << ',' << s.tier << ',' << s.sky.x << ',' << s.sky.y << ','
                    << s.tiles.uploaded << ',' << s.tiles.reused << ',' << s.tiles.staged << ','
                    << s.costs.record << ',' << s.costs.wait << ',' << s.costs.acquire << ',' << s.scale << ','
                    << s.reflection << ',' << s.tiles.directBlocks << ',' << s.tiles.stagedBlocks << ','
                    << s.tiles.shadowStaged << ',' << s.tiles.shadowReused << ',' << s.cars << ','
                    << s.vans << ',' << s.festive;
                if (!paris)
                    csv << ',' << s.walkers << ',' << s.birds << ',' << s.boats;
            }
            csv << '\n';
        }
        std::ofstream report(out + ".txt");
        report
            << std::fixed << std::setprecision(5) << "IKAROS = " << version
            << "\nAPI = vulkan\nRenderer = " << d.renderer << "\nDriver = " << d.driver
            << "\nVideo driver = " << d.video
            << "\nWindow = 1920 x 1200\nInternal = 1920 x 1200\nReflection = 1920 x 1200\nMSAA = 4\n"
               "Lighting = 1\nWeather = "
            << (draw.medium ? "variable" : "clear") << "\nTemporal AA = " << (withTaa ? "on" : "off")
            << "\nTemporal frames = " << count
            << "\nSwap interval = 0\nPresent = immediate\n"
               "Tree culling = compute\nWeather simulation = compute\nOcclusion = depth\nTemporal sample = "
            << temporalSample << "\nTiming = CPU frame intervals, final queue drained\nMap = "
            << (alpine           ? "Lac alpin (IKL1)"
                : perth          ? "Perth / Elizabeth Quay (IKQ1)"
                : pilot.rivoli() ? "Paris / Rivoli (IKF1)"
                                 : "Paris / Seine (IKP2)")
            << "\nFrames = " << times.size() << "\nMean FPS = " << 1000. * times.size() / total
            << "\n1% low FPS = " << 1000. * tail / slow
            << "\np99 ms = " << sorted[size_t(.99 * (times.size() - 1))] << "\nWorst ms = " << sorted.back()
            << "\n";
        if (draw.medium) {
            int scale = 100, reflection = 100, resets = 0, previous = 100;
            for (const auto &sample : samples) {
                scale = std::min(scale, sample.scale);
                reflection = std::min(reflection, sample.reflection);
                resets += sample.scale != previous;
                previous = sample.scale;
            }
            report << "Render scale min = " << scale << "\nReflection scale min = " << reflection
                   << "\nResolution resets = " << resets << "\n";
            report << "Profile = medium\nFrame cap = 60\nOptimizations = adaptive\nCamera frames = 300\n"
                   << (paris    ? "Dynamic city = on\nParis activity = winter\n"
                       : alpine ? "Dynamic scene = on\nScene activity = alpine\n"
                                : "Dynamic scene = on\nScene activity = quay\n")
                   << "Adaptive changes = " << draw.budget.changes
                   << "\nQuality min = " << draw.budget.minimum << "\nQuality max = " << draw.budget.maximum
                   << "\n";
        }
        if (!csv.flush() || !report.flush())
            throw std::runtime_error("Écriture du rapport impossible");
        std::cout << "Rapport • " << out << ".txt" << std::endl;
    }
};
} // namespace ik::gpu

int main(int argc, char **argv) try {
    using namespace ik::gpu;
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        std::cout << usage;
        return 0;
    }
    Options options(argc, argv);
    std::filesystem::create_directories("runs");
    std::filesystem::create_directories("captures");
    // Only the launcher's Auto path may recover before the first frame.
    // Once airborne, a second process would silently reset the flight.
    bool starting = options.configured && options.configured->renderer == ik::LaunchSettings::automatic;
    try {
        std::vector<ik::freestyle::Sample> course;
        if (options.freestyle)
            course = ik::freestyle::Course().run();
        const auto flightId = options.freestyle ? stamp() : std::string{};
        std::optional<FlightMovie> movie;
        if (options.record)
            movie.emplace(flightId, course);
        Display d;
        d.init(options.bench, options.medium, options.configured && options.configured->fullscreen,
               options.offscreen);
        Game game(d, options);
        if (options.freestyle) {
            auto next = options;
            next.paris = false;
            auto perth = std::make_unique<Game>(d, next);
            flyFreestyle(game, *perth, course, flightId, version, movie ? &*movie : nullptr);
        } else if (options.acroBench)
            benchmarkAcro(game, stamp(), version);
        else if (options.bench)
            game.benchmark();
        else {
            game.play(starting);
            if (options.configured && !options.configured->rememberCamera(game.pilot.cameraPreference()))
                std::cerr << "IKAROS • " << ik::tr("Impossible de mémoriser la caméra", "Could not save camera")
                          << '\n';
        }
    } catch (const std::exception &e) {
        if (!starting)
            throw;
        std::cerr << "IKAROS • Vulkan • " << e.what() << '\n';
        return ik::LaunchSettings::startupFailure;
    }
    return 0;
} catch (const std::exception &e) {
    std::cerr << "IKAROS • " << e.what() << "\n";
    return 1;
}
