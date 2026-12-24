"""The film's sound for a small soundbar across the room.

Two little drivers and a little woofer in one 20-inch bar, 2.5 m from a listener in the
middle, fed plain stereo by the television. Made from the 5.1 mix in three steps:

The tone (`TONE`) gives up what the bar cannot play and clears what would sound boxy.
Deep notes come back as their own 2nd, 3rd and 4th harmonics (`harmonics`). The ear hears
the note they belong to, although hardly anything plays it.
The bar is so narrow that both ears hear both ends of it nearly alike. Each end therefore
also sends a little against the other, so that what is meant for one ear is quieter in the
other (`turned`). What is behind in the 5.1 mix is then heard from the side.

Nothing here moves a sound in time: no filter has a delay.
"""
from pathlib import Path
import argparse
import wave
import numpy as np
from scipy.fft import ifft, irfft, next_fast_len, rfft, rfftfreq
from scipy.io import wavfile
from scipy.ndimage import maximum_filter1d, minimum_filter1d, uniform_filter1d
from scipy.signal import resample_poly
from score import LOUDNESS, SR, TAU, folded, loudness, smooth

CEILING = -1.5                   # dBTP, the highest the wave may go, between the samples too
BAR, SEAT = .40, 2.5             # metres from driver to driver, and from the bar to the listener
SIDE = np.degrees(np.arctan2(BAR / 2, SEAT))     # so each driver is this far off the middle: 4.6 degrees
EAR, RADIUS, AIR = 100, .0875, 343.              # degrees from the nose, metres, metres a second
# Where left and right, and the pair behind, are to be heard: degrees to either side, how much larger than life
# the difference between the ears is drawn, and the most dB by which the ends of the bar may be driven apart.
FRONT, BEHIND = (30, 1., 4), (110, 1.6, 7)
# Hz and dB, with straight lines between them over the logarithm of the frequency.
TONE = [(10, -40), (20, -20), (30, -9), (45, -3), (62, 0), (80, 2), (120, 2), (160, 0), (200, -2), (400, -2), (650, 0),
        (1600, 0), (2100, 1.5), (4000, 1.5), (5600, 0), (14500, 0), (16000, -1), (20000, -6)]
# The deep notes in three narrow bands, so that two of them seldom meet in one and growl. The bar
# plays some of the last one itself, which needs less help. From, to, how much.
DEEP = [(20, 33, 1.), (33, 47, .8), (47, 66, .5)]
HARMONICS = [(2, 1.25), (3, .90), (4, .50)]


def tone(f):
    x, y = zip(*TONE)
    return 10 ** (np.interp(np.log(np.maximum(f, 1)), np.log(x), y) / 20)


def window(f, low, high, wide=.5):
    """1 between the two, and gone `wide` octaves outside them."""
    f = np.log2(np.maximum(f, 1))
    return smooth((f - np.log2(low)) / wide + 1) * smooth((np.log2(high) - f) / wide + 1)


def spectrum(x):
    """With a second of silence behind it, so that the end does not run into the beginning."""
    size = next_fast_len(x.shape[-1] + SR, True)
    return rfft(x, size), rfftfreq(size, 1 / SR), size


def through(x, gain):
    """A filter without a delay. `gain` says how much of each frequency it leaves."""
    X, f, size = spectrum(x)
    return irfft(X * gain(f), size)[..., :x.shape[-1]]


def head(f, angle):
    """A ball for a head: how loud a sound from `angle` degrees to one side is at the ear on that side, and how late
    (Brown and Duda, 1998)."""
    away = np.abs((EAR - angle + 180) % 360 - 180)
    late = RADIUS / AIR * (-np.cos(np.radians(away)) if away < 90 else np.radians(away - 90))
    x = .5j * TAU * f * RADIUS / AIR
    return (1 + (1.05 + .95 * np.cos(np.radians(1.2 * away))) * x) / (1 + x), late


def turned(f, angle, more, reach):
    """What to do to the sum and to the difference of a pair so that it is heard `angle` degrees to either side."""
    f = np.maximum(f, 1.)
    (near, soon), (far, late) = head(f, SIDE), head(f, -SIDE)
    far = far * np.exp(-1j * TAU * f * (late - soon))
    both, apart = near + far, near - far
    # Low sounds are placed by when they reach each ear, high ones by how loud they are there.
    (near, soon), (far, late) = head(f, angle), head(f, -angle)
    want = np.abs(far / near) ** more * np.exp(-1j * TAU * f * (late - soon) * smooth(np.log2(1400 / f)))
    ratio = (1 - want) / (1 + want) * both / apart
    ratio *= np.minimum(1, 10 ** (reach / 20) / np.abs(ratio))
    # Below 300 Hz it would take far too much, above 7 kHz no two heads are alike.
    part = smooth(np.log2(f / 300) / 1.6) * smooth(np.log2(7000 / f) / .4)
    ratio = np.abs(ratio) ** part * np.exp(1j * np.angle(ratio) * part)
    # And as loud at the ears as before.
    level = np.sqrt((np.abs(both) ** 2 + np.abs(apart) ** 2) / (np.abs(both) ** 2 + np.abs(apart * ratio) ** 2))
    return level, level * ratio


