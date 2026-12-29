"""Packs Jack: the motion of act_jack.py on the bones he came with, and the give of his clothes.

    python3 -m director.dress_jack [COAST]        reads and writes assets/jack.bin.xz, its line in assets/SHA256SUMS,
                                                  and local-assets/jack.bin. COAST is local-assets/coast.tri.
"""

import hashlib
import sys
from pathlib import Path

import numpy as np
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components

from director.act_jack import act
from director.jack_rig import ARM, CLIPS, HEAD, SKIN, Rig

ASSET, SUMS, LOCAL = Path("assets/jack.bin.xz"), Path("assets/SHA256SUMS"), Path("local-assets/jack.bin")


def parts(rig):
    """Which piece of the mesh each vertex belongs to: shirt, sleeves, cuffs, trousers, shoes, hands, head."""
    a, b = rig.faces[:, [0, 1, 2]].ravel(), rig.faces[:, [1, 2, 0]].ravel()
    return connected_components(coo_matrix((np.ones(len(a)), (a, b)), shape=(len(rig.p),) * 2))[1]


def mark(rig):
    """His head and neck, which he does not see himself, and all of each hand as skin."""
    f, part = rig.flags, parts(rig)[rig.faces[:, 0]]
    f[(f & SKIN > 0) & (f & ARM == 0)] |= HEAD
    for p in np.unique(part[f & ARM > 0]):
        if (f[part == p] & SKIN > 0).mean() > .5:
            f[part == p] |= SKIN


def still(rig):
    """Clothes that keep to the skin."""
    index = np.arange(1000)
    return dict(index=index, scale=1., shapes=np.zeros((1, len(index), 3)), weights={k: np.zeros(((len(rig.clips[k][0]) - 1) // 4 + 2, 1)) for k in CLIPS})


def main(coast="local-assets/coast.tri"):
    rig = Rig(ASSET)
    for short in act(rig, coast):
        print("Falls short of what it reaches for by at most", {int(k): round(float(v.max()), 2) for k, v in short.items()}, "dm")
    mark(rig)
    rig.cloth = still(rig)
    rig.write(ASSET)
    rig.write(LOCAL)
    digest = hashlib.sha256(ASSET.read_bytes()).hexdigest()
    SUMS.write_text("".join(f"{digest}  {ASSET}\n" if line.endswith(ASSET.name) else line + "\n" for line in SUMS.read_text().splitlines()))
    print(f"{ASSET}: {ASSET.stat().st_size} bytes")


if __name__ == "__main__":
    main(*sys.argv[1:])
