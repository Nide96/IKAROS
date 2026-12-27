// Optional window used by jouer.sh before the first menu frame. Only
// a decoded texture and a CPU progress strip. Never start the flight engine.
#include "prepare_view.hpp"
#include "prologue.hpp"
#include <cerrno>
#include <poll.h>
#include <unistd.h>

namespace {
using namespace ik::menu;
struct Reader {
    Preparation state;
    std::string partial;
    bool changed = true;

    bool pollInput(int timeout) {
        pollfd input{STDIN_FILENO, POLLIN, 0};
        const int ready = poll(&input, 1, timeout);
        if (ready <= 0)
            return ready == 0 || errno == EINTR;
        if (input.revents & (POLLERR | POLLHUP | POLLNVAL))
            return false;
        char buf[512];
        ssize_t size = read(STDIN_FILENO, buf, sizeof buf);
        if (size <= 0)
            return size < 0 && errno == EINTR;
        for (auto c : std::string_view(buf, size_t(size))) {
            if (c == '\n') {
                changed |= state.receive(partial);
                partial.clear();
            } else if (partial.size() < 64)
                partial += c;
        }
        return true;
    }
};

struct Presentation {
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    SDL_Texture *card = nullptr;
    ~Presentation() {
        SDL_DestroyTexture(card);
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
    }
    bool upload(const Canvas &c) {
        if (!card || card->w != c.width || card->h != c.height) {
            SDL_DestroyTexture(card);
            card = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, c.width,
                                     c.height);
        }
        return card && SDL_UpdateTexture(card, nullptr, c.pixels.data(), c.width * sizeof(Color));
    }
    bool present(const Canvas &c) {
        return upload(c) && SDL_RenderTexture(renderer, card, nullptr, nullptr) &&
               SDL_RenderPresent(renderer);
    }
    bool strip(cinema::Player &show, Canvas &c, bool change) {
        int w = 0, h = 0;
        if (!SDL_GetRenderOutputSize(renderer, &w, &h) || !w || !h)
            return false;
        const float bar = float(std::min(w / 15, h / 6));
        SDL_FRect dst{0, h - bar, float(w), bar};
        if (change || !card) {
            c.makeOpaque();
            if (!upload(c))
                return false;
        }
        return show.paint(renderer, int(bar)) && SDL_RenderTexture(renderer, card, nullptr, &dst) &&
               SDL_RenderPresent(renderer);
    }
};
void status(Canvas &c, const Preparation &p, bool en) {
    auto message = en ? "Checking configuration" : "Vérification de la configuration";
    if (p.step == Preparation::Build) {
        message = en ? "Checking game files" : "Vérification des fichiers du jeu";
        if (p.task == Preparation::Shaders)
            message = en ? "Building Vulkan shaders" : "Compilation des shaders Vulkan";
        if (p.task == Preparation::Assets)
            message = en ? "Preparing map caches" : "Préparation des caches de carte";
        if (p.task == Preparation::Simulator)
            message = en ? "Building the simulator" : "Compilation du simulateur";
    }
    if (p.step == Preparation::Retry)
        message = en ? "Preparing OpenGL fallback" : "Passage à OpenGL";
    if (p.step == Preparation::Menu)
        message = en ? "Opening launcher" : "Ouverture du lanceur";
    c.box({0, 0, c.w, c.h}, 0x091622);
    c.label(message, 24, 39, 19, text, Bold, 0, 0, 460);
    if (p.total) {
        c.label(std::to_string(p.done) + " / " + std::to_string(p.total), 534, 39, 17, mint, Mono, .5f, 0,
                120);
        c.box({0, 61, c.w * p.done / p.total, 3}, mint);
    }
    c.label(en ? "Skip   Esc / Space  ·  B / Circle  ·  Click"
               : "Passer   Échap / Espace  ·  Rond / B  ·  Clic",
            936, 39, 15, muted, Bold, 1, 0, 327);
}
} // namespace

