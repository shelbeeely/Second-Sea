"""The sound stands on the film as light, and can be read off it again."""
import os
from pathlib import Path
import subprocess as sp
import tempfile
import unittest
import wave

import numpy as np

import film
import reel

WIDE = 1024
W, H = 2*int(WIDE*15.95/9.65/2+.5), 2*int(WIDE*7.62/9.65/2+.5)


class Track(unittest.TestCase):
    def test_what_is_written_is_heard(self):
        """The film before the first picture holds the sound of the first second: three tones, each louder and softer."""
        t = np.arange(3*reel.RATE)/reel.RATE
        sound = (.25*np.sin(2*np.pi*220*t)+.2*np.sin(2*np.pi*1000*t)+.1*np.sin(2*np.pi*3000*t))*(.6+.4*np.sin(2*np.pi*1.5*t))
        with tempfile.TemporaryDirectory() as tmp:
            score, black, out = (Path(tmp)/n for n in ("score.wav", "leader.nut", "heard.wav"))
            with wave.open(str(score), "wb") as f:
                f.setparams((2, 2, reel.RATE, 0, "NONE", ""))
                f.writeframes((np.repeat(sound[:, None], 2, 1)*32767).astype("<i2").tobytes())
            env = os.environ | {"SECOND_SEA_CAMERA": "bolex", "SECOND_SEA_STRIP": "1", "SECOND_SEA_SCORE": str(score)}
            raw = sp.check_output(["build/renderer", "--leader", str(WIDE), str(-reel.AHEAD), "0"], env=env)
            self.assertEqual(len(raw), reel.AHEAD*W*H*3)
            sp.run(["ffmpeg", "-nostdin", "-v", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}", "-framerate", "24", "-i", "-",
                    "-c:v", "utvideo", str(black)], input=raw, check=True)
            line, h = reel.light(black)
            got = reel.heard(line, h)
        want = sound[:len(got)]
        edge = reel.RATE//10
        for low, high, least, loss in ((100, 500, 30, .5), (700, 1400, 24, 1), (2500, 3500, 14, 6)):
            a, b = (self.band(x, low, high)[edge:-edge] for x in (want, got))
            gain = a@b/(a@a)
            noise = 20*np.log10(np.std(a*gain)/np.std(b-a*gain))
            print(f"{low} to {high} Hz: {20*np.log10(gain):+.2f} dB, {noise:.0f} dB over what does not belong there")
            self.assertGreater(noise, least)
            self.assertLess(abs(20*np.log10(gain)), loss)

    def test_a_projector_shows_what_is_on_the_film(self):
        """The picture alone is the middle of the piece of film, grain and all, and it is light where the holes are."""
        command = ["build/renderer", "build/cache", "320", "--crash-pov", "wide", "120"]
        shots = [sp.Popen(command, stdout=sp.PIPE, stderr=sp.DEVNULL, env=os.environ | {"SECOND_SEA_CAMERA": "bolex", "SECOND_SEA_STRIP": s}) for s in "01"]
        alone, whole = (np.frombuffer(p.communicate()[0], np.uint8) for p in shots)
        wide, high = film.picture(320, strip=True)
        whole = whole.reshape(high, wide, 3)
        x, y = film.window(320)
        apart = np.abs(whole[y:y+240, x:x+320].astype(int)-alone.reshape(240, 320, 3)).max((0, 2))
        self.assertEqual(apart[:300].max(), 0)
        self.assertLessEqual(apart.max(), 1)             # beside the track a breath of its light comes through the film
        self.assertGreater(alone.std(), 20)
        self.assertEqual(whole[2, round(1.8/15.95*wide)].tolist(), [255, 255, 255])
        self.assertLess(whole[high//2, round(1.8/15.95*wide)].max(), 40)

    def test_one_picture_of_its_own(self):
        """4:3, and neither a shape for phones nor a part of it."""
        for wrong in (("--shape", "phone"), ("--part", "960:408:4")):
            done = sp.run(["build/renderer", "build/cache", "160", *wrong, "200"], capture_output=True, env=os.environ | {"SECOND_SEA_CAMERA": "bolex"})
            self.assertEqual((done.returncode, done.stdout), (2, b""))

    def band(self, x, low, high):
        a, f = np.fft.rfft(x), np.fft.rfftfreq(len(x), 1/reel.RATE)
        return np.fft.irfft(a*((f > low) & (f < high)), len(x))


if __name__ == "__main__":
    unittest.main()
