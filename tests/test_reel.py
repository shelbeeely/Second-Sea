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

    def test_the_film_in_the_bathysphere(self):
        """It shows what was printed on it, with five empty pictures of film before each, and its sound beside them. Here with pictures of our own."""
        root, wide = Path.cwd(), 512
        steps = np.repeat(np.linspace(20, 235, 8), 102)
        with tempfile.TemporaryDirectory() as tmp:
            for name in ("build", "shots", "assets"):
                (Path(tmp)/name).symlink_to(root/name)
            own = Path(tmp)/"local-assets/projector"
            own.mkdir(parents=True)
            for other in (root/"local-assets").iterdir():
                if other.name != "projector":
                    (own.parent/other.name).symlink_to(other)
            for k in range(1, 9):                            # eight greys side by side, the other way round every second time
                (own/f"{k}.slide").write_bytes(np.tile(steps[::1 if k % 2 else -1, None], (560, 1, 3)).astype(np.uint8).tobytes())
            t = np.arange(4*reel.RATE)/reel.RATE
            sound = .4*np.sin(2*np.pi*440*t)*(t > 1)         # quiet for the first second
            with wave.open(str(own/"said.wav"), "wb") as f:
                f.setparams((1, 2, reel.RATE, 0, "NONE", ""))
                f.writeframes((sound*32767).astype("<i2").tobytes())
            env = {k: v for k, v in os.environ.items() if k != "SECOND_SEA_SCORE"}
            run = lambda *a: np.frombuffer(sp.check_output([str(root/"build/director"), "shots/arrival.json", *map(str, a)], cwd=tmp, env=env), np.uint8)
            w, h = film.picture(wide, strip=True)[0], film.picture(wide, strip=True)[1]
            first = run("reel", 0, 72, wide).reshape(-1, h, w, 3)
            cabin = run("raw", -496, -487, 160).reshape(9, -1, 160, 3)        # round 27.7 s, when the second picture comes
        x, y = film.window(wide)
        shown = first[:, y+192-40:y+192+40, x:x+wide].mean((1, 3))
        level = shown.mean(1)
        self.assertEqual([n for n in range(72) if level[n] > 215], [0, 1, 2, 3, 4, 67, 68, 69, 70, 71])
        # The greys come back from Kodachrome as they were, less the veil of light that lay on the screen in the capture. White is clear film.
        due = 255*(.0035+.8*((steps[50::102]/255)**2.2-.045).clip(0)/.955)**(1/2.2)
        grey = [shown[30, round((k+.5)*wide/8)-12:round((k+.5)*wide/8)+12].mean() for k in range(8)]
        print("greys of the film in the bathysphere:", np.round(grey))
        self.assertLess(np.abs(grey-due).max(), 6)
        # The line in the track: still beside the pictures of the second before, moving where the tone stands, 26 pictures ahead.
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)/"reel.nut"
            sp.run(["ffmpeg", "-nostdin", "-v", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{w}x{h}", "-framerate", "24", "-i", "-",
                    "-c:v", "utvideo", str(path)], input=first.tobytes(), check=True)
            heard = reel.heard(*reel.light(path))
        begins = np.argmax(np.abs(self.band(heard, 300, 600)) > .1)/reel.RATE
        self.assertLess(begins, .02)                         # what is heard 26 pictures on stands beside the first one, and by then the tone is there
        # On the canvas: five white pictures, and the film's own on both sides of them.
        light = cabin[:, 25:30, 70:90].mean((1, 2, 3))
        print("on the canvas:", np.round(light))
        self.assertEqual((light > 240).sum(), 5)

    def band(self, x, low, high):
        a, f = np.fft.rfft(x), np.fft.rfftfreq(len(x), 1/reel.RATE)
        return np.fft.irfft(a*((f > low) & (f < high)), len(x))


if __name__ == "__main__":
    unittest.main()
