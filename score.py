"""Original score and Foley with the prepared Welcome to Rapture cue.

All times are seconds except the MIDI pitches, on the clock the picture is timed
by. The film takes pieces of that clock in an order of its own: `film_time` puts them there,
and does so in one place only, where a sound is laid into the mix. The picture cuts between two
worlds, so the sound does too: every ambience bed is authored twice, above and
below the waterline, and one curve decides which side of it the lens is on, or
how how the two are mixed while the line divides the frame.

The film is mixed twice from the same sounds: in stereo, and for five speakers and
a subwoofer (`SEATS`). The second is no stereo spread out. Every sound is given its
own place in the room, and the sea is all around.
"""
from pathlib import Path
import acoustics
from director.delivery import Cut
import argparse
import os
import subprocess
import json
import numpy as np
from scipy.signal import butter, sosfilt, fftconvolve, lfilter
from scipy.ndimage import maximum_filter1d, uniform_filter1d
from scipy.io import wavfile

SR = 48000
RIDE = 21                        # seconds of the bathysphere's way down, as in src/core.h
# From which second of the clock each piece of the film runs, and for how long, as in src/core.h:
# the whale, her eye, the lamp, and from the storm on all the rest. But the lens waits at the lighthouse
# for a good minute before the bathysphere is on its way (shots/arrival.json), and stays for the lift at the end. What
# is heard while it waits has a stretch of the clock to itself, from `HOLD` on. The way down has 24 seconds
# of the clock, from 40.5 to 64.5, and 72 in the film, at the uneven pace of shots/arrival.json: `ride` reads it from there.
WAIT, HOLD, BRAKE = 66.5, 200, 1.25
LIFT = 14
STILL, BRUSH = 42.3, 1.6                                   # the sign has come to rest; how fast the words are painted: src/title.h
RISE = 10.5 - 39.9
# What the film opens with, as `Opening` in src/title.h: the owner's words alone, or the sign with the words under it.
TITLE = os.environ.get("SECOND_SEA_TITLE") or "words"
if TITLE not in ("words", "sign"):
    raise SystemExit(f"SECOND_SEA_TITLE is words or sign, not {TITLE}")
BEGINS, PACE = (STILL + RISE, BRUSH) if TITLE == "sign" else (10.5 + .7, 1.25)
EDIT = [(22.5, 6), (10.5, 4.5), (6, 4.5), (30, 10.5), (HOLD, WAIT)]


def ride(path=Path("shots/arrival.json")):
    """What the clock shows during the ride, 48 times a second: the same curve as `Shot::curve` in director/main.cpp.
    As there, the sign is hauled up by the time that really passes."""
    keys = json.loads(path.read_text())["keys"]
    t, v = np.array([[k["time"], (k["sourceFrame"] + 360) / 24] for k in keys]).T
    rate = np.diff(v) / np.diff(t)
    slope = np.zeros(len(t))
    pair = rate[:-1] * rate[1:]
    slope[1:-1] = np.where(pair > 0, 2 * pair / np.maximum(rate[:-1] + rate[1:], 1e-9), 0)
    at = np.arange(int(np.ceil(t[-1] * 24)) * 2 + 1) / 48
    x = np.minimum(at, t[-1])
    i = np.clip(np.searchsorted(t, x, "left") - 1, 0, len(t) - 2)
    h = t[i + 1] - t[i]
    u = (x - t[i]) / h
    shown = v[i] + (v[i + 1] - v[i]) * u * u * (3 - 2 * u) + h * u * (1 - u) * ((1 - u) * slope[i] - u * slope[i + 1])
    shown = np.where(at > 64, np.where(at < 69, at - 5, 64 + .5 * (at - 69) / (at[-1] - 69)), np.minimum(shown, 59))
    shown[-1] = 64.5
    return at, np.maximum.accumulate(shown + 1e-7 * at)


AT, SHOWN = ride()
BOARDS = sum(length for _, length in EDIT)                 # the ride begins, in seconds of the film
LANDS = BOARDS + AT[-1]                                    # and the lift
DURATION = LANDS + LIFT
N = round(SR * DURATION)
TAU = 2 * np.pi
# The 5.1 mix: left, right, centre, subwoofer, left and right behind.
SEATS = ("L", "R", "C", "LFE", "Ls", "Rs")
# How much of a sound comes from behind, 0 to 1, and how much of what is in the middle
# comes from the centre speaker. Whatever is not named here is in front: (.08, .35).
# Folded down to two, every sound is exactly where the stereo mix has it.
ROOM = {
    "Thunder": (.75, .2), "Ice": (.4, .4), "Buoy bell": (.15, .3), "Bubbles": (.6, .1), "Mother": (.7, .2), "Mother sings the signal": (.45, .5), "Calf": (.7, .1),
    "Heartbeat": (.35, .6), "Swell": (.55, .2), "Strings awake": (.7, .1), "Arm on the window": (.5, .2), "Crabs": (.2, .3),
    "City lights": (.55, .1), "The wave": (.6, .1), "Water off the sign": (.4, .3), "Sign dripping": (.35, .2),
    "Solo cello": (.05, .6), "Solo viola": (.05, .6), "Violin alone": (.05, .7),
    "Bathysphere pressure motor": (.1, .6), "Depth plate": (0, .6), "Depth plate bell": (0, .6), "Neon": (0, .4), "Arches": (.1, .6),
    "Title bell": (.15, .5), "Tagline": (0, .6), "Mother outside": (0, .5),
}
# What shakes the floor as well, and how hard. A receiver plays the subwoofer 10 dB louder.
FLOOR = {"Tail on the tunnel": .3, "Tail at rest": .3, "Storm at the wreck": .3, "Thunder": .4, "Ice": .3, "Heartbeat": .35, "Downbeat": .4, "Mother": .25, "Mother sings the signal": .15, "Station": .3, "Lift": .3,
         "Arm on the window": .3, "Sign hauled up": .25}
BEAT = .75                       # 80 bpm; one beat is eighteen frames
LOUDNESS = -16.0                 # integrated target, LUFS

# The signal is A-D-E: a fourth, then a step. The lamp only flashes it, without a
# sound, before her and after her. The whale is the one who sings it.
CALL = [(6.75, 69), (7.5, 74), (9, 76)]
REPLY = [(24, 57), (24.75, 62), (26.25, 64)]
RETURN = [(37.5, 69), (38.25, 74), (39.75, 76)]
# The storm, by the time that really passes (`passing`): when a strike is seen, how bright, and when it is
# heard. `STORM` in src/storm.h has the same strikes. The nearest is the fourth. The first
# is seen after it, far out, as the storm moves off.
KNOCK = 38.8                        # ice against the lighthouse
# What falls from the bay the tail breaks and strikes something hard: seconds after the strike, of what it is, how hard, and
# how far to the side. The pieces themselves say so (src/breach.h), and tests/breach.cpp compares.
# In the same way what knocks as it goes down round Jack: src/debris.h, tests/debris.cpp.
KNOCKS = [(0.21, "box", 0.41, 2), (0.73, "box", 0.93, 2), (1.28, "box", 1.20, 6), (2.21, "box", 0.72, -0), (3.00, "box", 0.73, -7), (3.51, "iron", 1.48, 10), (4.05, "iron", 0.67, -1), (4.92, "box", 0.55, -42), (5.49, "box", 0.40, -53)]
# When the mount of the engine over him gives way, and when it tears off and cuts down past him: `Debris` in src/debris.h.
ENGINE = 1.97, 2.63
CLANKS = [(0.37, "iron", 2.7, -6), (0.66, "iron", 2.3, 40), (1.13, "iron", 2.5, 22), (1.48, "iron", 3.3, -32), (1.60, "stone", 1.7, 21),
          (1.78, "iron", 2.7, 23), (2.88, "iron", 3.0, 50)]
STRIKES = [(33.65, .62, 34.62), (6.75, .45, 7.35), (7.5, .70, 7.80), (9, 1.15, 9.04), (37.5, .30, 38.40),
           (38.25, .22, 39.35), (39.75, .14, 41.15), (57, .10, 57.70)]
# How all but the first of them sound: far and dull behind the lamp, nearer, overhead. Then the storm
# moves off, and one last roll comes through the water ahead of the great wave. (km, seconds, level, side)
ROLLS = [(2.4, 3.2, .034, 0), (.9, 3.0, .048, .15), (.05, 5.4, .082, 0),
         (2.2, 3.2, .036, -.1), (2.8, 3.6, .031, .1), (3.6, 4.6, .027, .25), (3.2, 1.7, .045, 0)]

# The bolts that stand behind the tower through the wide shot, by the time that really passes, and how bright. `WILD` in
# src/storm.h has the same ones. In the opening there are three, counted from its first frame: `FORKS` in src/crash.h.
WILD = [(44.6, 0.8), (50.4, 0.6), (56.9, 0.7), (63.7, 0.9), (71.3, 0.9), (77, 0.7), (84.1, 0.8), (89.8, 0.6),
        (96.6, 0.9), (102.5, 0.6), (108.8, 0.7), (116.8, 0.6), (124.3, 0.6), (132, 0.7), (139, 0.6), (146.9, 0.6),
        (154.4, 0.7), (161.7, 0.8)]
FORKS = [(.80, .55), (1.85, 1), (3.05, .85)]

