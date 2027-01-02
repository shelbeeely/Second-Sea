"""Take Ryan's film out of the supplied capture 37368: its eight pictures, straightened and without the glow of the projector, and its sound.

python3 director/import_projector.py /path/to/37368.mp4
Both stay under the ignored local-assets/projector. The sound goes on the track of the reel and nowhere else.
"""
from pathlib import Path
import subprocess
import sys

import numpy as np

OUT = Path("local-assets/projector")
# For each picture a frame of the white before it, which shows where the screen hangs, and a second in which it stands still.
SHOWS = (77, 30), (291, 200), (291, 330), (486, 500), (609, 630), (729, 750), (870, 900), (1014, 1100)
WIDE, HIGH, RIM = 1440, 1012, 34                 # straightened; so much of its rim is the edge of the projector's gate and no picture
SIZE = 816, 560                                  # as it is kept: the capture has no more


def frames(clip, first, count):
    raw = subprocess.check_output(["ffmpeg", "-nostdin", "-v", "error", "-ss", f"{(first+.2)/30:.4f}", "-i", clip,
                                   "-frames:v", str(count), "-f", "rawvideo", "-pix_fmt", "rgb24", "-"])
    return np.frombuffer(raw, np.uint8).reshape(-1, 1080, 1920, 3)


def corners(white):
    """Where the four edges, half as bright as the white, would meet."""
    g = white.mean(2)
    half = g.max()/2
    ys = np.where(g[:, 900] > half)[0]
    xs = np.where(g[ys.mean().astype(int)] > half)[0]

    def edge(lines, along):
        ends = []
        for v in lines:
            k = np.where(v > half)[0][[0, -1]]
            ends.append((k[0]-(v[k[0]]-half)/(v[k[0]]-v[k[0]-1]), k[1]+(v[k[1]]-half)/(v[k[1]]-v[k[1]+1])))
        return [np.polyfit(along, e, 1) for e in np.array(ends).T]
    y, x = np.arange(ys[0]+70, ys[-1]-70, 4), np.arange(xs[0]+70, xs[-1]-70, 4)
    left, right = edge(g[y], y)
    top, bottom = edge(g[:, x].T, x)
    meet = []
    for a, c in (left, top), (right, top), (right, bottom), (left, bottom):
        v = (c[0]*a[1]+c[1])/(1-c[0]*a[0])
        meet.append((a[0]*v+a[1], v))
    return meet


def flat(img, four, w, h):
    """The four corners pulled to a rectangle."""
    a, b = [], []
    for (x, y), (u, v) in zip(((0, 0), (w, 0), (w, h), (0, h)), four):
        a += [x, y, 1, 0, 0, 0, -u*x, -u*y], [0, 0, 0, x, y, 1, -v*x, -v*y]
        b += u, v
    m = np.append(np.linalg.solve(np.array(a, float), b), 1).reshape(3, 3)
    x, y = np.meshgrid(np.arange(w)+.5, np.arange(h)+.5)
    u, v, z = (m[k, 0]*x+m[k, 1]*y+m[k, 2] for k in range(3))
    u, v = u/z-.5, v/z-.5
    i, j = np.floor(u).astype(int), np.floor(v).astype(int)

    def bell(t):
        t = abs(t)
        return np.where(t < 1, 1.5*t**3-2.5*t**2+1, np.where(t < 2, -.5*t**3+2.5*t**2-4*t+2, 0))
    return sum(img[j+b, i+a]*(bell(u-i-a)*bell(v-j-b))[..., None] for a in range(-1, 3) for b in range(-1, 3)).clip(0, 255)


def main(clip):
    OUT.mkdir(parents=True, exist_ok=True)
    light = [(flat(np.median(frames(clip, at, 60)[::4], 0), corners(frames(clip, white, 1)[0].astype(float)), WIDE, HIGH)/255)**2.2
             for white, at in SHOWS]
    # How far inside the edge with its round corners each place is, and how much light lies there on the dark pictures that is not theirs.
    x, y = np.meshgrid(abs(np.arange(WIDE)+.5-WIDE/2)-WIDE/2+70, abs(np.arange(HIGH)+.5-HIGH/2)-HIGH/2+70)
    deep = 70-np.hypot(x.clip(0), y.clip(0))-np.maximum(x, y).clip(None, 0)
    step = np.arange(0, 130, 2)
    burn = np.array([np.mean([np.percentile(light[k][(deep >= s) & (deep < s+2)].mean(1), 30) for k in (2, 4, 6, 7)]) for s in step])
    glow = np.interp(deep, step+1, (burn-burn[50:].mean()).clip(0), right=0)[..., None]
    w, h = SIZE
    a, b = WIDE-2*RIM, HIGH-2*RIM
    for k, p in enumerate(light, 1):
        p = (p-1.06*glow*(1-.55*p)).clip(0)[RIM:-RIM, RIM:-RIM]
        # Made smaller by the mean of what falls on each new pixel.
        for n, m in (a, w), (b, h):
            p = np.moveaxis(p, 1, 0)
            whole = np.concatenate((np.zeros((1, *p.shape[1:])), p.cumsum(0)))
            edge = np.linspace(0, n, m+1)
            i = edge.astype(int).clip(0, n-1)
            whole = whole[i]+(edge-i)[:, None, None]*p[i]
            p = np.diff(whole, axis=0)*m/n
        (OUT/f"{k}.slide").write_bytes((255*p.clip(0, 1)**(1/2.2)+.5).astype(np.uint8).tobytes())
    # The capture begins .27 s after the film does.
    subprocess.run(["ffmpeg", "-nostdin", "-v", "error", "-y", "-i", clip, "-t", "45.87", "-vn", "-af", "adelay=270:all=1", "-ac", "1", "-ar", "48000", "-c:a", "pcm_s16le",
                    str(OUT/"said.wav")], check=True)


if __name__ == "__main__":
    main(sys.argv[1])
