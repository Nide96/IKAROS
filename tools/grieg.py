"""Render Grieg's In the Hall of the Mountain King for the 120 s gameplay film.

Source: Edvard Grieg, Peer Gynt Suite No. 1, op. 46, IV, composer's piano
version. Leipzig, Edition Peters, plate 9563 (c. 1910), pp. 16-20. Public domain.
https://imslp.org/wiki/Peer_Gynt_Suite_No.1,_Op.46_(Grieg,_Edvard)#IMSLP66080
The scan has SHA-256 79362237c49a70a424edba8cc5bd9e1b25d415c50bb630e2511db87c033b7b0d.

Performance adaptation for IKAROS. All 88 bars, reduced inner parts, octave
doublings, instrumental colours, percussion on the score's accents and a tempo
curve fitted to the cuts. The sound is synthesized here, without samples.
Usage: python3 tools/grieg.py output.wav
"""

import argparse
from functools import cache

import numpy as np
from scipy import signal
from scipy.interpolate import PchipInterpolator
from scipy.io import wavfile

RATE = 48000
DURATION = 120
# Bar numbers start at one. Leave a second after bar 88 for the room to decay.
TIME = PchipInterpolator(
    [1, 2, 10, 18, 26, 34, 42, 50, 58, 66, 74, 78, 82, 88, 89],
    [0, 2, 16, 30, 44, 57, 68, 78, 87, 96, 104, 108, 112, 118, 119],
)
# Right hand, MIDI pitch and length in eighth notes. The second four bars
# answer the first four, sometimes an octave higher. E sharp sounds as F.
A = (
    ((59, 1), (61, 1), (62, 1), (64, 1), (66, 1), (62, 1), (66, 2)),
    ((65, 1), (61, 1), (65, 2), (64, 1), (60, 1), (64, 2)),
    ((59, 1), (61, 1), (62, 1), (64, 1), (66, 1), (62, 1), (66, 1), (71, 1)),
    ((69, 1), (66, 1), (62, 1), (66, 1), (69, 4)),
)
B = (
    ((66, 1), (68, 1), (70, 1), (71, 1), (73, 1), (70, 1), (73, 2)),
    ((74, 1), (70, 1), (74, 2), (73, 1), (70, 1), (73, 2)),
    ((66, 1), (68, 1), (70, 1), (71, 1), (73, 1), (70, 1), (73, 2)),
    ((74, 1), (70, 1), (74, 2), (73, 4)),
)
CADENCE = ((66, 1), (62, 1), (66, 1), (71, 1), (59, 4))
# Left hand by half bar. Bass, fifth, and upper voice in the piano ornaments.
TONIC = ((35, 42, 50), (35, 42, 50))
RELATIVE = ((38, 45, 54), (38, 45, 54))
DOMINANT = ((42, 49, 58), (42, 49, 58))
MIXED = ((38, 46, 58), (42, 49, 58))
BASS_A = (TONIC, ((35, 42, 49), (35, 42, 48)), TONIC, RELATIVE)
BASS_B = (DOMINANT, MIXED, DOMINANT, MIXED)

# Attack, release, harmonic rolloff, frequency of the main body resonance.
VOICES = {
    "pizz": (0.002, 0.068, 1.12, 340),
    "bassoon": (0.016, 0.035, 1.15, 510),
    "horn": (0.027, 0.066, 1.31, 620),
    "bow": (0.015, 0.052, 1.08, 1650),
    "brass": (0.009, 0.049, 0.86, 1160),
}
TABLE = 4096


def hz(key):
    return 440 * 2 ** ((key - 69) / 12)


@cache
def timbre(name, key):
    """Band-limited wavetable, with separate body and upper partials."""
    _, _, slope, formant = VOICES[name]
    rng = np.random.default_rng(100 * key + list(VOICES).index(name))
    partial = np.arange(1, min(160, int(14500 / hz(key))) + 1)
    freq = hz(key) * partial
    colour = 1 + 3.2 * np.exp(-2.7 * np.log(freq / formant) ** 2)
    if name == "bassoon":
        colour[1::2] *= 0.52
    if name == "bow":
        colour += 1.4 * np.exp(-10 * np.log(freq / 2900) ** 2)
    spec = colour * partial ** (-slope) * rng.uniform(0.76, 1.24, len(freq))
    spec *= np.exp(-freq / 5300)
    spectrum = spec / np.linalg.norm(spec) * np.exp(2j * np.pi * rng.random(len(freq)))
    split = np.clip((freq - 650) / 1300, 0, 1)
    return tuple(
        (np.fft.irfft(np.r_[0, spectrum * weight], n=TABLE) * TABLE / 2).astype("f")
        for weight in (1 - split, split)
    )


