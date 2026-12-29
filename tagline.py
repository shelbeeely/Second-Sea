"""The owner's animated "Would you kindly" as the renderer reads it: how much paint there is at a
point, and when the brush gets there. The GIF has ten pictures a second. With the time of every point, the strokes
grow without a step at any rate. Two of them: shots/stacked.gif opens the film, two lines on the left, one on the right and the
lighthouse in the gap. Under the sign there is more width than height, so the words of shots/tagline.gif stand side by side.
Writes the .bin beside each; to be run again only when a GIF is another one."""
from pathlib import Path
import subprocess as sp
import numpy as np
from scipy.ndimage import gaussian_filter

W, H, RATE = 640, 360, 10


GAP = 26                                                   # how much further apart the two sides stand, for the tower between them


def read(source):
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
    return paint, when


def save(out, paint, when):
    with out.open("wb") as f:
        np.array(paint.shape[::-1], "<i4").tofile(f)
        np.stack([np.rint(255 * paint), np.rint(when / 4 * 255)], -1).astype(np.uint8).tofile(f)


def stacked(source=Path("shots/stacked.gif"), out=Path("shots/stacked.bin")):
    paint, when = read(source)
    paint = paint * (paint > .12)                          # the last breath of the brush beside the words
    page = np.zeros((2, H, W + GAP))
    for k, a in enumerate((paint, when)):
        page[k][:, :311], page[k][:, 311 + GAP:] = a[:, :311], a[:, 311:]
    save(out, *page)


def convert(source=Path("shots/tagline.gif"), out=Path("shots/tagline.bin")):
    paint, when = read(source)
    # Each word as the GIF has it: a point left above it, its size, and where it goes. Every pixel stays as it was drawn.
    row = np.arange(H)[:, None], np.arange(W)[None, :]
    lower = row[0] > 176 - .02 * row[1]                    # where "Would" ends and "You" begins
    left = np.broadcast_to(row[1] < 330, (H, W))
    wide, high = 664, 216
    page = np.zeros((2, high, wide))
    for own, x, y in ((left & ~lower, 6, 14), (left & lower, 240, 56), (~left, 432, 2)):
        ys, xs = np.nonzero(own & (paint > .12))
        a, b, c, d = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
        box = np.s_[y:y + b - a, x:x + d - c]
        page[0][box] = np.maximum(page[0][box], paint[a:b, c:d] * own[a:b, c:d])
        page[1][box] = when[a:b, c:d]
    save(out, *page)


if __name__ == "__main__":
    convert()
    stacked()
