"""Original score and Foley. No sampler, synthesizer plug-ins or sound files.

All times are seconds except the MIDI pitches, on the clock the picture is timed
by. That clock has two gaps in it, which the film steps over: `film_time` closes them,
and does so in one place only, where a sound is laid into the mix. The picture cuts between two
worlds, so the sound does too: every ambience bed is authored twice, above and
below the waterline, and one curve decides which side of it the lens is on, or
how how the two are mixed while the line divides the frame.

The film is mixed twice from the same sounds: in stereo, and for five speakers and
a subwoofer (`SEATS`). The second is no stereo spread out. Every sound is given its
own place in the room, and the sea is all around until the bottle closes over it.
"""
from pathlib import Path
import argparse
import json
import numpy as np
from scipy.signal import butter, sosfilt, fftconvolve, lfilter, stft, istft
from scipy.ndimage import maximum_filter1d, uniform_filter1d
from scipy.io import wavfile

SR = 48000
RIDE = 21                        # seconds of the bathysphere's way down, as in src/core.h
DRAW = 6                         # and by how many the last move is drawn out
END = RIDE + DRAW                # what the last notes are late by
GAPS, SKIPPED = (15, 28.5), 7.5  # the clock's gaps and how long each is, as in src/core.h: five bars
DURATION = 51 + END - 2 * SKIPPED
N = round(SR * DURATION)
TAU = 2 * np.pi
# The 5.1 mix: left, right, centre, subwoofer, left and right behind.
SEATS = ("L", "R", "C", "LFE", "Ls", "Rs")
# How much of a sound comes from behind, 0 to 1, and how much of what is in the middle
# comes from the centre speaker. Whatever is not named here is in front: (.08, .35).
# Folded down to two, every sound is exactly where the stereo mix has it.
ROOM = {
    "Thunder": (.75, .2), "Buoy bell": (.15, .3), "Bubbles": (.6, .1), "Mother": (.7, .2), "Mother sings the signal": (.45, .5), "Calf": (.7, .1),
    "Heartbeat": (.35, .6), "Swell": (.55, .2), "Strings awake": (.7, .1), "Arm on the window": (.5, .2), "Crabs": (.2, .3),
    "City lights": (.55, .1), "The wave": (.6, .1), "Water off the sign": (.4, .3), "Sign dripping": (.35, .2), "Glass closing": (.3, .2),
    "The glass closes": (.5, .2), "Solo cello": (.05, .6), "Solo viola": (.05, .6), "Violin alone": (.05, .7),
    "Bathysphere pressure motor": (.1, .6), "Depth plate": (0, .6), "Depth plate bell": (0, .6), "Neon": (0, .4), "Arches": (.1, .6),
    "Title bell": (.15, .5), "Mother outside": (0, .5),
}
# What shakes the floor as well, and how hard. A receiver plays the subwoofer 10 dB louder.
FLOOR = {"Thunder": .4, "Heartbeat": .35, "Downbeat": .4, "Mother": .25, "Mother sings the signal": .15, "Station": .3,
         "Arm on the window": .3, "Sign hauled up": .25}
BEAT = .75                       # 80 bpm; one beat is eighteen frames
LOUDNESS = -16.0                 # integrated target, LUFS

# The signal is A-D-E: a fourth, then a step. The lamp only flashes it, without a
# sound, before her and after her. The whale is the one who sings it.
CALL = [(6.75, 69), (7.5, 74), (9, 76)]
REPLY = [(24, 57), (24.75, 62), (26.25, 64)]
RETURN = [(37.5, 69), (38.25, 74), (39.75, 76)]
# Once more at the very end, as silent: the lamp in the bottle.
KEPT = [(46.5 + END, 69), (47.25 + END, 74), (48.75 + END, 76)]
# The storm, in seconds of the clock: when a strike is seen, how bright, and when it is
# heard. `STORM` in src/storm.h has the same strikes. The nearest is the fourth.
STRIKES = [(3.65, .62, 4.62), (6.75, .45, 7.35), (7.5, .70, 7.80), (9, 1.15, 9.04), (37.5, .30, 38.40),
           (38.25, .22, 39.35), (39.75, .14, 41.15), (57, .10, 57.70)]
# How all but the first of them sound: far and dull behind the lamp, nearer, overhead. Then the storm
# moves off, and one last roll comes through the water ahead of the great wave. (km, seconds, level, side)
ROLLS = [(2.4, 3.2, .034, 0), (.9, 3.0, .048, .15), (.05, 5.4, .082, 0),
         (2.2, 3.2, .036, -.1), (2.8, 3.6, .031, .1), (3.6, 4.6, .027, .25), (3.2, 1.7, .045, 0)]

