"""The films for one screen each, from the plan to the checked file, with small stand-ins for the renderer and the mixes."""
import contextlib
import io
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest import mock
import wave

import numpy as np

import deliver
import film

# What is agreed about the renderer: 16-bit PQ to stdout, and one line of figures a frame, in the order it was asked for.
RENDERER = '''#!{python}
import argparse, json, sys
import numpy as np
a = argparse.ArgumentParser()
a.add_argument("cache"); a.add_argument("width", type=int); a.add_argument("frames", type=int, nargs="+")
a.add_argument("--shape", choices=["pixel"]); a.add_argument("--rate", type=int, required=True)
a.add_argument("--shutter", type=int, required=True); a.add_argument("--grade", required=True); a.add_argument("--light", required=True)
a = a.parse_args()
w, h = a.width, a.width*1080//2424 if a.shape else a.width*816//1920
peak = dict(tv=300, pixel=2000, archive=4000)[a.grade]
y, x = np.mgrid[:h, :w]/w
with open(a.light, "w") as light:
    for n in a.frames:
        t = n/a.rate
        lit = np.stack([.05+.4*y+.1*x, .05+.5*y, .1+.6*y], -1)*(1+.3*np.sin(9*x+t))[..., None]
        lit[np.hypot(x-.2-.02*t, y-.2) < .05] = peak*.98
        lit *= np.random.default_rng(n).uniform(.98, 1.02, (h, w, 1))
        p = (lit/10000)**.1593017578125
        np.minimum(((.8359375+18.8515625*p)/(1+18.6875*p))**78.84375*65535+.5, 65535).astype("<u2").tofile(sys.stdout.buffer)
        top = lit.max(-1)
        print(json.dumps(dict(frame=n, max=float(top.max()), mean=float(top.mean()), scene="lake" if t < 1 else "city", average=float(top.mean()),
                              maxscl=[float(v) for v in lit.max((0, 1))],
                              percentiles={{str(q): float(np.percentile(top, q)) for q in (1, 5, 10, 25, 50, 75, 90, 95, 99, 99.98)}})), file=light)
'''
TV = deliver.TV._replace(frame=(320, 182), film=(320, 134))
PIXEL = deliver.PIXEL._replace(frame=(202, 90), film=(202, 90))
ARCHIVE = deliver.ARCHIVE._replace(frame=(320, 136), film=(320, 136))


