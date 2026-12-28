"""End-to-end CLI checks using only local generated geometry."""
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory


def run(*args, requests=None, fail=False):
    data = None if requests is None else "".join(json.dumps(x)+"\n" for x in requests)
    result = subprocess.run(["build/director", shot, *args], text=True,
                            input=data, capture_output=True, timeout=30)
    if fail:
        assert result.returncode and "error" in json.loads(result.stderr)
        return
    assert result.returncode == 0, result.stderr
    if requests is not None:
        return [json.loads(x) for x in result.stdout.splitlines()]
    return json.loads(result.stdout)


with TemporaryDirectory() as root:
    folder = Path(root)
    shot = folder / "test.json"
    scene = json.loads(Path("shots/descent.json").read_text())
    scene["render"].update(width=320, height=144)
    shot.write_text(json.dumps(scene))
    city = run("list")
    assert city["instances"] > 1000 and city["cells"] > 100
    point = run("inspect", "Arcadia")["center"]
    pose = run("compose", "Arcadia", "0", "30", "130")
    assert pose["target"] == point
    camera = folder / "camera.json"
    camera.write_text(json.dumps(pose))
    revised = run("key", "2", camera)
    assert len(revised["keys"]) == 3
    shot.write_text(json.dumps(revised))
    assert run("sample", "2")["target"] == point
    assert run("sample", "1")["position"] != pose["position"]
    frame = folder / "frame.ppm"
    shot.write_text(json.dumps(scene))
    stats = run("preview", frame, "2.5")
    reference = frame.read_bytes()
    assert stats["occluded"] and stats["cellsMerged"] and all(stats["instancesByLOD"])
    assert reference.startswith(b"P6\n320 144\n255\n")
    scene["render"]["occlusion"] = False
    shot.write_text(json.dumps(scene))
    assert run("preview", frame, "2.5")["occluded"] == 0
    assert frame.read_bytes() == reference, "false occlusion"
    scene["keys"][1]["time"] = .125
    shot.write_text(json.dumps(scene))
    assert run("sequence", folder)["frames"] == 3
    assert len(list(folder.glob("0*.ppm"))) == 3
    mesh = folder / "fixture.obj"
    mesh.write_text("v -1 0 0\nv 1 0 0\nv 1 1 0\nv -1 1 0\nf -4 -3 -2 -1\n")
    scene["assets"] = [dict(file=mesh.name, id=f"arch{i}", position=[i*60, 300, 0],
                            size=[30, 30, 1]) for i in range(2)]
    shot.write_text(json.dumps(scene))
    pose = run("compose", "arch0", "0", "0", "50")
    req = dict(op="preview", camera=pose, output=str(frame))
    distant = dict(position=[9000, 0, 0], target=[0, 0, 0], fov=50)
    one, hit, gone, back = run("session", requests=[
        req, dict(op="pick", camera=pose, x=160, y=72), dict(req, camera=distant), req])
    assert one["resident"] == back["resident"] == 1 and gone["resident"] == 0
    assert hit["id"] == "arch0" and abs(hit["point"][2]) < .01
    live = subprocess.run(["build/director", shot, "live"],
                          input=(json.dumps(dict(op="live", camera=pose))+"\n").encode()*3,
                          capture_output=True, check=True, timeout=15)
    assert live.stdout.endswith(frame.read_bytes())
    scene["assets"] = [dict(file=mesh.name, id="Arcadia", replace=True,
                            size=[24, 60, 10], yaw=90, low="distant.obj")]
    shot.write_text(json.dumps(scene))
    replacement = run("inspect", "Arcadia")
    assert replacement["triangles"] == 2 and replacement["vertices"] == 4
    assert replacement["position"] == city["places"]["Arcadia"]
    assert run("list")["instances"] == city["instances"]
    run("preview", frame, fail=True)  # Missing distant LOD
    (folder / "distant.obj").write_text(mesh.read_text())
    assert run("preview", frame)["resident"] == 1
    scene["assets"][0].pop("low")
    shot.write_text(json.dumps(scene))
    mesh.write_text("v 0 0 0\nf 1 2 3\n")
    run("preview", frame, fail=True)
    scene["keys"][1]["time"] = 0
    shot.write_text(json.dumps(scene))
    run("list", fail=True)
    print("Director checks passed", stats)
