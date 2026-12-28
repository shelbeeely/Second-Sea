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
        """The score fits the picture as it is, but for the way down: that takes 24 seconds in it, and is drawn out."""
        from scipy.io import wavfile             # a machine that only draws has neither of them
        import score
        self.audio.mkdir(parents=True, exist_ok=True)
        told = film.FRAMES - self.start
        a, b = self.departs*2000, (self.departs+told)*2000
        long, over = self.ride*2000, 2400                                # the pieces overlap by a twentieth of a second
        tempo, steps = told/self.ride, []
        while tempo < .5:
            steps.append("atempo=0.5")
            tempo *= 2
        steps.append(f"atempo={tempo:.12f}")
        graph = ("[0:a]asplit=3[x][y][z];"
                 f"[x]atrim=end_sample={a+over}[open];"
                 f"[y]atrim=start_sample={a}:end_sample={b+over},asetpts=PTS-STARTPTS,{','.join(steps)},"
                 f"apad=whole_len={long+over},atrim=end_sample={long+over},asetpts=N/SR/TB[down];"
                 f"[z]atrim=start_sample={b}:end_sample={b+self.ascent*2000},asetpts=PTS-STARTPTS[lift];"
                 f"[open][down]acrossfade=ns={over}:c1=tri:c2=tri[most];[most][lift]acrossfade=ns={over}:c1=tri:c2=tri[a]")
        for name in (("score.wav",) if speakers_only else ("score.wav", "surround.wav")):
            film.run("ffmpeg", "-nostdin", "-v", "error", "-y", "-i", film.BUILD/name,
                     "-filter_complex", graph, "-map", "[a]", "-c:a", "pcm_f32le", self.audio/"long.wav")
            # The loud part is the one that was drawn out. The whole is brought back to its level, and only ever down.
            mix = wavfile.read(self.audio/"long.wav")[1].T
            gain = min(0, score.LOUDNESS - score.loudness(mix if len(mix) == 2 else score.around(mix)))
            film.run("ffmpeg", "-nostdin", "-v", "error", "-y", "-i", self.audio/"long.wav",
                     "-af", f"volume={gain:.3f}dB:precision=double", "-c:a", "pcm_s24le", self.audio/name)
            (self.audio/"long.wav").unlink()
