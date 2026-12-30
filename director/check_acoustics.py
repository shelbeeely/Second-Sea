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
    previous = None
    listeners = set()
    for view in Cut.VIEWS:
        clear, blocked, moving = probe(Cut(view).shot, requests)
        assert clear["sound"]["source"] == rim
        assert not clear["sound"]["walls"] and "metal" in blocked["sound"]["walls"]
        assert response(blocked)[0][0,2] < response(clear)[0][0,2] * .1
        common = (clear["sound"], blocked["sound"], moving["sound"]["source"])
        if previous is not None:
            assert previous == common
        previous = common
        listeners.add(tuple(moving["position"]))
        print(view, "blocked by", blocked["sound"]["walls"], "from", moving["position"])
    assert len(listeners) == 3


if __name__ == "__main__":
    check()
