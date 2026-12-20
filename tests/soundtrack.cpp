#include "sound.hpp"
#include "city_routes.hpp"
#include "weather.hpp"
#include <set>
#include <string_view>

using namespace ik;
static void check(bool result, const char *why) {
    if (!result)
        throw std::runtime_error(why);
}
struct Stats {
    double sum = 0., peak = 0., lr = 0.;
    size_t count = 0;
    void append(double l, double r) {
        check(std::isfinite(l) && std::isfinite(r), "Signal non fini");
        sum += l * l + r * r;
        peak = max(peak, max(abs(l), abs(r)));
        lr += abs(l - r);
        count += 2;
    }
    double rms() const { return sqrt(sum / count); }
};
static void spatial() {
    Flight f;
    auto energy = [&](bool fly, bool dynamic, float rain = 0.f) {
        Soundscape field;
        field.prepare(f, rain, 0.f, fly, dynamic);
        F2 power(0);
        for (int i = 0; i < 48000; ++i) {
            double l = 0, r = 0;
            field.mix(l, r);
            power += F2(l * l, r * r);
        }
        return power;
    };
    f.a.p = {0, .5, -20};
    f.a.rpm = 10800.;
    f.grounded = false;
    const auto still = energy(false, false), wash = energy(true, false);
    check(wash.x > still.x * 1.5 && wash.y > still.y * 1.5, "Glissement sur l’eau sans souffle");
    f.launchPerth();
    auto port = energy(false, true);
    auto rest = energy(false, false);
    f.a.q = glm::angleAxis(pi, up);
    auto turn = energy(false, true);
    check(port.x > port.y * 1.5 && turn.y > turn.x * 1.5 && port.x > rest.x,
          "Direction du ferry après demi-tour");
    f.launchParis(16);
    f.a.p = Rivoli::origin + Rivoli::axis * 36.;
    auto inside = energy(false, true, 1);
    f.a.p += up * 8.;
    auto outside = energy(false, true, 1);
    check(inside.x + inside.y < outside.x + outside.y, "Atténuation dans la galerie de Rivoli");
}
static void playlist() {
    using namespace std::literals;
    constexpr int hz = FlightMusic::rate;
    const auto &catalog = FlightMusic::catalog;
    FlightMusic player;
    auto render = [&](bool fast, int n, bool gaps = false) {
        Stats result;
        for (int i = 0; i < n; ++i) {
            double l = 0, r = 0;
            player.mix(l, r, fast, gaps);
            result.append(l, r);
        }
        return result;
    };
    for (bool fast : {false, true}) {
        player.shuffle(123, fast);
        std::string_view previous;
        for (int pass = 0; pass < 3; ++pass) {
            std::set<std::string_view> heard;
            for (unsigned i = 0; i < FlightMusic::bankSize; ++i) {
                std::string_view title = player.name();
                check(title != previous && heard.insert(title).second, "Répétition dans la sélection");
                auto first = catalog.begin() + (fast ? FlightMusic::bankSize : 0);
                check(std::any_of(first, first + FlightMusic::bankSize,
                                  [&](auto &p) { return p.name == title; }),
                      "Sélection incompatible avec le vol");
                if (!pass) {
                    auto snippet = render(fast, hz * 3);
                    check(snippet.rms() > .014 && snippet.peak < .85 && snippet.lr > 10, "Extrait stéréo");
                }
                previous = title;
                player.next(fast);
            }
        }
    }

    player.shuffle(0);
    const std::string_view calm = player.name();
    render(true, 2 * hz);
    render(false, hz);
    check(calm == player.name(), "Un passage bref en Sport redémarre la musique");
    render(true, 4 * hz);
    check(calm != player.name(), "Sélection sportive après stabilisation");
    // Run the shortest score to its natural end, including reverb, then
    // verify the ambient break and automatic start without a UI command.
    player.shuffle(0, true);
    for (unsigned i = 0; i < FlightMusic::bankSize && player.name() != "Bach BWV 847"sv; i++)
        player.next(true);
    check(player.name() == "Bach BWV 847"sv, "Prélude en do mineur absent");
    render(true, hz * 85, true);
    check(render(true, hz * 13, true).peak == 0, "Respiration entre deux pistes");
    check(render(true, hz * 4, true).rms() > .01 && player.name() != "Bach BWV 847"sv,
          "Enchaînement automatique");
    Soundtrack bus;
    auto initial = std::string_view(bus.trackName());
    bus.cycleMusic();
    bus.nextTrack();
    check(initial == bus.trackName(), "Piste changée pendant la sourdine");
    bus.cycleMusic();
    bus.nextTrack();
    auto manual = std::string_view(bus.trackName());
    bus.interrupt();
    bus.prepare(Flight{}, Listening::Menu);
    check(initial != manual && manual == bus.trackName(), "Piste manuelle perdue en pause");
}
int main() {
    playlist();
    spatial();
    Flight f;
    Sound s;
    auto play = [&](Listening scene, int n, F2 sky = F2(0)) {
        s.track.prepare(f, scene, sky, 0, 0, true);
        std::vector<float> data(n * 2);
        s.synth(data.data(), n, f, scene == Listening::Pilot, true, .72, 0);
        Stats result;
        for (int i = 0; i < n; ++i)
            result.append(data[2 * i], data[2 * i + 1]);
        check(result.peak < .999, "Écrêtage");
        return result;
    };
    Stats music = play(Listening::Menu, 96000);
    check(music.rms() > .025 && music.rms() < .25 && music.lr > 30, "Musique stéréo");
    s.track.cycleMusic();
    check(s.track.music == Music::Off, "Coupure musique");
    play(Listening::Menu, 24000);
    Stats quiet = play(Listening::Menu, 24000);
    check(!s.track.level && quiet.rms() > 0 && quiet.rms() < music.rms() * .48, "Ambiance autonome");
    s.track.cycleMusic();
    play(Listening::Pilot, 48000);
    double constant = s.track.target;
    cityRoute(f, CityRoute::Alpine, 11.);
    f.rpm.fill(f.a.rpm);
    f.a.p.y = .51;
    play(Listening::Pilot, 48000);
    check(s.track.target == constant, "Volume constant en vol");
    s.track.cycleMusic();
    play(Listening::Pilot, 48000);
    double gps = s.track.target;
    f.mode = SPORT;
    play(Listening::Pilot, 48000);
    check(s.track.target < gps && gps < constant, "Priorité aux moteurs");
    s.silence();
    f.grounded = true;
    f.passed = 3;
    s.track.prepare(f, Listening::Pilot);
    double l = 0, r = 0;
    for (int i = 0; i < 13000; ++i)
        s.track.cues.mix(l, r);
    check(l == 0 && r == 0, "Événement rejoué après mise en sourdine");
    for (bool paris : {true, false}) {
        f.launchCity(paris);
        f.liveTraffic = paris;
        cityRoute(f, paris ? CityRoute::Paris : CityRoute::Quay, 11.);
        f.rpm.fill(f.a.rpm);
        auto wet = play(Listening::Demo, 48000, F2(1, 0));
        check(wet.lr > 50 && wet.rms() > .035, "Pluie urbaine");
    }
    Immersion event;
    f.a.p.y = .08;
    f.a.v.y = -5;
    event.start(f.a, f.w, f.c.totalMass(), f.c.arm, f.a.rpm, true);
    check(event.valid(), "Entrée dans l’eau");
    s.follow({&event, 1.55});
    check(play(Listening::Crash, 9600).peak == 0, "Musique ou ambiance après immersion FPV");
    s.follow({});
    for (int i = 0; i < 7; ++i) {
        FlightFoley cues;
        cues.trigger(FlightFoley::Event(i));
        Stats fx;
        for (int j = 0; j < 48000; ++j) {
            double x = 0, y = 0;
            cues.mix(x, y);
            fx.append(x, y);
            if (j > 43000)
                check(x == 0 && y == 0, "Queue d'effet excessive");
        }
        check(fx.peak > .08 && fx.peak < .55, "Effet inaudible ou saturé");
    }
    check(SDL_Init(SDL_INIT_AUDIO), "Démarrage du périphérique factice");
    s.init();
    check(s.stream && std::string(SDL_GetCurrentAudioDriver()) == "dummy", "Pilote audio de test");
    SDL_PauseAudioStreamDevice(s.stream);
    s.track.prepare(f, Listening::Demo);
    s.pump(f, true, true, .72);
    check(SDL_GetAudioStreamQueued(s.stream) > 0, "Flux stéréo vide");
    s.silence();
    check(SDL_GetAudioStreamQueued(s.stream) == 0, "File en sourdine");
    s.close();
    SDL_Quit();
    std::cout << "RMS au menu " << music.rms() << " sans musique " << quiet.rms() << '\n';
}
