"""Integration checks on the same physical bake. Run make test-director-film."""
import json
from pathlib import Path
import subprocess as sp
from tempfile import TemporaryDirectory

frames = [50, 198, 324, 400, 924, 1400]
pixels = 320 * 136 * 3
reference = sp.check_output(["build/renderer", "build/cache", "320", *map(str, frames)])
with TemporaryDirectory() as folder:
    root = Path(folder)
    shot = root / "shot.json"
    film = json.loads(Path("shots/film.json").read_text())
    film["render"].update(width=320, height=136)
    shot.write_text(json.dumps(film))
    def session(requests):
        lines = "".join(json.dumps(r)+"\n" for r in requests)
        response = sp.check_output(["build/director", shot, "session"], input=lines, text=True)
        return [json.loads(line) for line in response.splitlines()]

    requests = [dict(op="preview", output=str(root / str(f)), time=f/24) for f in frames]
    results = session(requests)
    for i, f in enumerate(frames):
        assert results[i]["frame"] == f
        assert (root / str(f)).read_bytes() == b"P6\n320 136\n255\n" + reference[i*pixels:(i+1)*pixels], f
    film["keys"][0].update(zoom=1.25, panX=.05)
    shot.write_text(json.dumps(film))
    changed = sp.check_output(["build/director", shot, "raw", "324", "325", "320"])
    assert len(changed) == pixels and changed != reference[2*pixels:3*pixels]

    city = json.loads(Path("shots/rapture.json").read_text())
    city["render"].update(width=320, height=136)
    shot.write_text(json.dumps(city))
    first = dict(op="preview", output=str(root/"a"), time=0)
    other = dict(first, output=str(root/"b"), camera=city["keys"][1])
    a, b, bad = session([first, other, dict(first, time=30)])
    assert a["frame"] == b["frame"] == 864 and "error" in bad
    assert (root/"a").read_bytes() != (root/"b").read_bytes()
    city["production"]["composite"] = False
    shot.write_text(json.dumps(city))
    pick, isolated = session([dict(op="pick", x=160, y=68), dict(first, output=str(root/"c"))])
    assert pick is None or "point" in pick
    assert isolated["frame"] == 864
    assert (root/"c").read_bytes() != (root/"a").read_bytes()
    print("Native film frames match", frames, "and both framing and freecam respond to JSON")

    # The same off-axis lens controls both the iris and the actual lamp.
    match = json.loads(Path("shots/match.json").read_text())
    match["render"].update(width=320, height=136)
    shot.write_text(json.dumps(match))
    angle = dict(position=[0, 0, 5.24], target=[.5, 0, 0], fov=20.12)
    commands = []
    for index in (239, 247, 252):
        base = dict(first, output=str(root/f"eye{index}"), time=index/24)
        commands.extend([base, dict(base, camera=angle, output=str(root/f"side{index}"))])
    assert all("frame" in result for result in session(commands))
    for index in (239, 247, 252):
        assert (root/f"eye{index}").read_bytes() != (root/f"side{index}").read_bytes()

    ride = json.loads(Path("shots/bathysphere.json").read_text())
    ride["render"].update(width=320, height=136)
    shot.write_text(json.dumps(ride))
    def locked(subject, mode):
        return dict(op="sample", lock=dict(subject=subject, mode=mode))
    start, end, repeat, chase, track, free, bad, whale, calf = session([
        dict(op="sample"), dict(op="sample", time=2), dict(op="sample"),
        locked("bathysphere", "follow"), locked("bathysphere", "track"),
        dict(op="sample", lock=None), locked("missing", "pov"),
        locked("mother", "follow"), locked("calf", "follow")])
    from math import dist
    assert start == repeat and start["position"] != end["position"]
    assert start["fov"] > end["fov"] and abs(dist(start["position"], start["target"])-100)<.001
    assert abs(dist(start["position"], chase["target"])-31)<.001
    assert chase["target"] == track["target"] and free["position"] == track["position"]
    assert "error" in bad and whale["target"] != calf["target"]

    shot.write_text(json.dumps(dict(ride, production=dict(ride["production"], reflectionSamples=0))))
    sp.check_call(["build/director", shot, "preview", root/"flat", "0"])
    shot.write_text(json.dumps(ride))
    sp.check_call(["build/director", shot, "preview", root/"lit", "0"])
    assert (root/"flat").read_bytes() != (root/"lit").read_bytes()

    whales = json.loads(Path("shots/whales.json").read_text())
    whales["render"].update(width=320, height=136)
    shot.write_text(json.dumps(whales))
    ray = dict(op="pick", x=160, y=68)
    hit, miss = session([ray, dict(ray, camera=angle)])
    assert hit["subject"] == "mother" and (miss is None or miss["subject"] != "mother")
    print("Match cut, camera locks, reflections and whale picking passed")

    # The HOTEL sign sits on the fourth row of a stepped tower.
    facade = json.loads(Path("shots/facade.json").read_text())
    facade["render"].update(width=320, height=136)
    shot.write_text(json.dumps(facade))
    close = dict(first, time=2, output=str(root/"hotel"))
    distant = dict(first, output=str(root/"far"),
                   camera=dict(position=[735, 104, 2200], target=[735, 104, -1184], fov=45))
    far, near, sign = session([distant, close, dict(ray, time=2)])
    assert far["facades"]["triangles"] == 0
    assert all(n > 0 for n in near["facades"].values()), near
    assert sign and sign["subject"] == "facade", sign
    facade["production"]["facadeScale"] = 0
    shot.write_text(json.dumps(facade))
    plain, = session([dict(close, output=str(root/"plain"))])
    assert plain["facades"]["triangles"] == 0
    assert (root/"plain").read_bytes() != (root/"hotel").read_bytes()
    print("Facade distance, material geometry and picking passed", near["facades"])

    # The procedural backing must respond to the same floor spacing even
    # with the optional close mesh turned off.
    facade["production"]["floorHeightMetres"] = 4.0
    shot.write_text(json.dumps(facade))
    taller, = session([dict(close, output=str(root/"taller"))])
    assert taller["facades"]["triangles"] == 0
    assert (root/"plain").read_bytes() != (root/"taller").read_bytes()

    entrance = json.loads(Path("shots/entrance.json").read_text())
    entrance["render"].update(width=320, height=136)
    obj = Path("local-assets/into_the_cit.obj").resolve()
    entrance["production"]["intoCityObj"] = "missing.obj"
    shot.write_text(json.dumps(entrance))
    base, = session([dict(first, time=4, output=str(root/"fallback"))])
    assert base["entrance"] == "procedural"
    entrance["production"]["allowProceduralEntrance"] = False
    shot.write_text(json.dumps(entrance))
    missing = sp.run(["build/director", shot, "sample", "0"], capture_output=True)
    assert missing.returncode and b"missing entrance OBJ" in missing.stderr
    if obj.exists():
        entrance["production"]["intoCityObj"] = str(obj)
        shot.write_text(json.dumps(entrance))
        actual, = session([dict(first, time=4, output=str(root/"imported"))])
        assert actual["entrance"] == "INTO_CITY"
        assert (root/"imported").read_bytes() != (root/"fallback").read_bytes()
        print("Local entrance lettering passed")
