"""The film from its first frame to its last: which frames the director draws, and the sound cut to fit."""
import json
import film
from director.trailer import trailer


class Cut:
    """There is one film. It opens on the story's first 21 seconds (src/core.h). The storm sea then runs on into the
    wait at the lighthouse, the ride and the lift, as shots/arrival.json has them, without a cut."""
    def __init__(self):
        self.shot = trailer()
        config = json.loads(self.shot.read_text())
        ride = config["production"]["ride"]
        self.start, self.ride = film.ride_edit(config)
        self.opening = ride["boarding"]["wideStart"]
        self.boarding = ride["boarding"]["duration"] * film.FPS
        self.ascent = ride["ascent"]["seconds"] * film.FPS
        self.offset = self.start - self.boarding - self.opening          # what the director calls the first frame
        self.departs = self.opening + self.boarding                      # the bathysphere is on its way
        self.frames = self.departs + self.ride + self.ascent
        self.audio = film.BUILD / "film"

    def raw(self, first, end, width):
        if not 0 <= first < end <= self.frames:
            raise ValueError("Outside the film")
        return ["build/director", self.shot, "raw", first+self.offset, end+self.offset, width]

    def conform(self, *, speakers_only=False):
        """The score is written to the length of the film and to its pictures. Here it only gets the depth the encoders take."""
        self.audio.mkdir(parents=True, exist_ok=True)
        for name in (("score.wav",) if speakers_only else ("score.wav", "surround.wav")):
            film.run("ffmpeg", "-nostdin", "-v", "error", "-y", "-i", film.BUILD/name, "-c:a", "pcm_s24le", self.audio/name)
