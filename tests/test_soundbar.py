"""The mix for the soundbar. Made sounds for its parts, and the film once for the whole."""
from pathlib import Path
import tempfile
import unittest
import wave

import numpy as np
from scipy.io import wavfile
from scipy.signal import resample
from scipy.special import eval_legendre, spherical_jn, spherical_yn

import film
import score
import soundbar

SR = 48000


def db(x):
    return 20*np.log10(np.abs(x)+1e-12)


def six(seconds, **channels):
    x = np.zeros((6, round(SR*seconds)))
    for name, sound in channels.items():
        x[score.SEATS.index(name)] = sound
    return x


def noise(seconds, seed):
    return .05*np.random.default_rng(seed).normal(size=round(SR*seconds))


def sphere(f, degrees, ear=100):
    """What a hard ball does to a sound from far away, worked out exactly (Rayleigh, Duda and Martens),
    not by the shortcut the mix was made with."""
    ka, total = 2*np.pi*f*.0875/343, 0
    for n in range(45):
        term = (2*n+1)*(-1j)**(n-1)*eval_legendre(n, np.cos(np.radians(ear-degrees)))/(spherical_jn(n, ka, True)+1j*spherical_yn(n, ka, True))
        total = total+np.where(np.isfinite(term), term, 0)
    return np.conj(total/ka**2)


def octaves(power, f, centres):
    """Power in thirds of an octave."""
    return np.array([power[(f >= c*2**(-1/6)) & (f < c*2**(1/6))].mean() for c in centres])


