"""The mix for the phone's own speakers. Tones and strokes made here, and once the film itself."""
from pathlib import Path
import subprocess as sp
import sys
import tempfile
import unittest
import wave

import numpy as np
from scipy.io import wavfile
from scipy.signal import resample_poly

import film
import phone
from score import SR, band, clock, folded, loudness, low

L, R, C, LFE, LS, RS = range(6)


def db(x):
    return 10*np.log10(np.mean(np.square(x))+1e-15)


def room(seconds=6., **seats):
    """Six channels with these signals in them, over a bed too quiet to matter."""
    six = np.random.default_rng(1).normal(size=(6, round(seconds*SR)))*1e-5
    for seat, x in seats.items():
        six[globals()[seat]] += x
    return six


def tone(f, seconds=6., level=.2):
    return level*np.sin(2*np.pi*f*clock(seconds))


def between(x, low, high):
    """Power in dB between two frequencies."""
    power = np.abs(np.fft.rfft(x*np.hanning(x.shape[-1])))**2
    f = np.fft.rfftfreq(x.shape[-1], 1/SR)
    return 10*np.log10(power[..., (f >= low) & (f < high)].sum()+1e-15)


def folds(x):
    """What a single speaker loses, in dB: over all, and in the worst octave from 250 Hz to 8 kHz."""
    mid, side = x.sum(0)/2, (x[0]-x[1])/2
    octaves = [db(band(mid, f/2**.5, f*2**.5, 4))-np.logaddexp(*(db(band(y, f/2**.5, f*2**.5, 4))*np.log(10)/10 for y in (mid, side)))*10/np.log(10)
               for f in 250*2**np.arange(6)]
    return loudness(np.stack([mid, mid]))-loudness(x), min(octaves)


