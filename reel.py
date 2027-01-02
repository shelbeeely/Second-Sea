"""The 16 mm film itself, as SECOND_SEA_CAMERA=bolex SECOND_SEA_STRIP=1 draws it: read its sound back, or lay pieces of it out.

The sound is not copied from anywhere. It is the width of the clear line in the track, as the cell of a projector sees it
go by behind a slit. So it is in one channel, and what the film cannot hold is not there.
"""
import argparse
import json
from pathlib import Path
import subprocess as sp
import tempfile
import wave

import numpy as np

import film

WIDTH, PITCH, SHOWN = 15.95, 7.62, 9.65          # mm, as in src/strip.h: the film, from picture to picture, what is projected
RYAN = 1100                                      # so many pictures has the film in the bathysphere
TRACK, SCANNED, SLIT = 14.48, 1.80, .0127        # SMPTE 41: the middle of the track and how much of it is read. The slit is half a thousandth of an inch
CLEAR = .842                                     # clear film lets so much of the light through, less what black film lets through
AHEAD, RATE = 26, 48000                          # the sound runs so many pictures ahead of its own, SMPTE 233


def size(path):
    info = json.loads(sp.check_output(["ffprobe", "-v", "error", *listed(path), "-select_streams", "v", "-show_entries",
                                       "stream=width,height", "-of", "json", path]))["streams"][0]
    return info["width"], info["height"]


def listed(path):
    return ["-f", "concat", "-safe", "0"] if Path(path).suffix == ".txt" else []


def light(path):
    """How much light comes through the track, line for line down the film, from 0 to 1."""
    w, h = size(path)
    x0, x1 = (round((TRACK+s*SCANNED/2)*w/WIDTH) for s in (-1, 1))
    got = sp.Popen(["ffmpeg", "-nostdin", "-v", "error", *listed(path), "-i", path, "-vf", f"crop={x1-x0}:{h}:{x0}:0:exact=1,format=rgb24",
                    "-f", "rawvideo", "-"], stdout=sp.PIPE)
    see, rows = (np.arange(256)/255.)**2.2, []
    with got.stdout as pipe:
        while len(block := pipe.read((x1-x0)*h*3)) == (x1-x0)*h*3:
            rows.append(see[np.frombuffer(block, np.uint8)].reshape(h, -1).mean(1))
    if got.wait() or not rows:
        raise RuntimeError(f"Cannot read {path}")
    return np.concatenate(rows), h


