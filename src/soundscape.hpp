#pragma once
#include "rotor_wash.hpp"
#include "urban_echo.hpp"
#include "alpine_life.hpp"
#include "perth_life.hpp"

namespace ik {
// 48 kHz stereo. Spatial queries run once per audio block on the game thread.
// The sample loop only sees coefficients, with its own random stream so that
// changing weather never alters the rotors, impact sequence or flight model.
struct Soundscape {
  private:
    using Pair = glm::dvec2;
    struct Levels {
        Pair road{}, vessel{}, paddle{}, jet{}, call{};
        double shelter = 0.;
        double air = 0., trees = 0., shore = 0., rain = 0.;
    } goal{}, gain{};
    uint32_t seed = 0xbb67ae85u;
    double random() {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        return double(seed) / 2147483648. - 1.;
    }

    // Sparse impacts on the frame and tiny bubbles in spray. Each excitation
    // has its own resonant frequency and lasts only a few milliseconds.
    struct Drop {
        double x = 0., y = 0., bend = 0.;
        double tick(double trigger, double grain, double density) {
            if (trigger < -1. + density / 24000.) {
                bend = 1.91 - .40 * abs(grain);
                x += grain * .32;
            }
            double next = bend * x - .977 * y;
            y = x;
            x = abs(next) < 1.e-16 && abs(y) < 1.e-16 ? 0. : next;
            return x;
        }
    } drops[2];
    Pair breeze{}, low{}, leaves{}, foam{}, spray{}, swell{}, drift{}, patter{}, rustle{};
    double piston = 0., rumble = 0., tyres = 0., rush = 0.;
    // Short, asymmetric reflections of the airframe under covered spans.
    std::array<float, 1024> reflections{};
    unsigned head = 0;
    double callPhase = 0., callStep = 0., callTarget = 0.;
    double untilStroke = 0., exhaust = 0., block = 0., hullNoise = 0.;

  public:
    UrbanEcho echo;
    void reset() { *this = Soundscape{}; }

