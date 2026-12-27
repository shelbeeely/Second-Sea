"""Run with python3 -m director.check_delivery after generating build/trailer.json."""
import importlib
import os
import deliver
import film

reference = None
first, last = -1092, 2347
for name in ("extended", "bathysphere"):
    os.environ["SECOND_SEA_CUT"] = name
    d = importlib.reload(deliver)
    clock = (d.CUT.edit, d.CUT.offset, d.FRAMES, d.SAMPLES, d.schedule("pixelvfr").ticks)
    if reference is None:
        reference = clock
    assert clock == reference
    assert d.FRAMES == last-first
    assert len(d.costs()) == d.FRAMES
    assert d.AUDIO == film.BUILD / name
    assert d.CUT.raw(0, d.FRAMES, 1280)[3:5] == [first, last]
    assert d.CUT.raw(1740-first, 1741-first, 1280)[3:5] == [1740, 1741]
    assert len(set(d.SAMPLES)) == 12 and 0 <= min(d.SAMPLES) <= max(d.SAMPLES) < d.FRAMES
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
        if quality == "pixelvfr":
            timing = d.schedule(quality)
            ticks = []
            for part in parts:
                a, b = map(int, part.split("-"))
                ticks.extend(timing.ticks[timing.index(a):timing.index(b)])
            assert ticks == timing.ticks and len(parts) < 100
        if quality == "pixel60":
            spans = [tuple(map(int, part.split("-"))) for part in parts]
            ticks = [i for a, b in spans for i in range(d.output_tick(a, 60), d.output_tick(b, 60))]
            assert ticks == list(range(8598))
            assert len(parts) < 100
    print(name, d.FRAMES, "frames, all delivery plans passed")
