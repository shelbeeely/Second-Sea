"""The owner's animated "Would you kindly" (shots/tagline.gif) as the renderer reads it: how much paint there is at a
point, and when the brush gets there. The GIF has ten pictures a second. With the time of every point, the strokes
grow without a step at any rate. Writes shots/tagline.bin; to be run again only when the GIF is another one."""
from pathlib import Path
import subprocess as sp
import numpy as np
from scipy.ndimage import gaussian_filter

W, H, RATE = 640, 360, 10


def convert(source=Path("shots/tagline.gif"), out=Path("shots/tagline.bin")):
    raw = sp.check_output(["ffmpeg", "-v", "error", "-i", source, "-f", "rawvideo", "-pix_fmt", "rgb24", "-"])
    red = np.frombuffer(raw, np.uint8).reshape(-1, H, W, 3)[..., 0] / 255
    last = red[-1]
    paint = np.clip((last - .06) / (np.percentile(last[last > .3], 95) - .06), 0, 1)
    there = red > .5 * last
    # The first picture from which on a point stays painted.
    first = len(red) - np.argmin(there[::-1], 0) * 1. - 0
    first[there.all(0)] = 0
    inside = (paint > .2).astype(float)
    # Between two pictures the brush has moved on a good way. The steps are evened out along the paint only.
    when = gaussian_filter(first * inside, 5) / np.maximum(gaussian_filter(inside, 5), 1e-3)
    when = np.clip(np.where(inside > 0, np.clip(when, first - 1, first + 1), when) / RATE, 0, 4)
    with out.open("wb") as f:
        np.array([W, H], "<i4").tofile(f)
        np.stack([np.rint(255 * paint), np.rint(when / 4 * 255)], -1).astype(np.uint8).tofile(f)


if __name__ == "__main__":
    convert()
