#include "serial.hpp"
#include <iostream>

int main() {
    using namespace ik::rcn3;
    setenv("IKAROS_RC_N3_DIAG", "1", 1);
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (!SDL_Init(SDL_INIT_JOYSTICK)) {
        std::cerr << SDL_GetError() << '\n';
        return 2;
    }
    int result = 1;
    {
        std::cerr << "Diagnostic " << modelLabel(model()) << " • USB C5 détecté sur " << discover().size()
                  << " port(s) série.\n";
        Bridge radio(true);
        std::array<int, 6> low{}, high{};
        low.fill(32767);
        high.fill(-32767);
        std::array<bool, 4> pressed{};
        uint64_t latest = 0;
        std::cout << modelLabel(model())
                  << " • diagnostic de 20 s. Bouge les manches, la molette et les boutons.\n"
                     "Axes en % • gauche X Y, droit X Y, molette, sélecteur. Boutons 1 à 4.\n";
        auto start = Clock::now(), first = start, next = start;
        bool seen = false, reduced = false, interrupted = false;
        uint64_t initial = 0, generation = 0;
        while (Clock::now() - start < 20s) {
            SDL_Event e;
            bool quit = false;
            while (SDL_PollEvent(&e))
                if (e.type == SDL_EVENT_QUIT)
                    quit = true;
            if (quit) {
                interrupted = true;
                break;
            }
            bool live = radio.tick();
            const auto now = Clock::now();
            if (!live && (seen || now - start > 6s))
                break;
            if (live) {
                auto r = radio.report();
                if (!seen) {
                    seen = true;
                    reduced = r.axesOnly;
                    if (reduced)
                        std::cerr << "Cinq axes disponibles. Sélecteur et boutons indisponibles.\n";
                    initial = r.samples;
                    generation = r.generation;
                    first = now;
                }
                if (!r.live(now) || r.generation != generation || r.axesOnly != reduced) {
                    interrupted = true;
                    break;
                }
                for (size_t i = 0; i < (reduced ? 5u : 6u); i++) {
                    low[i] = std::min(low[i], int(r.input.axes[i]));
                    high[i] = std::max(high[i], int(r.input.axes[i]));
                }
                for (size_t i = 0; !reduced && i < 4; i++)
                    pressed[i] |= r.input.buttons[i];
                latest = r.samples;
                if (now < next) {
                    SDL_Delay(8);
                    continue;
                }
                next = now + 100ms;
                std::cout << "\r";
                for (size_t i = 0; i < (reduced ? 5u : 6u); i++) {
                    std::cout.width(5);
                    std::cout << (100 * r.input.axes[i] / 32767);
                }
                std::cout << "   ";
                if (!reduced)
                    for (auto b : r.input.buttons)
                        std::cout << (b ? '1' : '0');
                if (now - first > 1s)
                    std::cout << "   "
                              << int((r.samples - initial) /
                                     std::chrono::duration<double>(now - first).count())
                              << " réponses axes/s    ";
                std::cout << std::flush;
            }
            SDL_Delay(8);
        }
        const auto last = radio.report();
        result = seen && !interrupted && Clock::now() - start >= 20s && last.generation == generation &&
                         last.live(Clock::now())
                     ? 0
                     : 1;
        if (radio.state() == State::Permission)
            std::cerr << "Vérifie les accès avec Radio → Diagnostic USB.\n";
        radio.stop();
        std::cout << '\n' << std::flush;
        if (seen) {
            std::cerr << (reduced ? "Plages en % (LX LY RX RY molette)"
                                  : "Plages en % (LX LY RX RY molette sélecteur)");
            for (size_t i = 0; i < (reduced ? 5u : 6u); i++)
                std::cerr << " [" << 100 * low[i] / 32767 << "," << 100 * high[i] / 32767 << "]";
            if (!reduced) {
                std::cerr << " • boutons vus ";
                for (bool b : pressed)
                    std::cerr << (b ? '1' : '0');
            }
            std::cerr << " • " << latest - initial << " réponses axes en "
                      << std::chrono::duration<double>(Clock::now() - first).count() << " s\n";
        }
        std::cerr << (result ? "\nDiagnostic incomplet • aucune validation matérielle.\n"
                             : "\nFlux RC-N reçu. Vérifie le sens des axes dans Radio.\n");
    }
    SDL_Quit();
    return result;
}
