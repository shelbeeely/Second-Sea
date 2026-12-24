"""The film's sound for the two small speakers of a phone held sideways, made from the 5.1 mix.

What such speakers do is assumed here. Nobody has measured the phone: next to nothing comes out
below 200 Hz, there is a rough resonance around 1.1 kHz, and 2.5 to 5 kHz turns harsh when driven
hard. One speaker sits at the bottom edge and is fuller, the other is the slot at the ear, thin in
the low mids. The phone swaps left and right as it is turned, so either side can be the thin one.
That is why nothing in here knows left from right: whatever helps has to help both ways round.
"""
from pathlib import Path
import argparse
import wave
import numpy as np
from scipy.fft import fft, ifft, rfft, irfft, fftfreq, rfftfreq, next_fast_len
from scipy.io import wavfile
from scipy.ndimage import minimum_filter1d, uniform_filter1d
from scipy.signal import resample_poly
from score import SR, folded, loudness, low, smooth

LOUDNESS = -14.0                 # integrated target, LUFS
CEILING = -1.5                   # dBTP: between the samples as well
CUT = 110                        # Hz. Below it the notes themselves go, 24 dB to the octave
DEEP = ((38, 66), (66, 112), (112, 200))        # Hz. Narrow, so that few notes at a time meet in one
OVERTONES = .4                   # how loud they stand against the bass they are made of
FLOOR = 1.2                      # and how much the subwoofer adds to that bass: it holds what is to be felt, thunder and heartbeat
STROKE = .5                      # seconds of bass a stroke is held against, to see how far it stands out
OCTAVES = (600, 1200, 2400, 4800)               # Hz. Below the first both speakers play the same; above it the picture is wide
WIDER, BEHIND = 1.5, 1.25        # how far the sides are drawn out, and how much further what is behind
FOLDS = .8                       # the most the sides may have of the middle's power, so that it folds to mono
# The loud is held a little in each of four bands: up to where, from what level (dBFS), how hard.
PRESS = ((650, -21, 1.3), (2300, -24, 1.3), (5600, -30, 1.7), (SR, -36, 1.3))
QUIET, LIFT, MOST = -20, .25, 4  # dBFS over three seconds below which it is lifted, by how much of what is missing, and at most
MS = SR // 1000


def db(power):
    return 10 * np.log10(np.maximum(power, 0) + 1e-15)        # a running mean can end a hair below nothing


def rise(f, at, octaves=1.):
    """From 0 to 1 across so many octaves around `at`."""
    return smooth(.5 + np.log2(np.maximum(f, 1) / at) / octaves)