int main() try {
    Reader reader;
    // A fast build can hand off the pipe without initialising SDL or making noise.
    const auto limit = SDL_GetTicks() + 390;
    while (SDL_GetTicks() < limit) {
        if (!reader.pollInput(15))
            return 0;
        if (reader.state.step == Preparation::Menu)
            return 0;
    }
    SDL_SetAppMetadata("IKAROS", nullptr, "io.github.Nide96.IKAROS");
    if (!SDL_Init(SDL_INIT_VIDEO))
        return 1;
    Presentation out;
    auto config = ik::LaunchSettings::load();
    Artwork art(config.map);
    if (!reader.pollInput(0) || reader.state.step == Preparation::Menu)
        return 0;
    bool movie = filmAuto();
    constexpr auto flags = SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_BORDERLESS;
    // Reserve room below the 16:9 picture for the progress strip, even on smaller displays.
    int width = 1280;
    SDL_Rect bounds{};
    if (movie && SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &bounds) && bounds.w > 0 && bounds.h > 0)
        width = std::max(16, std::min({width, bounds.w, bounds.h * 240 / 151}) / 16 * 16);
    const int height = width * 9 / 16 + width / 15;
    if (!SDL_CreateWindowAndRenderer("IKAROS", movie ? width : 740, movie ? height : 392, flags, &out.window,
                                     &out.renderer))
        return 1;
    cinema::trace(out.renderer, "prepare");
    std::unique_ptr<cinema::Player> show;
    SDL_Gamepad *pad = nullptr;
    auto findPad = [&] {
        if (!pad) {
            int n = 0;
            auto *ids = SDL_GetGamepads(&n);
            for (int i = 0; i < n && !pad; ++i)
                pad = SDL_OpenGamepad(ids[i]);
            SDL_free(ids);
        }
    };
    if (movie) {
        show = std::make_unique<cinema::Player>();
        movie = show->open(out.renderer, config);
        if (movie && SDL_InitSubSystem(SDL_INIT_GAMEPAD))
            findPad();
    }
    Canvas band(art, 960, 64);
    band.scale = 1;
    band.w = 960;
    band.h = 64;
    std::unique_ptr<PreparationCard> card;
    uint64_t refresh = 0;
    bool shown = false, shadersShown = false;
    if (!movie)
        SDL_SetWindowFocusable(out.window, false);
    auto stop = [&] {
        movie = false;
        if (show)
            show->hush();
        show.reset();
        if (pad)
            SDL_CloseGamepad(pad);
        pad = nullptr;
        reader.changed = true;
        SDL_SetWindowFocusable(out.window, false);
        SDL_SetWindowSize(out.window, 740, 392);
    };
    if (!movie && show)
        stop();
    while (reader.pollInput(!shown ? 0 : movie ? show->delay() : 42)) {
        SDL_Event e{};
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
                return 1;
            if (movie && e.type == SDL_EVENT_GAMEPAD_ADDED)
                findPad();
            if (movie && e.type == SDL_EVENT_GAMEPAD_REMOVED && pad && !SDL_GamepadConnected(pad)) {
                SDL_CloseGamepad(pad);
                pad = nullptr;
                findPad();
            }
            if (movie && cinema::skip(e))
                stop();
            if (e.type == SDL_EVENT_RENDER_DEVICE_RESET) {
                if (movie)
                    stop();
                SDL_DestroyTexture(out.card);
                out.card = nullptr;
                reader.changed = true;
            }
            if (e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
                card.reset();
            if (e.type == SDL_EVENT_WINDOW_EXPOSED)
                reader.changed = true;
        }
        if (!reader.pollInput(0) || (!shown && reader.state.step == Preparation::Menu))
            break;
        const auto now = SDL_GetTicks();
        if (movie) {
            if (reader.state.step == Preparation::Menu)
                show->hush();
            auto frame = show->tick(out.renderer, config, true);
            if (frame == cinema::Waiting)
                continue;
            if (reader.changed)
                status(band, reader.state, config.language);
            if (frame != cinema::Frame || !out.strip(*show, band, reader.changed)) {
                if (cinema::diagnostic())
                    std::cerr << "FirstFlight playback failed" << std::endl;
                stop();
            } else if (cinema::diagnostic() && !shadersShown && reader.state.task == Preparation::Shaders) {
                int w = 0, h = 0;
                SDL_GetRenderOutputSize(out.renderer, &w, &h);
                auto picture = cinema::fit(w, h - std::min(w / 15, h / 6));
                std::cerr << "FirstFlight shaders " << reader.state.done << "/" << reader.state.total << " "
                          << picture.w << "x" << picture.h << std::endl;
                shadersShown = true;
            }
        }
        if (!movie) {
            if (!card) {
                int w, h;
                if (!SDL_GetWindowSizeInPixels(out.window, &w, &h) || w <= 0 || h <= 0)
                    return 1;
                card = std::make_unique<PreparationCard>(art, config.map, config.language, w, h);
                reader.changed = true;
            }
            if (!reader.changed && (reader.state.total || now < refresh))
                continue;
            if (!out.present(card->paint(reader.state, now)))
                return 1;
        }
        if (!shown) {
            if (!SDL_ShowWindow(out.window))
                return 1;
            cinema::trace(out.renderer, movie ? "video" : "static");
        }
        shown = true;
        reader.changed = false;
        refresh = now + 65;
    }
    if (show)
        show->hush();
    if (pad)
        SDL_CloseGamepad(pad);
    return 0;
} catch (...) {
    return 1;
}
