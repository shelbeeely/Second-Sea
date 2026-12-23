"""Original score and Foley. No sampler, synthesizer plug-ins or sound files.

All times are seconds except the MIDI pitches. The picture cuts between two
worlds, so the sound does too: every ambience bed is authored twice, above and
below the waterline, and one curve decides which side of it the lens is on.
"""
from pathlib import Path
import argparse
import json
import numpy as np
from scipy.signal import butter, sosfilt, fftconvolve, lfilter
from scipy.ndimage import maximum_filter1d, uniform_filter1d
from scipy.io import wavfile

SR = 48000
DURATION = 51
N = SR * DURATION
TAU = 2 * np.pi
BEAT = .75                       # 80 bpm; one beat is eighteen frames
LOUDNESS = -16.0                 # integrated target, LUFS

# The signal is A-D-E: a fourth, then a step. The light asks, the whale sings
# it back an octave lower, and the light says it once more as she leaves.
CALL = [(6.75, 69), (7.5, 74), (9, 76)]
REPLY = [(24, 57), (24.75, 62), (26.25, 64)]
RETURN = [(37.5, 69), (38.25, 74), (39.75, 76)]
# Once more at the very end, as small as a music box: the lamp in the bottle.
KEPT = [(46.5, 69), (47.25, 74), (48.75, 76)]

# Start, bass, voicing, level. D minor with the third withheld until the
# breach; the only D major chords are the farewell, the title and the last.
CHORDS = [
    (0, 38, (45, 52, 57), .30),                  # D open fifth, added ninth
    (3, 34, (41, 50, 57), .34),                  # B flat major seventh
    (6, 38, (45, 50, 52, 57), .40),              # D suspended: all three signal notes fit
    (9, 36, (43, 50, 52, 59), .46),              # C, reaching up to the E
    (10.5, 34, (41, 50, 57, 64), .44),           # below: B flat, raised fourth
    (12, 33, (40, 50, 55, 60), .46),
    (13.5, 31, (43, 50, 58, 65), .60),
    (15, 38, (45, 53, 57, 60, 64), .98),         # breach: the minor third at last
    (18, 34, (41, 50, 57, 60, 65), .86),
    (19.5, 31, (43, 50, 58, 62, 65), 1.0),       # she falls back
    (20.25, 33, (45, 53, 57, 60), .80),
    (21.75, 36, (43, 50, 52, 55), .52),
    (22.5, 38, (45, 52, 53), .26),               # the eye: nearly nothing
    (24.75, 31, (43, 50, 58), .32),
    (26.25, 36, (43, 52, 55, 62), .42),
    (27.75, 33, (45, 52, 55, 62), .44),
    (28.5, 29, (41, 48, 57, 64, 67), .62),       # descent: F major ninth
    (30, 31, (43, 50, 59, 64, 69), .68),
    (31.5, 34, (41, 50, 57, 64, 65), .78),
    (33, 36, (43, 52, 58, 62, 67), .86),
    (34.5, 33, (45, 52, 55, 62), .70),
    (36, 38, (45, 54, 57, 64), .46),             # surface: D major, first time
    (38.25, 35, (42, 50, 57, 62), .50),
    (39.75, 31, (43, 50, 59, 66), .60),
    (40.5, 34, (41, 50, 57, 64), .82),           # the city from the surface
    (42, 38, (45, 54, 57, 62, 64, 69), .90),     # title
    (43.5, 31, (50, 59, 66), .34),               # drawing back: only a thread of it
    (45, 34, (41, 50, 57, 65), .56),             # B flat, C, D: the whole bottle, and the room
    (46.5, 36, (43, 52, 55, 64), .70),
    (48, 38, (45, 54, 57, 62, 66), .92),         # and there it stands
]
# Solo line, mostly in the cello register. (start, length, pitch, level)
MELODY = [
    (1.5, 2.6, 57, .30), (4.5, 1.6, 53, .24),
    (11.25, 1.4, 60, .34), (12.75, 1.4, 62, .38), (14.25, .8, 65, .46),
    (15, .72, 62, .75), (15.75, .72, 69, .85), (16.5, 1.5, 76, .95),
    (18, .75, 74, .82), (18.75, .75, 72, .74), (19.5, 1.5, 69, .72),
    (21, 1.4, 67, .42),
    (28.5, 1.5, 69, .52), (30, 1.5, 74, .62), (31.5, 1.5, 76, .74),
    (33, 1.5, 79, .82), (34.5, 1.5, 76, .60),
    (40.5, 1.4, 65, .44), (42, 1.45, 66, .55),
    (45, 1.5, 65, .34), (46.5, 1.5, 67, .46), (48, 2.2, 69, .56),
]
# Which side of the surface the lens is on: 0 in air, 1 under water.
UNDER = [(0, 0), (10.48, 0), (10.52, 1), (14.98, 1), (15.02, 0), (22.48, 0), (22.52, 1),
         (35.98, 1), (36.02, 0), (36.9, 0), (39.4, .72), (43.5, .72), (45.6, 0), (51, 0)]