def heard(line, h):
    """From light to sound, 48,000 to the second."""
    f = np.fft.rfftfreq(len(line), 1/(h*film.FPS))
    a = np.fft.rfft(line)*np.sinc(f*SLIT/(PITCH*film.FPS))*np.exp(-1j*np.pi*f/(h*film.FPS))         # a line is read at its middle
    a /= 1+.25*(1-np.exp(-2*(np.pi*.060*f/(PITCH*film.FPS))**2))   # Kodachrome draws fine things up to a quarter too strongly (EDGE in src/kodachrome.h)
    a *= 1/(1+(45/np.maximum(f, 1e-3))**8)**.5                 # the line opens and closes as the sound needs it, slower than one hears
    n = len(line)*RATE//(h*film.FPS)
    b = np.zeros(n//2+1, complex)
    k = min(len(a), len(b))
    b[:k] = a[:k]
    return np.fft.irfft(b, n)*n/len(line)*SCANNED/(2*.76)/.46/CLEAR     # the line is 1.52 mm at most, and .46 of that is a full swing


def hear(path, out, leader=None):
    """The sound of a piece of film. That of its first 26 pictures stands on the 26 before it: `leader`."""
    line, h = light(path)
    if leader:
        line = np.concatenate([light(leader)[0], line])
    sound = heard(line, h)
    if not leader:                                # the sound beside the first picture belongs to the 27th
        sound = np.concatenate([np.zeros(AHEAD*RATE//film.FPS), sound])[:len(sound)]
    else:                                         # what stands beside the last of them belongs to what follows
        sound = sound[:len(sound)-AHEAD*RATE//film.FPS]
    with wave.open(str(out), "wb") as f:
        f.setparams((2, 2, RATE, 0, "NONE", ""))             # the same out of both loudspeakers
        f.writeframes((np.repeat(np.clip(sound, -1, 1)[:, None], 2, 1)*32767).astype("<i2").tobytes())
    return sound


def ryan(out, width=1024):
    """The film that Ryan shows in the bathysphere, from the black before it to its last picture, with the sound that is on it (director/feature.hpp)."""
    w, h = 2*int(width*WIDTH/SHOWN/2+.5), 2*int(width*PITCH/SHOWN/2+.5)
    with tempfile.TemporaryDirectory(dir=film.BUILD) as tmp:
        pieces, sound = Path(tmp)/"pieces.mkv", Path(tmp)/"sound.wav"
        draw = sp.Popen(["build/director", "shots/arrival.json", "reel", str(-AHEAD), str(RYAN), str(width)], stdout=sp.PIPE)
        sp.run(["ffmpeg", "-nostdin", "-v", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{w}x{h}", "-framerate", str(film.FPS), "-i", "-",
                "-c:v", "utvideo", str(pieces)], stdin=draw.stdout, check=True)
        if draw.wait():
            raise RuntimeError("No film in the projector")
        hear(pieces, sound)
        sp.run(["ffmpeg", "-nostdin", "-v", "error", "-y", "-i", str(pieces), "-i", str(sound), "-vf", "scale=out_color_matrix=bt709,format=yuv420p", "-c:v", "libx264",
                "-crf", "16", "-preset", "slow", "-color_primaries", "bt709", "-color_trc", "bt709", "-colorspace", "bt709", "-c:a", "aac", "-b:a", "192k",
                "-metadata", f"comment={film.DISCLAIMER} Not for sale or monetization. {film.CREDIT}", "-movflags", "+faststart", str(out)], check=True)
    made = sp.check_output(["ffprobe", "-v", "error", "-count_packets", "-select_streams", "v", "-show_entries", "stream=nb_read_packets", "-of", "csv=p=0", str(out)])
    if int(made) != AHEAD+RYAN:
        raise RuntimeError("Pictures are missing")


def lay(path, first, count, out, strips=1):
    """Pieces of the film under each other, as they hang together, and so many such strips side by side."""
    w, h = size(path)
    many = sp.check_output(["ffmpeg", "-nostdin", "-v", "error", *listed(path), "-i", path, "-vf", f"select=between(n\\,{first}\\,{first+count-1}),format=rgb24",
                            "-fps_mode", "passthrough", "-f", "rawvideo", "-"])
    a = np.frombuffer(many, np.uint8).reshape(-1, h, w, 3)
    each, gap = len(a)//strips, w//24
    sheet = np.full((each*h, strips*w+(strips-1)*gap, 3), 236, np.uint8)
    for s in range(strips):
        sheet[:, s*(w+gap):s*(w+gap)+w] = a[s*each:(s+1)*each].reshape(-1, w, 3)
    sp.run(["ffmpeg", "-nostdin", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{sheet.shape[1]}x{sheet.shape[0]}",
            "-i", "-", "-update", "1", str(out)], input=sheet.tobytes(), check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="what", required=True)
    job = sub.add_parser("hear", help="Write down the sound that is on the film")
    job.add_argument("film"), job.add_argument("out"), job.add_argument("--leader")
    job = sub.add_parser("lay", help="Lay pieces of it out as a picture")
    job.add_argument("film"), job.add_argument("out")
    job.add_argument("--first", type=int, default=0), job.add_argument("--count", type=int, default=4), job.add_argument("--strips", type=int, default=1)
    job = sub.add_parser("ryan", help="Draw the film that runs in the projector of the bathysphere")
    job.add_argument("out"), job.add_argument("--width", type=int, default=1024)
    args = parser.parse_args()
    if args.what == "ryan":
        ryan(args.out, args.width)
    elif args.what == "hear":
        hear(args.film, args.out, leader=args.leader)
    else:
        lay(args.film, args.first, args.count, args.out, args.strips)