@cache
def plucked(key):
    """A stopped string with a short, bright attack and inharmonic upper modes."""
    t = np.arange(RATE, dtype="f") / RATE
    wave = np.zeros_like(t)
    for k in range(1, min(43, int(10900 / hz(key)))):
        freq = hz(key) * k * (1 + 0.000029 * k * k)
        amplitude = np.sin(k * 0.73) * k**-0.91
        amplitude *= 1 + 1.1 * np.exp(-3.2 * np.log(freq / 370) ** 2)
        phase = 2 * np.pi * freq * (t + 0.00023 * (1 - np.exp(-44 * t)))
        wave += amplitude * np.cos(phase) * np.exp(-t * (4.1 + 0.014 * freq))
    return wave * (0.48 / wave[: RATE // 25].std())


class Pit:
    def __init__(self):
        self.mix = np.zeros((RATE * DURATION, 2), dtype="f")
        self.rng = np.random.default_rng(46)

    def place(self, at, sound, level, pan):
        start = max(0, round(at * RATE))
        data = self.mix[start : start + len(sound)]
        angle = np.pi * (1 + pan) / 4
        data[:, 0] += sound[: len(data)] * (level * np.cos(angle))
        data[:, 1] += sound[: len(data)] * (level * np.sin(angle))

    def play(self, name, key, at, length, level, pan):
        attack, release, _, _ = VOICES[name]
        if name == "pizz":
            length = min(length, 0.6)
        r = self.rng
        t = np.arange(round((length + 4 * release) * RATE), dtype="f") / RATE
        env = (1 - np.exp(-2.5 * t / attack)) * np.exp(
            -np.maximum(t - length, 0) / release
        )
        env *= np.minimum(1, 120 * (t[-1] - t))
        if name == "pizz":
            snap = r.standard_normal(len(t), dtype="f") * np.exp(-190 * t)
            tone = plucked(key)[: len(t)] + 0.18 * snap
            self.place(at + r.uniform(-0.002, 0.003), tone * env, level, pan)
            return
        low, high = timbre(name, key)
        cents = r.normal(0, 6.7 if name == "bow" else 2.3)
        vibrato = 0.0048 if name == "bow" else 0.001
        drift = vibrato * np.sin(t * r.uniform(28, 37) + r.uniform(0, 6.28))
        drift += r.uniform(-0.018, 0.005) * np.exp(-65 * t)
        phase = np.cumsum(1 + drift, dtype=np.float64) * (
            TABLE * hz(key + cents / 100) / RATE
        )
        i = (phase + r.uniform(0, TABLE)).astype(np.int32) & (TABLE - 1)
        env *= 0.71 + 0.29 * np.exp(-9 * t)
        tone = low[i] + high[i] * (0.46 + 0.47 * np.exp(-19 * t))
        if name in ("bow", "bassoon"):
            noise = r.standard_normal(len(t), dtype="f")
            tone += (noise - np.roll(noise, 1)) * (0.028 * np.exp(-80 * t) + 0.003)
        self.place(
            at + r.uniform(-0.005, 0.008),
            tone * env,
            level * r.uniform(0.94, 1.06),
            pan,
        )

    def accent(self, at, key, level, crash=False):
        """A mallet strike on the bass pitch, plus cymbal on forte downbeats."""
        t = np.arange(int(RATE * 1.4), dtype="f") / RATE
        f = hz(key + 12 if key < 30 else key)
        phase = 2 * np.pi * f * (t + 0.004 * (1 - np.exp(-40 * t)))
        drum = np.sin(phase) + 0.48 * np.sin(1.51 * phase) + 0.21 * np.sin(2.04 * phase)
        noise = self.rng.standard_normal(len(t), dtype="f")
        drum = drum * np.exp(-5.4 * t) + 0.36 * noise * np.exp(-105 * t)
        self.place(at, drum * (1 - np.exp(-900 * t)), level, -0.09)
        if crash:
            for pan in (-0.71, 0.68):
                metal = self.rng.standard_normal(len(t), dtype="f")
                metal = np.diff(metal, prepend=0) * (1 - np.exp(-130 * t))
                self.place(at, metal * np.exp(-3.3 * t), 0.13 * level, pan)

    def lead(self, bar, phrase, transpose, gain):
        """Pass the same melody from low reeds to strings and finally brass."""
        offset = 0
        for key, width in phrase:
            key += transpose
            t = float(TIME(bar + offset / 8))
            length = float(TIME(bar + (offset + width) / 8)) - t
            length *= 0.91 if width == 4 else (0.56 if bar < 34 else 0.74)
            level = gain * (1.13 if offset == 4 else 0.95 if offset % 2 else 1.02)
            if bar < 26:
                self.play("bassoon", key, t, length, 0.69 * level, 0.14)
                self.play("pizz", key, t, length, 0.95 * level, -0.42)
                self.play("pizz", key + 12, t, length, 0.83 * level, 0.36)
                self.play("bow", key + 12, t, length, 0.38 * level, -0.12)
                self.play("bow", key, t, length, 0.34 * level, -0.37)
            else:
                register = key - 12 if 50 <= bar <= 73 else key
                self.play("bow", key, t, length, 0.42 * level, -0.57)
                for pan in (-0.66, -0.27, 0.25, 0.55):
                    self.play("bow", register, t, length, 0.46 * level, pan)
                self.play("horn", key - 12, t, length, 0.50 * level, 0.23)
                if bar >= 50:
                    self.play("brass", register - 12, t, length, 0.72 * level, -0.08)
                    self.play("bow", register - 12, t, length, 0.56 * level, 0.44)
                else:
                    self.play("pizz", key - 12, t, length, 0.52 * level, 0.56)
            offset += width
        assert offset == 8

    def bass(self, bar, halves, gain):
        for half, (root, fifth, top) in enumerate(halves):
            beat = 2 * half

            def note(delta, key, weight=1.0, voice="pizz", beats=0.64, beat=beat):
                x = bar + (beat + delta) / 4
                self.play(
                    voice,
                    key,
                    float(TIME(x)),
                    float(TIME(x + beats / 4) - TIME(x)),
                    weight * gain,
                    0.29 if voice == "pizz" else -0.24,
                )

            if bar in (24, 25, 48, 49):
                # The descending bass leads into the two changes of texture.
                walk = (23, 35, 33, 31) if bar in (24, 48) else (30, 28, 26, 25)
                for k, key in enumerate(walk[beat : beat + 2]):
                    note(k, key)
                    if bar >= 48:
                        note(k, key + 12, 0.69, "horn")
                        note(k, 47, 0.52, "bow")
                continue
            if bar < 26:
                note(0, root - 12, 1.08)
                note(1, fifth - 12, 0.88)
                note(0, root, 0.45, "horn")
            elif bar < 42:
                note(0, root)
                note(0, root - 12, 0.62, "horn")
                note(1, top, 0.52, "bow")
                pivot = 50 if (root, fifth) == (38, 46) else fifth
                for onset, pitch in ((1, pivot), (1.25, pivot - 1), (1.5, pivot)):
                    note(onset, pitch, 0.57, beats=0.26)
            elif bar < 50:
                note(0, root - 12, 0.78, "horn")
                for k, pitch in enumerate(
                    (root, fifth - 1, fifth, top, fifth - 1, fifth)
                ):
                    note(k / 3, pitch, 0.86 if not k else 0.59, beats=0.31)
            else:
                if root == 35:
                    run = (47, 45, 43, 42)
                elif root == 38 and fifth == 45:
                    run = (50, 49, 47, 45)
                elif root == 38:
                    run = (50, 49, 50, 52)
                    if bar >= 62:
                        root, run = 39, (51, 49, 51, 53)
                else:
                    run = (54, 53, 51, 49) if bar >= 62 else (54, 52, 50, 49)
                note(0, root, 0.85, "brass", 1.30)
                note(0, root - 12, 1.0, "horn", 1.16)
                for k, pitch in enumerate(run):
                    note(k / 2, pitch, 0.64, "bow", 0.41)
                    note(k / 2, pitch, 0.59, beats=0.43)
                self.accent(
                    float(TIME(bar + half / 2)),
                    root,
                    gain * (0.6 if half else 0.89),
                    not half and bar in (50, 58, 66),
                )

    def march(self):
        for key in (54, 66):
            self.play("horn", key, 0, 1.55, 0.34, 0.17)
            for pan in (-0.38, -0.21, 0.29):
                self.play("bow", key, 0, 1.57, 0.23, pan)
        for bar in range(2, 74):
            index = (bar - 2) % 24
            middle = 8 <= index < 16
            turn = index % 4
            phrase = (B if middle else A)[turn]
            if bar in (25, 49, 73):
                phrase = CADENCE
            if bar in (63, 65):
                phrase = tuple(
                    (75 if key == 74 else key, width) for key, width in phrase
                )
            transpose = -24 if bar < 26 else 0 if bar < 50 else 24
            if index % 8 >= 4 and bar < 50:
                transpose += 12
            gain = np.interp(
                bar,
                [2, 18, 26, 34, 42, 50, 58, 73],
                [0.50, 0.54, 0.62, 0.69, 0.82, 1, 1.05, 1.10],
            )
            self.lead(bar, phrase, transpose, gain)
            self.bass(bar, (BASS_B if middle else BASS_A)[turn], gain * 0.84)

    def coda(self):
        def chord(t, keys, gain, length=0.15):
            for k, key in enumerate(keys):
                self.play(
                    "brass", key, t, length, gain * 0.66, 0.27 if k % 2 else -0.31
                )
                self.play(
                    "bow", key + 12, t, length, gain * 0.42, -0.43 if k % 2 else 0.48
                )

        def strike(t, keys, gain):
            for k, key in enumerate((92, 93, 94)):
                self.play("bow", key, t - (3 - k) * 0.045, 0.042, gain * 0.56, -0.4)
            chord(t, keys, gain)
            for key in (86, 95):
                self.play("bow", key, t, 0.13, gain * 0.57, 0.43)
            self.accent(t, 35, 1.32 * gain, gain >= 1)

        bright, minor = (51, 52, 56, 59), (50, 54, 59)
        for bar in (74, 75, 78, 79, 82, 83, 84):
            t = float(TIME(bar))
            chord(t, (35, 47), 1.02)
            strike(
                t + 0.25,
                minor if bar in (75, 79) else bright,
                0.33 if bar == 84 else 1.14,
            )
        for bar in (76, 80):
            t = float(TIME(bar))
            self.lead(bar, A[2], 12, 1.2)
            self.lead(bar + 1, ((70, 1), (66, 1), (70, 1), (73, 1), (71, 4)), 12, 1.2)
            dominant = (49, 54, 58) if bar == 76 else (52, 54, 58, 61)
            for k, keys in enumerate(
                (
                    (43, 55),
                    (50, 55, 59),
                    (42, 54),
                    minor,
                    (30, 42),
                    dominant,
                    (35, 47),
                    minor,
                )
            ):
                chord(t + k / 4, keys, 0.88)
        for k, level in enumerate((0.39, 0.45, 0.52, 0.62, 0.79, 0.96)):
            strike(float(TIME(84.5 + k / 4)), bright, level)
        for k in range(24):
            t = float(TIME(86.5 + k / 16))
            key = 35 if k % 2 == 0 else 47
            self.play("pizz", key, t, 0.08, 0.39 + 0.042 * k, 0.1)
            self.accent(t, key, 0.1 + 0.013 * k)
        chord(float(TIME(88)), (23, 35), 1.66, 0.26)
        strike(float(TIME(88.25)), (47, *minor), 1.68)

    def finish(self):
        """Short early reflections and a diffuse, darker hall tail."""
        dry = self.mix.mean(axis=1)
        t = np.arange(2 * RATE, dtype="f") / RATE
        for side in range(2):
            ir = self.rng.standard_normal(len(t), dtype="f")
            ir *= np.exp(-3.9 * t) * (1 - np.exp(-28 * t))
            ir = signal.sosfilt(signal.butter(2, 4200, fs=RATE, output="sos"), ir)
            ir *= 0.30 / np.linalg.norm(ir)
            for delay, weight in ((0.019, 0.15), (0.038, -0.12), (0.064, 0.11)):
                ir[int((delay + self.rng.uniform(-0.004, 0.004)) * RATE)] += weight
            self.mix[:, side] += signal.oaconvolve(dry, ir.astype("f"))[: len(dry)]
        self.mix[:] = signal.sosfilt(
            signal.butter(2, (32, 13200), btype="bandpass", fs=RATE, output="sos"),
            self.mix,
            axis=0,
        )
        self.mix[-RATE // 3 :] *= np.linspace(1, 0, RATE // 3)[:, None]
        if not np.all(np.isfinite(self.mix)):
            raise ValueError("Non-finite signal")
        return (np.tanh(self.mix * (0.157 / self.mix.std())) * 29600).astype("<i2")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("wav")
    args = parser.parse_args()
    pit = Pit()
    pit.march()
    pit.coda()
    wavfile.write(args.wav, RATE, pit.finish())