# Then the lens draws back and the sea turns out to be in a bottle. There is no
# cut: the walls come into the frame at 44.1 s and have closed by 46, and the
# surf goes small behind them as a quiet room opens. The room is ashore, and
# the first sea is a long way off behind its window.
GLASS = 44.15
CLOSED = 46.0


def hz(midi):
    return 440 * 2 ** ((midi - 69) / 12)


def clock(length):
    return np.arange(round(SR * length)) / SR


def smooth(t):
    t = np.clip(t, 0, 1)
    return t * t * (3 - 2 * t)


def curve(points, t):
    x, y = zip(*points)
    return np.interp(t, x, y)


def band(x, low, high, order=2):
    return sosfilt(butter(order, [low, high], btype="bandpass", fs=SR, output="sos"), x)


def low(x, f, order=2):
    return sosfilt(butter(order, f, btype="lowpass", fs=SR, output="sos"), x)


def table(weights):
    """One cycle of a harmonic series, with fixed phases, for interpolation."""
    x = np.arange(4097) / 4096
    y = sum(w * np.sin(TAU * h * x + 1.7 * h * h) for h, w in enumerate(weights, 1))
    return y / np.sqrt(np.mean(y * y))


def play(tab, cycles):
    p = (cycles % 1) * 4096
    i = p.astype(int)
    return tab[i] + (tab[i + 1] - tab[i]) * (p - i)


def loudness(x):
    """Integrated loudness after ITU-R BS.1770-4 for a 48 kHz stereo signal."""
    y = lfilter([1.53512485958697, -2.69169618940638, 1.19839281085285],
                [1, -1.69065929318241, .73248077421585], x)
    y = lfilter([1, -2, 1], [1, -1.99004745483398, .99007225036621], y)
    block, hop = int(.4 * SR), int(.1 * SR)
    total = np.concatenate([[0], np.cumsum((y ** 2).sum(0))])
    starts = np.arange(0, x.shape[1] - block, hop)
    power = (total[starts + block] - total[starts]) / block
    level = -.691 + 10 * np.log10(power + 1e-12)
    power = power[level > -70]
    gate = -.691 + 10 * np.log10(power.mean()) - 10
    power = power[-.691 + 10 * np.log10(power) > gate]
    return -.691 + 10 * np.log10(power.mean())


