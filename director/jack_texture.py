"""Run from the repository root with the extracted Full Body directory as argument.
Requires Pillow and NumPy. Verifies correspondence against the unpacked SSJ5 rig.
"""
import lzma
from pathlib import Path
import sys
import xml.etree.ElementTree as ET

import numpy as np
from PIL import Image


def pack(folder):
    rig = Path('local-assets/jack.bin').read_bytes()
    if rig[:4] != b'SSJ5':
        raise ValueError('Expected SSJ5')
    faces = np.frombuffer(rig, '<u2', 12576*3, 60).reshape(-1, 3)
    root = ET.parse(folder / 'JackRyan.dae')
    uv = bytearray(b'JTX1')
    pixels = bytearray()
    for i, (geometry, name, count) in enumerate(zip(
            root.findall('.//{*}geometry'), ('Body', 'Head'), (4809, 2307), strict=True)):
        mesh = geometry.find('{*}mesh')
        tri = np.fromstring(mesh.find('{*}triangles/{*}p').text, dtype=int, sep=' ').reshape(-1, 3)
        if not np.array_equal(tri + i*4809, faces[i*8268:i*8268+len(tri)]):
            raise ValueError('Jack topology mismatch')
        source = mesh.find('.//{*}input[@semantic="TEXCOORD"]').get('source')[1:]
        coords = mesh.find(f'{{*}}source[@id="{source}"]/{{*}}float_array')
        xy = np.fromstring(coords.text, sep=' ').reshape(count, 2)
        xy[:, 1] = 2 - xy[:, 1]  # COLLADA bottom origin, second tile
        if not (np.isfinite(xy).all() and xy.min() >= 0 and xy.max() < 2):
            raise ValueError('Invalid Jack UV')
        uv.extend(xy.astype('<f4').tobytes())
        image = Image.open(folder / f'Male{name}Jack_DIFF.png')
        if image.size != (2048, 2048):
            raise ValueError('Expected 2048 square diffuse')
        pixels.extend(image.convert('RGB').tobytes())
    Path('assets/jack.jtx.xz').write_bytes(lzma.compress(uv + pixels, preset=3))


if __name__ == '__main__':
    pack(Path(sys.argv[1]))
