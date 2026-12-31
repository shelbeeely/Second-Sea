"""The film from its first frame to its last: which frames the director draws, and the sound cut to fit."""
import json
import os
from pathlib import Path
import film
from director.trailer import trailer


class Cut:
    """Every camera shares the edit and sources. The listener follows the chosen cut.

    It is one of the three films, or what one of the ten passengers sees ("gown"), or a cut of the director's own, who may
    change the eyes at any point: "jack gown@0:40 extended@62.5", each with the second of the film from which it holds."""
    VIEWS = {"extended": "film", "jack": "passenger", "follow": "follow"}     # and what the director calls them
    PASSENGERS = ("suit", "dinner", "rocker", "sport", "worker", "shirtwaist", "gown", "costume", "bobbysoxer", "capri")

    @classmethod
    def cues(cls, name):
        """[(second of the film, whose eyes), ...]"""
        cues = []
        for word in name.replace(",", " ").split():
            who, _, at = word.partition("@")
            who = {"wide": "extended"}.get(who, who)
            if who not in cls.VIEWS and who not in cls.PASSENGERS:
                raise ValueError(f"Unknown cut: {who}")
            at = sum(float(part)*60**k for k, part in enumerate(reversed(at.split(":")))) if at else 0.
            if cues and at <= cues[-1][0] or not cues and at:
                raise ValueError("The first pair of eyes opens the film, and each of the others comes later than the last")
            cues.append((at, who))
        if not cues:
            raise ValueError("A cut needs somebody's eyes")
        return cues

    def __init__(self, name=None):
        self.name = os.environ.get("SECOND_SEA_CUT", "extended") if name is None else name
        self.eyes = self.cues(self.name)
        view = self.VIEWS.get(self.name, "film")
        self.shot = (trailer(povs=self.eyes) if self.name not in self.VIEWS else
                     Path("shots/arrival.json") if view == "passenger" else trailer(view=view))
        config = json.loads(self.shot.read_text())
        ride = config["production"]["ride"]
        if ride["view"] != view:
            raise ValueError("Wrong camera for selected cut")
        self.start, self.ride = film.ride_edit(config)
        self.opening = ride["boarding"]["wideStart"]
        self.boarding = ride["boarding"]["duration"] * film.FPS
        self.ascent = ride["ascent"]["seconds"] * film.FPS
        self.offset = self.start - self.boarding - self.opening          # what the director calls the first frame
        self.departs = self.opening + self.boarding                      # the bathysphere is on its way
        self.frames = self.departs + self.ride + self.ascent
        self.joins = self.departs + round(ride["follow"]["from"]*film.FPS)              # where the lens that follows takes over
        self.leaves = self.departs + round(ride["follow"]["to"]*film.FPS)
        self.audio = film.BUILD / "film"

    def who(self, second):
        """Whose eyes these are then."""
        return [name for at, name in self.eyes if at <= second+1e-6 or not at][-1]

    def raw(self, first, end, width):
        if not 0 <= first < end <= self.frames:
            raise ValueError("Outside the film")
        return ["build/director", self.shot, "raw", first+self.offset, end+self.offset, width]

    def conform(self, *, speakers_only=False):
        """The score is written to the length of the film and to its pictures. Here it only gets the depth the encoders take."""
        self.audio.mkdir(parents=True, exist_ok=True)
        for name in (("score.wav",) if speakers_only else ("score.wav", "surround.wav")):
            film.run("ffmpeg", "-nostdin", "-v", "error", "-y", "-i", film.BUILD/name, "-c:a", "pcm_s24le", self.audio/name)