def shape(x, gain):
    """Every frequency f of `x` times gain(f). Nothing is moved in time."""
    n = next_fast_len(x.shape[-1] + SR // 2, real=True)
    return irfft(rfft(x, n) * gain(rfftfreq(n, 1 / SR)), n)[..., :x.shape[-1]]


def split(x, edges):
    """`x` in bands that add up to it again."""
    above = [x, *(shape(x, lambda f: rise(f, at)) for at in edges), np.zeros_like(x)]
    return [a - b for a, b in zip(above, above[1:])]


def smear(x, seconds):
    return uniform_filter1d(x, int(seconds * SR), mode="constant")


def power(x, seconds):
    return np.maximum(smear(x * x, seconds), 0) + 1e-12


def overtones(x):
    """What the ear knows a deep note by when the note itself is missing: its overtones between 180 and
    700 Hz. Moment by moment they are as loud as the band they come from, and a stroke that stands out of it
    stands out half as much again, for so the ear hears it down there: a small step is a large one."""
    n = next_fast_len(x.size + SR // 2)
    f, spectrum, out = fftfreq(n, 1 / SR), fft(x, n), 0
    for at, to in DEEP:
        z = ifft(spectrum * 2 * (rise(f, at, .5) - rise(f, to, .5)))[:x.size]
        size = np.abs(z)
        turn = z / (size + 1e-12)
        size *= np.minimum(3, size / np.sqrt(power(size, STROKE)))
        tone = turn.copy()
        for k in range(2, int(700 / at) + 1):
            tone *= turn
            if k * to > 180:                           # phases apart, or they pile up into a buzz
                out = out + size * (tone * np.exp(1.7j * k * k)).real
    return shape(out, lambda f: rise(f, 200, .6) * (1 - rise(f, 620, .6)) * np.sqrt(200 / np.maximum(f, 200)))


def picture(mid, side, flat):
    """The stereo picture, octave by octave, as left and right. The middle is never thinned out, so a single
    speaker loses nothing but width. Unless `flat`, it is also made right for a full and a thin speaker,
    whichever is which: both play the lows, and nothing above is left to one of them alone."""
    left, right = 0, 0
    for octave, (m, s) in enumerate(zip(split(mid, OCTAVES), split(side, OCTAVES))):
        if octave:
            s = s * WIDER
        middle, sides, tilt = power(m, .2), power(s, .2), smear(m * s, .2)
        if octave:
            s *= np.sqrt(np.minimum(1, FOLDS * middle / sides))
        if not flat and octave:                        # hard to one side, the other comes to 11 dB below it
            s *= 1 - .4 * smooth((2 * np.abs(tilt) / (middle + sides) - .4) / .5)
        elif not flat:                                 # as loud as the two sides were; what the middle can't carry stays
            m, s = m * np.sqrt(np.minimum(4, 1 + sides / middle)), s * np.sqrt(np.maximum(0, 1 - 3 * middle / sides))
        left, right = left + m + s, right + m - s
    return np.stack([left, right])


def follow(want, attack, release):
    """A gain in dB, a value every millisecond, that gives way and comes back this fast (seconds)."""
    down, up = (1 - np.exp(-.001 / max(t, 1e-6)) for t in (attack, release))
    g, out = 0., []
    for w in want.tolist():
        g += (w - g) * (down if w < g else up)
        out.append(g)
    return np.array(out)


def turned(x, gain):
    """`x` with a gain in dB that has a value for the middle of every millisecond."""
    return x * 10 ** (np.interp(np.arange(x.shape[1]), (np.arange(gain.size) + .5) * MS, gain) / 20)


def blocks(x):
    """`x` a millisecond at a time."""
    return np.pad(x, [(0, 0)] * (x.ndim - 1) + [(0, -x.shape[-1] % MS)]).reshape(*x.shape[:-1], -1, MS)


def press(x):
    """Quiet scenes come up a little, over seconds. In each band the loud is held only after 30 ms: a crack is through by then."""
    level = db(smear(power(x, 2).sum(0), 1))
    x = x * 10 ** (np.clip((QUIET - level) * LIFT, 0, MOST) / 20)
    out = 0
    for part, (_, start, ratio) in zip(split(x, [p[0] for p in PRESS[:-1]]), PRESS):
        level = db(uniform_filter1d(blocks(part ** 2).mean(-1).sum(0), 10))
        out = out + turned(part, follow(np.minimum(0, (start - level) * (1 - 1 / ratio)), .03, .15))
    return out


def between(x):
    """The highest peak of either side in every millisecond, between the samples too: four times oversampled."""
    return blocks(np.abs(resample_poly(x, 4, 1, axis=1)).reshape(2, -1, 4).max(2)).max((0, 2))


def limit(x):
    """To the target, with a limiter that sees every peak 3 ms ahead and lets go of it within 120 ms.
    No peak is pushed down more than 6 dB: rather a film a little too quiet than a crack pressed flat."""
    peak = 20 * np.log10(between(x) + 1e-9)
    most = CEILING + 6 - peak.max()
    drive = min(most, LOUDNESS - loudness(x))
    for _ in range(6):
        held = follow(np.minimum(0, CEILING - .1 - peak - drive), 0, .12)
        y = turned(x, drive + uniform_filter1d(minimum_filter1d(held, 5), 3))
        drive = min(most, drive + LOUDNESS - loudness(y))
    return y * min(1, 10 ** (CEILING / 20) / between(y).max())


def mix(six, flat=False):
    """Left and right for the phone from L R C LFE Ls Rs. `flat` leaves out what is there for unequal speakers."""
    x, behind = folded(six), np.sqrt(.5) * (six[4] - six[5]) / 2
    mid, side = x.mean(0), (x[0] - x[1]) / 2 + shape(behind, lambda f: (BEHIND - 1) * rise(f, OCTAVES[0]))
    # The subwoofer's filter (`score.place`) holds it back by up to half a turn, and the two would cancel: once more, backwards.
    deep = overtones(mid + FLOOR * low(six[3][::-1], 90, 4)[::-1])
    mid, side = shape(np.stack([mid, side]), lambda f: 1 / np.sqrt(1 + (CUT / np.maximum(f, 1)) ** 8))
    x = picture(mid + OVERTONES * deep, side, flat)
    x = shape(x, lambda f: 1 - .16 * np.exp(-(np.log2(np.maximum(f, 1) / 1100) / .6) ** 2))        # 1.5 dB off the resonance
    return limit(press(x * 10 ** ((LOUDNESS - loudness(x)) / 20)))


def write(path, x):
    """24-bit PCM, which SciPy reads but does not write."""
    whole = np.rint(x.T * (2 ** 23 - 1)).astype("<i4")
    with wave.open(str(path), "wb") as out:
        out.setnchannels(2)
        out.setsampwidth(3)
        out.setframerate(SR)
        out.writeframes(whole.reshape(-1, 1).view("u1")[:, :3].tobytes())


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", type=Path, default=Path("build/surround.wav"))
    parser.add_argument("--output", type=Path, default=Path("build/phone.wav"))
    parser.add_argument("--flat", action="store_true", help="leave out what is there for unequal speakers, to compare")
    args = parser.parse_args()
    rate, six = wavfile.read(args.input)
    if rate != SR or six.dtype != np.int32 or six.shape[1:] != (6,):
        raise SystemExit(f"{args.input} is not the 5.1 mix: 32-bit, 48 kHz, L R C LFE Ls Rs")
    two = mix(six.T / 2 ** 31, args.flat)
    write(args.output, two)
    print(f"{args.output}: {loudness(two):.1f} LUFS, peak {20 * np.log10(between(two).max()):.2f} dBTP.")
