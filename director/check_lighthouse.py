"""Local regression check on the original 142/56 Lighthouse map."""
import sys
from pathlib import Path

import numpy as np
from director.lighthouse import decode, rotation, dxt1, path_centers
from director.coast import LAMP, SCALE, remove_globe

textures = {}
actors, meshes, materials = decode(Path(sys.argv[1]).read_bytes(), textures)
assert len(textures) == 160
assert textures[4788][:2] == (64, 64)
assert textures[4177][:2] == (64, 128)
assert materials[4788]["NormalMap"]["name"] == "Tunnel_P_NORM"
assert dxt1(bytes.fromhex("00f8e007e4e4e4e4"), 4, 4) == bytes.fromhex("ff000000ff00aa550055aa00") * 4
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
    if name == "BatPath":
        assert path_centers(meshes[actor["mesh"]][1], faces).shape == (106, 3)
    if name in ("ALL_GOOD", "THIS_EARTH", "Flow", "INTO_CITY"):
        assert "green" in materials[parts[0]["material"]]["name"].lower()
        signs.append((actor["location"][0], name))
assert [n for _, n in sorted(signs)] == ["ALL_GOOD", "THIS_EARTH", "Flow", "INTO_CITY"]
print("Static actors, section coverage and sign order OK")

# A solid imported globe would cover the production lens during the eye transition.

statue = next(a for a in actors if a["mesh"] == 2285 and a["location"][2] > 5000)
_, vertices, _, faces, _ = meshes[statue["mesh"]]
points = vertices @ rotation(statue["rotation"]) * statue["scale"] + statue["location"]
remaining = remove_globe(points, faces)
assert len(faces) - len(remaining) == 654
height = (points[remaining, 2] - LAMP[2]) * SCALE
assert 43 < height.max() < 44 and -96 < height.min() < -95
print("Lighthouse globe separation and crown height OK")
