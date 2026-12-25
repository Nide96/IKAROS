// Optional window used by jouer.sh before the first menu frame. Only
// a flat CPU card is presented by SDL. No 3D scene or saved preferences.
#include "prepare_view.hpp"
#include "launch_settings.hpp"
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
    bool present(const Canvas &c) {
        if (!card || card->w != c.width || card->h != c.height) {
            SDL_DestroyTexture(card);
            card = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, c.width,
                                     c.height);
        }
        return card && SDL_UpdateTexture(card, nullptr, c.pixels.data(), c.width * sizeof(Color)) &&
               SDL_RenderTexture(renderer, card, nullptr, nullptr) && SDL_RenderPresent(renderer);
    }
};
} // namespace

int main() try {
    Reader reader;
    if (!reader.pollInput(0))
        return 0;
    SDL_SetAppMetadata("IKAROS", nullptr, "io.github.Nide96.IKAROS");
    if (!SDL_Init(SDL_INIT_VIDEO))
        return 1;
    Presentation out;
    const auto config = ik::LaunchSettings::load();
    Artwork art(config.map);
    constexpr auto flags =
        SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_BORDERLESS | SDL_WINDOW_NOT_FOCUSABLE;
    // Native Wayland windows do not necessarily expose a CPU surface.
    if (!SDL_CreateWindowAndRenderer("IKAROS", 740, 392, flags, &out.window, &out.renderer))
        return 1;
    std::unique_ptr<PreparationCard> card;
    uint64_t refresh = 0;
    bool shown = false;
    while (reader.pollInput(shown ? 42 : 0)) {
        SDL_Event e{};
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
                return 1; // hide the popup, let the build run
            if (e.type == SDL_EVENT_RENDER_DEVICE_RESET) {
                SDL_DestroyTexture(out.card);
                out.card = nullptr;
                reader.changed = true;
            }
            if (e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
                card.reset();
            if (e.type == SDL_EVENT_WINDOW_EXPOSED)
                reader.changed = true;
        }
        if (!card) {
            int w, h;
            if (!SDL_GetWindowSizeInPixels(out.window, &w, &h) || w <= 0 || h <= 0)
                return 1;
            card = std::make_unique<PreparationCard>(art, config.map, config.language, w, h);
            reader.changed = true;
        }
        const auto now = SDL_GetTicks();
        if (!reader.changed && (reader.state.total || now < refresh))
            continue;
        if (!reader.pollInput(0))
            break;
        if (!out.present(card->paint(reader.state, now)))
            return 1;
        if (!shown && !SDL_ShowWindow(out.window))
            return 1;
        shown = true;
        reader.changed = false;
        refresh = now + 65;
    }
    return 0;
} catch (...) {
    return 1;
}