# Start, bass, voicing, level. D minor with the third withheld until the
# eye opens, and withheld again in the last chord. It never turns major.
CHORDS = [
    (22.5, 38, (45, 52, 53), .26),               # under water: the minor third, and nearly nothing
    (24.75, 31, (43, 50, 58), .32),
    (26.25, 36, (43, 52, 55, 62), .42),
    (27.75, 33, (45, 52, 55, 62), .50),          # and it leans on the surface: A, then D
    (10.5, 38, (45, 52, 57), .30),               # he is up: D open fifth, added ninth
    (12, 34, (41, 50, 57, 64), .38),             # B flat, raised fourth
    (13.5, 31, (43, 50, 58, 65), .54),
    (6, 38, (45, 50, 52, 57), .56),              # D suspended, and with the storm it carries the lamp alone
    (9, 36, (43, 50, 52, 59), .56),              # C, reaching up to the E
    (30, 38, (45, 52, 57), .36),                 # the wide sea: the fifth of the beginning
    (33, 34, (41, 50, 57), .36),                 # B flat major seventh
    (36, 38, (45, 53, 57, 64), .54),             # the sun is out, and only the light is left
    (38.25, 34, (41, 50, 57, 62), .54),
    (39.75, 31, (43, 50, 58, 65), .52),
    (HOLD + .75, 38, (45, 50, 57), .43),         # the long wait: a chord every ten beats, no pulse under it,
    (HOLD + 8.25, 34, (41, 50, 57), .36),        # and nothing that would say how long it will take
    (HOLD + 15.75, 31, (43, 50, 58), .40),
    (HOLD + 23.25, 33, (45, 52, 57), .36),
    (HOLD + 30.75, 38, (45, 52, 53), .36),
    (HOLD + 38.25, 36, (43, 52, 55), .40),
    (HOLD + 45.75, 34, (41, 50, 57), .43),
    (HOLD + 53.25, 31, (43, 50, 58), .49),
    (HOLD + 60.75, 33, (45, 52, 55, 62), .54),
    (41.25, 38, (45, 50, 53), .15),              # off down the line. The bass goes down with it, half
    (43.5, 37, (45, 52, 55), .15),               # a step to a bar, and there is next to nothing above it
    (45.75, 36, (45, 50, 53), .16),
    (48, 35, (45, 50, 53), .19),                 # she comes by
    (50.25, 34, (46, 50, 55), .26),
    (51, 34, (46, 53, 55, 61), .46),             # B flat minor under it: nothing left to stand on
    (52.5, 38, (45, 53, 57, 64), .62),           # turquoise, then the first lamps
    (54, 34, (41, 50, 57, 62), .68),
    (55.5, 31, (43, 53, 58, 62, 69), .76),
    (57, 33, (45, 52, 57, 62), .74),             # the names, one after another
    (58.5, 29, (45, 53, 57, 62, 69), 1.0),       # the whole city at once, and the crest of it
    (60, 31, (43, 50, 58, 65), .74),
    (40.5 + RIDE, 34, (41, 50, 57, 64), .62),
    (42 + RIDE, 38, (45, 53, 57, 62, 64, 69), .80),     # title
    (43.5 + RIDE, 31, (50, 58, 65), .20),               # at the station: only a thread of it
    (46.5 + RIDE, 28, (50, 58, 64), .16),               # and the bass sinks from under it once more
    (49.5 + RIDE, 34, (41, 50, 57, 65), .28),           # B flat, C, D, as the lift goes up
    (51.75 + RIDE, 36, (43, 52, 55, 64), .30),
    (54 + RIDE, 38, (45, 52, 57, 64), .32),             # and there it stands, neither glad nor sorry
]
# Solo line, mostly in the cello register. (start, length, pitch, level)
MELODY = [
    (11.25, 1.4, 60, .30), (12.75, 1.4, 62, .36), (14.25, .8, 65, .46),
    (31.5, 2.6, 57, .30), (34.5, 1.6, 53, .24),
    (HOLD + 5.25, 2.8, 57, .45), (HOLD + 12.75, 2.2, 60, .38), (HOLD + 20.25, 2.8, 62, .45),
    (HOLD + 35.25, 2.8, 57, .42), (HOLD + 42.75, 2.4, 64, .42), (HOLD + 50.25, 2.8, 65, .51), (HOLD + 57.75, 2.6, 64, .45),
    (51, 1.4, 61, .40),
    (40.5 + RIDE, 1.4, 65, .44), (42 + RIDE, 1.45, 65, .50),
    (49.5 + RIDE, 2.1, 65, .26), (51.75 + RIDE, 2.1, 67, .26), (54 + RIDE, 2.6, 64, .24),
]
# Nothing here has a tune to dance to. Low strings count the time, two strokes to
# a beat and never a different length: while he is up by the wreck, where they break off at the cut to the tower, and all the way down
# the line, where the bass sinks under them by half steps as the bathysphere does. (start, key), and how hard they play.
COUNT = [
    ([(10.5, 38), (12, 34), (13.5, 31), (15, 38)], [(10.5, .10), (13.5, .52), (15, 1.05)]),
    ([(40.5, 38), (43.5, 37), (45.75, 36), (48, 35), (50.25, 34), (52.5, 38), (54, 34), (55.5, 31), (57, 33), (58.5, 29), (60, 31), (61.5, 34), (63, 38)],
     [(40.5, .42), (43, .62), (51, .74), (52.5, .60), (58.5, 1.15), (60, .80), (63, .10)]),
]
STROKE = BEAT / 2
# One violin over it, close enough to hear the bow. It leans on the note next to
# the one it wants, and gives way. (start, length, pitch, level)
ALONE = [
    (42, 1.1, 81, .50), (43.1, .4, 80, .36), (43.5, .75, 82, .60), (44.25, .75, 81, .52), (45, .75, 79, .44),
    (45.75, 1.5, 77, .52), (47.25, .75, 76, .42), (48, .75, 77, .50), (48.75, .75, 80, .62), (49.5, .75, 81, .66),
    (50.25, .75, 86, .84), (51, 1.45, 85, .74),
]
# It is there as soon as the storm lets go.
FIRST = [(31.1, 1.7, 81, .34), (32.8, .7, 82, .40), (33.5, 2.2, 81, .32)]
# And again when it is in the station: one thin note with next to nothing under it, that
# sinks to the first one of the signal.
LAST = [(64.9, 2.6, 88, .34), (67.5, 1.5, 87, .30), (69, 2.6, 86, .32), (71.6, .4, 82, .24), (72, 1.4, 81, .30)]
# What it turns into: the violins alone at first, slow and very high by the end.
# It climbs through the three notes of the signal. (start, length, pitch, level)
SOAR = [
    (52.5, .75, 69, .52), (53.25, .75, 74, .60), (54, .75, 76, .66), (54.75, .375, 74, .60), (55.125, .375, 77, .68),
    (55.5, 1.5, 81, .80), (57, .75, 79, .76), (57.75, .75, 76, .72), (58.5, .75, 77, .84), (59.25, .75, 84, 1.0),
    (60, .75, 82, .94), (60.75, .375, 81, .84), (61.125, .375, 79, .80), (61.5, .75, 81, .80), (62.25, .75, 79, .68),
    (63, 1.4, 77, .70),
]
# Which side of the surface the lens is on: 0 in air, 1 under water. While the
# line divides the frame it rests at .72, more below than above. The lift is seen from
# under water. As Jack comes up, water becomes air. By `story`.
UNDER = [(0, 0), (22.49, 0), (22.5, 1), (27.6, 1), (28.5, 0), (36.9, 0), (39.4, .72), (43.49 + RIDE, .72), (43.5 + RIDE, .9), (90, .9)]

# How much tower, cabin or tunnel shut out where the lens of a film is, by the seconds of the film: 0 in the open, 1 in the
# craft. The tower lets the storm in through its door. The lens that follows goes down the shaft in the open water. By then
# it is in the water with the craft; the wide one keeps to `UNDER`.
SHUT = {"extended": [(0, 0)],
        "jack": [(20.8, 0), (21.2, .6), (22.5, .7), (24, 1), (168.3, 1), (168.5, .9)],
        "follow": [(20.8, 0), (21.2, .6), (26, .6), (27.7, .35), (40, .35), (46, 0), (168.3, 0), (168.5, .9)]}
SINKS = [(21, 0), (26, 0), (27.7, 1)]


class Ear:
    """Where a film is heard from: how much of its lens is in the water, how much is shut out there, and how deep it is."""
    def __init__(self, cut):
        self.cut = cut
        self.times = np.arange(BOARDS - 71, DURATION - .1, .5)
        self.deep = acoustics.depths(self.times, BOARDS)

    def __call__(self, film):
        film = np.asarray(film, float)
        wet = curve(UNDER, story(film))
        if self.cut == "extended":                             # at the water line from the start, and by it again at the end
            wet = np.where(film < 6, .72, wet)
        else:
            wet = np.where(film < SINKS[0][0], wet, curve(SINKS, film))
        return wet, curve(SHUT[self.cut], film), np.interp(film, self.times, self.deep, left=3)

    def storm(self, film):
        """The storm is over the sea from the first frame to the last. This much of it gets here as it is, and this much
        of its deepest part alone, through walls or down through the water."""
        wet, shut, deep = self(film)
        return (1 - wet) * (1 - shut) ** 2, (1 - .5 * shut) * ((1 - wet) * shut + .6 * wet * np.exp(-deep / 18))

    def outside(self, sound, film):
        clear, dull = self.storm(film)
        return sound * clear + low(sound, 260) * dull


def hz(midi):
    return 440 * 2 ** ((midi - 69) / 12)


def clock(length):
    return np.arange(round(SR * length)) / SR


def film_time(at):
    """From the clock everything is timed by to seconds of the film. What leads into the
    first beat of a piece starts up to a second before it, and moves along with it."""
    if 40.5 <= at < 64.5:
        return float(BOARDS + np.interp(at, SHOWN, AT))
    if 64.5 <= at <= 64.5 + LIFT:
        return LANDS + at - 64.5
    begin = 0
    for start, length in EDIT:
        if start <= at < start + length:
            return begin + at - start
        begin += length
    begin = 0
    for start, length in EDIT:
        if start - 1 < at < start or at == start + length:
            return begin + at - start
        begin += length
    raise ValueError(f"{at} s of the clock is not in the film")


def on_clock(film):
    """The way back: what the clock shows at these seconds of the film."""
    film, begin = np.asarray(film, float), 0
    at = film.copy()
    for start, length in EDIT:
        at = np.where(film >= begin, film - begin + start, at)
        begin += length
    at = np.where(film >= BOARDS, np.interp(film - BOARDS, AT, SHOWN), at)
    return np.where(film >= LANDS, film - LANDS + 64.5, at)