# Start, bass, voicing, level. D minor with the third withheld until the
# eye opens, and withheld again in the last chord. It never turns major.
CHORDS = [
    (0, 38, (45, 52, 57), .30),                  # D open fifth, added ninth
    (3, 34, (41, 50, 57), .34),                  # B flat major seventh
    (6, 38, (45, 50, 52, 57), .54),              # D suspended, and with the storm it carries the lamp alone
    (9, 36, (43, 50, 52, 59), .54),              # C, reaching up to the E
    (10.5, 34, (41, 50, 57, 64), .44),           # below: B flat, raised fourth
    (12, 33, (40, 50, 55, 60), .46),
    (13.5, 31, (43, 50, 58, 65), .60),
    (22.5, 38, (45, 52, 53), .26),               # the eye: the minor third at last, and nearly nothing
    (24.75, 31, (43, 50, 58), .32),
    (26.25, 36, (43, 52, 55, 62), .42),
    (27.75, 33, (45, 52, 55, 62), .44),          # and it leans on the cut: A, then D
    (36, 38, (45, 53, 57, 64), .54),             # surface: she is gone, and only the light is left
    (38.25, 34, (41, 50, 57, 62), .54),
    (39.75, 31, (43, 50, 58, 65), .52),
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
    (43.5 + RIDE, 31, (50, 58, 65), .20),               # drawing back: only a thread of it
    (46.5 + RIDE, 28, (50, 58, 64), .16),               # and the bass sinks from under it once more
    (49.5 + RIDE, 33, (50, 57, 64), .24),
    (45 + END, 34, (41, 50, 57, 65), .30),              # B flat, C, D: the whole bottle, and the room
    (46.5 + END, 36, (43, 52, 55, 64), .27),
    (48 + END, 38, (45, 52, 57, 64), .25),              # and there it stands, neither glad nor sorry, and nearly still
]
# Solo line, mostly in the cello register. (start, length, pitch, level)
MELODY = [
    (1.5, 2.6, 57, .30), (4.5, 1.6, 53, .24),
    (11.25, 1.4, 60, .34), (12.75, 1.4, 62, .38), (14.25, .8, 65, .46),
    (51, 1.4, 61, .40),
    (40.5 + RIDE, 1.4, 65, .44), (42 + RIDE, 1.45, 65, .50),
    (45 + END, 1.5, 65, .24), (46.5 + END, 1.5, 67, .22), (48 + END, 2.2, 64, .20),
]
# Nothing here has a tune to dance to. Low strings count the time, two strokes to
# a beat and never a different length: as she swims up, where they break off at the cut to her eye, and all the way down
# the line, where the bass sinks under them by half steps as the bathysphere does. (start, key), and how hard they play.
COUNT = [
    ([(10.5, 34), (12, 33), (13.5, 31), (15, 38)], [(10.5, .25), (13.5, .60), (15, 1.10)]),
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
# It is there before anything else is.
FIRST = [(1.1, 1.7, 81, .34), (2.8, .7, 82, .40), (3.5, 2.2, 81, .32)]
# And again when the lens draws back: one thin note with nothing under it, that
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
# line divides the frame it rests at .72, more below than above, and it
# comes back to air as the glass closes.
UNDER = [(0, 0), (10.48, 0), (10.52, 1),
         (28.48, 1), (28.5, .5), (36, .5), (36.02, 0), (36.9, 0), (39.4, .72), (43.5 + RIDE, .72), (47.7 + RIDE, 0), (DURATION, 0)]
# Then the lens draws back and the sea turns out to be in a bottle. There is no
# cut: the walls come into the frame at 66.3 s and have closed by 70, when the
# lens comes to rest, and the surf goes small behind them as a quiet room opens. The room is ashore, and
# the first sea is a long way off behind its window.
GLASS = 45.3 + RIDE
CLOSED = 49 + RIDE
# A sound is made as it is this many metres off. Further away it is weaker, and duller by so much
# of its strength for every metre and kilohertz (`WATER`), or for a wall between, rock or iron or glass (`WALL`).
AT, WATER, WALL = 10., .03, 2.
LAP = 512
# Where in the picture a thing is, for the ear, in points of (clock, value). The side is -1 at the
# left edge and 1 at the right one, and is read off src/cut.h, src/dive.h and src/sights.h. The whales are
# as many metres off as a whale of fourteen metres (the calf: five) has to be to look that large.
# Her throat is a little behind her nose. First she comes up past the lens:
RISES = dict(pan=[(11, -.49), (12, -.19), (13, .17), (14, .59), (14.9, .92)],
             far=[(11, 13), (12, 11.6), (13, 10.8), (13.5, 10.6), (14.9, 11.1)])
# Then right across the city, for a second and a half behind the rock, and out at the right edge. Her last
# call comes from there, and fades as she swims off into the haze.
CROSSES = dict(pan=[(48.7, -.92), (49, -.90), (50, -.63), (51, -.35), (52, -.08), (53, .20), (54, .49), (55, .77), (55.6, .92)],
               far=[(48.7, 20.4), (50, 18.5), (51, 17.7), (52, 17.4), (53, 17.6), (54, 18.5), (55, 19.8), (57.4, 24.2), (61.9, 25), (65.5, 32)],
               hid=[(50, 0), (50.45, 1), (51.2, 1), (51.6, 0), (62.5, 0), (65.5, .6)])
# The calf is behind the rock as well, when it is first heard, and it follows her out.
# Nothing follows them after that: there are none in the bottle.
FOLLOWS = dict(pan=[(51.3, -.49), (53.8, -.31), (57.8, -.03), (60.8, .22), (62.8, .39), (63.8, .51), (65.5, .72)],
               far=[(51.3, 29), (56.8, 28), (63, 30), (65.5, 34.5)], hid=[(53.8, .3), (55.5, 0), (62.8, 0), (65.6, .5)])
# The bathysphere is heard close by when it leaves, for the doors have just opened. It is carried
# off, comes nearer once more at the statue, and goes in through the arches, until the ring of the station is round it.
SINKS = dict(pan=[(40.4, -.37), (43, -.37), (45, -.42), (47, -.49), (48.25, -.57), (49.5, -.44), (51, -.23), (52.7, -.01), (54.5, -.11), (59.2, -.12), (61, -.075)],
             far=[(40.4, 10), (43.4, 12.5), (46.4, 23), (48.6, 24), (52.1, 21), (54, 28), (55.5, 36), (57.75, 52), (59.75, 80), (61.35, 130)],
             hid=[(58.65, 0), (59.6, 1)])
DOORS = [(39.2, .5), (40.6, 0)]                     # and what is heard through them until they are open
# Sound runs 1500 m a second in water and she swims at one or two, so what her passing does to
# the pitch is far too little to be heard. It is told so many times larger than it is.
TOLD = 10
# Struck iron, one row for each way it can shake: (hertz, how much of it, how fast it dies). Iron has
# no tune, so none is a multiple of another; only the lowest of the great ring stands on the D of the strings.
# What is this heavy, and has the sea against it, is low and soon still.
BOLT = ((236, .8, 9), (650, 1, 15), (1275, .6, 24), (2108, .3, 38))                             # a bar, free at both ends
RING = ((73.4, 1, 2.6), (208, .9, 3.4), (398, .6, 4.6), (644, .36, 6.5), (947, .16, 9.5))       # the ring of the lock
HATCH = ((103, 1, 5), (214, .8, 6), (351, .6, 7.5), (401, .5, 8), (515, .35, 10), (702, .2, 13))    # a round plate, held at its edge
HULL = ((88, 1, 4.2), (126, .8, 4.8), (153, .7, 5.4), (171, .55, 6), (297, .4, 8), (468, .22, 11))    # a ball: its lowest ones stand close together
RELAY = ((940, 1, 42), (2310, .7, 60), (3370, .4, 85), (5080, .2, 120))


def hz(midi):
    return 440 * 2 ** ((midi - 69) / 12)


def clock(length):
    return np.arange(round(SR * length)) / SR


def film_time(at):
    """From the clock everything is timed by to seconds of the film. What leads
    into the first beat after the gap starts before it, so it moves along."""
    if any(gap < at < gap + SKIPPED - 1 for gap in GAPS):
        raise ValueError(f"{at} s is in a gap, and nothing of it is in the film")
    return at - SKIPPED * sum(at > gap for gap in GAPS)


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


def through(x, far, hid):
    """What water and walls let pass: every metre and every wall takes something, and the
    more the higher the note. Nothing is moved in time, so a blow stays where it is."""
    f, t, wave = stft(x, SR, nperseg=2 * LAP, noverlap=LAP * 3 // 2)
    lost = (WATER * np.maximum(0, far - AT) + WALL * hid)[np.minimum((t * SR).astype(int), len(x) - 1)]
    return istft(wave * np.exp(-np.outer(f / 1000, lost)), SR, nperseg=2 * LAP, noverlap=LAP * 3 // 2)[1][:len(x)]


def bend(far, t):
    """What her way does to her voice: higher as she comes, lower as she goes."""
    return 1 - TOLD / 1500 * SR * np.gradient(uniform_filter1d(curve(far, t), int(.6 * SR), mode="nearest"))


def struck(iron, t, hard=1.):
    """What a blow leaves ringing in it. A softer one takes longer, and wakes less of what is high."""
    ring = sum(a * np.exp(-(f * .00028 / hard) ** 2 - d * t) * np.sin(TAU * f * t) for f, a, d in iron)
    return ring / np.sqrt(sum(a * a for _, a, _ in iron))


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
        # Water lets nothing but the deepest of it through.
        wet = curve(UNDER, at + t)
        both.append(sound * (1 - wet) + .6 * low(sound, 260) * wet)
    return 4 * np.tanh(np.array(both) / np.std(both) / 4)


def around(six):
    """The speakers of the 5.1 mix as `loudness` is to count them."""
    return six[[0, 1, 2, 4, 5]] * np.sqrt([1, 1, 1, 1.41, 1.41])[:, None]


def folded(six):
    """What two speakers make of the 5.1 mix, as every player does it."""
    return six[:2] + np.sqrt(.5) * (six[2] + six[4:6])


class Desk:
    """Where every sound is given its place, in stereo and in 5.1 at once. What is named in
    `keep` is written down by itself as well, dry and in stereo, for the tests to listen to."""
    def __init__(self, keep=()):
        self.mix, self.over = np.zeros((2, N)), np.zeros((2, N))
        self.hall, self.deep = np.zeros((2, N)), np.zeros((2, N))
        self.five, self.beside, self.sub = np.zeros((5, N)), np.zeros((5, N)), np.zeros(N)       # L R C Ls Rs, in the water and at the ear
        self.events, self.alone = [], {name: np.zeros((2, N)) for name in keep}

    def place(self, name, start, signal, gain, pan=0, room=.23, pitch=None, sea=0, near=0., far=AT, hid=0):
        """`room` feeds the hall, `sea` the long dark reverb of open water. What
        is `near` is heard beside the ear, not through the water. `far` is in metres, and `hid`
        is how much stands in the way, 0 to 1. Those two and `pan` are numbers, or
        points of (clock, value) for what moves."""
        at, start = start, film_time(start)
        k, lap, echo = int(round(start * SR)), 0, 1
        stop = min(k + len(signal), N) / SR
        if (far, hid) != (AT, 0):
            signal, k, lap = np.pad(signal, LAP), k - LAP, LAP        # the filter is even in time, so it needs room on both sides
        begin, end = max(0, -k), min(len(signal), N - k)
        if end <= begin:
            return
        t = at + (np.arange(len(signal)) - lap) / SR
        if lap:
            far, hid = (curve(v, t) if np.ndim(v) else np.full(len(t), v) for v in (far, hid))
            signal = through(signal, far, hid) * AT / far
            echo = np.sqrt(far / AT)[begin:end]                       # the room fades more slowly than what stirs it
        if np.ndim(pan):
            pan = curve(pan, t)[begin:end]
        clip = signal[begin:end] * gain
        dest = slice(k + begin, k + end)
        behind, middle = ROOM.get(name, (.08, .35))
        sides = np.sqrt(.5 - pan * .5), np.sqrt(.5 + pan * .5)
        centre = middle * np.sqrt(2) * np.minimum(*sides)
        for ch, part in enumerate((*((g - centre / np.sqrt(2)) * (1 - behind / np.sqrt(2)) for g in sides),
                                   centre * (1 - behind / np.sqrt(2)), *(g * behind for g in sides))):
            self.five[ch, dest] += clip * part * (1 - near)
            self.beside[ch, dest] += clip * part * near
        if name in FLOOR:
            self.sub[dest] += low(clip, 90, 4) * FLOOR[name]
        for ch, side in enumerate((-1, 1)):
            part = clip * np.sqrt(.5 + side * pan * .5)
            self.mix[ch, dest] += part * (1 - near)
            self.over[ch, dest] += part * near
            self.hall[ch, dest] += part * (room * echo)
            self.deep[ch, dest] += part * (sea * echo)
            if name in self.alone:
                self.alone[name][ch, dest] += part
        self.events.append(dict(source=name, start=start, end=stop, midi=pitch))


def render(cache, output, keep=()):
    rng = np.random.default_rng(17446)
    desk = Desk(keep)
    place, events = desk.place, desk.events
    mix, over, hall, deep, five, beside, sub = desk.mix, desk.over, desk.hall, desk.deep, desk.five, desk.beside, desk.sub
    T = clock(DURATION)
    for gap in GAPS:
        T[T >= gap] += SKIPPED
    wet = curve(UNDER, T)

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
        place(name, begin, (soft * (1 - open_) + box * open_) * force, level, pan, room, None, sea, .85)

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

    def whale(name, at, points, level, pan, throat, breath=.05, sea=.75, far=AT, hid=0):
        """Sung glides through three resonances. Points are (seconds, hertz)."""
        length = points[-1][0]
        t = clock(length)
        f = np.exp(uniform_filter1d(np.log(curve(points, t)), int(.16 * SR), mode="nearest"))
        f *= 1 + .011 * np.sin(TAU * 4.3 * t) * smooth(t / .8) + drift(len(t), 5, .0045)
        if np.ndim(far):
            f *= bend(far, at + t)
        tab = table([h ** -1.05 for h in range(1, 24)])
        source = play(tab, np.cumsum(f) / SR)
        rough = .5 + .5 * np.sin(TAU * np.cumsum(f * .125) / SR)
        source = source * (1 - .22 * rough) + breath * 2.2 * noise(len(t), 200, 2400)
        sound = .55 * low(source, throat * 1.1)
        for centre, gain in ((throat, 1.), (throat * 2.35, .5), (throat * 4.4, .20)):
            sound += gain * band(source, centre * .80, centre * 1.25)
        env = smooth(t / .55) * smooth((length - t) / .95)
        place(name, at, sound / np.std(sound) * env, level, pan, .20, None, sea, far=far, hid=hid)

    def thump(name, at, f0, f1, level, length=2.6, decay=2.1, pan=0, room=.3):
        t = clock(length)
        phase = TAU * (f1 * t + (f0 - f1) * (1 - np.exp(-9 * t)) / 9)
        skin = noise(len(t), 60, 420) * np.exp(-t * 20) * .35
        place(name, at, (np.sin(phase) * np.exp(-decay * t) + skin) * smooth(t / .006), level, pan, room)

    # ---- Music ------------------------------------------------------------
    for k, (at, bass, voicing, amp) in enumerate(CHORDS):
        length = film_time(CHORDS[k + 1][0] if k + 1 < len(CHORDS) else 50.3 + END) - film_time(at)
        below = float(curve(UNDER, at + .1))
        sea = .55 * below
        lead = .10 if amp > .8 else .30
        strings("Low strings", at - lead, length, bass, .060 * amp, 0, .30 if amp > .8 else .7, 1.4, .8, 4, sea)
        if amp > .55 or k + 1 == len(CHORDS):          # the last one has its basses however soft it is
            strings("Double basses", at - lead, length, bass - 12, .046 * amp, 0, .4, 1.4, 1.2, 3, sea)
        for j, key in enumerate(voicing):
            strings("High strings", at - lead + .035 * j, length, key, .032 * amp,
                    [-.42, .40, -.60, .22, .62, -.10][j], .35 if amp > .8 else .85, 1.6,
                    .75 + .9 * amp * (1 - .45 * below), 5, sea)
    for at, length, key, level in MELODY:
        below = float(curve(UNDER, at + .1))
        strings("Solo cello" if key < 66 else "Solo viola", at - .06, length, key, .062 * level, -.12,
                .16, .8, 1.25, 2, .6 * below)
    # The count. It grows as the city comes up, and is gone under the title.
    for steps, growth in COUNT:
        for k, at in enumerate(np.arange(steps[0][0], steps[-1][0] - .01, STROKE)):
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
        strings("Violins", at - .05, length, key, .074 * level, -.25, .14, .75, 3.0, 7, .35, lean, .85)
        strings("Violas", at - .05, length, key - 12, .052 * level, .22, .16, .75, 2.0, 5, .35, lean, .60)
        if at >= 58.5:
            strings("Cellos", at - .05, length, key - 24, .050 * level, .05, .18, .8, 1.2, 4, .35, lean)
    # One wave of it, up to the moment the whole city is alight, and out again.
    t = clock(6.4)
    wash = np.where(t < 2.2, np.clip(t / 2.2, 0, 1) ** 2.6, np.exp(-(t - 2.2) * 1.05)) * smooth((6.4 - t) / 1.5)
    for side in (-1, 1):
        place("The wave", 56.3, (noise(len(t), 60, 420) * .8 + noise(len(t), 420, 2600) * .42 + noise(len(t), 2600, 7000) * .22 * wash) * wash, .050, side * .8, .35, None, .5, .5)
    for key, level in ((29, .50), (41, .42), (53, .26)):
        horn("Low brass", 57.0, 2.9, key, level, .10, .7, .5, 1.6)
    thump("The wave", 58.5, 52, 29, .22, 4, 1.1, 0, .4)
    skip(76.3)                                         # the horns that called with the lamp, and under the whale
    glow = np.array([62, 64, 69, 74, 76, 78, 81, 86, 88])
    for i in range(30):
        glass(55.4 + 3.4 * rng.random(), int(rng.choice(glow[[0, 1, 2, 3, 4, 6, 7, 8]])), .006 * (.4 + rng.random()), rng.uniform(-.9, .9))
    for i, key in enumerate((74, 81, 88)):
        glass(42 + RIDE + .012 * i, key, .021 - .005 * i, -.3 + .3 * i, "Title bell", .7)
    kept = np.random.default_rng(4350)                 # its own draws, like the sign's
    for i in range(12):                                # the walls catch the light as they come in
        glass(GLASS + .1 + 3.6 * kept.random(), int(kept.choice(glow[[2, 3, 4, 6, 7, 8]])) + 12, .0042 * (.4 + kept.random()), kept.uniform(-.8, .8), "Glass closing", .5)

    # ---- Voices -----------------------------------------------------------
    whale("Mother", 11.0, [(0, 62), (.9, 118), (2.0, 146), (2.8, 139), (3.9, 74)], .088, throat=210, **RISES)
    whale("Mother sings the signal", 23.55, [(0, 130), (.40, 218.6), (1.08, 220.4), (1.24, 292.8), (2.45, 294.2),
          (2.72, 328.8), (3.95, 330.4), (4.9, 176)], .078, .05, 420)
    whale("Mother", 48.7, [(0, 68), (.9, 104), (2.0, 131), (3.1, 123), (4.4, 73)], .095, throat=230, sea=.9, **CROSSES)
    whale("Calf", 51.3, [(0, 330), (.4, 494), (1.1, 587), (1.7, 523), (2.3, 392)], .150, throat=760, breath=.03, **FOLLOWS)
    whale("Mother", 54.2, [(0, 104), (.9, 165), (2.0, 174), (3.2, 98)], .066, throat=260, sea=.8, **CROSSES)      # over the first lamps
    whale("Mother", 40.9 + RIDE, [(0, 110), (.9, 147), (1.9, 165), (2.9, 147), (3.6, 110)], .135, throat=260, **CROSSES)
    whale("Calf", 42.75 + RIDE, [(0, 440), (.4, 587), (1.2, 660), (1.7, 587)], .095, throat=760, breath=.02, **FOLLOWS)
    # Very faint, from far out at sea beyond the window.
    whale("Mother outside", 48.3 + END, [(0, 98), (.55, 146), (1.1, 147), (1.35, 164), (1.9, 165), (2.5, 112)], .060, .30, 190, .02, .95, far=20, hid=.6)

    # ---- The sea, from both sides ----------------------------------------
    calm = 1 - .80 * smooth((T - 22) / 14)
    closing = smooth((T - GLASS + .25) / (CLOSED - GLASS + .25))     # one long ease, as the picture has
    calm *= 1 - .9 * closing
    rain = (1 - .97 * smooth((T - 14) / 21)) * (1 - wet) * (1 - closing)
    glassy = smooth((T - 5.96) / .04) * smooth((10.52 - T) / .04)       # inside the lantern
    # The same surf again, and then behind glass.
    size = 1 - .96 * closing
    room = smooth((T - GLASS) / (CLOSED - GLASS + .5))
    def water(out, ch, dice):
        """Both sides of the sea, and the city's own voice, into one speaker."""
        swell = .62 + .26 * np.sin(1.11 * T + ch * .7) + .16 * np.sin(.59 * T + ch)
        out += noise(N, 1500, 7600, dice) * rain * .0135
        out += noise(N, 260, 1700, dice) * rain * (.012 - .007 * glassy)
        out += noise(N, 70, 520, dice) * swell * (1 - wet) * calm * (.034 - .020 * glassy)
        out += noise(N, 28, 90, dice) * (1 - wet) * calm * .012
        gust = np.clip(.5 + drift(N, .7, .34, dice), 0, 1.4)
        out += noise(N, 340, 880, dice) * gust * (1 - wet) * calm * .012       # wind
        # The farewell is calm but wide awake: surf at the tower, air over it.
        last = smooth((T - 35.98) / .05) * (1 - wet) ** 1.4 * size
        out += noise(N, 900, 9500, dice) * last * (.0068 + .0042 * np.sin(.92 * T + 1.1 * ch))
        out += noise(N, 240, 1300, dice) * last * (.55 + .45 * np.sin(.92 * T - .5 + ch)) * .0085
        # Drops: on water, and close and bright on the panes.
        for gate, count, f0, sweep, decay, gain in ((rain * (1 - glassy), 6800, 2630, 89000, 255, .060),
                                                    (rain * glassy, 9200, 4100, -52000, 420, .085)):
            hits = np.zeros(N)
            hits[dice.integers(0, N, count)] = dice.uniform(.06, .8, count) ** 2
            t = clock(.035)
            drop = (np.sin(TAU * (f0 * t + sweep * t * t)) + .71 * noise(len(t), 1000, 5430, dice)) * np.exp(-decay * t)
            out += fftconvolve(hits, drop)[:N] * gate * gain
        # Below: pressure, a filtered memory of the surface, and slow creaks.
        near = 1 - .5 * smooth((T - 22.5) / 1) * smooth((36 - T) / .1)
        out += noise(N, 30, 105, dice) * wet * .030
        out += noise(N, 110, 420, dice) * wet * near * (.75 + .25 * np.sin(.83 * T + ch)) * .013
        out += noise(N, 700, 1500, dice) * wet * near * .0016
        # The city has a voice: transformers, pumps, ventilation.
        power = .8 * smooth((T - 52.4) / 5.6) * (1 - .62 * closing)
        hum = sum(a * np.sin(TAU * f * T * (1 + .0006 * ch) + ch) for f, a in
                  ((36.7, .6), (73.4, 1), (110.1, .5), (146.9, .32), (220.2, .13)))
        out += power * hum * .0072 * (.86 + .14 * np.sin(TAU * .31 * T + ch))
        out += power * noise(N, 160, 640, dice) * .0058

    def indoors(out, ch, dice):
        """The room: still air, and beyond the window the tide on the stones."""
        wave = np.clip(.5 + .5 * np.sin(1.35 * T - 1.2 + .25 * ch), 0, 1) ** 2
        out += noise(N, 45, 160, dice) * room * .0065 * (.55 + .45 * wave)
        out += noise(N, 160, 900, dice) * room * .0050 * (.25 + .75 * wave)
        out += noise(N, 700, 3200, dice) * room * .0016 * (.15 + .85 * wave)

    beds = np.zeros((2, 4, N))                             # the sea and the room, in front and behind
    behind = np.random.default_rng(5101)                   # the speakers behind have water of their own
    for ch in range(4):
        water(beds[0, ch], ch, rng if ch < 2 else behind)
        beds[0, ch] += (low(beds[0, ch], 420) - beds[0, ch]) * closing      # what is in the bottle is heard through glass
        indoors(beds[1, ch], ch, rng if ch < 2 else behind)
    mix += beds[:, :2].sum(axis=0)
    # The sea is all round the listener. As the glass closes it draws off to the front, and
    # the room stays. The front gives up as much as the back is given.
    for bed, back in zip(beds, (.8 * (1 - closing), .6 * np.ones(N))):
        five[:2] += bed[:2] * np.sqrt(1 - .5 * back * back)
        five[3:] += bed[2:] * back
    # Bubbles, thickest just after anything large has passed.
    for start, length, count, level in ((10.6, 4.2, 70, .020), (22.6, 5.6, 40, .012), (39.6, 3.4, 70, .018), (43, 12, 60, .010)):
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
        for pan, sound in zip((side - .6, side + .6), thunder(storm, at, length, far)):
            place("Thunder", at, sound, level, pan, .35 + .1 * far, None, .1 * far)

    thump("Downbeat", 58.5, 56, 36, .13, 3, 1.4)
    thump("Downbeat", 42 + RIDE, 58, 36.7, .20, 3, 1.5)
    for beat in range(6):                              # the close-up has a pulse
        for off, level in ((0, .085), (.24, .052)):
            thump("Heartbeat", 22.72 + beat * .95 + off, 58, 41, level, .7, 8, .05, .1)
    # Reverse swells pull across the cuts out of air and into it.
    for at, length, level, lo, hi in ((13.4, 1.6, .055, 90, 900), (27.2, 1.3, .028, 90, 600), (50.9, 1.6, .040, 90, 900),
                                       (57.2, 1.3, .026, 200, 2400), (40.6 + RIDE, 1.4, .034, 120, 1500), (42.35 + RIDE, 1.2, .030, 700, 7000)):
        t = clock(length)
        place("Swell", at, noise(len(t), lo, hi) * (t / length) ** 2.6 * smooth((length - t) / .03), level, 0, .35)

    # The sign comes out of the second sea. Its top breaks the surface at 61.3 s
    # and its feet at 62.1 s; what it lifted falls back, then drips. The draws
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
    place("Sign hauled up", 39.0 + RIDE, (wander(3.0, 70) + spill(3.0, 60, 210) * .5) * haul, .046, .16, .25, None, .8)
    t = clock(4.4)
    pour = smooth(t / .55) * (np.exp(-sq(np.maximum(t - .85, 0) / .62)) + .10 * np.exp(-np.maximum(t - .85, 0) * 1.1))
    for side in (-.30, .62):
        wash = .62 + .38 * np.abs(wander(4.4, 7))
        place("Water off the sign", 40.22 + RIDE, (spill(4.4, 260, 1700) * .60 + spill(4.4, 1500, 7600) * .42) * pour * wash, .088, side, .22)
    t = clock(2.2)
    place("Water off the sign", 41.0 + RIDE, spill(2.2, 60, 340) * smooth(t / .03) * np.exp(-t * 3.4), .105, .18, .30)
    for _ in range(150):
        late = own.random()
        t, f = clock(.07), own.uniform(900, 3400)
        drip = np.sin(TAU * (f * t + 5200 * t * t)) * np.exp(-t * own.uniform(60, 130)) * smooth(t / .0015)
        place("Sign dripping", 41.15 + RIDE + 2.0 * late ** 2.2, drip, .026 * (.25 + own.random() ** 2) * (1 - .55 * late), own.uniform(-.35, .75), .25)
    t = clock(.5)                                      # the last heavy drop, and the ring it leaves
    plink = np.sin(TAU * (620 * t + 900 * t * t)) * np.exp(-t * 17) + .35 * np.sin(TAU * 1730 * t) * np.exp(-t * 46)
    place("Sign dripping", 43.02 + RIDE, plink * smooth(t / .002), .034, .38, .45)
    t = clock(2.6)                                     # iron taking its own weight, under the title chord
    groan = sum(a * np.sin(TAU * f * t * (1 - .012 * t)) * np.exp(-d * t) for f, a, d in ((87.3, 1, 1.9), (146.8, .6, 2.3), (221.5, .34, 3.1), (394, .13, 4.4)))
    place("Sign hauled up", 41.96 + RIDE, groan * smooth(t / .006), .052, .16, .5)

    # The lock opens at 39.2 s and the bathysphere is off from 40.4 s.
    # What clanks last is the cradle, swinging back empty: it runs on no rail.
    for at, strength, iron, hard in [(39.22, 1., RING + BOLT, 1.), (39.80, .55, HATCH, .8), (40.42, .72, HULL + RING, .8), (41.3, .30, RING, .5)]:
        t = clock(1.5)
        clank = (struck(iron, t, hard) + low(rng.normal(size=len(t)), 1300) * .6 * np.exp(-34 * t)) * smooth(t / .002)
        place("Pressure lock and cradle", at, clank, .070 * strength, -.37, .2, None, .8, hid=DOORS)
    # Its draws from here on are its own as well.
    ride = np.random.default_rng(4040)

    def rush(length, lo, hi):
        y = band(ride.normal(size=clock(length).size), lo, hi)
        return y / y.std()

    for at, length, level in ((39.16, 1.5, .030), (40.36, 2.1, .046)):       # the rams let go of their pressure
        t = clock(length)
        hiss = (rush(length, 2400, 10500) + .6 * rush(length, 500, 2400)) * smooth(t / .03) * np.exp(-t * 2.6)
        place("Hydraulics", at, hiss, level, -.32, .25, None, .4)
    thump("Off the sill", 40.42, 82, 34, .17, 1.8, 3.2, -.35, .25)
    # Its screw turns faster as it is carried off over the city, and slows at the
    # statue, before the arches and at the berth, as `Dive::gone` has it.
    length = 21.4
    t = clock(length)
    glide = 44 + 22 * np.exp(-t / 1.4) + curve([(0, 0), (1.2, 5), (6.1, 5), (8.2, 21), (11.2, 21), (12.6, 12), (13.6, 12), (14.5, 8), (19.35, 8), (20.95, 0), (length, 0)], t)
    phase = TAU * np.cumsum(glide) / SR
    motor = .72 * np.sin(phase) + .30 * np.sin(phase * 2.013 + .4) + .15 * np.sin(phase * 3.97) + .10 * rush(length, 90, 460)
    # What tells near from far is high up: the gears, and the water its blades tear.
    blades = np.random.default_rng(4041)
    tear = noise(len(t), 700, 5200, blades) * (.55 + .45 * np.sin(phase * .5)) * .10 + .035 * np.sin(phase * 13.07) + .025 * np.sin(phase * 21.4)
    place("Bathysphere pressure motor", 40.4, (motor + tear) * smooth(t / .5) * smooth((length - t) / 1.6), .040, room=.15, sea=.5, **SINKS)
    for k in range(64):                                # its breath, a few at a time, thinner as it draws away
        far = k / 64
        t, f = clock(.16), ride.uniform(300, 760)
        blip = np.sin(TAU * (f * t + 2.6 * f * t * t)) * np.exp(-t * ride.uniform(26, 48))
        at = 41.3 + 12.2 * far + .34 * ride.random()
        place("Bubbles", at, blip * smooth(t / .004), .0095 * (.3 + ride.random()) * (1 - .8 * far), curve(SINKS["pan"], at), .15, None, .6)
    # The lamps over the depth plates: a relay, then one stroke of a small bell.
    for at, key in ((42.75, 86), (44.95, 86)):
        t = clock(.22)
        place("Depth plate", at, (struck(RELAY, t) + rush(.22, 700, 3600) * .5 * np.exp(-t * 90)) * smooth(t / .001), .030, -.28, .15)
        glass(at + .16, key, .034, -.28, "Depth plate bell", .35)
        glass(at + .165, key + 12, .010, -.28, "Depth plate bell", .35)
    for _ in range(44):                                # claws on stone
        t = clock(.045)
        click = np.sin(TAU * ride.uniform(1900, 4300) * t) * np.exp(-t * 150) + .5 * rush(.045, 2000, 8000) * np.exp(-t * 210)
        part = ride.integers(3)
        place("Crabs", 45.4 + (0, .6, 1.1)[part] + .45 * ride.random(), click * smooth(t / .0008), .017 * (.3 + ride.random()), ride.uniform(-.45, -.2), .2)
    # The names catch and go on buzzing, very faintly: FINLEY as it runs by, the
    # others a beat apart when it has turned at the statue.
    for at, side in ((47.9, -.70), (52.5, .45), (53.25, .55), (54, .70)):
        for late in (0, .07, .16, .22):
            t = clock(.12)
            zap = np.sign(np.sin(TAU * 120 * t)) * .35 + rush(.12, 2500, 9000) * .6
            place("Neon", at + late, zap * np.exp(-t * 38) * smooth(t / .001), .012, side, .3)
        length = 64.7 - at
        t = clock(length)
        buzz = sum(np.sin(TAU * 120 * h * t + h) / h for h in (1, 2, 3, 5, 7)) * (.9 + .1 * rush(length, 2, 9).clip(-2, 2) * .5)
        place("Neon", at + .24, buzz * smooth(t / .05) * smooth((length - t) / 3), .0024, side, .2)
    length = 9.0                                       # the second bathysphere, from left to right
    t = clock(length)
    screw = (.6 * np.sin(TAU * 58 * t) + .35 * np.sin(TAU * 117 * t) + .5 * rush(length, 150, 700)) * (.6 + .4 * np.sin(TAU * 5.4 * t))
    env = smooth(t / 3) * smooth((length - t) / 3.5)
    place("Second bathysphere", 55.6, screw * env, .012, [(55.6, -.09), (64.6, .50)], .2, None, .6)
    # The four arches light as it goes in under them, a beat apart: the signal's
    # three notes, high up, and the first of them again an octave over it.
    for at, key in ((55.5, 81), (56.25, 86), (57, 88), (57.75, 93)):
        t = clock(.16)
        place("Arches", at, (struck(RELAY, t) + rush(.16, 700, 3600) * .5 * np.exp(-t * 90)) * smooth(t / .001), .012, -.12, .2)
        glass(at + .02, key, .036, -.12, "Arches", .6)
        glass(at + .026, key + 12, .009, -.12, "Arches", .6)
    # Then it is through the rim and in the station: a hall under water, and at 61.35 s
    # the berth takes hold of it.
    length = 5.6
    t = clock(length)
    hall_ = sum(a * np.sin(TAU * f * t + f) for f, a in ((73.4, .9), (110, .7), (146.8, .5), (220.6, .2))) * (.85 + .15 * np.sin(TAU * .7 * t)) + .35 * rush(length, 110, 620)
    place("Station", 57.6, hall_ * smooth(t / 1.6) * smooth((length - t) / 2.4), .0105, -.12, .5, None, .5)
    thump("Station", 58.65, 88, 46, .055, 1.4, 4.2, -.12, .5)
    for at, strength, iron in ((61.16, .5, BOLT), (61.35, 1., HULL + RING)):
        t = clock(1.2)
        clunk = (struck(iron, t, .7) + .4 * rush(1.2, 80, 1200) * np.exp(-34 * t)) * smooth(t / .002)
        place("Station", at, clunk, .030 * strength, -.08, .5, None, .6)
    # The arm: a soft weight against the hull, then skin dragged over wet glass.
    thump("Arm on the window", 45.70, 96, 52, .10, .9, 7, -.30, .15)
    length = 1.35
    t = clock(length)
    grip = np.interp(t, np.linspace(0, length, 60), ride.random(60))
    pitch = 780 + 460 * smooth(t / 1.1) - 260 * smooth((t - 1.05) / .4) + 90 * grip
    squeak = np.sin(TAU * np.cumsum(pitch) / SR) + .5 * np.sin(TAU * np.cumsum(pitch * 2.02) / SR) + .22 * np.sin(TAU * np.cumsum(pitch * 3.05) / SR)
    slip = (.35 + .65 * np.abs(np.sin(TAU * np.cumsum(17 + 14 * grip) / SR))) * (.4 + .6 * grip)
    place("Arm on the window", 45.80, (squeak * .8 + .5 * rush(length, 900, 3600)) * slip * np.sin(np.pi * np.minimum(t / length, 1)) ** .8, .015, -.30, .3)

    # The walls of the bottle come into the frame: a ring too low for a wine
    # glass, swelling with them, and the air of a room on the other side.
    t = clock(6)
    ring = sum(a * np.sin(TAU * f * t + f) * np.exp(-d * np.maximum(0, t - 2.4)) for f, a, d in ((412, 1, 1.7), (418, .7, 1.9), (1130, .42, 2.8), (2170, .20, 4.5), (3480, .07, 7)))
    place("The glass closes", GLASS - .1, ring * smooth(t / 2.9), .0036, .12, .45)
    t = clock(4.8)
    place("The glass closes", GLASS - .7, band(kept.normal(size=len(t)), 180, 1300) * np.sin(np.pi * t / 4.8) ** 2, .016, .05, .2)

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

    if keep:
        return desk.alone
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
    fade = smooth(T / .5) * smooth((50.96 + END - T) / 1.5)

    def under(bus):
        for k, x in enumerate(bus):
            x = x * (1 - .78 * wet) + low(x, 1900, 2) * (.78 * wet)
            bus[k] = sosfilt(butter(2, 27, btype="highpass", fs=SR, output="sos"), x)
        return bus

    # ---- Master ------------------------------------------------------------------
    def master(x, heard):
        """To the target, and never over the ceiling. `heard` picks what counts as loud."""
        for _ in range(3):
            x *= 10 ** ((LOUDNESS - loudness(heard(x))) / 20)
            # Look-ahead limiter at -1.6 dBFS, 5 ms ahead with an 80 ms release.
            peak = maximum_filter1d(np.abs(x).max(0), int(.010 * SR))
            gain = np.minimum(1, .83 / np.maximum(peak, 1e-9))
            gain = np.minimum(uniform_filter1d(gain, int(.005 * SR)), gain)
            slow = np.minimum(gain, uniform_filter1d(gain, int(.080 * SR)))
            x *= uniform_filter1d(slow, int(.004 * SR))
        return np.clip(x, -.9, .9)

    mix = master((under(mix) + over) * fade, lambda x: x)
    wavfile.write(output, SR, np.rint(32767 * mix.T).astype("<i2"))
    # What is behind counts for almost half as much again, and the subwoofer for nothing: BS.1770.
    five = (under(five) + beside) * fade
    six = master(np.stack([*five[:3], sub * fade, *five[3:]]), around)
    wavfile.write(output.with_name("surround.wav"), SR, np.rint((2 ** 31 - 1) * six.T).astype("<i4"))
    output.with_suffix(".json").write_text(json.dumps(sorted(events, key=lambda e: e["start"]), indent=2) + "\n")
    print(f"{len(events)} events. {loudness(mix):.1f} LUFS. Peak {20*np.log10(np.abs(mix).max()):.2f} dBFS. "
          f"In 5.1: {loudness(around(six)):.1f} LUFS, {20*np.log10(np.abs(six).max()):.2f} dBFS.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--cache", type=Path, default=Path("build/cache"))
    parser.add_argument("--output", type=Path, default=Path("build/score.wav"))
    args = parser.parse_args()
    render(args.cache, args.output)
