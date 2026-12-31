"""The passengers of DF-0301 in the cabin the film begins in, strapped into their seats as in the trailer (the owner,
2026-12-30): the ten people of wardrobe.py ("Swap the plane passengers for these", 2026-12-31) in poses of the one rig the
film has, reached for with the same bones as act_jack.py. Each has two, between which the water moves them.
`python3 -m director.passengers` writes shots/passengers.bin."""

import struct
from pathlib import Path

import numpy as np
from scipy.spatial.transform import Rotation

from director.act_jack import MIRROR, PIVOT, SIDES, SOLE, Body, Hand
from director.jack_rig import KEY, Rig
from director.wardrobe import LOOKS

HIPS = 5.35                                                             # of the pelvis over the floor, on the cushion
HERS = .93                                                              # how much smaller a woman is drawn: HER_SCALE in src/wardrobe.h
# Who, then row, side (-1 left, 1 right) and seat (-1 left to 1 right), then how they sit: the back forwards, turned and
# sideways, the head the same, and where each hand floats from its shoulder: outwards, up, ahead (dm).
SEATED = dict(
    suit=((2, -1, 1), (.62, -.30, -.42), (.55, .10, -.25), (1.6, -3.2, 3.4), (.9, -2.4, 4.0)),        # sunk over the arm of his seat
    dinner=((3, 1, 0), (.18, .10, .12), (.42, .15, .22), (1.0, .9, 4.6), (1.9, -.6, 4.4)),            # his arms afloat before him
    rocker=((1, 1, -1), (.38, .25, .10), (.50, -.10, .15), (.8, -1.0, 4.8), (2.2, 1.2, 3.6)),
    shirtwaist=((1, -1, 0), (.10, -.12, -.10), (-.35, -.20, -.25), (2.0, 1.8, 3.2), (1.2, .3, 4.6)),  # her head back
    sport=((4, -1, -1), (.30, .20, .16), (.40, .30, .10), (.9, -1.6, 4.4), (1.4, .2, 4.6)),
    bobbysoxer=((4, 1, 1), (.45, -.15, -.15), (.60, -.10, -.10), (1.2, -2.6, 3.9), (1.6, -.8, 4.5)),
    costume=((5, -1, 0), (.22, .05, -.08), (.35, .05, -.20), (1.8, .4, 4.2), (1.0, -.9, 4.7)),
    worker=((5, 1, 0), (.12, .10, .10), (-.30, .25, .20), (1.2, 1.4, 4.2), (2.1, .9, 3.8)),
    gown=((2, 1, 1), (.26, .12, -.12), (.38, .20, -.28), (1.0, .4, 4.3), (1.7, 1.5, 3.7)),
    capri=((3, -1, -1), (.16, -.10, .14), (.30, -.25, .24), (1.5, 1.2, 4.1), (.8, -1.2, 4.5)))


def pose(hands, her, back, head, left, right):
    """Two moments of one of them in the seat."""
    body, sway = Body(2), np.array([-1., 1])
    pelvis = Rotation.from_rotvec(np.stack([-.10 + .02 * sway, 0 * sway, 0 * sway], 1)).as_matrix()
    body.R[:, [0, 1, 2]] = pelvis[:, None]
    body.trunk(np.zeros((2, 3)), np.array(back) + np.outer(sway, [.035, .03, -.04]))
    turn = np.array(head) + np.outer(sway, [.05, .10, .06])
    body.hang([67], 14, PIVOT[67], turn / 2)
    body.hang([68], 67, PIVOT[68], turn / 2)
    for k, (sign, collar, upper, fore, palm, thigh) in enumerate(SIDES):
        m = MIRROR if sign < 0 else np.ones(3)
        out, up, ahead = (left, right)[k]
        shoulder = body.at(13, PIVOT[16] * m)
        place = shoulder + np.stack([sign * (out + .25 * sway), up + (.45 if k else -.45) * sway, ahead - .15 * sway], 1)
        pole = np.tile([sign * .8, -1., -.35], (2, 1))
        body.reach(k, True, place, pole)
        hand = body.R[:, fore] @ Rotation.from_rotvec(np.stack([.35 + .12 * sway, 0 * sway, sign * .12 * sway], 1)).as_matrix()
        body.reach(k, True, place, pole, hand)
        hands.open(body, k, np.zeros(2), np.full(2, .9))
        ankle = np.tile([sign * (.75 if her else .95 + .25 * k), SOLE - 8.49 - HIPS / (HERS if her else 1), 3.5 + .5 * k], (2, 1))
        level = Rotation.from_rotvec([0, sign * .15, 0]).as_matrix()
        short = body.reach(k, False, ankle, np.tile([.25 * sign, 1., .6], (2, 1)), np.tile(level, (2, 1, 1)))
        assert abs(short).max() < .5, short
    return body.keys()


def main():
    rig = Rig("local-assets/jack.bin")
    hands = Hand(rig)
    out = [b"SSP2", struct.pack("<I", len(SEATED))]
    for name, (seat, *how) in SEATED.items():
        q, t = pose(hands, LOOKS[name][0] == "f", *how)
        key = np.zeros((2, 69), KEY)
        key["q"], key["t"] = np.rint(q * 32767), np.rint(t * 1000)
        out += [struct.pack("<4i", *seat, list(LOOKS).index(name)), key.tobytes()]
    Path("shots/passengers.bin").write_bytes(b"".join(out))


if __name__ == "__main__":
    main()