def before(at, lead):
    """This many seconds of the film ahead of a moment of the clock."""
    return float(on_clock(film_time(at) - lead)) if 40.5 < at < 64.5 + LIFT else at - lead


def lasts(at, length):
    """How long the film takes over what is this long by the clock."""
    return film_time(at + length) - film_time(at) if 40.5 <= at < 64.5 else length


def aboard(seconds):
    """The clock at this many seconds into the ride."""
    return float(on_clock(BOARDS + seconds))


def passing(at):
    """What lives by itself in the wide shot, such as the lightning, does not wait while the film dwells:
    this is where on the clock a moment lies that is seen when `Cut::now` in src/cut.h shows `at`."""
    return at if at < 40.5 else HOLD + at - 40.5


def story(film):
    """What the picture has come to: the clock, but slow while the lens sinks at the lighthouse.
    The same curve as `Shot::curve` in director/main.cpp."""
    film = np.asarray(film, float)
    begins = film_time(36)
    waited = np.clip(film - begins, 0, 4.5 + WAIT)
    coast = lambda t: BRAKE * (1 - np.exp(-t / BRAKE))
    sunk = 36 + coast(waited) + (4.5 - coast(4.5 + WAIT)) * smooth(waited / (4.5 + WAIT))
    return np.where((film < begins) | (film > begins + 4.5 + WAIT), on_clock(film), sunk)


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


def thunder(storm, at, length, far):
    """What the left and the right hear of one bolt. It is a crooked line, kilometres long, and all of it cracks
    at once. The near pieces come first and sharp, the rest as a roll: a stretch that lies across the way to the
    ear arrives all together, as a clap, one that leads away is drawn out. `far` is where it begins, in km."""
    lead, force = storm.uniform(-.35, 1, round(7 * length)), storm.uniform(.2, 1, round(7 * length))
    lead[:4], force[:4] = (.14, .05, .20, .30), (.7, 1, .9, .8)   # its foot stands upright: this is the crack, and it tears
    lead = np.repeat(lead, 130)
    force = np.repeat(force, 130) * storm.normal(size=len(lead))
    away = np.cumsum(lead)
    away = (away - away.min()) * .8 * length / np.ptp(away)       # seconds after the nearest piece
    size = np.exp(.4 * storm.normal(size=len(away)))              # no two pieces are equally strong
    t = clock(length)
    both = []
    for side in (-1, 1):
        late = np.abs(away + .005 * storm.normal(size=len(away)) + .004 * side * lead)
        path = far + .34 * late
        sound = np.zeros(len(t))
        for part in np.array_split(np.argsort(path * size), 9):
            # Air takes the edge off, and draws each crack out: a long way off only the deep part is left.
            way = (path * size)[part].mean()
            hits = np.bincount((late[part] * SR).astype(int), force[part] / (path[part] + .08), len(t))[:len(t)]
            crack = np.linspace(1, -1, round(SR * (.0014 + .0042 * min(way, 1.8) ** .7)))
            sound += low(fftconvolve(hits, crack)[:len(t)], np.clip(700 / way ** 1.3, 180, 9000))
        # The bolt flickers on the same path, and the sea and the tower throw it back, each time darker.
        once = sound.copy()
        for wait, share, dark in ((.07, .9, 420), (.21 + .05 * side, .4, 1200)):
            k = round(SR * wait)
            sound[k:] += share * low(once, dark)[:-k]
        sound += low(sound, 90) * 2 / (1 + 2 * far)               # close by, the ground takes the blow as well
        sound *= smooth(t / (.002 + .08 * far)) * smooth((length - t) / (.5 * length))
        both.append(sound)
    return 4 * np.tanh(np.array(both) / np.std(both) / 4)


def around(six):
    """The speakers of the 5.1 mix as `loudness` is to count them."""
    return six[[0, 1, 2, 4, 5]] * np.sqrt([1, 1, 1, 1.41, 1.41])[:, None]


def folded(six):
    """What two speakers make of the 5.1 mix, as every player does it."""
    return six[:2] + np.sqrt(.5) * (six[2] + six[4:6])


WELCOME = Path(__file__).resolve().parent / "assets/welcome.opus"