class Soundbar(unittest.TestCase):
    def test_tone(self):
        # Read off the middle channel, so nothing on its way but the tone changes it.
        x = six(1, C=np.eye(1, SR, SR//2)[0])
        two = soundbar.bar(x, bass=0)
        answer = db(np.fft.rfft(two[0])*np.sqrt(2))
        for f, wanted in ((30, -9), (45, -3), (100, 2), (300, -2), (1500, 0), (3000, 1.5), (8000, 0), (16000, -1)):
            self.assertAlmostEqual(answer[f], wanted, delta=1, msg=f)
        self.assertEqual(np.argmax(np.abs(two[0])), SR//2)

    def test_the_deep_note_is_heard_by_its_harmonics(self):
        t = np.arange(4*SR)/SR
        note = .2*np.sin(2*np.pi*30*t)*np.exp(-t/2)
        for x in (six(4, L=note, R=note), six(4, LFE=note)):
            made = soundbar.bar(x)-soundbar.bar(x, bass=0)
            self.assertLess(np.abs(made[0]-made[1]).max(), 1e-9)
            line = db(np.fft.rfft(made[0]*np.hanning(len(t))))[::4]       # 1 Hz a step
            for f in (60, 90, 120):
                self.assertEqual(line[f-8:f+9].argmax(), 8)
                self.assertGreater(line[f], line[60]-14)
            # Nothing that is not one of the three, and nothing where a small box sounds muddy.
            self.assertLess(max(line[40:56].max(), line[65:86].max(), line[95:116].max(), line[125:].max()), line[60]-40)
            # They die away as the note does.
            self.assertAlmostEqual(db(made[0, SR//2:SR].std()/made[0, 5*SR//2:3*SR].std()), db(np.e), delta=.5)

    def test_two_deep_notes_do_not_growl(self):
        t = np.arange(4*SR)/SR
        line = db(np.fft.rfft(soundbar.harmonics(.1*np.sin(2*np.pi*27*t)+.1*np.sin(2*np.pi*55*t))*np.hanning(len(t))))[::4]
        self.assertLess(max(line[f] for f in (82, 137, 192)), line[54]-30)

    def test_what_is_behind_is_heard_at_one_ear(self):
        # A head in the listener's seat. Both ends of the bar reach both ears.
        f, thirds = np.fft.rfftfreq(4*SR, 1/SR)[1:], (1600, 2000, 2500, 3150, 4000, 5000)
        keep = (f > 1300) & (f < 6000)
        near, far = sphere(f[keep], soundbar.SIDE), sphere(f[keep], -soundbar.SIDE)
        for wide, low, high in ((False, 0, 2), (True, 10, 40)):
            for channel in ("Ls", "Rs"):
                left, right = np.fft.rfft(soundbar.bar(six(4, **{channel: noise(4, 1)}), 0, wide))[:, 1:][:, keep]
                ears = [octaves(np.abs(e)**2, f[keep], thirds) for e in (left*near+right*far, left*far+right*near)]
                apart = 10*np.log10(ears[0]/ears[1])*(1 if channel == "Ls" else -1)
                self.assertGreater(apart.min(), low, channel)
                self.assertLess(apart.max(), high, channel)

    def test_the_gain_of_it_is_bounded(self):
        f = np.geomspace(20, 20000, 4000)
        for place in (soundbar.FRONT, soundbar.BEHIND):
            total, split = soundbar.turned(f, *place)
            self.assertLess(db(split).max(), 8)
            self.assertGreater(db(total).min(), -2)         # what both of a pair share is never hollowed out
            self.assertLess(db(total).max(), 2)
            for part in (total, split):
                self.assertLess(np.abs(part[(f < 300) | (f > 7000)]-1).max(), 1e-9)

    def test_the_middle_stays_the_middle(self):
        x = noise(2, 2)
        for channels in (dict(C=x), dict(L=x, R=x), dict(Ls=x, Rs=x)):
            left, right = soundbar.bar(six(2, **channels))
            self.assertLess(np.abs(left-right).max(), 1e-12)
        # From 30 cm beside the seat it is what any pair of speakers so far apart gives, not a hair less.
        f = np.fft.rfftfreq(2*SR, 1/SR)
        ways = [np.hypot(.3-end, soundbar.SEAT) for end in (-soundbar.BAR/2, soundbar.BAR/2)]
        heard = lambda two: sum(np.fft.rfft(e)*np.exp(-2j*np.pi*f*w/343) for e, w in zip(two, ways))
        thirds = [c for c in 125*2**(np.arange(22)/3)]
        level = lambda two: 10*np.log10(octaves(np.abs(heard(two))**2, f, thirds))
        middle = six(2, C=x)
        np.testing.assert_allclose(level(soundbar.bar(middle, 0)), level(soundbar.bar(middle, 0, False)), atol=.01)
        beside = 10*np.log10(octaves(np.abs(1+np.exp(-2j*np.pi*f*(ways[0]-ways[1])/343))**2/4, f, thirds))
        self.assertGreater(beside[np.array(thirds) < 1700].min(), -3)

    def test_mono(self):
        x = six(3, L=noise(3, 3), R=noise(3, 4), C=.5*noise(3, 5), Ls=.7*noise(3, 6), Rs=.7*noise(3, 7))
        one = lambda two: score.loudness(np.tile(two.mean(0), (2, 1)))
        self.assertGreater(one(soundbar.bar(x, 0)), one(soundbar.bar(x, 0, False))-1)

    def test_thunder_does_not_push_down_the_rest(self):
        t = np.arange(8*SR)/SR
        roll = score.band(noise(8, 8), 28, 120)*np.where(t < 4, 0, np.exp(-(t-4)))
        bird = .05*np.sin(2*np.pi*3000*t)
        two = np.stack([bird+1.5*roll/np.abs(roll).max()]*2)
        out = soundbar.level(two, soundbar.loudness(two))
        self.assertGreater(db(soundbar.peaks(two).max()), -1.5)
        self.assertLessEqual(db(soundbar.peaks(out).max()), -1.5)
        steady = score.band(out, 2500, 3500)[0].reshape(-1, SR//10).std(1)
        self.assertLess(np.ptp(db(steady[2:-2])), 1)

    def test_the_film(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp)/"soundbar.wav"
            soundbar.render(film.BUILD/"surround.wav", path)
            with wave.open(str(path), "rb") as wav:
                self.assertEqual(wav.getparams()[:4], (2, 3, SR, score.N))
            rate, two = wavfile.read(path)                  # 24 bits come in the upper three bytes of 32
        two = two.T/2**31
        plain = score.folded(wavfile.read(film.BUILD/"surround.wav")[1].T/2**31)
        self.assertEqual((rate, two.shape), (SR, plain.shape))
        self.assertAlmostEqual(score.loudness(two), score.LOUDNESS, delta=.5)
        for side in two:                                    # by another way than the limiter's own
            self.assertLess(db(resample(side, 4*len(side)).max()), -1.5)
            self.assertLess(db(resample(-side, 4*len(side)).max()), -1.5)
        self.assertLess(np.abs(two[:, -100:]).max(), .005)
        plain *= 10**((score.LOUDNESS-score.loudness(plain))/20)
        one = lambda x: score.loudness(np.tile(x.mean(0), (2, 1)))
        self.assertGreater(one(two), one(plain)-1)
        # The quiet end is as loud beside the rest as it is in the stereo mix, and no second is lost.
        self.assertAlmostEqual(score.loudness(two[:, -5*SR:]), score.loudness(plain[:, -5*SR:]), delta=1)
        second = lambda x: db(x[:, :x.shape[1]//SR*SR].reshape(2, -1, SR).std((0, 2)))
        self.assertLess(np.abs(second(two)-second(plain)).max(), 3)

    def test_only_five_point_one(self):
        with tempfile.TemporaryDirectory() as temp:
            wavfile.write(Path(temp)/"two.wav", SR, np.zeros((SR, 2), np.int32))
            with self.assertRaises(ValueError):
                soundbar.render(Path(temp)/"two.wav", Path(temp)/"out.wav")


if __name__ == "__main__":
    unittest.main()
