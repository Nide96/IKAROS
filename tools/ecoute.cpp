// Offline audition of the actual 48 kHz stereo mixer, no window or device.
#include "sound.hpp"
#include "prelude.hpp"
#include "city_routes.hpp"
using namespace ik;
// Twelve seconds per track, in catalog order. Cue past the initial rests,
// then taper the excerpt at both edges without changing the note velocities.
static void sampler(std::ostream &out) {
    constexpr unsigned hz = FlightMusic::rate, duration = 12 * hz;
    constexpr unsigned offsets[] = {18, 62, 12, 31, 12, 9, 18, 6};
    static_assert(std::size(offsets) == FlightMusic::catalog.size());
    FlightMusic player;
    for (unsigned i = 0; i < FlightMusic::catalog.size(); ++i) {
        const bool sport = i >= FlightMusic::bankSize;
        const auto &song = FlightMusic::catalog[i];
        player.shuffle(0, sport);
        for (unsigned n = 0; n < FlightMusic::bankSize && player.name() != song.name; ++n)
            player.next(sport);
        if (player.name() != song.name)
            throw std::runtime_error("Piste absente de la sélection");
        const auto offset = offsets[i] * hz;
        for (unsigned j = 0; j < offset + duration; ++j) {
            double l = 0, r = 0;
            player.mix(l, r, sport, false);
            if (j >= offset) {
                double t = (j - offset) / double(hz);
                double level = 1.48 * sm(0., .45, t) * sm(0., .85, 12. - t);
                float stereo[] = {float(l * level), float(r * level)};
                out.write(reinterpret_cast<char *>(stereo), sizeof(stereo));
            }
        }
    }
}

int main(int argc, char **argv) {
    const std::string mode = argc == 3 ? argv[1] : "";
    if (mode != "mix" && mode != "piano" && mode != "effects" && mode != "selection") {
        std::cerr << "Usage: ikaros_audio mix|piano|effects|selection sortie.f32\n";
        return 2;
    }
    std::ofstream out(argv[2], std::ios::binary);
    out.exceptions(std::ios::badbit | std::ios::failbit);
    if (mode == "selection") {
        sampler(out);
        out.close();
        return 0;
    }
    Sound s;
    s.track.player.shuffle(39); // Barcarolle, Vivaldi, Clair de lune.
    Prelude archive;
    if (mode == "effects")
        s.track.music = Music::Off;
    Flight f;
    Immersion event;
    constexpr int frames = 480, blocks = 6800;
    std::array<float, frames * 2> data{};
    for (int i = 0; i < blocks; ++i) {
        double t = i * .01;
        if (mode == "piano") {
            for (int j = 0; j < frames; ++j) {
                double l = 0, r = 0;
                archive.mix(l, r, .9f);
                data[2 * j] = float(l * 1.52);
                data[2 * j + 1] = float(r * 1.52);
            }
        } else {
            // Fixed poses and dry controls use the same event detection as
            // live flight. The last three seconds include an actual splash.
            auto scene = Listening::Menu;
            float rain = 0;
            if (t >= 8. && t < 25.) {
                scene = Listening::Pilot;
                if (t >= 10.) {
                    cityRoute(f, CityRoute::Alpine, t - 10.);
                    f.a.p.y = std::lerp(f.a.p.y, .46, sm(18., 21., t));
                    f.a.v *= 1. - sm(18., 21., t);
                    f.mode = t >= 14. ? SPORT : GPS;
                }
            } else if (t >= 25. && t < 44.) {
                if (i == 2500)
                    f.launchPerth();
                scene = Listening::Demo;
                cityRoute(f, CityRoute::Quay, t - 24.);
                f.mode = SPORT;
                const auto boat = perth_life::fleet[0].at(f.streetTime());
                f.a.p = V(boat.point) + V(8., 2.8, 2.);
                f.a.v = V(0., 0., 5.2);
                rain = float(sm(31., 33., t) - sm(38., 41., t));
            } else if (t >= 44. && t < 65.) {
                if (i == 4400) {
                    f.launchParis();
                    f.liveTraffic = true;
                }
                scene = Listening::Demo;
                cityRoute(f, CityRoute::Paris, std::min(t - 44., 19.9));
                f.mode = GPS;
                f.a.p.y = 2. - 1.88 * sm(61., 65., t);
                f.a.v *= 1. - .86 * sm(53., 62., t);
            } else if (t >= 65.) {
                scene = Listening::Crash;
                if (i == 6500) {
                    f.a.v.y = -4.5;
                    event.start(f.a, f.w, f.c.totalMass(), f.c.arm, f.a.rpm, true);
                    if (!event.valid())
                        throw std::runtime_error("Immersion incorrecte");
                    f.crashed = true;
                }
                s.follow({&event, t - 65.});
            }
            bool fly = scene == Listening::Pilot || scene == Listening::Demo;
            if (fly && !f.grounded) {
                f.a.rpm = 10200. + 400. * sin(.93 * t) + 170. * sin(4.5 * t) + (f.mode == SPORT ? 2200. : 0.);
                for (int j = 0; j < 4; j++)
                    f.rpm[j] = f.a.rpm + 170. * sin(1.7 * t + j * 1.5);
            }
            s.track.prepare(f, scene, {rain, 0}, 0, int(t > 3.) + int(t > 4.5), true);
            s.synth(data.data(), frames, f, fly, true, .72, 0);
            if (t >= 65. + Immersion::length)
                data.fill(0);
        }
        out.write(reinterpret_cast<char *>(data.data()), sizeof(data));
    }
    out.close();
}
