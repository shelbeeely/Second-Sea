"""Real station rays and a fixed listener across all three production cuts."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from director.delivery import Cut
from acoustics import probe, response


def check():
    rim = [-178,287,-643]
    requests = [dict(op="sample", time=63, sound=dict(anchor="station"),
                     camera=dict(position=p, target=rim, fov=55))
                for p in ([-178,287,-558], [-98,287,-615])]
    requests.append(dict(op="sample", time=63, sound=dict(anchor="passing")))
    # The craft, the crabs, the bell, the ice, the fires and the animals: one place each, whoever listens.
    landmarks = [(20, "bell"), (20, "wreck"), (24, "ice"), (106, "crabs"), (118, "mother"), (125, "calf")]
    requests += [dict(op="sample", time=at-92, sound=dict(anchor=name)) for at, name in landmarks]
    previous = None
    listeners = set()
    for view in Cut.VIEWS:
        clear, blocked, moving, *others = probe(Cut(view).shot, requests)
        assert clear["sound"]["source"] == rim
        assert not clear["sound"]["walls"] and "metal" in blocked["sound"]["walls"]
        assert response(blocked)[0][0,2] < response(clear)[0][0,2] * .1
        common = (clear["sound"], blocked["sound"], moving["sound"]["source"], [(x["sound"]["source"], x["sound"]["dry"]) for x in others])
        assert [x["sound"]["dry"] for x in others] == [name in ("bell", "wreck", "ice") for _, name in landmarks]
        if previous is not None:
            assert previous == common
        previous = common
        listeners.add(tuple(moving["position"]))
        print(view, "blocked by", blocked["sound"]["walls"], "from", moving["position"])
    assert len(listeners) == 3


if __name__ == "__main__":
    check()
