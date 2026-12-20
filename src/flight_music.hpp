#pragma once
#include "flight_scores.hpp"
#include "music_room.hpp"
#include <algorithm>
#include <span>

namespace ik {
// Two banks of public-domain scores. Both synthesizers (here and the archive
// piano in prelude.hpp) feed the same 48 kHz stereo mix. No sampled tracks.
class FlightMusic {
  public:
    static constexpr unsigned rate = 48000, bankSize = 4;
    struct Piece {
        const char *name;
        std::span<const uint32_t> notes;
        unsigned bpm, pickup; // quarter notes/min, pickup length in 48ths
        float attackMs, releaseMs, shimmer, detune, bass, drums, gain;
    };
    static constexpr std::array<Piece, 2 * bankSize> catalog{{
        {"Barcarolle", scores::m1741, 72, 24, 9, 335, .34f, .0026f, .57f, .31f, 1.04f},
        {"Clair de lune", scores::m1778, 75, 0, 62, 540, .19f, .0034f, .26f, 0, 1.11f},
        {"Chopin op. 28/4", scores::m468, 62, 48, 32, 235, .28f, .0017f, .77f, .34f, 0.84f},
        {"Intermezzo", scores::m535, 86, 0, 23, 290, .49f, .0032f, .49f, 0, 0.96f},
        {"Vivaldi RV 356", scores::m2048, 126, 24, 6, 105, .68f, .0036f, .87f, .94f, 0.9f},
        {"Prestissimo", scores::m1277, 168, 0, 11, 140, .54f, .0021f, 1.f, .84f, 0.79f},
        {"Chopin op. 10/12", scores::m743, 162, 0, 4, 116, .73f, .0045f, .89f, 1.f, 0.79f},
        {"Bach BWV 847", scores::m550, 114, 0, 5, 85, .58f, .0018f, .97f, .88f, 0.74f},
    }};

  private:
    // Each score gets its own harmonic spectrum, from a glassy bell to
    // filtered saws. The highest partial stays below Nyquist at MIDI 97.
    static const auto &colours() {
        static const auto table = [] {
            constexpr float bands[][9] = {{.11f, .17f, 0, .033f, .025f, 0, .019f, 0, .01f}, // hollow pluck
                                          {.13f, .069f, .042f, .013f, 0, 0, 0, 0, 0},       // soft pad
                                          {.29f, .08f, .041f, 0, .01f, 0, 0, 0, 0},         // warm keys
                                          {.07f, .19f, .05f, .06f, 0, .032f, 0, .012f, 0},  // reed
                                          {.48f, .33f, .21f, .17f, .12f, .09f, .07f, .035f, .022f},
                                          {.33f, .22f, .13f, .069f, .039f, .028f, .012f, 0, 0},
                                          {.18f, .31f, .14f, .22f, .08f, .086f, 0, .062f, 0},
                                          {.41f, .18f, .08f, .06f, .031f, 0, 0, 0, 0}};
            std::array<std::array<float, 4096>, catalog.size()> result{};
            const auto &wave = sineTable();
            for (unsigned id = 0; id < result.size(); ++id)
                for (unsigned i = 0; i < 4096; ++i)
                    for (unsigned h = 0; h < std::size(bands[id]); ++h)
                        result[id][i] += bands[id][h] * wave[(i * (h + 2)) & 4095];
            return result;
        }();
        return table;
    }

    // The carrier is one octave below the printed pitch. Its second partial
    // carries the note, the first reinforces the left hand and the other
    // partials decay after the attack. Two detuned oscillators add width.
    struct Voice {
        uint32_t phase, step, left, right, split;
        float gain, rise, attack, decay, release, gloss, sub, pan, colour;
        int hold;
    };
    std::array<Voice, 32> voices{};
    unsigned count = 0;
    MusicRoom room;
    struct Percussion {
        uint32_t kickPhase = 0, rimPhase = 0, noise = 92641;
        float kick = 0, bend = 0, rim = 0, hat = 0, low = 0, high = 0;
        float punch = 0, snap = 0;
        void thump() {
            kick = bend = 1;
            kickPhase = 0;
            punch = 0;
        }
        // Reinforce attacks in the score only. No metronome over rests.
        void accent(unsigned id, unsigned tick, float amount) {
            if (tick < catalog[id].pickup || amount == 0)
                return;
            unsigned beat = tick - catalog[id].pickup;
            if (id == 0) { // 6/8
                if (beat % 144 == 0)
                    thump();
                if (beat % 144 == 72)
                    rim = .58f;
            } else if (id == 2) { // 2/2
                if (beat % 96 == 0)
                    thump();
                if (beat % 96 == 48)
                    rim = .58f;
            } else {
                const unsigned b = beat % 192;
                bool halfTime = id == 5 || id == 6;
                if (b == 0 || (!halfTime && b % 48 == 0) || (id == 5 && b == 128) ||
                    (id == 6 && (b == 72 || b == 132)))
                    thump();
                if (halfTime ? b == 96 : b % 96 == 48)
                    rim = 1;
            }
            if (beat % 48 == (id == 5 ? 32u : 24u))
                hat = .72f;
            else if (beat % 48 == 0)
                hat = .26f;
        }
        float tick(const float *sine) {
            // Short pitch drop, band-limited noise for the rim and air.
            noise = noise * 1664525u + 1013904223u;
            float grain = float(noise >> 8) * (1.f / 8388608) - 1.f;
            low += .24f * (grain - low);
            high += .69f * (grain - high);
            kickPhase += uint32_t(4205489.f + 11632203.f * bend);
            rimPhase += 16732477u;
            punch += .035f * (1.f - punch);
            snap = rim == 0 && snap < 1.e-7f ? 0.f : snap + .072f * (rim - snap);
            float drum = punch * kick * (.27f * sine[kickPhase >> 20] + .079f * sine[(kickPhase * 2) >> 20]);
            drum += snap * (.145f * (high - low) + .091f * rim * sine[rimPhase >> 20]);
            drum += .16f * hat * (grain - high);
            kick = kick < 1.e-6f ? 0.f : kick * .99975f;
            bend = bend < 1.e-6f ? 0.f : bend * .997f;
            rim = rim < 1.e-6f ? 0.f : rim * .99958f;
            hat = hat < 1.e-6f ? 0.f : hat * .99893f;
            return drum;
        }
    } rhythm;

