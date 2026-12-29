"""Run with python3 -m director.check_delivery."""
import json
from unittest.mock import patch
from director.delivery import Cut
import deliver as d
import film

first, last = -1596, 2683
assert d.FRAMES == last-first
assert len(d.costs()) == d.FRAMES
assert d.AUDIO == film.BUILD / "film"
assert d.CUT.raw(0, d.FRAMES, 1280)[3:5] == [first, last]
assert d.CUT.raw(1740-first, 1741-first, 1280)[3:5] == [1740, 1741]
assert len(set(d.SAMPLES)) == len(d.SAMPLES) == 13 and 0 <= min(d.SAMPLES) <= max(d.SAMPLES) < d.FRAMES
for quality in d.PRESETS:
    if quality in ("pixel24", "pixel60", "pixelvfr"):
        width, internal = d.PRESETS[quality]
        assert d.dimensions(width, pixel_shape=True) == (2424, 1080)
        assert 160 <= internal <= 7680 and internal % 8 == 0
        assert d.CUT.raw(0, 1, internal)[-1] == internal
    parts = d.plan(quality)
    if quality == "proofs":
        assert parts == ["stills"]
        continue
    frames = [i for part in parts for i in range(*map(int, part.split("-")))]
    assert frames == list(range(d.FRAMES))
    if quality.startswith("pixel"):
        # By the measured times every part is done well inside the limit, and a matrix holds them all.
        cost, timing = d.costs(), d.schedule(quality)
        seconds = []
        for part in parts:
            a, b = map(int, part.split("-"))
            pictures = [timing.index(i+1)-timing.index(i) if timing else (2.5 if quality == "pixel60" else 1) for i in range(a, b)]
            seconds.append(sum(c*n for c, n in zip(cost[a:b], pictures))*(internal/960)**2/4)
        print(f"{quality}: {len(parts)} parts, {sum(seconds)/3600:.0f} machine-hours, the longest {max(seconds)/60:.0f} minutes of {d.limit(quality)}")
        assert len(parts) <= 250 and max(seconds) < .85*60*d.limit(quality), quality
    if quality == "pixelvfr":
        timing = d.schedule(quality)
        ticks = []
        for part in parts:
            a, b = map(int, part.split("-"))
            ticks.extend(timing.ticks[timing.index(a):timing.index(b)])
        assert ticks == timing.ticks
    if quality == "pixel60":
        spans = [tuple(map(int, part.split("-"))) for part in parts]
        ticks = [i for a, b in spans for i in range(d.output_tick(a, 60), d.output_tick(b, 60))]
        assert ticks == list(range(10698))
print(d.FRAMES, "frames, all delivery plans passed")

# Exercise every camera even when CI was dispatched for only one.
for name, view in (("extended", "film"), ("jack", "passenger"), ("follow", "follow")):
    with patch.dict("os.environ", SECOND_SEA_CUT=name):
        cut = Cut()
    assert json.loads(cut.shot.read_text())["production"]["ride"]["view"] == view
    assert (cut.frames, cut.offset, cut.opening, cut.departs, cut.audio) == (4279, -1596, 504, 2208, d.AUDIO)
    assert cut.raw(0, cut.frames, 160)[3:5] == [first, last]