    void prepare(const Flight &f, float rain, float snow, bool flying, bool dynamic = false) {
        const V p = f.a.p, side = f.a.q * right;
        const double t = f.streetTime(), h = max(0., p.y);
        auto balance = [&](V delta) {
            double pan = .84 * glm::dot(delta, side) / sqrt(1. + glm::dot(delta, delta));
            return Pair(1. - pan, 1. + pan);
        };
        auto source = [&](V point, double size) {
            V d = point - p;
            return balance(d) / (1. + glm::dot(d, d) / sq(size));
        };
        goal = {};
        double muffled = 1. - .47 * sat(snow);
        double breezeLevel = sat(glm::length(f.wind) / 6.);
        double clearance = h, shelter = 0.;
        double waterLevel = 0.;
        bool underDeck = false;
        if (f.perth) {
            const auto &map = perthMap(f.paris);
            // The core mesh covers most bridges. The southern spans by the
            // island are part of the local collision tiles instead.
            Surface ground, ceiling;
            double bottom = .001, top = p.y + .08;
            map.lower(p, bottom, ground);
            map.lower(p + up * 24., top, ceiling);
            // Limit the extra local query to low flight near Saint-Michel
            // and Petit-Pont. Only an actual deck, never an adjacent roof,
            // can turn on the arch response. The ray starts above the drone.
            if (f.paris && !ceiling && h < 10. && p.x > 3930. && p.x < 4260. &&
                p.z > 260. && p.z < 510. &&
                (horiz(p - V(4010., 0., 341.5)) < 76. || horiz(p - V(4181., 0., 430.)) < 65.)) {
                Surface local;
                double from = p.y + .08;
                map.metro.lower(p + up * 12., from, local);
                if (local.kind == Site::Deck)
                    ceiling = local;
            }
            shelter = ceiling ? .82 : 0.;
            underDeck = ceiling && ceiling.kind == Site::Deck;
            clearance = ground ? max(0., h - bottom) : h;
            // Outside the core an absent floor is inconclusive. Keep the
            // wash close to water level, unless a known waterway is nearby.
            if (!ground)
                waterLevel = 1. - sm(3., 7., h) * sm(90., 155., horiz(p - f.port()));
            if (f.paris) {
                double station = Rivoli::distance(p);
                double cross = abs(glm::dot(p - Rivoli::origin, Rivoli::side));
                if (station >= 0. && station <= 144. && cross < 1.55 && h < 13.05)
                    shelter = .88;
            }

            // Separate distant road wash from actual moving vehicles, never
            // parked ones. Reduce all local sources to two stereo gain pairs.
            roadTraffic(f.paris).visit(F(p), t, 82.f, [&](const ParisTraffic::Pose &q, float) {
                if (!q.parked)
                    goal.road += source(V(q.position), 12.) * (q.tall() ? 1.26 : .95) * (1. - .62 * q.brake);
            });
            for (const Car &c : map.metro.cars) {
                if (!c.barge())
                    continue;
                V d = V(c.center) - p;
                if (glm::dot(d, d) > sq(c.period + 155.))
                    continue;
                V position(c.motion(t, f.paris).position);
                goal.vessel += source(position, 30.);
                if (!ground)
                    waterLevel = max(waterLevel, 1. - sm(25., 60., horiz(p - position)));
            }
            if (!f.paris && dynamic)
                goal.vessel += source(V(perth_life::fleet[0].at(t).point), 38.);
            goal.vessel = glm::min(goal.vessel, Pair(1.36)) * muffled;
            double city = (f.paris ? .48 : .22) / (1. + sq(h / 94.));
            goal.road = (city + goal.road / (1. + .85 * goal.road)) * muffled;
        } else {
            double ground = height(p.x, p.z);
            waterLevel = 1. - sm(-1.5, 1., ground);
            clearance = max(0., h - max(ground, 0.));
            goal.trees =
                (1. - .35 * waterLevel) * (1. + breezeLevel) * muffled * (1. - sm(8., 85., clearance));
            if (dynamic)
                for (const auto &route : alpine_life::routes) {
                    V kayak(alpine_life::position(route, t).center);
                    double stroke = sin(3.43 * t + kayak.x * .03);
                    goal.paddle += source(kayak, 10.) * sq(sq(stroke));
                }
        }
        // A sparse, rough cry tied to a visible bird's trajectory. Irregular
        // pauses are derived from simulation time, independent of frame rate.
        if (dynamic && !f.paris && t > 0.) {
            const double period = f.perth ? 7.4 : 10.7;
            const auto part = uint32_t(t / period);
            double age = fmod(t, period) - (.9 + 2.7 * unit(part + 16));
            const double duration = f.perth ? .41 : .78;
            if (age > 0 && age < duration) {
                V bird = f.perth ? V(paris_birds::pose(perth_life::gulls[0], 0, t, F(p)).center)
                                 : V(alpine_life::flight(alpine_life::spirals[part % 3], t, F(p)));
                double u = age / duration;
                double shape = sm(0., .09, u) * (1. - sm(.43, 1., u));
                double hz = f.perth ? 770. + 455. * sm(0., .18, u) - 565. * u : 2040. - 1140. * u;
                callTarget = hz * (1. + .037 * sin(32. * u) + .09 * unit(316 + part)) * 2. * pi / 48000.;
                goal.call = source(bird, 49.) * (.067 * shape * (1. - .7 * sat(rain + snow)));
            }
        }
        echo.prepare(p, side, f.paris, underDeck);
        shelter = std::max(shelter, echo.tunnel * .97);
        goal.shelter = shelter;
        goal.rain = sat(rain) * (1. - shelter);
        goal.air = (.30 + .16 * breezeLevel + .09 * sm(15., 80., clearance)) * (1. - .67 * shelter) * muffled;
        goal.shore = waterLevel * (f.paris ? .72 : f.perth ? 1.12 : .80) / (1. + sq(h / 12.));
        if (flying) {
            const auto jet = water::wash(f).jet;
            if (jet.w > 0)
                goal.jet = double(jet.w) * balance(V(jet.x, 0., jet.y) - p);
        }
    }

