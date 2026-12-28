"""One 120 Hz presentation clock for scene sampling, distributed jobs and MP4."""
from bisect import bisect_left
from fractions import Fraction
import json
from pathlib import Path
import subprocess


class Schedule:
    def __init__(self, cues, frames):
        self.end = frames * 5  # 24 fps edit units
        starts = []
        if not isinstance(cues, list) or not 1 <= len(cues) <= 64:
            raise ValueError("Expected 1–64 PixelVFR cues")
        for cue in cues:
            tick = Fraction(str(cue["start"])) * 120
            if tick.denominator != 1 or not 0 <= tick < self.end:
                raise ValueError("Cue must fall on a 120 Hz tick inside the cut")
            if (not starts and tick != 0) or (starts and tick <= starts[-1]):
                raise ValueError("Start at zero and advance strictly")
            if type(cue["fps"]) is not int or cue["fps"] not in (24, 60, 120):
                raise ValueError("PixelVFR supports 24, 60 and 120 fps")
            starts.append(int(tick))
        self.ticks = []
        self.segments = []
        for cue, first, end in zip(cues, starts, starts[1:]+[self.end]):
            step = 120 // cue["fps"]
            if (end-first) % step:
                raise ValueError("Place each cue at a whole frame of the preceding cadence")
            self.segments.append((len(self.ticks), first, step))
            self.ticks.extend(range(first, end, step))

    def index(self, frame):
        return bisect_left(self.ticks, frame*5)

    def raw(self, shot, offset, first, end, width):
        a, b = self.index(first), self.index(end)
        times = [t+offset*5 for t in self.ticks[a:b]]
        stop = self.ticks[b] if b < len(self.ticks) else self.end
        return ["build/director", shot, "rawvfr", times[0], stop+offset*5, width,
                json.dumps(times, separators=(",", ":"))]

    def mux_args(self):
        # The lossless reel stores frames in order. Assign both timestamps and
        # duration (including the last sample) without reordering or resampling.
        pts = duration = None
        for index, first, step in reversed(self.segments):
            value = f"{first}+(N-{index})*{step}"
            if pts is not None:
                pts = f"if(lt(N,{boundary}),{value},{pts})"
                duration = f"if(lt(N,{boundary}),{step},{duration})"
            else:
                pts, duration = value, str(step)
            boundary = index
        return ["-bf", "0", "-enc_time_base:v", "1:120", "-video_track_timescale", "120",
                "-bsf:v", f"setts=ts='{pts}':duration='{duration}':time_base=1/120"]

    def verify(self, movie):
        info = json.loads(subprocess.check_output([
            "ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries",
            "stream=time_base:packet=pts,duration", "-of", "json", movie]))
        scale = Fraction(info["streams"][0]["time_base"]) * 120
        packets = info["packets"]
        if len(packets) != len(self.ticks):
            raise RuntimeError("Wrong PixelVFR picture count")
        for i, (p, start, end) in enumerate(zip(packets, self.ticks, self.ticks[1:]+[self.end])):
            if int(p["pts"])*scale != start or int(p["duration"])*scale != end-start:
                raise RuntimeError(f"Wrong PixelVFR timestamp or duration at picture {i}")


def load(cut, frames):
    if cut in ("extended", "bathysphere"):
        cut = "journey"
    cues = json.loads(Path("shots/pixelvfr.json").read_text())
    return Schedule(cues[cut], frames)
