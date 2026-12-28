"""Local regression check on the original 142/56 Lighthouse map."""
import sys
from pathlib import Path

import numpy as np
from director.lighthouse import decode, rotation

actors, meshes, materials = decode(Path(sys.argv[1]).read_bytes())
assert len(actors) == 910 and len(meshes) == 259
assert sum(a["mesh"] in meshes for a in actors) == 909
assert sum(bool(a["skins"]) for a in actors) == 104
assert len({a["id"] for a in actors}) == len(actors)
np.testing.assert_allclose([1, 0, 0] @ rotation([0, -16384, 0]), [0, -1, 0], atol=1e-8)
signs = []
for actor in actors:
    if actor["mesh"] is None:
        continue
    name, _, _, faces, parts = meshes[actor["mesh"]]
    assert sum(p["faces"] for p in parts) == len(faces)
    if name in ("ALL_GOOD", "THIS_EARTH", "Flow", "INTO_CITY"):
        assert "green" in materials[parts[0]["material"]]["name"].lower()
        signs.append((actor["location"][0], name))
assert [n for _, n in sorted(signs)] == ["ALL_GOOD", "THIS_EARTH", "Flow", "INTO_CITY"]
print("Static actors, section coverage and sign order OK")