    void reflect(double &left, double &rightChannel) {
        gain.shelter += .00041 * (goal.shelter - gain.shelter);
        if (gain.shelter < 1.e-10)
            gain.shelter = 0.;
        echo.mix(left,rightChannel);
        reflections[head] = float(.5 * (left + rightChannel));
        left +=
            gain.shelter * (.39 * reflections[(head - 469) & 1023] + .15 * reflections[(head - 997) & 1023]);
        rightChannel +=
            gain.shelter * (.36 * reflections[(head - 615) & 1023] + .18 * reflections[(head - 823) & 1023]);
        head = (head + 1) & 1023;
    }
    void mix(double &left, double &rightChannel) {
        // ~25 ms smoothing across blocks, including camera cuts and restarts.
        auto follow = [](auto &current, auto target) {
            current += .00084 * (target - current);
            // Long, silent tails must not fall into subnormal arithmetic.
            if (glm::dot(current, current) < 1.e-26)
                current = target;
        };
        follow(gain.air, goal.air);
        follow(gain.trees, goal.trees);
        follow(gain.shore, goal.shore);
        follow(gain.rain, goal.rain);
        follow(gain.road, goal.road);
        follow(gain.vessel, goal.vessel);
        follow(gain.jet, goal.jet);
        follow(gain.paddle, goal.paddle);
        follow(gain.call, goal.call);
        Pair wind{random(), random()}, water{random(), random()}, rain{random(), random()};
        // The slow pressure fluctuations reach both ears. Fine spray and
        // needles stay decorrelated to give passing air a wider image.
        auto diffuse = [](Pair s) { return .92 * s + .18 * Pair(s.y, s.x); };
        breeze += .052 * (diffuse(wind) - breeze);
        low += .0032 * (breeze - low);
        leaves += .19 * (wind - leaves);
        drift += .000034 * (wind - drift);
        Pair gust = glm::clamp(.94 + 112. * drift, .28, 1.65);
        rustle = glm::max(.99968 * rustle, glm::max(1. - 1750. * (1. - rain), 0.));
        Pair field =
            gust * (gain.air * (breeze - low) + (.124 + .21 * rustle) * gain.trees * (leaves - breeze));

        swell += .000066 * (water - swell);
        foam += .107 * (diffuse(water) - foam);
        spray += .51 * (water - spray);
        Pair slosh = glm::clamp(.65 + 114. * swell, .05, 1.8);
        field += gain.shore * slosh * (.19 * foam + .013 * spray);
        field += (gain.jet + gain.paddle) * (.25 * foam + .066 * spray);

        // Common mechanical source with close stereo tyre hiss. Position and
        // distance come from the same world clock as the moving hulls/wheels.
        double road = random();
        piston += .016 * (road - piston);
        rumble += .003 * (piston - rumble);
        tyres += .17 * (road - tyres);
        rush += .00022 * (road - rush);
        field += gain.road * (.68 * (piston - rumble) + .12 * (tyres - piston) + .047 * leaves);
        // Uneven low-frequency exhaust pulses through a muffled hull. Use a
        // high-pass on the pressure step so there is no DC between strokes.
        if (--untilStroke <= 0.) {
            untilStroke += 1380. + 165. * road;
            exhaust += .13 + .046 * wind.x;
        }
        exhaust *= .991;
        block += .017 * (exhaust - block);
        hullNoise += .046 * (block - exhaust - hullNoise);
        field += gain.vessel * ((1.05 + 18. * rush) * (piston - rumble) + .09 * foam + hullNoise);

        patter += .28 * (rain - patter);
        field += gain.rain * (.145 * patter + .068 * foam);
        Pair dropsNear = gain.rain + .65 * gain.jet + .28 * gain.paddle;
        for (int i = 0; i < 2; ++i)
            field[i] += .23 * dropsNear[i] * drops[i].tick(rain[i], water[i], 46. * dropsNear[i]);
        if (gain.call.x > 1.e-6 || gain.call.y > 1.e-6) {
            callStep += .003 * (callTarget - callStep);
            callPhase += callStep * (1. + .12 * wind.x);
            if (callPhase > 2 * pi)
                callPhase -= 2 * pi;
            field += gain.call *
                     (.58 * sin(callPhase) + .28 * sin(2 * callPhase) + .14 * sin(3 * callPhase)) *
                     (1. + .51 * leaves.y);
        }
        left += field.x;
        rightChannel += field.y;
    }
};
} // namespace ik