def harmonics(deep):
    """The 2nd, 3rd and 4th of whatever deep note this is. Each band is bent by the Chebyshev curves, scaled to how loud
    it is just then: a note gives these three and nothing else, and they swell and die away with it."""
    X, f, size = spectrum(deep)
    octave, out = np.log2(np.maximum(f, 1)), np.zeros(len(deep))
    for start, end, much in DEEP:
        share = np.sqrt(smooth((octave - np.log2(start)) / .3 + .5) * smooth((np.log2(end) - octave) / .3 + .5))
        z = ifft(2 * X * share, size)[:len(deep)]          # only the positive frequencies: a length and a phase
        loud = np.abs(z) + 1e-12
        for order, level in HARMONICS:
            out += much * level * (z ** order / loud ** (order - 1)).real
    return through(out, lambda f: window(f, 60, 220))


def bar(six, bass=1., wide=True):
    """From the six channels of the 5.1 mix to the two of the bar, before they are brought to their level."""
    _, f, size = spectrum(six[0])
    both, apart = 0, 0
    for pair, place in ((six[:2], FRONT), (np.sqrt(.5) * six[4:6], BEHIND)):
        total, split = turned(f, *place) if wide else (1, 1)
        a, b = rfft(pair, size)
        both, apart = both + total * (a + b) / 2, apart + split * (a - b) / 2
    # The middle goes to both ends alike, and nothing but the tone is done to it.
    both = both + rfft(np.sqrt(.5) * six[2], size)
    two = irfft(np.stack([both + apart, both - apart]) * tone(f), size)[:, :six.shape[1]]
    # A receiver plays the subwoofer 10 dB louder. Here both ends share it.
    return two + bass * harmonics(folded(six).mean(0) + np.sqrt(10) / 2 * six[3])


def peaks(x):
    """The highest the wave goes from each sample to the next, seen at four points (BS.1770)."""
    return np.abs(resample_poly(x, 4, 1, axis=1)).reshape(2, -1, 4).max((0, 2))


def eased(need, ahead):
    """A gain that is down in time for every peak, and comes back softly. `need` is what each moment asks for."""
    need = minimum_filter1d(need, int(2 * ahead * SR))
    gain = np.minimum(uniform_filter1d(need, int(ahead * SR)), need)
    gain = np.minimum(gain, uniform_filter1d(gain, int(16 * ahead * SR)))
    return uniform_filter1d(gain, int(.8 * ahead * SR))


def level(two, target=LOUDNESS):
    """As loud as the film's other mixes, and never over the ceiling, as `master` in score.py does it. But what is too
    much is first taken from the deepest octaves alone, so that thunder does not push down the rain and the voices."""
    room = 10 ** ((CEILING - .15) / 20)
    for _ in range(3):
        two = two * 10 ** ((target - loudness(two)) / 20)
        deep = through(two, lambda f: window(f, 1, 150, 1))
        spare = 1 - (peaks(two) - room) / np.maximum(maximum_filter1d(peaks(deep), int(.030 * SR)), 1e-9)
        two = two - deep * (1 - eased(np.clip(spare, .3, 1), .015))
        two = two * eased(np.minimum(1, room / np.maximum(peaks(two), 1e-9)), .005)
    return two * min(1, 10 ** (CEILING / 20) / peaks(two).max())


def write(path, two):
    """24 bits, which SciPy does not write."""
    whole = np.rint((2 ** 23 - 1) * two.T).astype("<i4")
    with wave.open(str(path), "wb") as out:
        out.setparams((2, 3, SR, len(whole), "NONE", None))
        out.writeframes(whole.reshape(-1, 1).view(np.uint8)[:, :3].tobytes())


def render(source, output):
    rate, six = wavfile.read(source)
    if rate != SR or six.dtype != np.int32 or six.shape[1:] != (6,):
        raise ValueError(f"{source} is not 32-bit 5.1 at {SR} Hz")
    two = level(bar(six.T / 2 ** 31))
    write(output, two)
    print(f"{loudness(two):.1f} LUFS. True peak {20*np.log10(peaks(two).max()):.2f} dBTP.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", type=Path, default=Path("build/surround.wav"))
    parser.add_argument("--output", type=Path, default=Path("build/soundbar.wav"))
    args = parser.parse_args()
    render(args.input, args.output)
