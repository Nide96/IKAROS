#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace ik {
// One family of dry latches and moving air, from the controller to the airframe.
// The voices live in the 48 kHz mixer and never touch the simulation's RNG.
struct FlightFoley {
    enum Event { Boot, Move, Select, Takeoff, Land, ModeSwitch, Gate };

  private:
    static constexpr int lengthsMs[] = {870, 39, 117, 392, 238, 154, 305};
    struct Voice {
        Event kind;
        int frame;
        std::uint32_t seed;
        double low{}, mid{}, bright{}, rumble{}, spread{};

        double noise() {
            seed = 1664525u * seed + 1013904223u;
            return double(seed) / 2147483648. - 1.;
        }
        static double ease(double x) {
            x = std::clamp(x, 0., 1.);
            return x * x * (3. - 2. * x);
        }
        // All timings below in ms. A bipolar pressure impulse gives the tap
        // some weight even on small speakers, with no sustained oscillator.
        static double tap(double t, double width) {
            const double x = 2. * t / width - 1.;
            if (std::abs(x) >= 1.)
                return 0.;
            const double h = 1. - x * x;
            return -3.49 * x * h * h;
        }
        static double puff(double t, double attack, double end) {
            if (t <= 0. || t >= end)
                return 0.;
            return t < attack ? ease(t / attack) : ease((end - t) / (end - attack));
        }
        void add(double &left, double &right) {
            const double t = frame++ / 48.;
            const double air = noise();
            low += .036 * (air - low);
            rumble += .009 * (low - rumble);
            mid += .177 * (air - mid);
            bright += .53 * (air - bright);
            spread += .109 * (noise() - spread);
            const double shell = low - rumble, scrape = mid - low, snap = bright - mid;
            double centre = 0., side = 0.;
            auto latch = [&](double start, double size, double gain, double pan) {
                const double u = (t - start) / size;
                if (u <= 0. || u >= 39.)
                    return;
                const double body = tap(u, 3.8) - .39 * tap(u - 4.7, 5.2);
                const double clip = .42 * tap(u, .7) + .47 * tap(u - 7.3, .92);
                const double texture = shell * puff(u, .4, 39.) + .82 * scrape * puff(u, .24, 21.) +
                                       .56 * snap * puff(u, .12, 6.);
                const double sample = gain * (body + clip + texture);
                centre += sample;
                side += sample * pan;
            };
            auto rush = [&](double amplitude, double edge, double pan) {
                const double flow =
                    amplitude * (1.84 * shell + (.26 + .52 * edge) * scrape + .16 * edge * snap);
                centre += flow;
                side += pan * flow + .49 * amplitude * spread;
            };
            switch (kind) {
            case Boot: {
                latch(0., .82, .18, -.19);
                // Spin up from separated blade pulses into a smooth wash,
                // then close the catch. The blades only modulate wind noise.
                const double speed = ease(t / 534.);
                const double turn = t * (.003 + t * .000031);
                const double flutter = puff(turn - std::floor(turn), .18, .77);
                rush(.43 * puff(t, 502., 870.) * (.68 + (.63 - .38 * speed) * flutter), speed,
                     .4 * (speed - .5));
                latch(521., 1.25, .20, .14);
                latch(601., 1.54, .31, -.04);
                break;
            }
            case Move:
                latch(0., .78, .18, -.06);
                break;
            case Select:
                latch(0., .97, .24, -.09);
                rush(.18 * puff(t, 19., 90.), .51, .1);
                latch(58., 1.5, .31, .12);
                break;
            case Takeoff:
                latch(0., .91, .21, -.18);
                rush(.41 * puff(t, 86., 392.), ease(t / 164.), .35 * ease(t / 220.) - .17);
                break;
            case Land:
                centre += .32 * tap(t, 9.4) + .15 * tap(t - 36., 7.);
                latch(4., 1.6, .20, -.18);
                latch(39., 1.3, .14, .21);
                rush(.28 * puff(t, 8., 238.), .12, -.08);
                break;
            case ModeSwitch:
                latch(0., .64, .19, -.22);
                rush(.34 * puff(t, 43., 154.), .77, .44 * ease(t / 73.) - .22);
                latch(77., 1.1, .30, .22);
                break;
            case Gate: {
                // Two pressure fronts as the frame passes either side of the lens.
                const double pass = ease(t / 139.);
                rush(.48 * puff(t, 66., 305.), 1. - pass, .81 * pass - .42);
                centre += .19 * tap(t - 61., 10.) + .12 * tap(t - 85., 13.);
                break;
            }
            }
            left += centre - side;
            right += centre + side;
        }
    };
    std::array<Voice, 6> voices{};
    unsigned active = 0;
    std::uint32_t serial = 0;

  public:
    void reset() {
        active = 0;
        serial = 0;
    }
    void trigger(Event event) {
        if (active == voices.size())
            return;
        // Collapse duplicate input events in the same audio block.
        for (unsigned i = 0; i < active; ++i)
            if (voices[i].kind == event && voices[i].frame < 480)
                return;
        voices[active++] = {event, 0, 0x329d28a3u + 0x9e3779b9u * ++serial + std::uint32_t(event)};
    }
    void mix(double &left, double &right) {
        if (!active)
            return;
        double l = 0., r = 0.;
        for (unsigned i = 0; i < active;) {
            auto &voice = voices[i];
            voice.add(l, r);
            if (voice.frame >= 48 * lengthsMs[voice.kind])
                voices[i] = voices[--active];
            else
                ++i;
        }
        // Limit just the transient bus, including simultaneous gate / mode changes.
        const double gain = 1. / std::sqrt(1. + 4. * std::max(l * l, r * r));
        left += gain * l;
        right += gain * r;
    }
};
} // namespace ik
