"""Map delivery frame numbers to the director and conform the original baked mixes."""
import json
from pathlib import Path
import film


class Cut:
    def __init__(self, name):
        if name not in ("extended", "bathysphere"):
            raise ValueError(f"Unknown film cut {name}")
        self.name = name
        self.shot = Path("build/trailer.json" if name == "extended" else "shots/arrival.json")
        config = json.loads(self.shot.read_text())
        self.edit = start, length = film.ride_edit(config)
        passenger = name == "bathysphere"
        if config["production"]["ride"]["view"] != ("passenger" if passenger else "film"):
            raise ValueError("Wrong camera for cut")
        self.boarding = config["production"]["ride"]["boarding"]["duration"] * film.FPS if passenger else 0
        self.offset = start - self.boarding if passenger else 0
        self.frames = self.boarding + length if passenger else start + length + film.FRAMES - 1188
        self.audio = film.BUILD / name

    def raw(self, first, end, width):
        if not 0 <= first < end <= self.frames:
            raise ValueError("Outside cut")
        return ["build/director", self.shot, "raw", first+self.offset, end+self.offset, width]

    def conform(self, *, speakers_only=False):
        self.audio.mkdir(exist_ok=True)
        first = self.offset + self.boarding
        graph = film.score_graph(first, self.offset+self.frames, self.edit).replace("[1:a]", "[0:a]")
        if self.boarding:
            # Loop the low-frequency opening bed under the enclosed section.
            # Leave the exterior mix and its sample-accurate splice intact.
            n = self.boarding * 2000
            graph = ("[0:a]asplit[bed][music];"
                     f"[bed]atrim=end_sample=960000,lowpass=f=115,volume=0.45,"
                     f"aloop=loop=-1:size=960000,atrim=end_sample={n},asetpts=N/SR/TB,"
                     f"afade=t=in:ns=24000,afade=t=out:ss={n-48000}:ns=48000[intro];"
                     + graph.replace("[0:a]", "[music]").replace("[a]", "[city]")
                     + ";[intro][city]concat=n=2:v=0:a=1[a]")
        for name in (("score.wav",) if speakers_only else ("score.wav", "surround.wav")):
            film.run("ffmpeg", "-nostdin", "-v", "error", "-y", "-i", film.BUILD/name,
                     "-filter_complex", graph, "-map", "[a]", "-c:a", "pcm_s24le", self.audio/name)
