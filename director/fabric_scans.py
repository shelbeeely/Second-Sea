"""The photographed cloth and leather that the clothes of director/wardrobe.py are made of, packed for src/scan.h.

The scans are from Poly Haven, CC0: the public domain. Each is some 27 cm of real cloth, and repeats.
    python3 -m director.fabric_scans FOLDER     # fetches what FOLDER lacks, then writes assets/cloth.bin.xz
"""
import json
import lzma
import struct
import sys
import urllib.request
from pathlib import Path

import numpy as np
from scipy.fft import dctn

N = 1024                                         # texels each way: a quarter of a millimetre
WORTH = 2.4                                      # how much coarser than STEP a scan is kept before it shows
# What it is here, the scan, how much of its relief is kept, and how much of its quarrel of light and dark. The order is that of Scan in src/scan.h.
SCANS = (("herringbone", "poly_wool_herringbone"), ("felt", "caban"), ("gabardine", "terlenka"), ("jersey", "cotton_jersey"), ("knit", "knitted_fleece"), ("terry", "terry_cloth"),
         ("poplin", "stretch_poplin"), ("satin", "crepe_satin"), ("denim", "denim_fabric_04"), ("chambray", "denim_fabric_03"), ("gingham", "gingham_check"), ("corduroy", "ribbed_corduroy"), ("hide", "brown_leather"), ("calf", "leather_white"))
STEP = 5 + 1.6 * np.add.outer(np.arange(8), np.arange(8))                # how coarsely each wave of a block is kept, in steps of 256
HOST = "https://api.polyhaven.com/files/"


def fetch(url):
    return urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0 asset-fetch"}), timeout=90).read()


def picture(folder, scan, kind):
    from PIL import Image
    path = folder / f"{scan}_{kind}.jpg"
    if not path.exists():
        files = json.loads(fetch(HOST + scan))
        path.write_bytes(fetch(files[dict(diff="Diffuse", nor="nor_gl", rough="Rough")[kind]]["2k"]["jpg"]["url"]))
    return np.asarray(Image.open(path).convert("RGB").resize((N, N), Image.BOX), float) / 255


def waves(a, coarse):
    """A picture in eight by eight blocks of waves, [wave down, wave across, block]: that packs small."""
    c = dctn(a.reshape(N // 8, 8, N // 8, 8), axes=(1, 3), norm="ortho") / (coarse * STEP[None, :, None])
    c = np.rint(c).astype(int)
    if abs(c).max() > 32767:
        raise ValueError("A wave is too high")
    return c.transpose(1, 3, 0, 2).reshape(8, 8, -1)


def pack(folder):
    out, sizes = [], json.loads(fetch("https://api.polyhaven.com/assets?type=textures"))
    head = [struct.pack("<II", len(SCANS), N)]
    for name, scan in SCANS:
        ink = picture(folder, scan, "diff")
        light = (ink ** 2.2) @ [.2126, .7152, .0722]
        low, high = np.percentile(light, (.5, 99.5))
        # How light each thread is between the darkest and the lightest; which colours those are is up to the cloth.
        tone = np.clip((light - low) / max(high - low, 1e-4), 0, 1)
        n = picture(folder, scan, "nor") * 2 - 1
        slope = -n[..., :2] / np.maximum(n[..., 2:], .2)                    # how steep it is, across and up
        slope -= slope.mean((0, 1))
        steep = max(np.percentile(abs(slope), 99.7), 1e-3)
        rough = picture(folder, scan, "rough")[..., 0]
        wide, tall = (k / 100 for k in sizes[scan]["dimensions"])
        # A cloth with little light and dark in it, or little relief, needs fewer steps for the same look.
        plain, flat = WORTH * max(1, .9 / ((high - low) / light.mean())), WORTH * max(1, .30 / steep)
        head.append(struct.pack("<12s9f", name.encode(), wide, tall, low / light.mean(), high / light.mean(), tone.mean(), steep, rough.mean(), plain, flat))
        for plane, coarse in ((tone * 255 - 128, plain), (np.clip(slope[..., 0] / steep, -1, 1) * 127, flat), (np.clip(slope[..., 1] / steep, -1, 1) * 127, flat)):
            out.append(waves(plane, coarse).astype("<i2"))
        print(f"{name:12s} {wide:.2f} x {tall:.2f} dm, threads {low / light.mean():.2f} to {high / light.mean():.2f} of the mean, relief {steep:.2f}, roughness {rough.mean():.2f}")
    # All first waves, then all second ones: like beside like, low bytes and then high ones.
    v = np.stack(out).transpose(1, 2, 0, 3).ravel().view("<u2")
    return b"SST1" + b"".join(head) + (v & 255).astype("u1").tobytes() + (v >> 8).astype("u1").tobytes()


def main():
    folder = Path(sys.argv[1])
    folder.mkdir(parents=True, exist_ok=True)
    data = pack(folder)
    Path("local-assets/cloth.bin").write_bytes(data)
    small = lzma.compress(data, preset=4)
    Path("assets/cloth.bin.xz").write_bytes(small)
    print(f"assets/cloth.bin.xz: {len(small) / 1e6:.2f} MB")


if __name__ == "__main__":
    main()
