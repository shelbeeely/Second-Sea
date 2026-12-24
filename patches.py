"""Pictures for the test clips that need no renderer: patches of known brightness, and lines of writing.

They go straight into PQ (SMPTE ST 2084), 16 bits over the full range, as `renderer --grade` writes its own.
Everything stays clear of the rounded corners of a phone and of the hole for its camera.
"""
import numpy as np

# Five columns of seven dots to a letter, two hex digits a column, the top dot in the lowest bit.
FONT = {c: bytes.fromhex(dots) for c, dots in zip(
    " .,:-0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ",
    ("0000000000 0060600000 0050300000 0036360000 0808080808 3E5149453E 00427F4000 4261514946 2141454B31 1814127F10 "
     "2745454539 3C4A494930 0171090503 3649494936 064949291E 7E1111117E 7F49494936 3E41414122 7F4141221C 7F49494941 "
     "7F09090901 3E4149497A 7F0808087F 00417F4100 2040413F01 7F08142241 7F40404040 7F020C027F 7F0408107F 3E4141413E "
     "7F09090906 3E4151215E 7F09192946 4649494931 01017F0101 3F4040403F 1F2040201F 3F4038403F 6314081463 0708700807 "
     "6151494543").split())}
WRITING = 20                     # nits, bright enough to read and too dim to matter beside the patches


def pq(nits):
    """The signal, from 0 to 1, for so many nits."""
    y = (np.asarray(nits, float)/1e4)**.1593017578125
    return ((.8359375+18.8515625*y)/(1+18.6875*y))**78.84375


def nits(signal):
    """And back."""
    e = np.asarray(signal, float)**(1/78.84375)
    return 1e4*(np.maximum(e-.8359375, 0)/(18.8515625-18.6875*e))**(1/.1593017578125)


def write(canvas, text, x, y, dot):
    """A line of writing with its middle at x and its top at y, every dot of it `dot` pixels wide."""
    columns = b"".join(FONT[c]+b"\0" for c in text)[:-1]
    dots = np.array([[c >> row & 1 for c in columns] for row in range(7)]).repeat(dot, 0).repeat(dot, 1)
    left = int(x-dots.shape[1]/2)
    canvas[y:y+7*dot, left:left+dots.shape[1]][dots > 0] = WRITING


def scale(width, height, values):
    """Small patches on black with their nits beneath, and under them a ramp from black to one nit."""
    canvas = np.zeros((height, width))
    dot, side, step = max(1, width//640), width*52//1000, width*88//1000
    write(canvas, "NITS", width//2, height*12//100, 2*dot)
    for i, value in enumerate(values):
        x, y = width//2+(2*i-len(values)+1)*step//2, height*30//100
        canvas[y:y+side, x-side//2:x-side//2+side] = value
        write(canvas, f"{value:,g}", x, y+side+4*dot, dot)
    # Even steps of the signal, so every step of the ten bits is as wide as the next.
    left, right, top = width//10, width*9//10, height*66//100
    canvas[top:top+height//10, left:right] = nits(np.linspace(0, pq(1), right-left))
    for value in (0, .01, .1, 1):
        write(canvas, f"{value:g}", left+(right-left)*float(pq(value)-pq(0))/float(pq(1)-pq(0)), top+height//10+4*dot, dot)
    return canvas


def card(width, height, lines):
    canvas, dot = np.zeros((height, width)), max(1, width//240)
    for i, line in enumerate(lines):
        write(canvas, line, width//2, height//2+(12*i-6*len(lines))*dot, dot)
    return canvas


def signal(canvas):
    """One grey picture as the renderer hands it over: RGB, 16 bits, little end first."""
    return np.rint(65535*pq(canvas)).astype("<u2")[:, :, None].repeat(3, 2).tobytes()


def light(canvas, scene):
    """What the renderer's --light says of each of its frames."""
    marks = (1, 5, 10, 25, 50, 75, 90, 95, 99, 99.98)
    top, mean = float(canvas.max()), float(canvas.mean())
    return {"max": top, "mean": mean, "scene": scene, "maxscl": [top]*3, "average": mean,
            "percentiles": {f"{p:g}": float(v) for p, v in zip(marks, np.percentile(canvas, marks))}}