    // Damped stereo echo at three eighths of a quarter-note. At 24 kHz
    // the two delay lines fit in 72 KiB even for the slowest piece.
    struct Echo {
        struct Frame {
            float l, r;
        };
        static constexpr unsigned size = 9000;
        std::array<Frame, size> line{};
        unsigned write = 0;
        Frame filter{}, out{};
        void process(float &l, float &r, unsigned frame, unsigned length, float wet) {
            filter.l += .33f * (l - filter.l);
            filter.r += .33f * (r - filter.r);
            if (!(frame & 1)) {
                Frame &tap = line[write];
                out = tap;
                tap = {filter.r + .39f * out.r, filter.l + .39f * out.l};
                if (++write == std::clamp(length, 1u, size))
                    write = 0;
            }
            l += wet * out.l;
            r += wet * out.r;
        }
    } echo;

    uint32_t seed = 0;
    unsigned current = 0, selected = 0, cursor = 0, tick = 0, onset = 0, end = 0;
    unsigned banks[2]{}, last[2]{bankSize, bankSize};
    unsigned delay = 0, pending = 0, fade = 0, fadeLength = 0, silence = 0;
    bool fast = false;
    size_t index = 0;
    static constexpr unsigned tail = rate * 4;
    const Piece &piece() const { return catalog[current]; }
    unsigned at(unsigned t) const {
        return unsigned((uint64_t(t) * (rate * 60 / 48) + piece().bpm / 2) / piece().bpm);
    }
    unsigned draw(bool sport) {
        // Each bank is exhausted before a title can return. At the boundary
        // exclude its previous last song from the first draw.
        auto &pool = banks[sport];
        constexpr unsigned all = (1u << bankSize) - 1;
        if (!pool)
            pool = all;
        seed = 1664525u * seed + 1013904223u;
        unsigned choice = (seed >> 24) % bankSize;
        while (!(pool & (1u << choice)) || choice == last[sport])
            choice = (choice + 1) % bankSize;
        pool &= ~(1u << choice);
        last[sport] = choice;
        return choice + (sport ? bankSize : 0);
    }
    void start() {
        current = selected;
        index = cursor = end = count = fade = 0;
        delay = at(18) / 2;
        tick = piece().notes.front() & 511;
        onset = at(tick);
        room = {};
        echo = {};
        rhythm = {};
    }
    void change(unsigned fadeFrames) {
        selected = draw(fast);
        pending = silence = 0;
        if (!cursor || cursor >= end)
            start();
        else if (!fade)
            fade = fadeLength = fadeFrames;
    }
    void note(uint32_t word, float accent) {
        // See tools/flight_scores.py for the packing and historical editions.
        unsigned length = (word >> 9) & 1023;
        int key = (word >> 19) & 127;
        bool lower = (word >> 26) & 1;
        float velocity = .32f + .68f * float(word >> 27) / 31.f;
        const auto &p = piece();
        // Soften the upper register without breaking melodic intervals.
        float treble = std::clamp((key - 57) / 24.f, 0.f, 1.f);
        float depth = lower ? std::clamp((64 - key) / 13.f, 0.f, 1.f) : .1f;
        float gain = .091f * velocity * accent * (1.f - .39f * treble);
        if (key > 84)
            gain *= .79f;
        if (lower && key >= 53)
            gain *= .76f;
        unsigned slot = count;
        if (count < voices.size())
            ++count;
        else
            slot = unsigned(std::min_element(voices.begin(), voices.end(),
                                             [](auto &a, auto &b) { return a.gain < b.gain; }) -
                            voices.begin());
        Voice &v = voices[slot];
        v = {};
        v.step = uint32_t(4294967296. * 220. / rate * std::exp2((key - 69) / 12.));
        v.split = uint32_t(2.f * v.step * p.detune);
        v.pan = std::clamp(.011f * (key - 60) + .083f * float(int(index % 3) - 1), -.34f, .34f);
        v.gain = gain;
        v.attack = 1.f / (48.f * p.attackMs);
        v.decay = std::exp(-(current < bankSize ? .67f : 1.86f) / rate);
        v.release = std::exp(-1.f / (48 * p.releaseMs));
        v.hold = int(at(length));
        v.sub = p.bass * depth * (key < 35 ? .15f : 1.27f);
        v.gloss = p.shimmer * (1 - .73f * treble);
        v.colour = (1.f - .63f * treble) * (lower ? .84f : .66f);
        end = std::max(end, cursor + unsigned(v.hold) + tail);
    }
    void chord() {
        const auto &p = piece();
        const auto first = index;
        do {
            ++index;
        } while (index < p.notes.size() && !(p.notes[index] & 511));
        const float pulse = tick >= p.pickup && (tick - p.pickup) % 48 == 0 ? 1.f : .84f;
        const float accent = pulse / std::sqrt(1.f + .33f * float(index - first - 1));
        for (auto i = first; i < index; ++i)
            note(p.notes[i], accent);
        rhythm.accent(current, tick, p.drums);
        if (index < p.notes.size()) {
            tick += p.notes[index] & 511;
            onset = at(tick);
        } else
            onset = UINT32_MAX;
    }

