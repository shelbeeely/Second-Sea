"""Compare the native director's production and arbitrary cameras at the same instant."""
import json
import subprocess
from pathlib import Path
from trailer import trailer


def sample(shot, requests):
    result = subprocess.run(
        ["build/director", shot, "session"], text=True, check=True,
        input="".join(json.dumps(r)+"\n" for r in requests), capture_output=True,
    )
    return [json.loads(line) for line in result.stdout.splitlines()]


def verify():
    shot = Path("shots/arrival.json")
    config = json.loads(shot.read_text())
    ride = config["production"]["ride"]
    times = [i / 24 for i in range(-71*24, 1735+14*24)]
    times.extend([-43.999, .0125, 24.999, 25.001, 61.999, 64.2, 77.75, 82.41])
    requests = [dict(op="sample", time=t) for t in times]
    reference = sample(shot, requests)
    assert len(reference) == len(times)
    for pose, time in zip(reference,times):
        state = pose["world"]
        assert state["rim"] == [-178,287,-643]
        assert min(state[k] for k in ("frontage","station","district","welcome","medical")) > 0
        assert state["squidAge"] == time-ride["film"]["squid"]
        if pose["view"] == "passenger":
            assert pose["position"] == pose["vehicle"]["position"]
    camera = dict(position=[-180,320,-472],target=[-178,287,-643],fov=55)
    for view,source,reqs in (
        ("Wide",trailer(),requests),
        ("Follow",trailer(view="follow"),requests),
        ("Free",shot,[dict(r,camera=camera) for r in requests]),
    ):
        actual=sample(source,reqs)
        assert len(actual)==len(reference)
        for time,a,b in zip(times,reference,actual):
            for key in ("vehicle","sourceFrame","world"):
                if a[key]!=b[key]:
                    raise AssertionError((view,time,key,a[key],b[key]))
            if view=="Free":
                assert b["position"]==camera["position"]
        print(view,len(times),"samples agree with Jack")


if __name__=="__main__":
    verify()