def small(reel, cut):
    """The same reel for a screen the size of a stamp."""
    screen = {deliver.TV: TV, deliver.PIXEL: PIXEL, deliver.ARCHIVE: ARCHIVE}[reel.screen]
    return reel._replace(screen=screen, width=reel.width*screen.frame[0]//reel.screen.frame[0], cut=cut(reel))


def mixes(folder, frames):
    t = np.arange(frames*2000)/48000
    for i, (name, count) in enumerate((("score", 2), ("surround", 6), ("soundbar", 2), ("phone", 2), ("phone-flat", 2))):
        tones = np.stack([.2*np.sin(2*np.pi*((40 if c == 3 else 110*(i+c+1))*t+30*t*t/t[-1]))*(.6+.4*np.sin(t+c)) for c in range(count)], -1)
        with wave.open(str(folder/f"{name}.wav"), "wb") as out:
            out.setparams((count, 3, 48000, 0, "NONE", None))
            raw = (tones*2**23).astype("<i4")
            out.writeframes(raw.view("u1").reshape(-1, 4)[:, :3].tobytes())


class Packing(unittest.TestCase):
    def setUp(self):
        self.folder = Path(self.enterContext(tempfile.TemporaryDirectory()))
        renderer = self.folder/"renderer"
        renderer.write_text(RENDERER.format(python=sys.executable))
        renderer.chmod(0o755)
        for where, name, value in ((film, "BUILD", self.folder), (film, "RENDERER", renderer), (deliver, "PARTS", self.folder/"parts"),
                                   (deliver, "PLAN", self.folder/"plan.json"), (deliver, "blender", lambda: "none")):
            self.enterContext(mock.patch.object(where, name, value))

    def step(self, *arguments):
        """One call of deliver.py, as the workflow makes it."""
        out = io.StringIO()
        with mock.patch.object(sys, "argv", ["deliver.py", *arguments]), contextlib.redirect_stdout(out), contextlib.redirect_stderr(io.StringIO()):
            deliver.main()
        return out.getvalue()

    def make(self, quality, frames, cut, share=1e9):
        """Plan, every part, join. Returns what Render.json says of each film."""
        mixes(self.folder, frames)
        reels = {quality: tuple(small(reel, cut) for reel in deliver.REELS[quality])}
        with mock.patch.multiple(deliver, REELS=reels, SHARE=share), mock.patch.object(film, "FRAMES", frames), \
                mock.patch.object(deliver, "costs", lambda: [1.]*frames):
            parts = json.loads(self.step(quality, "--plan"))
            for name in parts:
                self.step(quality, "--part", name)
            self.step(quality, "--join")
        self.parts = parts
        return json.loads((self.folder/"delivery/Render.json").read_text())["films"]

    def whole(self, quality, frames=48, share=1e9):
        # The cut is at a whole picture at 60 a second too.
        with mock.patch.object(deliver, "CUTS", (0, frames//2)):
            films = self.make(quality, frames, lambda reel: (deliver.Take(0, frames),), share)
        (name, about), = films.items()
        reel, = deliver.REELS[quality]
        self.assertEqual(name, reel.name+reel.screen.suffix)
        self.assertEqual(about["pictures"], frames*reel.rate//24)
        self.assertGreater(about["parts"], 1)
        self.assertLess(about["dips_at_joins"][0], 1.5)
        return about

    def test_television(self):
        real, spoilt = deliver.validate_screen, []

        def check(reel, movie, light, decoded, starts, temp, plus=False):
            """The finished file is right. Every way of spoiling it has to be noticed."""
            about = real(reel, movie, light, decoded, starts, temp, plus)
            copy = ("-map", "0", "-c", "copy")
            for name, options in (("missing", ("-map", "-0:a:2")), ("order", ("-map", "-0:a", "-map", "0:a:1", "-map", "0:a:0", "-map", "0:a:2", "-map", "0:a:3")),
                                  ("default", ("-disposition:a:0", "0", "-disposition:a:1", "default")), ("title", ("-metadata:s:a:0", "title=Sound")),
                                  ("curve", ("-bsf:v", "hevc_metadata=transfer_characteristics=18", "-color_trc", "arib-std-b67")),
                                  ("dynamic", ("-bsf:v", "filter_units=remove_types=39")), ("late", ("-bsf:v", "setts=pts=PTS+40*gt(N\\,20)")),
                                  ("short", ("-frames:v", "30")), ("other", ("-map", "-0:a:3", "-map", "0:a:3", "-c:a:3", "ac3", "-b:a:3", "640k", "-filter:a:3", "volume=.5"))):
                wrong = temp/f"{name}.mkv"
                film.run("ffmpeg", "-nostdin", "-v", "error", "-y", "-i", movie, *copy, *options, wrong)
                with self.assertRaises((RuntimeError, KeyError), msg=name) as caught:
                    real(reel, wrong, light, decoded, starts, temp)
                spoilt.append((name, str(caught.exception)))
            with self.assertRaisesRegex(RuntimeError, "light"):
                real(reel, movie, (light[0], light[1]+1), decoded, starts, temp)
            return about
        with mock.patch.object(deliver, "validate_screen", check):
            about = self.whole("tv24")
        self.assertEqual(len(spoilt), 9)
        if os.getenv("SHOW"):
            print(about, *spoilt, sep="\n", file=sys.stderr)

    def test_television_60(self):
        about = self.whole("tv60", 24, 1)
        # So small a share that several machines draw one stretch, and the packing step encodes it.
        self.assertTrue(any(" of " in name for name in self.parts))
        self.assertEqual(about["fps"], 60)

    def test_phone(self):
        for quality, frames in (("pixel24", 48), ("pixel60", 24)):
            with self.subTest(quality):
                shutil.rmtree(self.folder/"parts", ignore_errors=True)
                self.assertEqual(self.whole(quality, frames)["MaxCLL"], 2000)

    def test_archive(self):
        about = self.whole("archive")
        self.assertEqual(set(about["sound"].values()), {"lossless"})

    def test_clips(self):
        """The test clips have cards, silence, two sounds for one passage, another file at a higher rate, and HDR10+ if its tool is there."""
        tool = os.getenv("HDR10PLUS_TOOL", "hdr10plus_tool")
        for quality in ("tv-test", "pixel-test"):
            with self.subTest(quality):
                shutil.rmtree(self.folder/"parts", ignore_errors=True)
                takes = {}

                def cut(reel):
                    takes[reel.name] = [t._replace(end=t.first+(t.end-t.first)//10) for t in reel.cut if t.first in (0, 36, 60, 204, 1040)]
                    return tuple(takes[reel.name])
                films = self.make(quality, film.FRAMES, cut)
                self.assertEqual(len(films), 2+bool(shutil.which(tool)))
                for reel in deliver.REELS[quality]:
                    count = sum((t.end-t.first)*reel.rate//24 for t in takes[reel.name])
                    self.assertEqual(films[reel.name+reel.screen.suffix]["pictures"], count)

    def test_dynamic(self):
        """HDR10+ as SMPTE ST 2094-40 has it: tenths of a nit, one set of figures a scene."""
        row = lambda scene, top: {"scene": scene, "maxscl": [top, top/2, top/4], "average": 10,
                                  "percentiles": {str(p): float(p) for p in (1, 5, 10, 25, 50, 75, 90, 95, 99, 99.98)}}
        made = deliver.dynamic([row("lake", 100), row("lake", 300), row("city", 50)])
        self.assertEqual(made["SceneInfoSummary"], {"SceneFirstFrameIndex": [0, 2], "SceneFrameNumbers": [2, 1]})
        first = made["SceneInfo"][0]["LuminanceParameters"]
        self.assertEqual(first, made["SceneInfo"][1]["LuminanceParameters"])
        self.assertEqual((first["MaxScl"], first["AverageRGB"]), ([3000, 1500, 750], 100))
        self.assertEqual(first["LuminanceDistributions"]["DistributionValues"], [10, 0, 255, 250, 500, 750, 900, 950, 1000])

    def test_dark(self):
        """A dark gradient keeps its steps: as many levels as before encoding, and none much wider."""
        w, h = 640, 272
        for screen in (deliver.TV, deliver.PIXEL):
            with self.subTest(screen.grade):
                reel = deliver.REELS["tv24"][0]._replace(screen=screen._replace(frame=(w, h), film=(w, h)))
                # From black to one nit, from left to right, and the same grain the grade has: half a step of ten bits.
                import patches
                codes = np.broadcast_to(patches.pq(np.linspace(0, 1, w))[:, None]*65535, (h, w, 3))
                source, made = self.folder/"dark.mkv", self.folder/"dark.mp4"
                raw = b"".join(np.clip(codes+np.random.default_rng(n).uniform(-32, 32, (h, w, 1))+.5, 0, 65535).astype("<u2").tobytes() for n in range(24))
                subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb48le", "-s", f"{w}x{h}", "-framerate", "24", "-i", "-",
                                "-vf", "setparams=range=pc:color_primaries=bt2020:color_trc=smpte2084:colorspace=gbr,zscale=m=2020_ncl:r=limited:c=topleft,"
                                "format=yuv420p10le", "-c:v", "ffv1", str(source)], input=raw, check=True)
                deliver.encode(reel, [source], made, 24)

                def steps(path):
                    luma = np.frombuffer(subprocess.check_output(["ffmpeg", "-v", "error", "-i", str(path), "-vf", "extractplanes=y", "-f", "rawvideo",
                                                                  "-pix_fmt", "gray10le", "-"]), "<u2").reshape(24, h, w)
                    levels = np.rint(luma.mean((0, 1)))
                    edges = np.flatnonzero(np.diff(levels, prepend=-1, append=-1))
                    return len(np.unique(levels)), int(np.diff(edges).max()), luma.mean((0, 1))
                (before, flat, a), (after, wide, b) = steps(source), steps(made)
                self.assertGreater(before, 100)
                self.assertGreaterEqual(after, before-2)
                self.assertLessEqual(wide, 2*flat)
                self.assertLess(np.abs(a-b).max(), .75)

    def test_headers(self):
        """Parts that were not encoded alike cannot be put end to end."""
        head = lambda level: b"".join(b"\0\0\0\1"+bytes((kind << 1, 1, level)) for kind in (32, 33, 34))
        picture = b"\0\0\1"+bytes((19 << 1, 1, 128, 7))
        heads, pictures = deliver.units((head(5)+picture)*2)
        self.assertEqual((sorted(heads), len(pictures)), ([32, 33, 34], 2))
        with self.assertRaisesRegex(RuntimeError, "headers differ"):
            deliver.units(head(5)+picture+head(6)+picture)

    def test_mixes(self):
        """The two mixes for the phone come from one script that has one name for both."""
        calls = []

        def run(python, script, *options, stdout):
            calls.append((script, *options))
            (self.folder/script).with_suffix(".wav").write_text(" ".join(options) or "compensated")
        with mock.patch.object(film, "run", run):
            deliver.prepare("pixel60")
            self.assertEqual(calls, [("phone.py", "--flat"), ("phone.py",)])
            self.assertEqual([(self.folder/f"{n}.wav").read_text() for n in ("phone-flat", "phone")], ["--flat", "compensated"])
            deliver.prepare("tv24")
            self.assertEqual(calls[2:], [("soundbar.py",)])
        with mock.patch.object(film, "RENDERER", "false"), self.assertRaisesRegex(SystemExit, "cannot draw tv24"):
            deliver.prepare("tv24")


class Plan(unittest.TestCase):
    def test_parts(self):
        """Every picture once, in parts that are neither long nor tiny, the dearest first."""
        for quality, reels in deliver.REELS.items():
            queue = deliver.share(quality)
            self.assertEqual(queue, sorted(queue, reverse=True))
            self.assertLessEqual(len(queue), 256)
            self.assertLess(queue[0][0]/4, 3600, quality)                # seconds on a machine; it may take three times that
            for reel in reels:
                names = sorted(tuple(map(int, re.findall(r"\d+", name)[1:])) for _, name in queue if name.startswith(f"{reel.rate}fps"))
                self.assertEqual([0, *(n[1] for n in names)], [*(n[0] for n in names), deliver.length(reel)])
                whole = {n[2:] or n for n in names}
                self.assertGreaterEqual(min(b-a for a, b in whole), min(deliver.LEAST, min(b-a for a, b, _ in deliver.takes(reel))))
                for a, b in deliver.RESTS if len(reel.cut) == 1 else ():
                    a, b = a*reel.rate//24, b*reel.rate//24
                    self.assertTrue(all(min(n[1], b)-max(n[0], a) >= deliver.LEAST for n in names if n[1] > a+1 and n[0] < b-1), (quality, names))

    def test_older_presets(self):
        self.assertEqual(deliver.PRESETS, {"proofs": (1280, 1280), "fast": (1280, 1280), "master": (1920, 2560), "uhd": (3840, 3840), "all": (3840, 3840)})

    def test_workflow(self):
        """The new films start by hand alone, and what a push or a pull request starts is as it was."""
        try:
            import yaml
        except ImportError:
            self.skipTest("PyYAML is not installed")
        text = Path(".github/workflows/render.yml").read_text()
        flow = yaml.safe_load(text)
        on = flow[True]                                      # YAML takes `on` for a yes
        choice = on["workflow_dispatch"]["inputs"]["quality"]
        self.assertEqual(set(choice["options"]), {*deliver.PRESETS, *deliver.REELS})
        self.assertEqual(choice["default"], "fast")
        self.assertEqual(set(on), {"push", "pull_request", "workflow_dispatch"})
        self.assertEqual(on["push"]["branches"], ["main"])
        self.assertEqual(flow["env"]["QUALITY"], "${{ inputs.quality || (github.event_name == 'pull_request' && 'proofs' || 'fast') }}")
        listed, = re.findall(r"contains\(fromJSON\('(.*?)'\), inputs\.quality\)", text)
        self.assertEqual(set(json.loads(listed)), set(deliver.REELS))


if __name__ == "__main__":
    unittest.main()
