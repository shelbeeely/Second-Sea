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
        self.offset = start if passenger else 0
        self.frames = length if passenger else start + length + film.FRAMES - 1188
        self.audio = film.BUILD / name

    def raw(self, first, end, width):
        if not 0 <= first < end <= self.frames:
            raise ValueError("Outside cut")
        return ["build/director", self.shot, "raw", first+self.offset, end+self.offset, width]

    def conform(self, *, speakers_only=False):
        self.audio.mkdir(exist_ok=True)
        graph = film.score_graph(self.offset, self.offset+self.frames, self.edit).replace("[1:a]", "[0:a]")
        for name in (("score.wav",) if speakers_only else ("score.wav", "surround.wav")):
            film.run("ffmpeg", "-nostdin", "-v", "error", "-y", "-i", film.BUILD/name,
                     "-filter_complex", graph, "-map", "[a]", "-c:a", "pcm_s24le", self.audio/name)