class Phone(unittest.TestCase):
    def test_a_deep_note_is_heard_by_its_overtones(self):
        for six in (room(L=tone(60), R=tone(60)), room(LFE=tone(60))):
            y = phone.mix(six)[0]
            self.assertGreater(between(y, 175, 610), between(y, 20, 90)+10)
            # They are overtones of that note: its multiples and nothing else.
            on = sum(10**(between(y, f-4, f+4)/10) for f in range(180, 700, 60))
            self.assertGreater(on, .98*10**(between(y, 150, 900)/10))

    def test_the_subwoofer_adds(self):
        # score.place lays the same sound in both, but late in the subwoofer. They must not cancel.
        x = tone(82)
        both, alone = (phone.mix(room(C=x+tone(900, level=.05), LFE=k*low(x, 90, 4)))[0] for k in (.4, 0))
        of = lambda y: between(y, 180, 700)-between(y, 850, 950)
        self.assertGreater(of(both), of(alone)+1.5)

    def test_a_heartbeat_stays_a_heartbeat(self):
        # Strokes of 50 Hz over a held bass. Above 200 Hz they come through as strokes, on time.
        t, beat = clock(6), np.zeros(6*SR)
        for at in np.arange(1, 5.5, .75):
            late = np.maximum(t-at, 0)
            beat += np.sin(2*np.pi*50*late)*np.exp(-late*8)*(t >= at)
        y = band(phone.mix(room(C=.25*beat+tone(65, level=.04)))[0], 200, 700)
        level = 10*np.log10(np.convolve(y*y, np.ones(1920)/1920, "same")+1e-12)
        for at in np.arange(1.75, 5.5, .75):
            i = round(at*SR)
            self.assertGreater(level[i:i+SR//10].max(), level[i-SR//10:i-SR//25].mean()+8)

    def test_both_speakers_play_the_lows(self):
        for seat, side in (("L", 0), ("R", 1), ("Ls", 0)):
            seats = {seat.upper(): tone(300)}
            y = phone.mix(room(**seats))
            self.assertAlmostEqual(db(y[0]), db(y[1]), delta=.1)
            flat = phone.mix(room(**seats), flat=True)
            self.assertGreater(db(flat[side]), db(flat[1-side])+20)
            # Higher up the sound keeps its side, but the other speaker is not left out.
            y = phone.mix(room(**{seat.upper(): tone(2000)}))
            self.assertTrue(4 < db(y[side])-db(y[1-side]) < 13)

    def test_lows_out_of_step_are_not_lost(self):
        # Left the reverse of right: the middle has nothing of it, so it stays where it was.
        six = room(L=tone(300), R=-tone(300), C=tone(900, level=.05))
        of = lambda y: db(band(y, 250, 350, 4))-db(band(y, 850, 950, 4))
        self.assertAlmostEqual(of(phone.mix(six)), of(phone.mix(six, flat=True)), delta=1)

    def test_whichever_side_is_thin(self):
        # Turn the phone, and the thin speaker (8 dB down here) is on the other side.
        x = np.random.default_rng(2).normal(size=(2, 6*SR))*.1
        six = room(L=band(x[0], 200, 400, 4), R=band(x[1], 200, 400, 4)*.3)
        turned = lambda y: abs(np.log10(np.mean(y[0]**2)*.16+np.mean(y[1]**2))-np.log10(np.mean(y[0]**2)+np.mean(y[1]**2)*.16))*10
        self.assertLess(turned(phone.mix(six)), .2)
        self.assertGreater(turned(phone.mix(six, flat=True)), 4)

    def test_no_side_is_built_in(self):
        x = np.random.default_rng(3).normal(size=(6, 4*SR))*.05
        x[LFE] = 0
        np.testing.assert_allclose(phone.mix(x[[R, L, C, LFE, RS, LS]]), phone.mix(x)[::-1], atol=1e-9)

    def test_flat_differs_in_the_compensation_alone(self):
        x = band(np.random.default_rng(4).normal(size=4*SR), 100, 6000)*.1
        centred = room(4, C=x)
        centred[[R, RS]] = centred[[L, LS]]
        np.testing.assert_allclose(phone.mix(centred), phone.mix(centred, flat=True), atol=1e-7)
        self.assertGreater(db(np.subtract(phone.mix(room(4, L=x)), phone.mix(room(4, L=x), flat=True))), -30)

    def test_wide_but_whole_in_mono(self):
        x = np.random.default_rng(5).normal(size=(4, 6*SR))*.05
        middle = np.random.default_rng(6).normal(size=6*SR)*.09
        six = room(L=x[0], R=x[1], LS=x[2], RS=x[3], C=middle)
        y, before = phone.mix(six), folded(six)
        self.assertGreater(folds(y)[1], -3)
        wide = lambda z: db(band(z[0]-z[1], 1200, 5000))-db(band(z[0]+z[1], 1200, 5000))
        self.assertGreater(wide(y), wide(before)+1)

    def test_a_crack_stays_a_crack(self):
        # As far above its bed as the nearest thunder of the film: 18 dB.
        rng, t = np.random.default_rng(7), clock(6)
        late = np.maximum(t-3, 0)
        crack = .17*band(rng.normal(size=t.size), 500, 6000)*np.exp(-late*25)*(t >= 3)
        six = room(L=.03*rng.normal(size=t.size), R=.03*rng.normal(size=t.size), C=crack)
        def rise(x):
            now = np.abs(x[:, 3*SR:3*SR+SR//50]).max()
            return 20*np.log10(now)-db(x[:, int(2.7*SR):int(2.95*SR)])
        y = phone.mix(six)
        self.assertAlmostEqual(rise(folded(six)), 18, delta=1)
        self.assertGreater(rise(y), rise(folded(six))-2)
        self.assertGreater(np.abs(y[:, 3*SR:3*SR+SR//50]).max(), .7)

    def test_the_limiter_gives_up_in_time(self):
        # A huge crack over next to nothing: 6 dB off it at the most, and the rest is left quiet. Then silence.
        x = .005*np.random.default_rng(8).normal(size=(2, 6*SR))
        x[:, 3*SR] = .9
        x[:, 5*SR:] = 0
        y = phone.limit(x)
        rise = lambda z: 20*np.log10(np.abs(z[:, 3*SR-50:3*SR+50]).max())-db(z[:, SR:2*SR])
        self.assertGreater(rise(y), rise(x)-6.5)
        # In that silence a running mean may end a hair below nothing. One such value would spoil all that follows.
        self.assertTrue(np.isfinite(phone.db(np.array([0, -1e-14]))).all())
        self.assertFalse(np.abs(y[:, 5*SR+SR//2:]).max() > 1e-6)

    def test_the_film(self):
        with tempfile.TemporaryDirectory() as temp:
            out = Path(temp)/"phone.wav"
            sp.run([sys.executable, "phone.py", "--output", out], check=True, stdout=sp.DEVNULL)
            with wave.open(str(out), "rb") as wav:
                self.assertEqual(wav.getparams()[:4], (2, 3, 48000, film.FRAMES*2000))
            y = wavfile.read(out)[1].T/2**31
        before = folded(wavfile.read(film.BUILD/"surround.wav")[1].T/2**31)
        self.assertAlmostEqual(loudness(y), phone.LOUDNESS, delta=.3)
        self.assertLess(20*np.log10(np.abs(resample_poly(y, 4, 1, axis=1)).max()), phone.CEILING)
        self.assertLess(np.abs(y[:, -100:]).max(), .005)
        overall, octave = folds(y)
        self.assertGreater(overall, -1)
        self.assertGreater(octave, -3)
        # The quiet comes up, and what is quiet and what is loud stays so.
        level = lambda x: np.array([loudness(x[:, a*SR:b*SR]) for a, b in ((0, 6), (10, 15), (27, 33), (43, 48), (52, 58))])
        was, now = level(before), level(y)
        self.assertEqual(now.argmax(), was.argmax())
        self.assertGreater(now[3]-now[4], .6*(was[3]-was[4]))
        self.assertLess(now[3]-now[4], was[3]-was[4]-2)


if __name__ == "__main__":
    unittest.main()
