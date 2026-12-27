#include "menu/application.hpp"
#include <cassert>
#include <thread>
using namespace ik::menu;
int main() {
    assert(cinema::fit(1920, 1200).y == 60 && cinema::fit(1920, 1200).h == 1080);
    Settings s;
    s.fullscreen = 0;
    Window app(s, true);
    app.showHome();
    app.paint();
    assert(app.texture && filmAuto());
    Photo sheet;
    sheet.read("docs/v115/carnet.jpg");
    assert(sheet.w == 2400 && sheet.h == 3000 && !sheet.rgb.empty());
    auto home = app.m.home;
    auto start = app.m.s.site;
    app.key(SDLK_F8);
    assert(!filmAuto());
    app.pad(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    assert(filmAuto());
    for (int q = 0; q < 4; q++) {
        if (q % 2)
            app.pad(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
        else
            app.key(SDLK_F7);
        assert(app.replayFilm);
        SDL_Event e{};
        if (q < 2) {
            e.type = SDL_EVENT_KEY_DOWN;
            e.key.key = q ? SDLK_ESCAPE : SDLK_SPACE;
        }
        if (q == 2)
            e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        if (q == 3) {
            e.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
            e.gbutton.button = SDL_GAMEPAD_BUTTON_EAST;
        }
        std::thread press([&] {
            SDL_Delay(200);
            SDL_PushEvent(&e);
        });
        app.watch();
        press.join();
        assert(app.result == Stay && app.m.home == home && app.m.s.site == start && app.notice.empty());
        app.paint();
    }
#ifdef IKAROS_PROLOGUE
    cinema::Player show;
    s.volume = 60;
    s.musicVolume = 50;
    s.music = 0;
    auto verifySound = [&](float gain) {
        assert(show.open(app.renderer, s) && show.audio && show.audio->stream);
        auto &audio = *show.audio;
        assert(std::abs(audio.gain - gain) < .001f);
        assert(audio.length == 78 * 32000);
        while (audio.sample < audio.length) {
            int before = audio.sample;
            assert(SDL_ClearAudioStream(audio.stream) && audio.pump());
            assert(audio.sample > before);
        }
    };
    verifySound(.3f);
    s.music = 1;
    verifySound(.6f);
    s.music = 0;
    s.musicVolume = 0;
    verifySound(.6f);
    s.volume = 0;
    assert(show.open(app.renderer, s) && !show.audio);
    s.volume = 60;
    s.muted = 1;
    assert(show.open(app.renderer, s) && !show.audio);
    assert(show.length == 2340 && show.movie->width == 1280 && show.movie->height == 720);
    for (int i = 0; i < 2340; i++)
        assert(show.movie->next(true));
    show.decoded = show.length;
    // Simulate the end of playback without asking the user to wait 78 seconds.
    show.epoch = SDL_GetTicksNS() - 78000000000ULL;
    assert(show.tick(app.renderer, s, false) == cinema::End);
    s.muted = 0;
    s.musicVolume = 50;
    assert(show.tick(app.renderer, s, true) == cinema::Frame && show.decoded == 1);
    assert(show.movie->width == 1280 && show.movie->height == 720 && show.audio->started);
#endif
    std::cout << "Commandes, choix, audio et flux OK\n";
}