  public:
    FlightMusic() {
        (void)colours();
        shuffle(0);
    }
    // Seed live playback once, separately from physics, weather and effects.
    void shuffle(uint32_t value, bool sport = false) {
        fast = sport;
        pending = silence = 0;
        seed = value;
        banks[0] = banks[1] = 0;
        last[0] = last[1] = bankSize;
        selected = draw(fast);
        start();
    }
    const char *name() const { return catalog[selected].name; }
    void firstTrack(int number) {
        if (number < 1 || number > int(catalog.size())) return;
        // Reserve the requested opening title in an otherwise fresh shuffle.
        selected = unsigned(number - 1);
        fast = selected >= bankSize;
        last[fast] = selected % bankSize;
        banks[fast] = ((1u << bankSize) - 1) & ~(1u << last[fast]);
        pending = silence = 0;
        start();
    }
    void next(bool sport) {
        fast = sport;
        change(rate / 4);
    }
    void mix(double &left, double &right, bool sport, bool breathe) {
        // Debounce mode changes in sample time. Neither stutters nor camera
        // cuts can keep restarting a track, and pause freezes the counter.
        if (sport == fast)
            pending = 0;
        else if (++pending >= 3 * rate) {
            fast = sport;
            change(rate);
        }
        if (cursor >= end && index == piece().notes.size()) {
            if (fade)
                start();
            else if (breathe && silence++ < 15 * rate)
                return;
            else
                change(0);
        }
        if (cursor == onset)
            chord();
        const auto &p = piece();
        const float *sine = sineTable().data();
        const float *colour = colours()[current].data();
        float l = 0, r = 0;
        for (unsigned i = 0; i < count;) {
            auto &v = voices[i];
            if (v.gain < 1.e-5f) {
                v = voices[--count];
                continue;
            }
            v.phase += v.step;
            v.left += v.step * 2 - v.split;
            v.right += v.step * 2 + v.split;
            v.rise += v.attack * (1.f - v.rise);
            const uint32_t a = v.phase;
            const float edge = .48f * sine[(4 * a) >> 20] + .29f * sine[(6 * a) >> 20] +
                               .115f * sine[(8 * a) >> 20] + .078f * sine[(10 * a) >> 20];
            const float body = .64f * sine[(2 * a) >> 20] + v.gloss * edge + v.sub * sine[a >> 20];
            const float tone = body + v.colour * colour[(2 * a) >> 20];
            const float amp = v.gain * v.rise;
            l += amp * (tone + .39f * sine[v.left >> 20]) * (1 - v.pan);
            r += amp * (tone + .39f * sine[v.right >> 20]) * (1 + v.pan);
            v.gain *= --v.hold > 0 ? v.decay : v.release;
            v.gloss *= .99981f;
            ++i;
        }
        constexpr float depth[] = {.24f, .32f, .15f, .19f, .23f, .14f, .095f, .16f};
        echo.process(l, r, cursor, delay, depth[current]);
        room.mix(l, r);
        if (p.drums > 0) {
            float duck = 1.f - .48f * rhythm.kick * p.drums;
            float drums = rhythm.tick(sine) * p.drums;
            l = l * duck + drums;
            r = r * duck + drums;
        }
        float envelope = std::min(1.f, float(cursor) / (rate * .44f));
        if (fade)
            envelope *= float(fade) / fadeLength;
        if (index == p.notes.size())
            envelope *= std::min(1.f, float(end - cursor) / rate);
        left += l * envelope * p.gain;
        right += r * envelope * p.gain;
        ++cursor;
        if (fade && !--fade)
            start();
    }
};
} // namespace ik