def render(cache, output, welcome=WELCOME):
    rng = np.random.default_rng(17446)
    mix, over = np.zeros((2, N)), np.zeros((2, N))
    hall, deep = np.zeros((2, N)), np.zeros((2, N))
    five, beside, sub = np.zeros((5, N)), np.zeros((5, N)), np.zeros(N)       # L R C Ls Rs, in the water and at the ear
    film = clock(DURATION)
    T = story(film)
    run = film + 15                                    # what has to swing on without a step
    wet = curve(UNDER, T)
    beneath = lambda at: float(curve(UNDER, story(film_time(at) + .1)))
    events = []
    stems = []
    cut = Cut().name
    ear = Ear(cut)
    water_, shut, deep_ = ear(film)
    clear, dull = ear.storm(film)
    route = json.loads(Path("shots/arrival.json").read_text())["production"]["ride"]

    def place(name, start, signal, gain, pan=0, room=.23, pitch=None, sea=0, near=0.):
        """`room` feeds the hall, `sea` the long dark reverb of open water. What
        is `near` is heard beside the ear, not through the water."""
        if TITLE != "sign" and name in ("Sign hauled up", "Water off the sign", "Sign dripping", "Title bell"):
            return                                     # composed all the same: every other sound keeps its draws
        start = film_time(start)
        k = int(round(start * SR))
        begin, end = max(0, -k), min(len(signal), N - k)
        if end <= begin:
            return
        clip = signal[begin:end] * gain
        dest = slice(k + begin, k + end)
        if name == "Heartbeat" and cut != "jack":
            return                                     # nobody else hears his heart
        if name == "He comes up" and cut != "jack":
            clip = clip * .6                           # some metres off
        if cut == "extended" and TITLE != "sign" and start < 10:       # from outside it is seen from 5 m farther back: Storm::BACK in src/crash.h
            clip = clip * {"He comes up": .38, "Burning fuel": .85}.get(name, 1)
        if name == "Thunder":
            clip = ear.outside(clip, film[dest])
        anchor = acoustics.SOURCES.get(name)
        if name == "Bubbles" and start >= BOARDS - 71:
            anchor = "motor"
        if name == "Mother" and start >= BOARDS - 71:
            anchor = "mother"
        if name == "Burning fuel" and start > 10:
            anchor = "wreck"
        if anchor or name in ("Arches", "Neon"):
            if name == "Arches":
                sound = dict(anchor="arch", index=arch_index)
            elif name == "Neon":
                sound = dict(anchor="point", position=route["signs"][sign_index])
            else:
                sound = dict(anchor=anchor)
            stems.append((dest.start, clip, sound, FLOOR.get(name, 0)))
            for ch, side in enumerate((-1, 1)):        # the open water goes on ringing for everyone who is in it
                deep[ch, dest] += clip * np.sqrt(.5 + side * pan * .5) * sea * (water_ * (1 - .5 * shut))[dest]
            events.append(dict(source=name, start=start, end=(k+end)/SR, midi=pitch, sound=sound))
            return
        behind, middle = ROOM.get(name, (.08, .35))
        sides = np.sqrt(.5 - pan * .5), np.sqrt(.5 + pan * .5)
        centre = middle * np.sqrt(2) * min(sides)
        for ch, part in enumerate((*((g - centre / np.sqrt(2)) * (1 - behind / np.sqrt(2)) for g in sides),
                                   centre * (1 - behind / np.sqrt(2)), *(g * behind for g in sides))):
            five[ch, dest] += clip * part * (1 - near)
            beside[ch, dest] += clip * part * near
        if name in FLOOR:
            sub[dest] += low(clip, 90, 4) * FLOOR[name]
        for ch, side in enumerate((-1, 1)):
            part = clip * np.sqrt(.5 + side * pan * .5)
            mix[ch, dest] += part * (1 - near)
            over[ch, dest] += part * near
            hall[ch, dest] += part * room
            deep[ch, dest] += part * sea
        events.append(dict(source=name, start=start, end=(k + end) / SR, midi=pitch))

    def noise(n, lo, hi, dice=rng):
        y = band(dice.normal(size=n), lo, hi)
        return y / max(1.e-9, y.std())

    def skip(length):
        """Something that sounded here is gone. Its draws are taken all the same, so every later cue keeps its own."""
        rng.normal(size=round(SR * length))

    def drift(n, rate, depth, dice=rng):
        """Slow random wander, for players who are never quite in tune."""
        points = max(3, int(n / SR * rate) + 2)
        return depth * np.interp(np.arange(n), np.linspace(0, n, points), dice.normal(size=points))

    # ---- Instruments ----------------------------------------------------
    def strings(name, at, length, key, level, pan, attack=.62, release=1.5, bright=1., players=6, sea=0, slide=0., near=0.):
        t = clock(length + release)
        env = smooth(t / attack) * smooth((length + release - t) / release)
        env *= .90 + .10 * np.sin(TAU * t / max(length, 1.5) - 1.2)
        f = hz(key) * 2 ** (slide / 12 * np.exp(-t * 17))        # leans into the note from the last one
        count = max(3, min(46, int(8200 / hz(key))))
        tab = table([h ** -1.02 * np.exp(-h * hz(key) / (2100 * bright)) for h in range(1, count)])
        for i in range(players):
            vib = .0032 * np.sin(TAU * (5.1 + .5 * rng.random()) * t + rng.uniform(0, TAU)) * smooth((t - .3) / .9)
            cents = (i - (players - 1) / 2) * .0021 + drift(len(t), 1.7, .0011)
            tone = play(tab, np.cumsum(f * (1 + vib + cents)) / SR + rng.random())
            rosin = noise(len(t), max(300, hz(key) * 2), 6000) * .035
            spread = np.clip(pan + (i / (players - 1) - .5) * .7, -.95, .95)
            place(name, at, (tone + rosin) * env, level / players ** .5, spread, .50, key, sea, near)

    def horn(name, at, length, key, level, pan=0, room=.7, sea=0, tail=.9):
        """Brass speaks darkly, opens as it swells, and closes again."""
        t = clock(length + tail)
        f = hz(key)
        swell = smooth(t / .16) * smooth((length + tail - t) / (tail * 1.055))
        swell *= .82 + .18 * np.exp(-t * 3)
        open_ = np.clip(swell, 0, 1) ** 1.6 * .55
        scoop = 1 - .022 * np.exp(-t * 26)
        for side in (-1, 1):
            vib = 1 + .0026 * np.sin(TAU * 4.6 * t + side) * smooth((t - .35) / .5) + side * .0014
            cycles = np.cumsum(f * scoop * vib) / SR
            sound = np.zeros_like(t)
            for h in range(1, max(4, min(15, int(9000 / f)))):
                sound += h ** -.72 * open_ ** (.28 * (h - 1)) * np.exp(-h * f / 3000) * np.sin(TAU * h * cycles + h * h)
            sound += .05 * noise(len(t), 500, 3800) * np.exp(-t * 18)
            place(name, at, sound * swell, level * .115, np.clip(pan + side * .16, -1, 1), room, key, sea)

    def violin(name, notes, level, pan, room=.34, sea=.30):
        """One player, one bow, one string at a time: the pitch slides from note to
        note, and the vibrato starts only once a note has settled."""
        notes = [(film_time(at), lasts(at, length), key, force) for at, length, key, force in notes]
        begin, end = notes[0][0] - .06, notes[-1][0] + notes[-1][1]
        t = clock(end - begin + .7) + begin
        path, bow, shake = [(begin, notes[0][2] - .7)], [(begin, 0)], np.zeros_like(t)
        for k, (at, length, key, force) in enumerate(notes):
            far = min(.16, .05 + .02 * abs(key - path[-1][1]))
            path += [(at - far * .7, path[-1][1]), (at + far * .5, key)]
            swell = .16 * min(length, 1.5)
            bow += [(at + .02, .50 * force), (at + .16 + swell, force), (at + length * .72, .92 * force), (at + length - .03, .56 * force)]
            shake += np.where((t >= at) & (t < at + length), smooth((t - at - .14) / .5), 0)
        bow += [(end + .65, 0)]
        # Points may meet where notes are short; interpolation wants them in order.
        order = lambda points: sorted(points, key=lambda q: q[0])
        key = uniform_filter1d(curve(order(path), t), int(.035 * SR))
        force = uniform_filter1d(curve(order(bow), t), int(.05 * SR)) * (1 + drift(len(t), 7, .06))
        shake = uniform_filter1d(shake, int(.08 * SR))
        rate = np.cumsum(5.7 + drift(len(t), 1.5, .35)) / SR
        cents = 26 * shake * (np.sin(TAU * rate) - .25) + drift(len(t), 2.5, 3.5)
        f = hz(key + cents / 100)
        top = int(10500 / hz(max(n[2] for n in notes)))
        tab = table([h ** -.80 for h in range(1, max(4, top))])
        string = play(tab, np.cumsum(f) / SR) + (.16 * noise(len(t), 900, 7500)) * (.6 + .4 * np.clip(force, 0, 1))
        # The box round it stands still while the string moves, and that is what makes it sing.
        box = .30 * string + 1.1 * band(string, 250, 340) + .95 * band(string, 420, 580) + .70 * band(string, 850, 1250) + 1.7 * band(string, 2000, 4200)
        soft = low(box, 3200)
        open_ = np.clip(force, 0, 1) ** .8
        place(name, float(on_clock(begin)), (soft * (1 - open_) + box * open_) * force, level, pan, room, None, sea, .85)

    def stroke(name, at, key, level, pan, sea=0):
        """A short bow in the low strings: it bites, and lets go."""
        t = clock(.42)
        f = hz(key)
        tab = table([h ** -.9 * np.exp(-h * f / 1500) for h in range(1, max(6, min(40, int(4200 / f))))])
        for side in (-1, 1):
            tone = play(tab, f * (1 + side * .0011) * t + rng.random()) + .10 * noise(len(t), 400, 3200) * np.exp(-t * 30)
            place(name, at + .004 * side + .004, tone * smooth(t / .028) * np.exp(-t * 6.5) * smooth((.42 - t) / .12), level, pan + side * .3, .30, key, sea, .45)

    def pluck(name, at, key, level, pan, sea=0):
        t = clock(.9)
        f = hz(key)
        sound = sum(h ** -1.1 * np.sin(np.pi * h * .23) * np.sin(TAU * f * h * t * (1 + .00012 * h * h)) * np.exp(-t * (4.2 + 1.5 * h))
                    for h in range(1, max(4, min(18, int(5200 / f)))))
        body = noise(len(t), 120, 1400) * np.exp(-t * 60) * .10
        place(name, at, (sound + body) * smooth(t / .003) * smooth((.9 - t) / .1), level, pan, .30, key, sea)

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

    def thump(name, at, f0, f1, level, length=2.6, decay=2.1, pan=0, room=.3, near=0., dice=rng):
        t = clock(length)
        phase = TAU * (f1 * t + (f0 - f1) * (1 - np.exp(-9 * t)) / 9)
        skin = noise(len(t), 60, 420, dice) * np.exp(-t * 20) * .35
        place(name, at, (np.sin(phase) * np.exp(-decay * t) + skin) * smooth(t / .006), level, pan, room, near=near)

    # ---- Ice --------------------------------------------------------------
    # A small berg drifts against the lighthouse: the terrace booms, and the iron of the shaft rings
    # after it, all the way down. KNOCK in src/model.h is the same moment.
    ring = np.random.default_rng(1945)
    for at, level in ((KNOCK, 1.), (KNOCK + .52, .34)):
        t = clock(4.6)
        iron = sum(a * np.sin(TAU * f * t + ring.uniform(0, TAU)) * np.exp(-t * d)
                   for f, a, d in ((87, 1, .9), (139, .8, 1.1), (211, .55, 1.4), (338, .42, 1.9), (521, .30, 2.7), (829, .16, 4.2), (1307, .08, 6.5)))
        crack = noise(len(t), 180, 2600, ring) * np.exp(-t * 26)
        place("Ice", at, (iron * smooth(t / .004) + 1.3 * crack), .030 * level, .25, .75, sea=.35)
    # ---- Music ------------------------------------------------------------
    for k, (at, bass, voicing, amp) in enumerate(CHORDS):
        length = film_time(CHORDS[k + 1][0] if k + 1 < len(CHORDS) else 57 + RIDE) - film_time(at)
        below = beneath(at)
        sea = .55 * below
        lead = .10 if amp > .8 else .30
        strings("Low strings", before(at, lead), length, bass, .060 * amp, 0, .30 if amp > .8 else .7, 1.4, .8, 4, sea)
        if amp > .55 or k + 1 == len(CHORDS):          # the last one has its basses however soft it is
            strings("Double basses", before(at, lead), length, bass - 12, .046 * amp, 0, .4, 1.4, 1.2, 3, sea)
        for j, key in enumerate(voicing):
            strings("High strings", before(at, lead - .035 * j), length, key, .032 * amp,
                    [-.42, .40, -.60, .22, .62, -.10][j], .35 if amp > .8 else .85, 1.6,
                    .75 + .9 * amp * (1 - .45 * below), 5, sea)
    for at, length, key, level in MELODY:
        below = beneath(at)
        strings("Solo cello" if key < 66 else "Solo viola", before(at, .06), lasts(at, length), key, .062 * level, -.12,
                .16, .8, 1.25, 2, .6 * below)
    # The count. It grows as the city comes up, and is gone under the title.
    for steps, growth in COUNT:
        # The bows keep their own time, however slowly the story goes.
        for k, at in enumerate(on_clock(np.arange(film_time(steps[0][0]), film_time(steps[-1][0]) - .01, STROKE))):
            key = [bass for start, bass in steps if start <= at + .01][-1]
            force = float(curve(growth, at)) * (1, .52, .74, .52)[k % 4]
            stroke("Low strings count", at, key, .080 * force, 0, .15)
            stroke("Low strings count", at, key + 12, .062 * force, .10, .15)
            if k % 4 == 0:                             # and a hollow octave, struck like a far-off piano
                glass(at, key + 24, .010 * force, -.15, "Low strings count", .5)
    # Others are awake as well, up in the dark, and none of them together.
    awake = np.random.default_rng(1946)
    for k in range(230):
        at = 40.2 + 18.6 * awake.random() ** .92
        crowd = float(curve([(40, 0), (43, .55), (48, .8), (51.5, 1.2), (52.6, .45), (56, .8), (58.4, 1.6), (59, 0)], at))
        near_ = (69, 70, 74, 76, 77) if at < 48 else (68, 71, 74, 77, 80) if at < 50.25 else (70, 73, 77, 79, 85) if at < 52.5 else (69, 74, 77, 81, 82, 86)
        key = int(awake.choice(near_)) + 12 * int(awake.random() < .3)
        strings("Strings awake", at, awake.uniform(.05, .22), key, .024 * crowd * (.4 + awake.random()), awake.uniform(-.95, .95), .035, .16, 2.4, 2, .5, awake.uniform(-.5, .5), .6)
    violin("Violin alone", FIRST, .085, -.15, .50)
    violin("Violin alone", ALONE, .150, -.10)
    violin("Violin alone", SOAR, .125, -.10)           # and leads the others up
    violin("Violin alone", LAST, .110, -.20, .55, .10)
    last = SOAR[0][2]
    for at, length, key, level in SOAR:
        lean, last = float(np.clip(last - key, -4, 4)), key
        at, length = before(at, .05), lasts(at, length)
        strings("Violins", at, length, key, .074 * level, -.25, .14, .75, 3.0, 7, .35, lean, .85)
        strings("Violas", at, length, key - 12, .052 * level, .22, .16, .75, 2.0, 5, .35, lean, .60)
        if at >= 58.4:
            strings("Cellos", at, length, key - 24, .050 * level, .05, .18, .8, 1.2, 4, .35, lean)
    # One wave of it, up to the moment the whole city is alight, and out again.
    t = clock(6.4)
    wash = np.where(t < 2.2, np.clip(t / 2.2, 0, 1) ** 2.6, np.exp(-(t - 2.2) * 1.05)) * smooth((6.4 - t) / 1.5)
    for side in (-1, 1):
        place("The wave", before(58.5, 2.2), (noise(len(t), 60, 420) * .8 + noise(len(t), 420, 2600) * .42 + noise(len(t), 2600, 7000) * .22 * wash) * wash, .050, side * .8, .35, None, .5, .5)
    for key, level in ((29, .50), (41, .42), (53, .26)):
        horn("Low brass", before(58.5, 1.5), 2.9, key, level, .10, .7, .5, 1.6)
    thump("The wave", 58.5, 52, 29, .22, 4, 1.1, 0, .4)
    skip(76.3)                                         # the horns that called with the lamp, and under the whale
    glow = np.array([62, 64, 69, 74, 76, 78, 81, 86, 88])
    for i in range(30):
        glass(55.4 + 3.4 * rng.random(), int(rng.choice(glow[[0, 1, 2, 3, 4, 6, 7, 8]])), .006 * (.4 + rng.random()), rng.uniform(-.9, .9))
    for i, key in enumerate((74, 81, 88)):
        glass(42.1 + RISE + .012 * i, key, .021 - .005 * i, -.3 + .3 * i, "Title bell", .7)

    if welcome:
        # Gameplay 270.300 is city zero. The album recording starts at 236.422375.
        start = round((BOARDS - 33.877625) * SR)
        raw = subprocess.check_output(["ffmpeg", "-nostdin", "-v", "error", "-i", welcome,
                                       "-map", "0:a:0", "-ar", str(SR), "-ac", "2", "-f", "f32le", "-"])
        cue = np.frombuffer(raw, "<f4").reshape(-1, 2).T
        count = cue.shape[1]
        prepared = Path(welcome).resolve() == WELCOME
        valid = count == 110 * SR if prepared else 112 * SR <= count <= 114 * SR
        if not valid or start < 0 or start + count > N or not np.isfinite(cue).all():
            raise ValueError("Invalid Welcome to Rapture cue duration or samples")
        span = slice(start, start + count)
        level = loudness(mix[:, span] + over[:, span]) - loudness(cue)
        if not np.isfinite(level):
            raise ValueError("Cannot match cue loudness")
        t = np.arange(count) / SR
        blend = smooth(t / 3) * smooth((110 - t) / 8)
        # Replace just the orchestra before adding voices, water and machinery.
        for bus in (mix, over, five, beside, hall, deep):
            bus[:, span] *= 1 - blend
        sub[span] *= 1 - blend
        # The packaged cue already has the entry and exit fades.
        music = (cue if prepared else cue * blend) * 10 ** (level / 20)
        over[:, span] += music
        beside[:2, span] += music
        events.append(dict(source="Welcome to Rapture", start=start / SR, end=start / SR + 110, midi=None))
        del music, cue, raw, blend, t

    # He comes up out of the muffled water into the burning slick, at film frame 144.
    crash = np.random.default_rng(1960)
    t = clock(4.5)
    flames = noise(len(t), 70, 690, crash) + .26 * noise(len(t), 1500, 6800, crash)
    flames *= smooth(t / .28) * smooth((4.5 - t) / .14) * (.8 + .19 * np.sin(8 * t))
    place("Burning fuel", 10.5, flames, .044, .16, .08, near=.85)
    # His head comes through: water thrown up, and what runs off him.
    r = clock(1.6)
    place("He comes up", 10.5, noise(len(r), 420, 6200, np.random.default_rng(144)) * smooth(r / .02) * (np.exp(-7 * r) + .16 * np.exp(-1.6 * r)) * smooth((1.6 - r) / .4), .060, -.1, .15, near=.8)
    # The same storm that stands round the lighthouse afterwards, and its bolts.
    gust = noise(len(t), 160, 900, crash) * (.7 + .3 * np.sin(TAU * .31 * t)) + .5 * noise(len(t), 2400, 7800, crash)
    place("Storm at the wreck", 10.5, gust * smooth(t / .4) * smooth((4.5 - t) / .12), .030, -.2, .15, near=.6)
    for at, power in FORKS:                            # close by: the crack comes with the light, and rolls until the cut
        r = clock(4.42 - at)
        roll = noise(len(r), 34, 170, crash) * smooth(r / .05) * np.exp(-1.5 * r) + .22 * noise(len(r), 700, 4200, crash) * np.exp(-11 * r) * smooth(r / .002)
        place("Storm at the wreck", 10.5 + at + .06, roll * smooth((r[-1] - r) / .3), .075 * power, .35, .5, near=.5)
    # Seen from the lighthouse the fuel still burns, and burns down through the wait.
    t = clock(80)
    far = noise(len(t), 90, 620, crash) * (.75 + .25 * np.sin(5.3 * t) * np.sin(1.9 * t))
    place("Burning fuel", 30.0, far * smooth(t / 3) * smooth((80 - t) / 25), .0075, .30, .35, near=.5)
    # The tail strikes the tunnel by the Welcome Center: hull on bronze, glass, and the sea going in.
    flight = json.loads(Path("shots/arrival.json").read_text())["production"]["ride"]["flight"]
    strikes, lands = flight["strikes"], flight["lands"]
    t = clock(2.6)
    groan = np.sin(TAU * np.cumsum(118 - 26 * smooth(t / 2.4) + 7 * np.sin(TAU * 5.1 * t)) / SR) * (.5 + .5 * np.sin(TAU * 23 * t) ** 2)
    place("Tail on the tunnel", aboard(strikes - 2.4), groan * smooth(t / 1.9) * smooth((2.6 - t) / .2), .020, .10, .5, None, .6)
    thump("Tail on the tunnel", aboard(strikes), 72, 26, .17, 3.0, 1.5, .10, .5, dice=crash)
    t = clock(3.7)
    glass_ = noise(len(t), 2100, 7600, crash) * (np.exp(-16 * t) + .5 * np.exp(-9 * np.maximum(0, t - .16)) * (t > .16) + .3 * np.exp(-7 * np.maximum(0, t - .42)) * (t > .42))
    place("Tail on the tunnel", aboard(strikes + .02), glass_ * smooth(t / .002), .040, .15, .45, None, .5)
    place("Tail on the tunnel", aboard(strikes + .05), noise(len(t), 60, 760, crash) * smooth(t / .3) * np.exp(-.7 * t) * smooth((3.7 - t) / 1.2), .055, .10, .3, None, .7)
    def iron(tone, dice):
        t = clock(1.9)
        bar = sum(a * np.sin(TAU * tone * k * t + dice.uniform(0, TAU)) * np.exp(-t * d) for k, a, d in ((1, 1, 3.2), (2.76, .6, 4.6), (5.40, .30, 7), (8.93, .12, 11)))
        return (bar + .7 * noise(len(t), 160, 1500, dice) * np.exp(-t * 34)) * smooth(t / .003) * smooth((1.9 - t) / .3)

    # Ribs, rails and pieces of the deck strike the hull, one another and the rocks. Iron rings, but not for long under water.
    bay = np.random.default_rng(301)
    for after, what, force, side in CLANKS:
        pan, level = float(np.clip((side - 20) / 110, -.6, .6)), min(1., force / 5) ** .7
        if what == "stone":
            thump("Tail on the tunnel", aboard(strikes + after), 88, 34, .085 * level, 1.4, 3.4, pan, .5, near=.4, dice=bay)
            continue
        place("Tail on the tunnel", aboard(strikes + after), iron(bay.uniform(150, 260) / level ** .4, bay), .030 * level, pan, .5, None, .4, near=.35)
    # Then it slides off and comes to rest: the torn end in the rocks, a second later all the rest of it. Muffled, through the glass.
    t = clock(2.7)
    moan = np.sin(TAU * np.cumsum(84 - 22 * smooth(t / 2.6) + 5 * np.sin(TAU * 3.3 * t)) / SR) * (.6 + .4 * np.sin(TAU * 17 * t) ** 2)
    place("Tail at rest", aboard(lands - 2.4), moan * smooth(t / .9) * smooth((2.7 - t) / .3), .016, .20, .5, None, .6)
    thump("Tail at rest", aboard(lands), 60, 25, .10, 1.6, 1.8, .22, .5, dice=crash)
    thump("Tail at rest", aboard(lands + 1.0), 52, 22, .12, 1.0, 1.4, .18, .5, dice=crash)
    # He is in the flooded cabin at the beginning. The hull groans as it slides away from under him, the air in it goes
    # up past him, and the fuel burns on the water overhead. It gets duller as he goes down.
    dive = np.random.default_rng(301960)
    t = clock(4.2)
    moan = np.sin(TAU * np.cumsum(92 - 34 * smooth(t / 3.4) + 6 * np.sin(TAU * 2.7 * t)) / SR) * (.55 + .45 * np.sin(TAU * 13 * t) ** 2)
    place("Cabin", 22.5, moan * smooth(t / .5) * np.exp(-.5 * t) * smooth((4.2 - t) / .8), .034, .10, .3, None, .6)
    place("Cabin", 22.5, noise(len(t), 38, 240, dive) * (.8 + .2 * np.sin(7.3 * t) * np.sin(2.9 * t)) * smooth(t / .3) * smooth((4.0 - t) / 2.6), .060, .15, .15, None, .5)
    for at in np.sort(dive.uniform(.1, 3.6, 46)):
        r = clock(.16)
        tone = dive.uniform(260, 900)
        place("Cabin", 22.5 + at, np.sin(TAU * tone * (r + 1.6 * r * r)) * np.exp(-r * 30) * smooth(r / .004) * smooth((.16 - r) / .04),
              .012 * dive.uniform(.3, 1), dive.uniform(-.6, .6), .15, None, .3, near=.5)
    # And what drifts and goes down round him: iron rings, a case or a seat only thuds.
    sinks = np.random.default_rng(385)
    for at, what, force, side in KNOCKS:
        pan, level = float(np.clip(side / 60, -.7, .7)), min(1., force / 1.6) ** .7
        if what == "iron":
            place("Debris", 22.5 + at, iron(sinks.uniform(120, 230) / level ** .3, sinks), .026 * level, pan, .4, None, .45, near=.4)
        else:
            thump("Debris", 22.5 + at, sinks.uniform(90, 130), 48, .050 * level, .5, 5, pan, .4, near=.4, dice=sinks)
    # Over him an engine breaks off the wing: the mount groans, the pylon tears, and the water roars as it goes down past
    # him on his right with its air, loudest as it is beside him, and is gone below. The roar stays under the last note of
    # the whale, 330 Hz, which comes at that moment.
    swings, tears = ENGINE
    fall = np.random.default_rng(707)
    t = clock(tears - swings + .15)
    groan = np.sin(TAU * np.cumsum(118 + 70 * (t / t[-1]) ** 2 + 9 * np.sin(TAU * 4.1 * t)) / SR) * (.5 + .5 * np.sin(TAU * 23 * t) ** 2)
    place("Engine", 22.5 + swings, groan * smooth(t / .12) * smooth((t[-1] - t) / .05), .030, -.22, .35, None, .5)
    for late, level in (0, 1.), (.09, .6), (.21, .45):
        place("Engine", 22.5 + tears + late, iron(fall.uniform(90, 160) / level ** .4, fall), .050 * level, -.10, .45, None, .45, near=.4)
    t = clock(2.9)
    past = np.exp(-((t - 1.0) / .55) ** 2) + .35 * smooth(t / .2) * np.exp(-.9 * t)
    place("Engine", 22.5 + tears, noise(len(t), 45, 160, fall) * past * smooth((2.9 - t) / .5), .115, .32, .15, None, .5, near=.3)
    place("Engine", 22.5 + tears, noise(len(t), 900, 4200, fall) * past * (.7 + .3 * np.sin(31 * t) * np.sin(17.3 * t)) * smooth((2.9 - t) / .5), .020, .32, .15, None, .4, near=.4)
    thump("Fuselage", 10.98, 148, 31, .14, pan=.32, dice=crash)
    thump("Submersion", 22.5, 82, 28, .16, decay=1.45, dice=crash)
    t = clock(3.2)
    place("Wreck turbulence", 22.5, noise(len(t), 58, 510, crash) * smooth(t / .06)
          * np.exp(-1.45 * t) * smooth((3.2 - t) / .5), .092, -.35, .12, None, .7)

    # ---- Voices -----------------------------------------------------------
    whale("Mother", 11.0, [(0, 62), (.9, 118), (2.0, 146), (2.8, 139), (3.9, 74)], .080, -.25, 210)
    whale("Mother sings the signal", 23.55, [(0, 130), (.40, 218), (1.08, 220), (1.24, 292), (2.45, 293.7),
          (2.72, 327), (3.95, 329.6), (4.9, 176)], .078, .05, 420)
    whale("Mother", 48.7, [(0, 68), (.9, 104), (2.0, 131), (3.1, 123), (4.4, 73)], .052, -.30, 230, .05, .9)
    whale("Calf", 51.3, [(0, 330), (.4, 494), (1.1, 587), (1.7, 523), (2.3, 392)], .030, -.65, 760, .03)
    whale("Mother", 54.2, [(0, 104), (.9, 165), (2.0, 174), (3.2, 98)], .034, .25, 260, .05, .8)      # over the first lamps
    whale("Mother", 40.9 + RIDE, [(0, 110), (.9, 147), (1.9, 165), (2.9, 147), (3.6, 110)], .054, .40, 260)
    whale("Calf", 42.75 + RIDE, [(0, 440), (.4, 587), (1.2, 660), (1.7, 587)], .022, .75, 760, .02)
    # From far off while the lens waits: something is down there. And once more at the end, outside the station.
    whale("Mother", HOLD + 27.4, [(0, 68), (.9, 104), (2.0, 131), (3.1, 123), (4.4, 73)], .026, .35, 230, .05, .95)
    whale("Mother outside", 51.6 + RIDE, [(0, 98), (.55, 146), (1.1, 147), (1.35, 164), (1.9, 165), (2.5, 112)], .034, .30, 190, .02, .95)

    # ---- The sea, from both sides ----------------------------------------
    def water(out, ch, dice):
        """Both sides of the sea, and the city's own voice, into one speaker."""
        swell = .62 + .26 * np.sin(1.11 * run + ch * .7) + .16 * np.sin(.59 * run + ch)
        gust = np.clip(.5 + drift(N, .7, .34, dice), 0, 1.4)
        # The storm blows as hard at the end as at the beginning. Where the lens is decides what is heard of it.
        storm = noise(N, 1500, 7600, dice) * .0135 + noise(N, 260, 1700, dice) * .012                # rain
        storm += noise(N, 70, 520, dice) * swell * .034 + noise(N, 28, 90, dice) * .012              # the sea
        storm += noise(N, 340, 880, dice) * gust * .012                                              # wind
        hits = np.zeros(N)
        count = int(108 * DURATION)
        hits[dice.integers(0, N, count)] = dice.uniform(.06, .8, count) ** 2
        t = clock(.035)
        drop = (np.sin(TAU * (2630 * t + 89000 * t * t)) + .71 * noise(len(t), 1000, 5430, dice)) * np.exp(-255 * t)
        storm += fftconvolve(hits, drop)[:N] * .060
        out += storm * clear + low(storm, 260) * dull
        # Below: pressure, a filtered memory of the surface, and slow creaks. Steel and glass keep half of it out.
        near = 1 - .5 * smooth((T - 22.5) / 1) * smooth((29 - T) / 1.5)
        sea = water_ * (1 - .5 * shut)
        out += noise(N, 30, 105, dice) * sea * .030
        out += noise(N, 110, 420, dice) * sea * near * (.75 + .25 * np.sin(.83 * run + ch)) * .013
        out += noise(N, 700, 1500, dice) * sea * near * .0016 * (1 - shut)
        # Within walls there is air, and it is never quite still.
        out += (noise(N, 90, 380, dice) * .0045 + noise(N, 900, 2600, dice) * .0011) * shut * (.85 + .15 * np.sin(.37 * run + ch))
        # The city has a voice: transformers, pumps, ventilation.
        power = .8 * smooth((T - 52.4) / 5.6) * (.3 + .7 * np.clip(deep_ / 40, 0, 1))          # louder down among the houses
        hum = sum(a * np.sin(TAU * f * run * (1 + .0006 * ch) + ch) for f, a in
                  ((36.7, .6), (73.4, 1), (110.1, .5), (146.9, .32), (220.2, .13)))
        out += power * hum * .0072 * (.86 + .14 * np.sin(TAU * .31 * run + ch))
        out += power * noise(N, 160, 640, dice) * .0058

    beds = np.zeros((4, N))                                # in front and behind
    behind = np.random.default_rng(5101)                   # the speakers behind have water of their own
    for ch in range(4):
        water(beds[ch], ch, rng if ch < 2 else behind)
    mix += beds[:2]
    # The sea is all round the listener. The front gives up as much as the back is given.
    five[:2] += beds[:2] * np.sqrt(1 - .5 * .8 ** 2)
    five[3:] += beds[2:] * .8
    # Bubbles, thickest just after anything large has passed.
    for start, length, count, level in ((10.6, 4.2, 70, .020), (22.6, 5.6, 40, .012), (HOLD + 2, 9, 110, .02), (43, 12, 60, .010)):
        for _ in range(count):
            t = clock(.09 + .10 * rng.random())
            f = rng.uniform(260, 980)
            pop = np.sin(TAU * (f * t + f * 2.4 * t * t)) * np.exp(-t * 34) * smooth(t / .004)
            place("Bubbles", start + length * rng.random(), pop, level * rng.random() ** 1.5, rng.uniform(-.8, .8), .1, None, .5)

    # ---- Cues against picture ----------------------------------------------
    def sq(x):
        return x * x

    # The first strike is far out over the sea, and was always there.
    at = STRIKES[0][2]
    t = clock(4.6)
    roll = low(rng.normal(size=len(t)), 95) * 9 + low(rng.normal(size=len(t)), 260) * 1.6
    shape = smooth(t / .05) * (np.exp(-t * 1.0) + .55 * np.exp(-sq(t - 4.6 * .32) * 3) + .3 * np.exp(-sq(t - 4.6 * .6) * 4))
    place("Thunder", at, roll * shape, .050, -.25, .55)
    place("Thunder", at, noise(len(t), 500, 5200) * np.exp(-t * 9) * smooth(t / .002), .050 * .10, -.3, .5)
    skip(19.44)                                        # a second one, and the clockwork that turned the lamp
    storm = np.random.default_rng(1752)
    for (_, _, at), (far, length, level, side) in zip(STRIKES[1:], ROLLS):
        for pan, sound in zip((side - .6, side + .6), thunder(storm, passing(at), length, far)):
            place("Thunder", passing(at), sound, level, pan, .35 + .1 * far, None, .1 * far)

    wild = np.random.default_rng(1787)
    for at, power in WILD:                             # quieter once the lens is in the water, for the ride has its own sounds
        heard = float(on_clock(at - 15 + 1.1))         # `Cut::now` is 15 s ahead of the film out there
        for pan, sound in zip((-.7, .5), thunder(wild, heard, 4.2, 1.3)):
            place("Thunder", heard, sound, .030 * power, pan, .5, None, .13)

    thump("Downbeat", 58.5, 56, 36, .13, 3, 1.4)
    thump("Downbeat", 42 + RIDE, 58, 36.7, .20, 3, 1.5)
    for beat in range(6):                              # the close-up has a pulse, and it slows
        for off, level in ((0, .085), (.24, .052)):
            thump("Heartbeat", 22.72 + beat * (.85 + .0106 * beat) + off, 58, 41, level, .7, 8, .05, .1)
    # Reverse swells pull across the cuts out of air and into it.
    for at, length, level, lo, hi in ((13.4, 1.6, .055, 90, 900), (26.9, 1.6, .036, 90, 1400), (50.9, 1.6, .040, 90, 900),
                                       (57.2, 1.3, .026, 200, 2400), (40.6 + RIDE, 1.4, .034, 120, 1500), (42.35 + RIDE, 1.2, .030, 700, 7000)):
        t = clock(length)
        place("Swell", before(at + length, length), noise(len(t), lo, hi) * (t / length) ** 2.6 * smooth((length - t) / .03), level, 0, .35)

    # The sign comes out of the sea as the film opens. RISE is where its own clock begins on the film's, as in
    # src/title.h. What it lifted falls back, then drips. The draws are its own, so every other cue keeps the numbers it had.
    own = np.random.default_rng(4104)

    def spill(length, lo, hi):
        y = band(own.normal(size=clock(length).size), lo, hi)
        return y / y.std()

    def wander(length, rate):
        y = low(own.normal(size=clock(length).size), rate)
        return y / y.std()

    t = clock(3.0)
    haul = smooth(t / 1.1) * smooth((2.35 - t) / 1.0)
    place("Sign hauled up", 39.0 + RISE, (wander(3.0, 70) + spill(3.0, 60, 210) * .5) * haul, .046, .16, .25, None, .8)
    t = clock(4.4)
    pour = smooth(t / .55) * (np.exp(-sq(np.maximum(t - .85, 0) / .62)) + .10 * np.exp(-np.maximum(t - .85, 0) * 1.1))
    for side in (-.30, .62):
        wash = .62 + .38 * np.abs(wander(4.4, 7))
        place("Water off the sign", 40.22 + RISE, (spill(4.4, 260, 1700) * .60 + spill(4.4, 1500, 7600) * .42) * pour * wash, .088, side, .22)
    t = clock(2.2)
    place("Water off the sign", 41.0 + RISE, spill(2.2, 60, 340) * smooth(t / .03) * np.exp(-t * 3.4), .105, .18, .30)
    for _ in range(150):
        late = own.random()
        t, f = clock(.07), own.uniform(900, 3400)
        drip = np.sin(TAU * (f * t + 5200 * t * t)) * np.exp(-t * own.uniform(60, 130)) * smooth(t / .0015)
        place("Sign dripping", 41.15 + RISE + 2.0 * late ** 2.2, drip, .026 * (.25 + own.random() ** 2) * (1 - .55 * late), own.uniform(-.35, .75), .25)
    t = clock(.5)                                      # the last heavy drop, and the ring it leaves
    plink = np.sin(TAU * (620 * t + 900 * t * t)) * np.exp(-t * 17) + .35 * np.sin(TAU * 1730 * t) * np.exp(-t * 46)
    place("Sign dripping", 43.60 + RISE, plink * smooth(t / .002), .034, .38, .45)
    t = clock(2.6)                                     # iron taking its own weight, under the title chord
    groan = sum(a * np.sin(TAU * f * t * (1 - .012 * t)) * np.exp(-d * t) for f, a, d in ((87.3, 1, 1.9), (146.8, .6, 2.3), (221.5, .34, 3.1), (394, .13, 4.4)))
    place("Sign hauled up", 42.10 + RISE, groan * smooth(t / .006), .052, .16, .5)

    # Five seconds into the wait the lock opens, and 1.7 s later the bathysphere is off, as `boarding` has it.
    # The cues are written for a lock at 39.2 s.
    off = lambda at: passing(at + 1.8)
    # What clanks last is the cradle, swinging back empty: it runs on no rail.
    for at, strength in [(39.22, 1.), (39.80, .55), (40.42, .72), (41.3, .30)]:
        t = clock(1.5)
        body = np.sin(TAU * (92 * t - 17 * t * t)) * np.exp(-4.6 * t)
        ring = np.sin(TAU * 311 * t) * np.exp(-5.2 * t) + .6 * np.sin(TAU * 617 * t) * np.exp(-8.4 * t)
        clank = (body * .8 + ring * .30 + low(rng.normal(size=len(t)), 1300) * 1.1 * np.exp(-24 * t)) * smooth(t / .002)
        place("Pressure lock and cradle", off(at), clank, .070 * strength, -.40, .2, None, .8)
    # Its draws from here on are its own as well.
    ride = np.random.default_rng(4040)

    def rush(length, lo, hi):
        y = band(ride.normal(size=clock(length).size), lo, hi)
        return y / y.std()

    for at, length, level in ((39.16, 1.5, .030), (40.36, 2.1, .046)):       # the rams let go of their pressure
        t = clock(length)
        hiss = (rush(length, 2400, 10500) + .6 * rush(length, 500, 2400)) * smooth(t / .03) * np.exp(-t * 2.6)
        place("Hydraulics", off(at), hiss, level, -.32, .25, None, .4)
    thump("Off the sill", off(40.42), 82, 34, .17, 1.8, 3.2, -.35, .25)
    # Its screw keeps one pace over the city, runs up a little as it is drawn in through the arches, and stops at the berth.
    length = 70.5
    t = clock(length)
    glide = 56 + curve([(0, 0), (58, 0), (63.5, 9), (66, 6), (69.5, -12), (length, -12)], t) + 1.5 * np.sin(.23 * t)
    phase = TAU * np.cumsum(glide) / SR
    motor = .72 * np.sin(phase) + .30 * np.sin(phase * 2.013 + .4) + .15 * np.sin(phase * 3.97) + .10 * rush(length, 90, 460)
    place("Bathysphere pressure motor", 40.5, motor * smooth(t / 3) * smooth((length - t) / 1.6), .025)
    # On its way down the shaft, before the lens is low enough to see it.
    # Then it is on its way over the roofs, and comes nearer.
    t = clock(64)
    turns = TAU * np.cumsum(56 - 12 * smooth(t / 3) * smooth((20 - t) / 5) + 10 * np.exp(-t / 1.4)) / SR
    place("Bathysphere pressure motor", off(40.4), (.72 * np.sin(turns) + .30 * np.sin(turns * 2.013 + .4) + .10 * rush(64, 90, 460))
          * smooth(t / .5) * (np.exp(-t / 5) + .5 * smooth((t - 16) / 40)) * smooth((64 - t) / 3), .030, -.20, .2, None, .6)
    for k in range(64):                                # its breath, a few at a time, thinner as it draws away
        far = k / 64
        t, f = clock(.16), ride.uniform(300, 760)
        blip = np.sin(TAU * (f * t + 2.6 * f * t * t)) * np.exp(-t * ride.uniform(26, 48))
        place("Bubbles", 41.3 + 12.2 * far + .34 * ride.random(), blip * smooth(t / .004), .0095 * (.3 + ride.random()) * (1 - .8 * far), -.36 + .5 * far, .15, None, .6)
    # The lamps over the depth plates: a relay, then one stroke of a small bell.
    for at, key in ((42.75, 86), (44.95, 86)):
        t = clock(.22)
        place("Depth plate", at, rush(.22, 700, 3600) * np.exp(-t * 55) * smooth(t / .001), .030, .05, .15)
        glass(at + .16, key, .034, .05, "Depth plate bell", .35)
        glass(at + .165, key + 12, .010, .05, "Depth plate bell", .35)
    for _ in range(44):                                # claws on stone
        t = clock(.045)
        click = np.sin(TAU * ride.uniform(1900, 4300) * t) * np.exp(-t * 150) + .5 * rush(.045, 2000, 8000) * np.exp(-t * 210)
        part = ride.integers(3)
        place("Crabs", 45.4 + (0, .6, 1.1)[part] + .45 * ride.random(), click * smooth(t / .0008), .017 * (.3 + ride.random()), ride.uniform(-.45, -.2), .2)
    # The names catch and go on buzzing, very faintly: FINLEY as it runs by, the
    # others a beat apart when it has turned at the statue.
    for sign_index, (at, side) in enumerate(((47.9, -.70), (52.5, .45), (53.25, .55), (54, .70))):
        for late in (0, .07, .16, .22):
            t = clock(.12)
            zap = np.sign(np.sin(TAU * 120 * t)) * .35 + rush(.12, 2500, 9000) * .6
            place("Neon", at + late, zap * np.exp(-t * 38) * smooth(t / .001), .012, side, .3)
        length = lasts(at, 64.4 - at)
        t = clock(length)
        buzz = sum(np.sin(TAU * 120 * h * t + h) / h for h in (1, 2, 3, 5, 7)) * (.9 + .1 * rush(length, 2, 9).clip(-2, 2) * .5)
        place("Neon", at + .24, buzz * smooth(t / .05) * smooth((length - t) / 3), .0024, side, .2)
    length = 19.0                                      # the second bathysphere, from left to right
    t = clock(length)
    screw = (.6 * np.sin(TAU * 58 * t) + .35 * np.sin(TAU * 117 * t) + .5 * rush(length, 150, 700)) * (.6 + .4 * np.sin(TAU * 5.4 * t))
    env = smooth(t / 3) * smooth((length - t) / 3.5)
    place("Second bathysphere", aboard(52), screw * env, .012)
    # The four arches light as it goes in under them, a beat apart: the signal's
    # three notes, high up, and the first of them again an octave over it.
    for arch_index, (at, key) in enumerate(((55.5, 81), (56.25, 86), (57, 88), (57.75, 93))):
        t = clock(.16)
        place("Arches", at, rush(.16, 700, 3600) * np.exp(-t * 60) * smooth(t / .001), .012, -.12, .2)
        glass(at + .02, key, .036, -.12, "Arches", .6)
        glass(at + .026, key + 12, .009, -.12, "Arches", .6)
    # Then it is through the rim and in the station: a hall under water, and three seconds
    # later the berth takes hold of it.
    length = 8.0
    t = clock(length)
    hall_ = sum(a * np.sin(TAU * f * t + f) for f, a in ((73.4, .9), (110, .7), (146.8, .5), (220.6, .2))) * (.85 + .15 * np.sin(TAU * .7 * t)) + .35 * rush(length, 110, 620)
    place("Station", aboard(63.2), hall_ * smooth(t / 1.6) * smooth((length - t) / 2.4), .0105, -.12, .5, None, .5)
    thump("Station", aboard(65.1), 88, 46, .055, 1.4, 4.2, -.12, .5)
    for at, strength in ((aboard(68.0), .5), (aboard(68.2), 1.)):
        t = clock(1.2)
        clunk = (np.sin(TAU * (104 * t - 20 * t * t)) * np.exp(-6 * t) + .28 * np.sin(TAU * 347 * t) * np.exp(-7 * t) + .5 * rush(1.2, 80, 1200) * np.exp(-26 * t)) * smooth(t / .002)
        place("Station", at, clunk, .030 * strength, -.12, .5, None, .6)
    # The lift: the lock goes dark, rams take the ball up, the water runs off the window as it comes out, and it settles.
    lift = json.loads(Path("shots/arrival.json").read_text())["production"]["ride"]["ascent"]
    at, length = 43.5 + RIDE, lift["settle"] - lift["rise"] + .8
    t = clock(length)
    climb = smooth(t / .8) * smooth((length - t) / 1.2)
    turns = TAU * np.cumsum(52 + 9 * smooth(t / 2.4) - 14 * smooth((t - length + 2) / 1.8)) / SR
    place("Lift", at + lift["rise"], (.7 * np.sin(turns) + .3 * np.sin(2.01 * turns + 1) + .22 * rush(length, 120, 900)) * climb, .030, 0, .4, None, .3, .4)
    t = clock(5)
    for side in (-.55, .5):
        place("Lift", at + 2.7, rush(5, 500, 5200) * smooth(t / 1.0) * np.exp(-np.maximum(0, t - 1.0) * .9) * smooth((5 - t) / 1.5), .020, side, .35, None, .2, .4)
    thump("Lift", at + .3, 90, 48, .060, 1.4, 4.2, 0, .5)
    thump("Lift", at + lift["settle"] - .2, 104, 52, .070, 1.2, 5.0, 0, .5)
    # The arm: a soft weight against the hull, then skin dragged over wet glass.
    arm = json.loads(Path("shots/arrival.json").read_text())["production"]["ride"]["squid"]["time"]
    thump("Arm on the window", aboard(arm + 1.7), 96, 52, .10, .9, 7, -.30, .15)
    length = 1.35
    t = clock(length)
    grip = np.interp(t, np.linspace(0, length, 60), ride.random(60))
    pitch = 780 + 460 * smooth(t / 1.1) - 260 * smooth((t - 1.05) / .4) + 90 * grip
    squeak = np.sin(TAU * np.cumsum(pitch) / SR) + .5 * np.sin(TAU * np.cumsum(pitch * 2.02) / SR) + .22 * np.sin(TAU * np.cumsum(pitch * 3.05) / SR)
    slip = (.35 + .65 * np.abs(np.sin(TAU * np.cumsum(17 + 14 * grip) / SR))) * (.4 + .6 * grip)
    place("Arm on the window", aboard(arm + 1.8), (squeak * .8 + .5 * rush(length, 900, 3600)) * slip * np.sin(np.pi * np.minimum(t / length, 1)) ** .8, .015, -.30, .3)

    # The owner's words: a coarse brush on glass, stroke by stroke as shots/stacked.gif has them, or shots/tagline.gif under the sign.
    brush = np.random.default_rng(1960)
    stacked = ((.07, .09), (.15, .08), (.23, .10), (.32, .08), (.42, .13), (.56, .18), (.74, .16), (.94, .10), (1.05, .13), (1.19, .08), (1.29, .16),
               (1.51, .10), (1.62, .10), (1.73, .08), (1.84, .08), (1.93, .13), (2.08, .10), (2.19, .12), (2.38, .10), (2.46, .16))
    for at, length in stacked if TITLE == "words" else ((.10, .10), (.17, .09), (.22, .09), (.27, .10), (.34, .12), (.45, .12), (.56, .10), (.64, .16), (.96, .12), (1.06, .16),
                       (1.18, .11), (1.30, .16), (1.60, .14), (1.72, .12), (1.80, .11), (1.90, .08), (1.98, .13), (2.12, .14), (2.28, .11), (2.38, .10), (2.46, .22)):
        t = clock(length * 1.6)
        rasp = band(brush.normal(size=len(t)), 700, 5200) * (.6 + .4 * np.sin(TAU * brush.uniform(38, 60) * t))
        place("Tagline", BEGINS + at / PACE, rasp / rasp.std() * smooth(t / .012) * smooth((length * 1.6 - t) / (length * 1.1)),
              .020 * brush.uniform(.75, 1.1), (-.05 if TITLE == "words" else -.25) + .28 * at, .12, None, 0, .9)

    # The bell is struck at peak excursions of Bullet's independent clapper.
    motion = np.fromfile(cache / "buoy.bin", "<f4").reshape(-1, 4)[108:]        # the lamp comes before it
    distance = np.abs(motion[:, 3] - motion[:, 2])
    last = -28
    for idx in range(1, 143):
        if idx - last > 20 and distance[idx] > .175 and distance[idx] >= max(distance[idx - 1], distance[idx + 1]):
            t = clock(2.6)
            s = sum(np.sin(TAU * f * t) * np.exp(-t * d) * a for f, d, a in
                    [(428, 2.1, .77), (703, 2.2, .59), (1070, 3.8, .28), (1872, 5.7, .16)])
            place("Buoy bell", 30 + idx / 24, s * smooth(t / .001), .034, -.62, .55)
            last = idx

    # These paths already include filtering, reflections and propagation delay.
    acoustics.mix_world(stems, over, beside, sub, ear, BOARDS)
    stems.clear()

    # ---- Space ----------------------------------------------------------------
    for bus, length, tail, lo, hi, back, taps in (
            (hall, 3.8, 1.75, 140, 5600, .55, [(41, .30), (79, .20), (127, .16), (192, .12), (305, .07)]),
            (deep, 6.0, .95, 90, 1500, .75, [(120, .20), (330, .18), (610, .14)])):
        for k in range(4):                                 # and the walls behind answer a little later
            t = clock(length)
            ir = noise(len(t), lo, hi, rng if k < 2 else behind) * np.exp(-tail * t) * smooth((t - .019) / .084)
            ir *= .80 / np.linalg.norm(ir)
            for ms, level in taps:
                ir[round(SR * (ms + k * 11) / 1000)] += level
            tail_ = fftconvolve(bus[k % 2], ir)[:N]
            if k < 2:
                mix[k] += tail_
                five[k] += tail_ * np.sqrt(1 - .5 * back * back)
            else:
                five[k + 1] += tail_ * back
    # Under water nothing sharp survives. Music keeps a little of its air.
    fade = smooth(film / .5) * smooth((DURATION - .04 - film) / 1.5)

    def under(bus):
        for k, x in enumerate(bus):
            x = x * (1 - .78 * wet) + low(x, 1900, 2) * (.78 * wet)
            bus[k] = sosfilt(butter(2, 27, btype="highpass", fs=SR, output="sos"), x)
        return bus

    # ---- Master ------------------------------------------------------------------
    def master(x, heard, down=lambda x: x):
        """To the target, and never over the ceiling. `heard` picks what counts as loud, `down` is
        what a player with fewer speakers makes of it: that must not clip either."""
        for _ in range(3):
            x *= 10 ** ((LOUDNESS - loudness(heard(x))) / 20)
            # Look-ahead limiter at -1.6 dBFS, 5 ms ahead with an 80 ms release.
            peak = maximum_filter1d(np.maximum(np.abs(x).max(0), .87 * np.abs(down(x)).max(0)), int(.010 * SR))
            gain = np.minimum(1, .83 / np.maximum(peak, 1e-9))
            gain = np.minimum(uniform_filter1d(gain, int(.005 * SR)), gain)
            slow = np.minimum(gain, uniform_filter1d(gain, int(.080 * SR)))
            x *= uniform_filter1d(slow, int(.004 * SR))
        return np.clip(x, -.9, .9)

    mix = master((under(mix) + over) * fade, lambda x: x)
    wavfile.write(output, SR, np.rint(32767 * mix.T).astype("<i2"))
    # What is behind counts for almost half as much again, and the subwoofer for nothing: BS.1770.
    five = (under(five) + beside) * fade
    six = master(np.stack([*five[:3], sub * fade, *five[3:]]), around, folded)
    wavfile.write(output.with_name("surround.wav"), SR, np.rint((2 ** 31 - 1) * six.T).astype("<i4"))
    output.with_suffix(".json").write_text(json.dumps(sorted(events, key=lambda e: e["start"]), indent=2) + "\n")
    print(f"{len(events)} events. {loudness(mix):.1f} LUFS. Peak {20*np.log10(np.abs(mix).max()):.2f} dBFS. "
          f"In 5.1: {loudness(around(six)):.1f} LUFS, {20*np.log10(np.abs(six).max()):.2f} dBFS.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--cache", type=Path, default=Path("build/cache"))
    parser.add_argument("--output", type=Path, default=Path("build/score.wav"))
    parser.add_argument("--welcome", type=Path, default=WELCOME, help="Local 1:53 Welcome to Rapture recording")
    args = parser.parse_args()
    render(args.cache, args.output, args.welcome)
