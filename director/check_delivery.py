"""Run with python3 -m director.check_delivery after generating build/trailer.json."""
import importlib
import os
import deliver
import film

for name, first, last in (("extended", 0, 2671), ("bathysphere", 612, 2347)):
    os.environ["SECOND_SEA_CUT"] = name
    d = importlib.reload(deliver)
    assert d.FRAMES == last-first
    assert len(d.costs()) == d.FRAMES
    assert d.AUDIO == film.BUILD / name
    assert d.CUT.raw(0, d.FRAMES, 1280)[3:5] == [first, last]
    assert d.CUT.raw(1740-first, 1741-first, 1280)[3:5] == [1740, 1741]
    assert len(set(d.SAMPLES)) == 12 and 0 <= min(d.SAMPLES) <= max(d.SAMPLES) < d.FRAMES
    for quality in d.PRESETS:
        parts = d.plan(quality)
        if quality == "proofs":
            assert parts == ["stills"]
            continue
        frames = [i for part in parts for i in range(*map(int, part.split("-")))]
        assert frames == list(range(d.FRAMES))
    print(name, d.FRAMES, "frames, all delivery plans passed")