def render(cache, output):
    rng = np.random.default_rng(17446)
    mix = np.zeros((2, N))
    hall, deep = np.zeros((2, N)), np.zeros((2, N))
    T = clock(DURATION)
    wet = curve(UNDER, T)
    events = []

    def place(name, start, signal, gain, pan=0, room=.23, pitch=None, sea=0):
        """`room` feeds the hall, `sea` the long dark reverb of open water."""
        k = int(round(start * SR))
        begin, end = max(0, -k), min(len(signal), N - k)
        if end <= begin:
            return
        clip = signal[begin:end] * gain
        dest = slice(k + begin, k + end)
        for ch, side in enumerate((-1, 1)):
            part = clip * np.sqrt(.5 + side * pan * .5)
            mix[ch, dest] += part
            hall[ch, dest] += part * room
            deep[ch, dest] += part * sea
        events.append(dict(source=name, start=start, end=(k + end) / SR, midi=pitch))

    def noise(n, lo, hi):
        y = band(rng.normal(size=n), lo, hi)
        return y / max(1.e-9, y.std())

    def drift(n, rate, depth):
        """Slow random wander, for players who are never quite in tune."""
        points = max(3, int(n / SR * rate) + 2)
        return depth * np.interp(np.arange(n), np.linspace(0, n, points), rng.normal(size=points))

    # ---- Instruments ----------------------------------------------------
    def strings(name, at, length, key, level, pan, attack=.62, release=1.5, bright=1., players=6, sea=0):
        t = clock(length + release)
        env = smooth(t / attack) * smooth((length + release - t) / release)
        env *= .90 + .10 * np.sin(TAU * t / max(length, 1.5) - 1.2)
        f = hz(key)
        count = max(3, min(46, int(8200 / f)))
        tab = table([h ** -1.02 * np.exp(-h * f / (2100 * bright)) for h in range(1, count)])
        for i in range(players):
            vib = .0032 * np.sin(TAU * (5.1 + .5 * rng.random()) * t + rng.uniform(0, TAU)) * smooth((t - .3) / .9)
            cents = (i - (players - 1) / 2) * .0021 + drift(len(t), 1.7, .0011)
            tone = play(tab, np.cumsum(f * (1 + vib + cents)) / SR + rng.random())
            rosin = noise(len(t), max(300, f * 2), 6000) * .035
            spread = np.clip(pan + (i / (players - 1) - .5) * .7, -.95, .95)
            place(name, at, (tone + rosin) * env, level / players ** .5, spread, .50, key, sea)

    def horn(name, at, length, key, level, pan=0, room=.7, sea=0, soft=False):
        """Brass speaks darkly, opens as it swells, and closes again."""
        t = clock(length + .9)
        f = hz(key)
        swell = smooth(t / (.16 if soft else .075)) * smooth((length + .9 - t) / .95)
        swell *= .82 + .18 * np.exp(-t * 3)
        open_ = np.clip(swell, 0, 1) ** 1.6 * (.55 if soft else 1)
        scoop = 1 - .022 * np.exp(-t * 26)
        for side in (-1, 1):
            vib = 1 + .0026 * np.sin(TAU * 4.6 * t + side) * smooth((t - .35) / .5) + side * .0014
            cycles = np.cumsum(f * scoop * vib) / SR
            sound = np.zeros_like(t)
            for h in range(1, max(4, min(15, int(9000 / f)))):
                sound += h ** -.72 * open_ ** (.28 * (h - 1)) * np.exp(-h * f / 3000) * np.sin(TAU * h * cycles + h * h)
            sound += .05 * noise(len(t), 500, 3800) * np.exp(-t * 18)
            place(name, at, sound * swell, level * .115, np.clip(pan + side * .16, -1, 1), room, key, sea)

    def glass(at, key, level, pan, name="City lights", sea=.8):
        t = clock(3.4)
        f = hz(key)
        sound = sum(a * np.sin(TAU * f * r * t + r) * np.exp(-t * d) for r, a, d in
                    [(1, 1, 1.5), (2.756, .42, 2.6), (5.404, .17, 4.4), (8.93, .06, 7)])
        place(name, at, sound * smooth(t / .004), level, pan, .55, key, sea)

    def whale(name, at, points, level, pan, throat, breath=.05, sea=.75):
        """Sung glides through three resonances. Points are (seconds, hertz)."""
        length = points[-1][0]
        t = clock(length)
        f = np.exp(uniform_filter1d(np.log(curve(points, t)), int(.16 * SR), mode="nearest"))
        f *= 1 + .011 * np.sin(TAU * 4.3 * t) * smooth(t / .8) + drift(len(t), 5, .0045)
        tab = table([h ** -1.05 for h in range(1, 24)])
        source = play(tab, np.cumsum(f) / SR)
        rough = .5 + .5 * np.sin(TAU * np.cumsum(f * .125) / SR)
        source = source * (1 - .22 * rough) + breath * 2.2 * noise(len(t), 200, 2400)
        sound = .55 * low(source, throat * 1.1)
        for centre, gain in ((throat, 1.), (throat * 2.35, .5), (throat * 4.4, .20)):
            sound += gain * band(source, centre * .80, centre * 1.25)
        env = smooth(t / .55) * smooth((length - t) / .95)
        place(name, at, sound / np.std(sound) * env, level, pan, .20, None, sea)

    def thump(name, at, f0, f1, level, length=2.6, decay=2.1, pan=0, room=.3):
        t = clock(length)
        phase = TAU * (f1 * t + (f0 - f1) * (1 - np.exp(-9 * t)) / 9)
        skin = noise(len(t), 60, 420) * np.exp(-t * 20) * .35
        place(name, at, (np.sin(phase) * np.exp(-decay * t) + skin) * smooth(t / .006), level, pan, room)

    # ---- Music ------------------------------------------------------------
    for k, (at, bass, voicing, amp) in enumerate(CHORDS):
        length = (CHORDS[k + 1][0] if k + 1 < len(CHORDS) else 50.3) - at
        below = float(curve(UNDER, at + .1))
        sea = .55 * below
        lead = .10 if amp > .8 else .30
        strings("Low strings", at - lead, length, bass, .060 * amp, 0, .30 if amp > .8 else .7, 1.4, .8, 4, sea)
        if amp > .55:
            strings("Double basses", at - lead, length, bass - 12, .046 * amp, 0, .4, 1.4, 1.2, 3, sea)
        for j, key in enumerate(voicing):
            strings("High strings", at - lead + .035 * j, length, key, .032 * amp,
                    [-.42, .40, -.60, .22, .62, -.10][j], .35 if amp > .8 else .85, 1.6,
                    .75 + .9 * amp * (1 - .45 * below), 5, sea)
    for at, length, key, level in MELODY:
        below = float(curve(UNDER, at + .1))
        if 15 <= at < 21:
            horn("Horns", at, length, key, .62 * level, -.18, .75)
            horn("Horns", at, length, key - 12, .50 * level, .24, .75, 0, True)
        strings("Solo cello" if key < 66 else "Solo viola", at - .06, length, key, .062 * level, -.12,
                .16, .8, 1.25, 2, .6 * below)
    # The signal. Two horns on the light; one, far off and dark, under the whale.
    for at, key in CALL + RETURN:
        last = key == 76
        horn("Signal", at, 1.15 if last else .52, key, .92 if at < 10 else .72, .12, .95, .25)
        horn("Signal overtone", at, 1.0 if last else .45, key + 12, .16, .30, .9, .5, True)
        # It comes back off the weather.
        horn("Signal echo", at + .56, .8 if last else .35, key, .15, -.62, 1., .3, True)
    for at, key in REPLY:
        horn("Signal", at, 1.35 if key == 64 else .55, key, .34, -.1, .6, 1., True)
    glow = np.array([62, 64, 69, 74, 76, 78, 81, 86, 88])
    for i in range(46):
        at = 28.9 + 6.6 * rng.random() ** .8
        glass(at, int(rng.choice(glow[[0, 1, 2, 3, 4, 6, 7]])) + 12 * int(rng.random() < .3),
              .0065 * (.35 + rng.random()), rng.uniform(-.9, .9))
    for i in range(16):
        glass(39.65 + 1.7 * rng.random(), int(rng.choice(glow)), .006 * (.4 + rng.random()), rng.uniform(-.9, .9))
    for i, key in enumerate((74, 81, 88)):
        glass(42 + .012 * i, key, .021 - .005 * i, -.3 + .3 * i, "Title bell", .7)
    kept = np.random.default_rng(4350)                 # its own draws, like the sign's
    for i in range(12):                                # the walls catch the light as they come in
        glass(GLASS + .1 + 2.0 * kept.random(), int(kept.choice(glow[2:])) + 12, .0042 * (.4 + kept.random()), kept.uniform(-.8, .8), "Glass closing", .5)
    for at, key in KEPT:
        glass(at, key + 12, .036 if key < 76 else .040, -.22, "Music box", .25)
        glass(at + .006, key + 24, .011, -.12, "Music box", .25)

    # ---- Voices -----------------------------------------------------------
    whale("Mother", 11.0, [(0, 62), (.9, 118), (2.0, 146), (2.8, 139), (3.9, 74)], .080, -.25, 210)
    whale("Mother", 15.35, [(0, 96), (.7, 178), (2.0, 236), (3.0, 220), (4.2, 120)], .070, -.30, 330, .09, .15)
    whale("Mother sings the signal", 23.55, [(0, 130), (.40, 218), (1.08, 220), (1.24, 292), (2.45, 293.7),
          (2.72, 327), (3.95, 329.6), (4.9, 176)], .078, .05, 420)
    whale("Calf", 29.9, [(0, 390), (.5, 590), (1.2, 655), (1.7, 587), (2.3, 440)], .036, .42, 760, .03)
    whale("Mother", 32.1, [(0, 104), (.9, 165), (2.0, 174), (3.2, 98)], .058, -.35, 260)
    whale("Calf", 34.0, [(0, 440), (.35, 660), (.9, 587), (1.4, 495)], .028, .55, 760, .03)
    whale("Mother", 40.9, [(0, 110), (.9, 147), (1.9, 165), (2.9, 147), (3.6, 110)], .054, .40, 260)
    whale("Calf", 42.75, [(0, 440), (.4, 587), (1.2, 660), (1.7, 587)], .022, .75, 760, .02)
    # From far out on the first sea she answers the music box.
    whale("Mother outside", 48.3, [(0, 98), (.55, 146), (1.1, 147), (1.35, 164), (1.9, 165), (2.5, 112)], .034, .30, 190, .02, .95)

    # ---- The sea, from both sides ----------------------------------------
    calm = 1 - .80 * smooth((T - 22) / 14)
    closing = smooth((T - GLASS + .25) / (CLOSED - GLASS + .25))     # one long ease, as the picture has
    calm *= 1 - .9 * closing
    rain = (1 - .97 * smooth((T - 14) / 21)) * (1 - wet) * (1 - closing)
    glassy = smooth((T - 5.96) / .04) * smooth((10.52 - T) / .04)       # inside the lantern
    # The same surf again, and then behind glass.
    size = 1 - .96 * closing
    room = smooth((T - GLASS) / (CLOSED - GLASS + .5))
    for ch in range(2):
        swell = .62 + .26 * np.sin(1.11 * T + ch * .7) + .16 * np.sin(.59 * T + ch)
        mix[ch] += noise(N, 1500, 7600) * rain * .0135
        mix[ch] += noise(N, 260, 1700) * rain * (.012 - .007 * glassy)
        mix[ch] += noise(N, 70, 520) * swell * (1 - wet) * calm * (.034 - .020 * glassy)
        mix[ch] += noise(N, 28, 90) * (1 - wet) * calm * .012
        gust = np.clip(.5 + drift(N, .7, .34), 0, 1.4)
        mix[ch] += noise(N, 340, 880) * gust * (1 - wet) * calm * .012       # wind
        # The farewell is calm but wide awake: surf at the tower, air over it.
        last = smooth((T - 35.98) / .05) * (1 - wet) ** 1.4 * size
        mix[ch] += noise(N, 900, 9500) * last * (.0068 + .0042 * np.sin(.92 * T + 1.1 * ch))
        mix[ch] += noise(N, 240, 1300) * last * (.55 + .45 * np.sin(.92 * T - .5 + ch)) * .0085
        # Drops: on water, and close and bright on the panes.
        for gate, count, f0, sweep, decay, gain in ((rain * (1 - glassy), 6800, 2630, 89000, 255, .060),
                                                    (rain * glassy, 9200, 4100, -52000, 420, .085)):
            hits = np.zeros(N)
            hits[rng.integers(0, N, count)] = rng.uniform(.06, .8, count) ** 2
            t = clock(.035)
            drop = (np.sin(TAU * (f0 * t + sweep * t * t)) + .71 * noise(len(t), 1000, 5430)) * np.exp(-decay * t)
            mix[ch] += fftconvolve(hits, drop)[:N] * gate * gain
        # Below: pressure, a filtered memory of the surface, and slow creaks.
        near = 1 - .5 * smooth((T - 22.5) / 1) * smooth((36 - T) / .1)
        mix[ch] += noise(N, 30, 105) * wet * .030
        mix[ch] += noise(N, 110, 420) * wet * near * (.75 + .25 * np.sin(.83 * T + ch)) * .013
        mix[ch] += noise(N, 700, 1500) * wet * near * .0016
        # The city has a voice: transformers, pumps, ventilation.
        power = smooth((T - 28.6) / 5) * smooth((36.02 - T) / .05) + .8 * smooth((T - 37.2) / 2.2) * (1 - .62 * closing)
        hum = sum(a * np.sin(TAU * f * T * (1 + .0006 * ch) + ch) for f, a in
                  ((36.7, .6), (73.4, 1), (110.1, .5), (146.9, .32), (220.2, .13)))
        mix[ch] += power * hum * .0072 * (.86 + .14 * np.sin(TAU * .31 * T + ch))
        mix[ch] += power * noise(N, 160, 640) * .0058
        # The room: still air, and beyond the window the tide on the stones.
        wave = np.clip(.5 + .5 * np.sin(1.35 * T - 1.2 + .25 * ch), 0, 1) ** 2
        mix[ch] += noise(N, 45, 160) * room * .0065 * (.55 + .45 * wave)
        mix[ch] += noise(N, 160, 900) * room * .0050 * (.25 + .75 * wave)
        mix[ch] += noise(N, 700, 3200) * room * .0016 * (.15 + .85 * wave)
    # Bubbles, thickest just after anything large has passed.
    for start, length, count, level in ((10.6, 4.2, 70, .020), (22.6, 5.6, 40, .012), (28.6, 7.2, 60, .010), (39.6, 4.6, 50, .012)):
        for _ in range(count):
            t = clock(.09 + .10 * rng.random())
            f = rng.uniform(260, 980)
            pop = np.sin(TAU * (f * t + f * 2.4 * t * t)) * np.exp(-t * 34) * smooth(t / .004)
            place("Bubbles", start + length * rng.random(), pop, level * rng.random() ** 1.5, rng.uniform(-.8, .8), .1, None, .5)

    # ---- Cues against picture ----------------------------------------------
    def thunder(at, length, level, crack):
        t = clock(length)
        roll = low(rng.normal(size=len(t)), 95) * 9 + low(rng.normal(size=len(t)), 260) * 1.6
        shape = smooth(t / .05) * (np.exp(-t * 1.0) + .55 * np.exp(-sq(t - length * .32) * 3) + .3 * np.exp(-sq(t - length * .6) * 4))
        place("Thunder", at, roll * shape, level, -.25, .55)
        if crack:
            place("Thunder", at, noise(len(t), 500, 5200) * np.exp(-t * 9) * smooth(t / .002), level * crack, -.3, .5)

    def sq(x):
        return x * x

    thunder(4.62, 4.6, .050, .10)                     # strike seen at 3.65 s
    thunder(10.12, 4.2, .085, .75)                    # strike on the guardian, 9.98 s

    # Clockwork that turns the optic: six panels, so a detent on every beat.
    for i in range(6):
        at = 6 + BEAT * i
        t = clock(.30)
        tick = noise(len(t), 900, 4200) * np.exp(-85 * t) + .8 * np.sin(TAU * 1180 * t) * np.exp(-48 * t) + .8 * np.sin(TAU * 208 * t) * np.exp(-26 * t)
        place("Optic detent", at, tick * smooth(t / .001), .030, .18, .22)
    t = clock(4.5)
    gears = (.6 * np.sin(TAU * 98 * t) + .3 * np.sin(TAU * 196.5 * t) + .16 * noise(len(t), 300, 900)) * (.8 + .2 * np.sin(TAU * t * 8 / BEAT))
    place("Optic drive", 6, gears * smooth(t / .02) * smooth((4.5 - t) / .02), .011, .1, .15)
    for at, _ in CALL:
        t = clock(.18)
        place("Shutter relay", at - .023, noise(len(t), 520, 3060) * np.exp(-49 * t) * smooth(t / .001), .040, .21, .18)

    def splash(at, level, pan, fall):
        """A body of water moved: pressure, sheet, then everything it threw up."""
        thump("Breach", at, 74, 31, .34 * level, 2.8, 1.5, pan)
        t = clock(5.2)
        sheet = noise(len(t), 160, 1500) * smooth(t / .09) * np.exp(-t * 1.7)
        spray = noise(len(t), 1300, 8200) * smooth(t / .22) * (np.exp(-t * 1.5) + .42 * np.exp(-sq(t - fall) * 2.6))
        for side in (-.55, .55):
            place("Spray", at, np.roll(sheet, int(side * 900)) * .092 * level + np.roll(spray, int(side * 1700)) * .046 * level,
                  1, np.clip(pan + side, -1, 1), .30)

    splash(15.02, .9, -.45, 1.4)
    splash(19.46, 1.35, -.10, 1.5)                    # flat on the beat
    # Forty tonnes landing: most of the blow is below hearing the water itself.
    thump("Breach", 19.47, 47, 25, .30, 3.4, 1.15, -.05, .4)
    t = clock(2.4)
    place("Breach", 19.47, noise(len(t), 45, 230) * smooth(t / .012) * np.exp(-t * 2.6), .105, -.05, .35)
    splash(21.35, .20, -.30, .8)                      # the flukes go under
    thump("Downbeat", 28.5, 60, 37, .13)
    thump("Downbeat", 42, 58, 36.7, .20, 3, 1.5)
    for beat in range(6):                              # the close-up has a pulse
        for off, level in ((0, .085), (.24, .052)):
            thump("Heartbeat", 22.72 + beat * .95 + off, 58, 41, level, .7, 8, .05, .1)
    # Reverse swells pull across the cuts out of air and into it.
    for at, length, level, lo, hi in ((13.4, 1.6, .055, 90, 900), (27.2, 1.3, .028, 90, 600), (40.6, 1.4, .034, 120, 1500), (42.35, 1.2, .030, 700, 7000)):
        t = clock(length)
        place("Swell", at, noise(len(t), lo, hi) * (t / length) ** 2.6 * smooth((length - t) / .03), level, 0, .35)

    # The sign comes out of the second sea. Its top breaks the surface at 40.3 s
    # and its feet at 41.1 s; what it lifted falls back, then drips. The draws
    # are its own, so every other cue keeps the numbers it had.
    own = np.random.default_rng(4104)

    def spill(length, lo, hi):
        y = band(own.normal(size=clock(length).size), lo, hi)
        return y / y.std()

    def wander(length, rate):
        y = low(own.normal(size=clock(length).size), rate)
        return y / y.std()

    t = clock(3.0)
    haul = smooth(t / 1.1) * smooth((2.35 - t) / 1.0)
    place("Sign hauled up", 39.0, (wander(3.0, 70) + spill(3.0, 60, 210) * .5) * haul, .046, .16, .25, None, .8)
    t = clock(4.4)
    pour = smooth(t / .55) * (np.exp(-sq(np.maximum(t - .85, 0) / .62)) + .10 * np.exp(-np.maximum(t - .85, 0) * 1.1))
    for side in (-.30, .62):
        wash = .62 + .38 * np.abs(wander(4.4, 7))
        place("Water off the sign", 40.22, (spill(4.4, 260, 1700) * .60 + spill(4.4, 1500, 7600) * .42) * pour * wash, .088, side, .22)
    t = clock(2.2)
    place("Water off the sign", 41.0, spill(2.2, 60, 340) * smooth(t / .03) * np.exp(-t * 3.4), .105, .18, .30)
    for _ in range(150):
        late = own.random()
        t, f = clock(.07), own.uniform(900, 3400)
        drip = np.sin(TAU * (f * t + 5200 * t * t)) * np.exp(-t * own.uniform(60, 130)) * smooth(t / .0015)
        place("Sign dripping", 41.15 + 2.0 * late ** 2.2, drip, .026 * (.25 + own.random() ** 2) * (1 - .55 * late), own.uniform(-.35, .75), .25)
    t = clock(.5)                                      # the last heavy drop, and the ring it leaves
    plink = np.sin(TAU * (620 * t + 900 * t * t)) * np.exp(-t * 17) + .35 * np.sin(TAU * 1730 * t) * np.exp(-t * 46)
    place("Sign dripping", 43.02, plink * smooth(t / .002), .034, .38, .45)
    t = clock(2.6)                                     # iron taking its own weight, under the title chord
    groan = sum(a * np.sin(TAU * f * t * (1 - .012 * t)) * np.exp(-d * t) for f, a, d in ((87.3, 1, 1.9), (146.8, .6, 2.3), (221.5, .34, 3.1), (394, .13, 4.4)))
    place("Sign hauled up", 41.96, groan * smooth(t / .006), .052, .16, .5)

    # The lock opens at 39.2 s and the bathysphere is paid out from 40.4 s.
    for at, strength in [(39.22, 1.), (39.80, .55), (40.42, .72), (41.0, .85), (41.92, .42), (42.72, .30)]:
        t = clock(1.5)
        body = np.sin(TAU * (92 * t - 17 * t * t)) * np.exp(-4.6 * t)
        ring = np.sin(TAU * 311 * t) * np.exp(-5.2 * t) + .6 * np.sin(TAU * 617 * t) * np.exp(-8.4 * t)
        clank = (body * .8 + ring * .30 + low(rng.normal(size=len(t)), 1300) * 1.1 * np.exp(-24 * t)) * smooth(t / .002)
        place("Pressure lock and rack rail", at, clank, .070 * strength, -.40, .2, None, .8)
    t = clock(3.2)
    glide = 74 - 30 * smooth(t / 4)
    phase = TAU * np.cumsum(glide) / SR
    motor = .72 * np.sin(phase) + .30 * np.sin(phase * 2.013 + .4) + .15 * np.sin(phase * 3.97) + .10 * noise(len(t), 90, 460)
    place("Bathysphere pressure motor", 40.4, motor * smooth(t / .5) * smooth((3.2 - t) / .7), .040, -.38, .15, None, .5)

    # The walls of the bottle come into the frame: a ring too low for a wine
    # glass, swelling with them, and the air of a room on the other side.
    t = clock(4.2)
    ring = sum(a * np.sin(TAU * f * t + f) * np.exp(-d * t) for f, a, d in ((412, 1, 1.7), (418, .7, 1.9), (1130, .42, 2.8), (2170, .20, 4.5), (3480, .07, 7)))
    place("The glass closes", GLASS - .1, ring * np.exp(1.1 * np.minimum(t, 1.6)) * smooth(t / 1.5), .0075, .12, .45)
    t = clock(2.6)
    place("The glass closes", GLASS - .5, band(kept.normal(size=len(t)), 180, 1300) * np.sin(np.pi * t / 2.6) ** 2, .016, .05, .2)

    # The bell is struck at peak excursions of Bullet's independent clapper.
    motion = np.fromfile(cache / "buoy.bin", "<f4").reshape(144, 4)
    distance = np.abs(motion[:, 3] - motion[:, 2])
    last = -28
    for idx in range(1, 143):
        if idx - last > 20 and distance[idx] > .175 and distance[idx] >= max(distance[idx - 1], distance[idx + 1]):
            t = clock(2.6)
            s = sum(np.sin(TAU * f * t) * np.exp(-t * d) * a for f, d, a in
                    [(428, 2.1, .77), (703, 2.2, .59), (1070, 3.8, .28), (1872, 5.7, .16)])
            place("Buoy bell", idx / 24, s * smooth(t / .001), .034, .62, .55)
            last = idx

    # ---- Space ----------------------------------------------------------------
    for bus, length, tail, lo, hi, taps in (
            (hall, 3.8, 1.75, 140, 5600, [(41, .30), (79, .20), (127, .16), (192, .12), (305, .07)]),
            (deep, 6.0, .95, 90, 1500, [(120, .20), (330, .18), (610, .14)])):
        for k in range(2):
            t = clock(length)
            ir = noise(len(t), lo, hi) * np.exp(-tail * t) * smooth((t - .019) / .084)
            ir *= .80 / np.linalg.norm(ir)
            for ms, level in taps:
                ir[round(SR * (ms + k * 11) / 1000)] += level
            mix[k] += fftconvolve(bus[k], ir)[:N]
    # Under water nothing sharp survives. Music keeps a little of its air.
    for k in range(2):
        dull = low(mix[k], 1900, 2)
        mix[k] = mix[k] * (1 - .78 * wet) + dull * (.78 * wet)
        mix[k] = sosfilt(butter(2, 27, btype="highpass", fs=SR, output="sos"), mix[k])
    mix *= smooth(T / .5) * smooth((50.96 - T) / 1.5)

    # ---- Master ------------------------------------------------------------------
    for _ in range(3):
        mix *= 10 ** ((LOUDNESS - loudness(mix)) / 20)
        # Look-ahead limiter at -1.6 dBFS, 5 ms ahead with an 80 ms release.
        peak = maximum_filter1d(np.abs(mix).max(0), int(.010 * SR))
        gain = np.minimum(1, .83 / np.maximum(peak, 1e-9))
        gain = np.minimum(uniform_filter1d(gain, int(.005 * SR)), gain)
        slow = np.minimum(gain, uniform_filter1d(gain, int(.080 * SR)))
        mix *= uniform_filter1d(slow, int(.004 * SR))
    mix = np.clip(mix, -.9, .9)
    wavfile.write(output, SR, np.rint(32767 * mix.T).astype("<i2"))
    output.with_suffix(".json").write_text(json.dumps(sorted(events, key=lambda e: e["start"]), indent=2) + "\n")
    print(f"{len(events)} events. {loudness(mix):.1f} LUFS. Peak {20*np.log10(np.abs(mix).max()):.2f} dBFS.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--cache", type=Path, default=Path("build/cache"))
    parser.add_argument("--output", type=Path, default=Path("build/score.wav"))
    args = parser.parse_args()
    render(args.cache, args.output)
