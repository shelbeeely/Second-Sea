"""Measure film hull clearance to the prepared station and both room meshes."""
from pathlib import Path
import struct

import numpy as np
from scipy.spatial import cKDTree
from trimesh.triangles import closest_point

from check_one_world import sample
from exterior import station_boxes


def verify():
    poses = sample(Path("shots/arrival.json"), [
        dict(op="sample", time=i/24) for i in range(-71*24, 1735+14*24)
    ])
    path = np.array([p["vehicle"]["position"] for p in poses]) / 10
    rim = np.array(poses[0]["world"]["rim"]) / 10
    ahead = np.array([-259., 525., 2468.])
    ahead /= np.linalg.norm(ahead)
    side = np.cross([0., 1., 0.], ahead)
    side /= np.linalg.norm(side)
    up = np.cross(ahead, side)
    port = (path-rim) @ np.stack([-ahead, up, side]).T + [735.5, -260.7, 0]
    gaps = []

    def check_box(material, x, y, z, w, h, d, angle=0):
        c, s = np.cos(angle), np.sin(angle)
        local = (port-[x,y,z]) @ [[1,0,0], [0,c,-s], [0,s,c]]
        delta = np.maximum(0, np.abs(local)-np.array([w,h,d])/2)
        gaps.append(np.linalg.norm(delta, axis=1).min())

    station_boxes(check_box)
    print("Port minimum centre distance in metres", min(gaps))
    assert min(gaps) > 2.8

    # Work in the packet's upright lift frame. An enclosing sphere lets us
    # discard distant faces before doing exact point-to-triangle queries.
    route = (path-path[-1]) @ np.stack([np.cross([0,1,0],side), [0,1,0], side]).T
    tree = cKDTree(route)
    packet = Path("local-assets/rooms.bin").read_bytes()
    assert packet[:4] == b"SSR1"
    offset = 4
    for name in ("Welcome", "Medical"):
        count, = struct.unpack_from("<I", packet, offset)
        faces = np.frombuffer(packet, "<f4", count*9, offset+4).reshape(-1,3,3)
        offset += 4 + count*36
        centers = faces.mean(1)
        radius = np.linalg.norm(faces-centers[:,None], axis=2).max(1)
        candidates = tree.query_ball_point(centers, radius+3.5)
        gap = 3.5
        for face, indices in zip(faces, candidates):
            if len(indices):
                points = route[indices]
                near = closest_point(np.broadcast_to(face, (len(points),3,3)), points)
                gap = min(gap, np.linalg.norm(points-near, axis=1).min())
        print(name, "centre distance in metres (capped at 3.5)", gap)
        assert gap > 2.8
    assert offset == len(packet)


if __name__ == "__main__":
    verify()
