#pragma once
#include "immersion.hpp"
#include "impact.hpp"
#include "soundtrack.hpp"
#include <SDL3/SDL.h>
namespace ik {
// Four independent rotor blade-pass oscillators and filtered noise. No sampled audio.
struct Sound {
    SDL_AudioStream *stream = nullptr;
    Soundtrack track;
    void silence() {
        if (stream)
            SDL_ClearAudioStream(stream);
        track.interrupt();
        vol = 0;
        impact = 0;
        rpm.fill(0.);
        windGain = 0;
    }
    std::array<double, 4> phase{}, rpm{};
    uint32_t seed = 79;
    double lp = 0, high = 0, impact = 0, vol = 0, windGain = 0;
    // Châssis, claquement des bras, frottement des patins. Les enveloppes
    // suivent les poses à 480 Hz, y compris les rebonds après le premier choc.
    std::vector<F> contactGain;
    double impactTime = -1, impactFrame = -1, impactRate = 1, impactPan = 0;
    void followImpact(ImpactView hit, double playback = 1) {
        if (!hit) {
            impactTime = -1;
            return;
        }
        impact = 0; // Ne pas doubler le choc avec le bruit de secours.
        if (playback <= 0 || hit.time >= Impact::length) {
            impactTime = -1;
            return;
        }
        if (impactTime < 0 || hit.time < impactFrame) {
            impactTime = hit.time;
            const auto &event = *hit.event;
            const auto &first = event.poses.front();
            V relative = first.v - event.obstacleVelocity;
            double speed = glm::length(relative);
            double incidence = sat(abs(glm::dot(relative, event.normal)) / max(.1, speed));
            double energy = .13 + .87 * event.intensity;
            double strike = energy * (.38 + .62 * incidence);
            double snap = strike, slide = 0;
            impactPan = -.26 * glm::dot(first.q * right, event.normal);
            contactGain.resize(event.poses.size());
            for (size_t i = 0; i < event.poses.size(); ++i) {
                const auto &p = event.poses[i];
                if (i) {
                    // Détecter les reprises de contact par l'impulsion, pas par
                    // des délais artificiels. L'accélération en vol reste sous le seuil.
                    double dv = glm::length(p.v - event.poses[i - 1].v);
                    double rebound = i > 5 ? .68 * sm(.34, 7., dv) : 0.;
                    strike = max(.955 * strike, rebound);
                    snap = max(.786 * snap, rebound);
                }
                double gap = abs(glm::dot(p.p - event.origin, event.normal));
                V tangent = p.v - event.normal * glm::dot(p.v, event.normal);
                double rub = sm(.12, 12., glm::length(tangent)) * (1. - sm(.13, .29, gap));
                slide = max(.951 * slide, rub);
                contactGain[i] =
                    event.soft ? F(.46 * strike, .14 * snap, .34 * slide) : F(strike, snap, slide);
            }
        }
        if (impactRate != playback || abs(hit.time - impactTime) > .13 * playback)
            impactTime = hit.time;
        impactFrame = hit.time;
        impactRate = playback;
    }
    void knock(double &l, double &r) {
        double t = impactTime;
        impactTime += impactRate / 48000.;
        if (t >= Impact::length)
            return;
        double tick = min(t / step, double(Impact::ticks));
        size_t i = min(size_t(tick), contactGain.size() - 2);
        F gain = glm::mix(contactGain[i], contactGain[i + 1], float(tick - i));
        // Bruit déterministe indexé en temps simulé. Le ralenti et le retour
        // arrière retrouvent la même texture sans toucher à la graine des rotors.
        auto grain = [t](double hz, uint32_t salt) {
            double x = t * hz;
            uint32_t k = uint32_t(x);
            return 2. * std::lerp(unit(k + salt), unit(k + salt + 1), sm(0., 1., x - k)) - 1.;
        };
        double edge = sm(0., .00065, t) * sm(0., .022, Impact::length - t);
        double body = gain.x * (1.28 * grain(385., 353) + .47 * grain(1380., 597));
        double crack = gain.y * .84 * grain(10800., 821);
        double grit = gain.z * (.28 + .15 * grain(81., 47));
        l += edge * ((body + crack) * (1. - impactPan) + grit * grain(5830., 281));
        r += edge * ((body + crack) * (1. + impactPan) + grit * grain(6370., 727));
    }
    // Deux bandes de bruit d'eau, gerbe et impacts retardés des gouttes.
    double waterTime = -1, rate = 1, force = 0, entry = 0, lens = 0, deep = 0, foam = 0, scatter = 0,
           lowL = 0, lowR = 0;
    void follow(WaterView wet, double playback = 1) {
        if (!wet || playback == 0) {
            waterTime = -1;
            return;
        }
        if (waterTime < 0 || abs(wet.time - waterTime) > .13) {
            waterTime = wet.time;
            deep = foam = scatter = lowL = lowR = 0;
        }
        rate = playback;
        force = wet.event->intensity;
        entry = wet.event->entry;
        lens = wet.event->lens;
    }
    void splash(double &l, double &r, bool fpv) {
        double t = waterTime;
        waterTime += rate / 48000.;
        double a = rnd(), b = rnd();
        deep += .021 * (a - deep);
        foam += .286 * (a - foam);
        scatter += .41 * (b - scatter);
        double wet = max(0., t - entry), envelope = sm(0, .009, wet);
        double pressure = exp(-t * 52.) * .32 + envelope * exp(-wet * 18.) * (1.9 + 3.8 * force);
        double spray = envelope * exp(-wet * (6.1 - 2.6 * force)) * (.36 + .7 * force);
        double falling = sm(.045, .15, wet) * exp(-wet * 2.9) * (.5 + force);
        double pops = .18 + sq(unit(uint32_t(wet * 111) + 398));
        // Short pressure resonances after the lens crosses the surface.
        // Index each irregular pocket by simulated time so that a seek or
        // slow-motion replay does not shift the individual bubbles.
        if (track.scene != Listening::Raw) {
            spray *= .74;
            pressure *= .84;
            if (wet > 0. && wet < 1.05) {
                for (unsigned channel = 0; channel < 3; ++channel) {
                    const double width = .067 + .017 * channel;
                    const auto block = uint32_t(wet / width);
                    const auto salt = block + 483 * channel + 51;
                    const double age = wet - width * (block + .39 * unit(salt + 91));
                    if (age <= 0.)
                        continue;
                    const double size = unit(salt + 971);
                    const double hz = 146. + 780. * size * size;
                    const double envelope = sm(0., .0022, age) * (1. - sm(.34 * width, .59 * width, age));
                    const double pop = sin(2 * pi * hz * age * (1. + 3. * age)) * envelope *
                                       exp(-age * (54. + 68. * size) - 2.4 * wet) * (.044 + .12 * force);
                    const double pan = .62 * (2. * unit(salt + 137) - 1.);
                    l += pop * (1. - pan);
                    r += pop * (1. + pan);
                }
            }
        }
        double splash = deep * pressure + foam * spray;
        l += splash + falling * pops * (.94 * scatter + .26 * foam);
        r += .89 * splash + falling * pops * (.52 * scatter + .7 * foam) + .32 * scatter * spray;
        if (fpv) {
            double under = sm(-.015, .062, t - lens);
            lowL += .055 * (l - lowL);
            lowR += .055 * (r - lowR);
            double carrier = 1. - sm(.31, .91, t - lens);
            l = carrier * std::lerp(l, lowL * .71, under);
            r = carrier * std::lerp(r, lowR * .71, under);
        }
    }
    // A pair of short mechanical transients. Feed the existing 48 kHz stereo
    // stream directly because the flight mixer stops on the result screen.
    void shutter(double volume) {
        if (!stream || volume <= 0.)
            return;
        std::array<float, 2 * 6720> pcm{};
        uint32_t state = 0x924ea71u;
        double low = 0.;
        for (size_t i = 0; i < pcm.size() / 2; ++i) {
            state = 1664525u * state + 1013904223u;
            const double noise = (state >> 8) / 8388608. - 1.;
            low += .32 * (noise - low);
            const bool closing = i >= 2784;
            const double t = (i - (closing ? 2784 : 0)) / 48000.;
            const double envelope = std::min(1., t * 4600.) * std::exp(-t * (closing ? 93. : 147.));
            const double body = std::sin((closing ? 2639. : 4210.) * t);
            const float sample = float(volume * (closing ? .62 : .84) * envelope *
                                       (.38 * (noise - low) + .36 * body));
            pcm[2 * i] = pcm[2 * i + 1] = sample;
        }
        SDL_PutAudioStreamData(stream, pcm.data(), int(sizeof(pcm)));
        SDL_FlushAudioStream(stream);
    }
    void init() {
        track.player.shuffle(uint32_t(SDL_GetPerformanceCounter()));
        SDL_AudioSpec spec{SDL_AUDIO_F32, 2, 48000};
        stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
        if (stream)
            SDL_ResumeAudioStreamDevice(stream);
        else
            std::cerr << "Audio indisponible : " << SDL_GetError() << "\n";
    }
    void close() {
        if (stream)
            SDL_DestroyAudioStream(stream);
        stream = nullptr;
    }
    double rnd() {
        seed = 1664525u * seed + 1013904223u;
        return (double(seed) / 2147483648. - 1.);
    }
    void synth(float *out, int n, const Flight &f, bool fly, bool fpv, double volume, float pan) {
        const bool live = track.scene != Listening::Raw;
        // Preserve the dry export balance. In the interactive mix, tame
        // the blade fundamental and the shared high-frequency air noise.
        const double motorLevel = live ? .45 : 1.;
        double air = fly ? min(1., glm::length(f.a.v - f.wind) / 16.) : .06;
        for (int k = 0; k < n; k++) {
            double r = rnd();
            lp += .037 * (r - lp);
            high += .38 * (r - high);
            windGain += .00039 * (air - windGain);
            vol += .0008 * (volume - vol);
            double noise = lp * (.22 + windGain * 1.17) + high * (.007 + windGain * .035);
            if (live)
                noise *= fly ? .36 : .09;
            double l = noise, rgt = noise + lp * (live ? .008 : .025);
            for (int j = 0; j < 4; j++) {
                rpm[j] += .0027 * ((fly ? f.rpm[j] : 0) - rpm[j]);
                double rate = rpm[j] / 60.;
                phase[j] += 2 * pi * (rate * (1 + .0017 * j)) / 48000.;
                if (phase[j] > 2 * pi)
                    phase[j] -= 2 * pi;
                double p = phase[j], a = rate / 365.;
                double sample = (sin(p * 3) * .125 + sin(p) * .075 + sin(6 * p) * .044 + sin(9 * p) * .023 +
                                 (live ? .074 : .18) * high) *
                                a * motorLevel;
                double pos = clamp(pan + (j == 0 || j == 3 ? -.29 : .29), -.95, .95);
                l += sample * (1. - pos) * (fpv ? .88 : .65);
                rgt += sample * (1. + pos) * (fpv ? .88 : .65);
            }
            if (live)
                track.mix(l, rgt);
            if (waterTime >= 0)
                splash(l, rgt, fpv);
            else if (impactTime >= 0)
                knock(l, rgt);
            double hit = impact * (3 * lp + .58 * high);
            impact *= .99961;
            out[2 * k] = float(tanh(vol * (l + hit)));
            out[2 * k + 1] = float(tanh(vol * (rgt + hit)));
        }
    }
    void pump(const Flight &f, bool fly, bool fpv, double volume, float pan = 0) {
        if (!stream)
            return;
        if (volume <= 0.) {
            if (vol > 0)
                silence();
            return;
        }
        int queued = SDL_GetAudioStreamQueued(stream);
        if (queued < 0)
            return;
        float chunk[1024];
        for (int i = queued; i < 4 * 4096; i += 4096) {
            synth(chunk, 512, f, fly, fpv, volume, pan);
            SDL_PutAudioStreamData(stream, chunk, sizeof(chunk));
        }
    }
};
} // namespace ik
