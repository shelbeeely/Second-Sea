"""Create the same verified, portable render package locally and in CI.

One machine:    python3 deliver.py fast
Many machines:  python3 deliver.py fast --plan          (after one bake; prints the parts)
                python3 deliver.py fast --part 0-91     (once for each part, anywhere)
                python3 deliver.py fast --join          (with every part in build/parts)

`fast` is for every day. `master` is the film at 1920. `all` renders it once at 3840 and
makes four sizes of that. Every film is an .mp4 with stereo sound and 5.1 to choose from,
and `all` has each as an .mkv for a home cinema too.

All parts must share one bake. Blender's ocean differs in the last bit from run
to run, so parts from separate bakes would not match where they meet.

The versions for one screen each go the same way: `tv24` and `tv60` for the television,
`pixel24` and `pixel60` for the phone, `archive` to keep, and `tv-test` and `pixel-test`,
twenty seconds to try first. They are HDR10 in HEVC, and their parts are encoded where
they are drawn. See "For one screen each" below.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction
import hashlib
import heapq
import itertools
import json
import math
import os
from pathlib import Path
import re
import shlex
import shutil
import struct
import subprocess
import sys
import tempfile
from typing import NamedTuple
import wave

import film
import inspect_film
import review

PRESETS = {"proofs": (1280, 1280), "fast": (1280, 1280),
           "master": (1920, 2560), "uhd": (3840, 3840), "all": (3840, 3840)}
SIZES = {3840: "4K", 2560: "1440p", 1920: "1080p", 1280: "720p"}        # the films of `all`
SAMPLES = tuple(n for n in (41, 148, 183, 219, 314, 415, 730, 924, 1030, 1174, 1340, 1478) if n < film.FRAMES)
BASS = 1.58
TRACKS = ("Stereo", "5.1 Surround")       # as the menu for sound shows them
PARTS = film.BUILD/"parts"
PLAN = film.BUILD/"plan.json"
MACHINES, WORTHWHILE = 18, 240          # most parts, and core-seconds that justify one


def costs():
    """Relative cost of every frame, from the points measured in film.py."""
    points = getattr(film, "COST", ((0, 1), (film.FRAMES-1, 1)))
    out = []
    for (a, x), (b, y) in zip(points, points[1:]):
        out += [x+(y-x)*(i-a)/(b-a) for i in range(a, b)]
    return out+[points[-1][1]]


def plan(quality):
    """Contiguous parts of equal work, and the stills, which are drawn separately."""
    parts = ["stills"]
    if quality != "proofs":
        cost = costs()
        total = sum(cost)
        work = total*(PRESETS[quality][1]/960)**2
        count = max(1, min(MACHINES, round(work/WORTHWHILE)))
        edges, done = [0], 0
        for i, c in enumerate(cost):
            if len(edges) < count and done+c/2 >= total*len(edges)/count:
                edges.append(i)
            done += c
        parts += [f"{a}-{b}" for a, b in zip(edges, edges[1:]+[film.FRAMES])]
    return parts


def blender():
    if hasattr(film, "blender_version"):
        return film.blender_version()
    return subprocess.check_output([film.BLENDER, "-v"], text=True).splitlines()[0]


def revision():
    found = subprocess.run(["git", "-c", "safe.directory=*", "rev-parse", "HEAD"], text=True, capture_output=True)
    return found.stdout.strip() if found.returncode == 0 else None


def stills(folder, width, internal):
    """Sample frames, each from its own process, so none can lean on its neighbours."""
    folder.mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(max_workers=min(film.JOBS, len(SAMPLES))) as pool:
        list(pool.map(lambda i: film.render(i, i+1, width, internal, folder/f"{i:04d}.png", still=True),
                      SAMPLES))


def part(quality, name):
    width, internal = PRESETS[quality]
    if name == "stills":
        stills(PARTS/"proofs", width, internal)
        return
    first, end = map(int, name.split("-"))
    if not 0 <= first < end <= film.FRAMES:
        raise SystemExit("Choose a part inside the film, such as 0-91")
    PARTS.mkdir(parents=True, exist_ok=True)
    out = PARTS/f"{first:04d}.mkv"
    # The delivery-size pictures exactly, with the checksums film.py takes of them.
    # Encoding the film here would leave a keyframe and a dip in quality at every
    # join. Ut Video is lossless and quick to read back, which the encoder needs.
    render = [film.RENDERER, film.CACHE, internal, *range(first, end)]
    encode = ["ffmpeg", "-nostdin", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
              "-s", f"{internal}x{internal*816//1920}", "-framerate", film.FPS, "-i", "pipe:0",
              "-filter_complex", f"[0:v]scale={width}:{width*816//1920}:flags=lanczos+accurate_rnd,"
              "format=rgb24,split=2[scene][checks]",
              "-map", "[scene]", "-c:v", "utvideo", "-pix_fmt", "gbrp", out,
              "-map", "[checks]", "-c:v", "rawvideo", "-f", "framehash", "-hash", "sha256",
              out.with_suffix(".frames")]
    with subprocess.Popen([str(v) for v in render], stdout=subprocess.PIPE) as renderer:
        try:
            film.run(*encode, stdin=renderer.stdout)
        finally:
            renderer.stdout.close()
    if renderer.returncode:
        raise RuntimeError(f"Renderer exited with {renderer.returncode}")


def join(movies):
    """Encode the finished parts in one pass, exactly as one machine would.

    `movies` has the width of each. The parts are as wide as the widest, and their
    pictures have to come out of that one unchanged.
    """
    pieces, hashes = [], []
    for piece in sorted(PARTS.glob("*.mkv")):
        if int(piece.stem) != len(hashes):
            break
        hashes += film.frame_hashes(piece.with_suffix(".frames")).values()
        pieces.append(f"file '{piece.name}'\n")
    if len(hashes) != film.FRAMES:
        raise RuntimeError(f"No part starts at frame {len(hashes)}")
    order, reel = PARTS/"order.txt", PARTS/"reel"
    order.write_text("".join(pieces))
    # The reel stands in for the renderer. It hands over the same raw pictures.
    reel.write_text("#!/bin/sh\nexec ffmpeg -nostdin -v error -f concat -i "
                    f"{shlex.quote(str(order.resolve()))} -fps_mode passthrough -f rawvideo -pix_fmt rgb24 -\n")
    reel.chmod(0o755)
    renderer, film.RENDERER = film.RENDERER, reel
    try:
        for width, movie in movies.items():
            film.render(0, film.FRAMES, width, max(movies), movie)
    finally:
        film.RENDERER = renderer
    if list(film.frame_hashes(movies[max(movies)].with_suffix(".frames")).values()) != hashes:
        raise RuntimeError("The joined pictures differ from the rendered parts")
    return len(pieces)


def theatre(movie):
    """The same picture with the sound for a home cinema: surround twice over, and stereo.

    Every player and receiver takes Dolby Digital, so that comes first, in 5.1. DTS follows
    at its full rate. Few players take that in an .mp4.

    FFmpeg's DTS encoder spoils the subwoofer channel: `shift_history` in its dcaenc.c
    keeps the past of the speaker on the right behind for it, so a pure tone comes back
    weak, with false ones beside it. The other five are cleaner than in Dolby Digital. So
    the DTS track is 5.0, and its front speakers have the sound of the subwoofer, `BASS`
    times: a receiver plays that channel 10 dB louder, and two speakers are 6 dB louder
    than one. It sends what is deep to the subwoofer in any case.
    """
    out = movie.with_suffix(".mkv")
    six = "pan=5.1(side)|" + "|".join(f"c{i}=c{i}" for i in range(6))
    bass = f"pan=5.0(side)|c0=c0+{BASS}*c3|c1=c1+{BASS}*c3|c2=c2|c3=c4|c4=c5"
    tracks = ("Dolby Digital 5.1", "DTS 5.0", "Stereo")
    names = [v for i, name in enumerate(tracks) for v in (f"-metadata:s:a:{i}", f"title={name}", f"-metadata:s:a:{i}", "language=eng")]
    film.run("ffmpeg", "-nostdin", "-v", "error", "-y", "-i", movie, "-i", film.BUILD/"surround.wav",
             "-filter_complex", f"[1:a]asplit=2[a][b];[a]{six}[dolby];[b]{bass}[dts]", "-map", "0:v:0", "-map", "[dolby]", "-map", "[dts]", "-map", "0:a:0",
             "-c:v", "copy", "-c:a:0", "ac3", "-b:a:0", "640k", "-c:a:1", "dca", "-strict", "-2", "-b:a:1", "1509k", "-c:a:2", "copy",
             *names, "-disposition:a:0", "default", "-disposition:a:1", "0", "-disposition:a:2", "0", "-map_metadata", "0", out)
    return out


def choice(movie):
    """Put the 5.1 mix beside the stereo one, for whoever is watching to choose.

    Stereo comes first and is the one that is on: a player without a menu for sound has
    the right one, and so has every website. Both have a name for the menu.

    The second is also what a phone needs for Spatial Audio. Android makes a room only of
    sound with more than two channels, and only of what the phone decodes itself. Every
    one has to decode AAC in 5.1. It need not know Dolby Digital or DTS, so the .mkv is no
    use there. While Spatial Audio is on, Android's own player takes this track unasked.
    The phone does the rest: it follows the head with Pixel Buds Pro and Pro 2, and with
    Pixel Buds 2a the room stands still. The mix must not be made for headphones
    beforehand, or it would be done twice.
    """
    out = movie.with_stem(movie.stem+"-both")
    six = "pan=5.1|" + "|".join(f"c{i}=c{i}" for i in range(6))     # speakers behind, not beside: AAC has a number for that
    names = [v for i, name in enumerate(TRACKS) for key in ("title", "handler_name") for v in (f"-metadata:s:a:{i}", f"{key}={name}")]
    film.run("ffmpeg", "-nostdin", "-v", "error", "-y", "-i", movie, "-i", film.BUILD/"surround.wav",
             "-filter_complex", f"[1:a]{six}[room]", "-map", "0:v:0", "-map", "0:a:0", "-map", "[room]",
             "-c:v", "copy", "-c:a:0", "copy", "-c:a:1", "aac", "-b:a:1", "512k", "-movflags", "+faststart",
             *names, "-disposition:a:0", "default", "-disposition:a:1", "0", "-map_metadata", "0", out)
    if picture(out) != picture(movie):
        raise RuntimeError("The pictures changed when the second sound track went in")
    out.replace(movie)


def checksum(path):
    with path.open("rb") as handle:
        return hashlib.file_digest(handle, "sha256").hexdigest()


def picture(movie):
    """A fingerprint of the encoded pictures, whatever file they are in."""
    return subprocess.check_output(["ffmpeg", "-v", "error", "-i", movie, "-map", "0:v:0", "-c", "copy",
                                    "-bsf:v", "h264_mp4toannexb", "-f", "md5", "-"])


def sound(path, track=0):
    """One track, decoded, as (samples, channels)."""
    import numpy as np
    count = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-select_streams", f"a:{track}",
                                                "-show_entries", "stream=channels", "-of", "json", path]))["streams"][0]["channels"]
    raw = subprocess.check_output(["ffmpeg", "-v", "error", "-xerror", "-i", path, "-map", f"0:a:{track}", "-f", "f32le", "-"])
    return np.frombuffer(raw, "<f4").reshape(-1, count)


def fidelity(copy, source):
    """How far the error of a decoded track lies under its source, in dB. The codecs start late by up to a frame."""
    import numpy as np
    n = min(len(copy), len(source))
    a, b = copy[:n], source[:n]
    size = 2*n
    lag = int(np.argmax(np.fft.irfft(np.fft.rfft(a[:, 0], size)*np.conj(np.fft.rfft(b[:, 0], size)))))
    lag = lag if lag < n else lag-size
    if abs(lag) > 2048:
        raise RuntimeError(f"A sound track is {lag} samples out of step")
    a, b = (a[lag:], b[:n-lag]) if lag >= 0 else (a[:n+lag], b[-lag:])
    return 10*np.log10(np.sum(b.astype(float)**2)/np.sum((a-b).astype(float)**2))


def tracks(movie):
    """What there is to hear in a film, and everything known about its streams."""
    info = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-show_streams", "-show_data", "-of", "json", movie]))["streams"]
    return [(s["codec_name"], s["channels"], int(s["sample_rate"]), s.get("channel_layout")) for s in info[1:]], info


def validate_choice(movie):
    """Two tracks to choose from, stereo on, and a true copy of the 5.1 mix that every phone can make a room of."""
    found, (video, pair, room) = tracks(movie)
    if found != [("aac", 2, 48000, "stereo"), ("aac", 6, 48000, "5.1")]:
        raise RuntimeError(f"Unexpected sound tracks: {found}")
    # AAC-LC, 48 kHz, layout 6: the first 13 bits a decoder reads. Any other layout has to be spelt out, and few read that.
    if room["profile"] != "LC" or "11b0" not in room["extradata"].split(":", 1)[1][:6]:
        raise RuntimeError(f"Not the plain 5.1 that every phone decodes: {room['extradata']}")
    if (pair["disposition"]["default"], room["disposition"]["default"]) != (1, 0):
        raise RuntimeError("Stereo has to be the track that is on")
    if tuple(s["tags"].get("handler_name") for s in (pair, room)) != TRACKS:
        raise RuntimeError("The menu for sound has no names")
    if pair["tags"].get("language") != room["tags"].get("language"):
        raise RuntimeError("Players would choose between the tracks by language")
    if abs(float(room["duration"])-float(video["duration"])) > .001:
        raise RuntimeError("Picture and surround differ in length")
    clear = fidelity(sound(movie, 1), sound(film.BUILD/"surround.wav"))
    if clear < 24:
        raise RuntimeError(f"The surround track is only {clear:.1f} dB from its source")
    return clear


def validate_theatre(movie):
    """The .mkv shows the very pictures of its .mp4, and each of its tracks is whole and true."""
    home = movie.with_suffix(".mkv")
    if picture(home) != picture(movie):
        raise RuntimeError(f"{home.name} and {movie.name} do not show the same pictures")
    found, info = tracks(home)
    if found != [("ac3", 6, 48000, "5.1(side)"), ("dts", 5, 48000, "5.0(side)"), ("aac", 2, 48000, "stereo")]:
        raise RuntimeError(f"Unexpected sound tracks: {found}")
    source, report = sound(film.BUILD/"surround.wav").copy(), []
    for track, least in ((0, 25), (1, 45)):
        if track == 1:                                       # as `theatre` says
            source[:, :2] += BASS*source[:, 3:4]
            source = source[:, [0, 1, 2, 4, 5]]
        heard = sound(home, track)
        if abs(len(heard)-len(source)) > 2048:
            raise RuntimeError(f"{info[track+1]['codec_name']} ends early or late")
        report.append(fidelity(heard, source))
        if report[-1] < least:
            raise RuntimeError(f"{info[track+1]['codec_name']} is only {report[-1]:.1f} dB from its source")
    return report


def validate(movie, width):
    """Decode every frame and check that neither muxed stream ended early."""
    film.run("ffmpeg", "-v", "error", "-xerror", "-nostdin", "-i", movie,
             "-map", "0:v:0", "-map", "0:a:0", "-f", "null", "-")
    info = json.loads(subprocess.check_output(
        ["ffprobe", "-v", "error", "-show_streams", "-of", "json", movie]))
    video, audio = info["streams"][:2]
    expected = (width, width*816//1920, "24/1", film.FRAMES, "h264", "yuv420p", "aac", 48000, 2)
    actual = (video["width"], video["height"], video["avg_frame_rate"], int(video["nb_frames"]),
              video["codec_name"], video["pix_fmt"], audio["codec_name"], int(audio["sample_rate"]),
              audio["channels"])
    if expected != actual or any(abs(float(s["duration"])-film.FRAMES/film.FPS) > .001 for s in (video, audio)):
        raise RuntimeError(f"Unexpected movie streams: {actual}")
    # Every frame lands on its own 24th of a second, joins included.
    stamps = subprocess.check_output(["ffprobe", "-v", "error", "-select_streams", "v", "-show_entries",
                                      "packet=pts_time", "-of", "csv=p=0", movie], text=True).split()
    if any(abs(float(t.strip(","))*film.FPS-i) > .01
           for i, t in enumerate(sorted(stamps, key=lambda t: float(t.strip(","))))):
        raise RuntimeError("Frames are early, late or unevenly spaced")
    hashes = film.frame_hashes(movie.with_suffix(".frames"))
    if list(hashes) != list(range(film.FRAMES)) or len(set(hashes.values())) < film.FRAMES-14:
        raise RuntimeError("Missing frame sequence or too many duplicate frames")
    if hashes[0] != hashes[film.FRAMES-1]:
        raise RuntimeError("The black endpoints differ")
    return hashes


def assemble(folder, quality, joined=False):
    width, internal = PRESETS[quality]
    frames = None
    manifest = None
    machines = 1
    movies = {width: folder/"The-Second-Sea.mp4"}
    surround, homes = False, []
    if quality == "all":
        movies = {w: folder/f"The-Second-Sea-{name}.mp4" for w, name in SIZES.items()}
        if not joined:                                       # every size is made from the same lossless pictures
            shutil.rmtree(PARTS, ignore_errors=True)
            part(quality, f"0-{film.FRAMES}")
    movie = movies[width]
    if quality != "proofs":
        if joined or quality == "all":
            machines = join(movies)
        else:
            film.render(0, film.FRAMES, width, internal, movie)
        # The original cut has no sound for six speakers.
        if (film.BUILD/"surround.wav").exists():
            surround = True
            for m in movies.values():
                choice(m)
            homes = [theatre(m) for m in movies.values()] if quality == "all" else []
        with ThreadPoolExecutor(max_workers=3) as pool:
            sheet = pool.submit(review.sheet, movies[min(movies)], folder/"Contact-Sheet.png")
            checked = {w: pool.submit(validate, m, w) for w, m in movies.items()}
            heard = [pool.submit(check, m) for check, made in ((validate_choice, surround), (validate_theatre, homes))
                      if made for m in movies.values()]
            frames, _ = checked[width].result(), sheet.result()
            for step in (*checked.values(), *heard):
                step.result()
        manifest = movie.with_suffix(".frames")
    proofs = folder/"proofs"
    if joined:
        shutil.copytree(PARTS/"proofs", proofs)
    else:
        stills(proofs, width, internal)
    for index in SAMPLES:
        rgb = subprocess.check_output(["ffmpeg", "-v", "error", "-i", proofs/f"{index:04d}.png",
                                       "-pix_fmt", "rgb24", "-f", "rawvideo", "-"])
        if frames is not None and hashlib.sha256(rgb).hexdigest() != frames[index]:
            raise RuntimeError(f"Independent RGB render of frame {index} differs")
    inspect_film.build(manifest)
    for name in ("Frame-Inspector.html", "score.json", "score.wav", "surround.wav"):
        if (film.BUILD/name).exists():
            shutil.copyfile(film.BUILD/name, folder/name)
    shutil.copyfile("DISCLAIMER.md", folder/"DISCLAIMER.md")
    baked = json.loads(PLAN.read_text()) if joined else {"revision": revision(), "blender": blender()}
    metadata = {"revision": baked["revision"],
                "workflow_revision": os.getenv("GITHUB_SHA"), "preset": quality, "width": width,
                "height": width*816//1920, "internal_width": internal, "samples": SAMPLES,
                "films": [m.name for m in (*movies.values(), *homes) if m.exists()],
                "frames_verified": len(frames or {}), "fps": film.FPS, "parts": machines,
                "blender": baked["blender"],
                "ffmpeg": subprocess.check_output(["ffmpeg", "-version"], text=True).splitlines()[0]}
    (folder/"Render.json").write_text(json.dumps(metadata, indent=2)+"\n")
    lines = [f"{checksum(p)}  {p.relative_to(folder)}\n"
             for p in sorted(folder.rglob("*")) if p.is_file()]
    (folder/"SHA256SUMS").write_text("".join(lines))
    if os.getenv("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a") as out:
            print(f"## The Second Sea · {quality}\n\n{width} × {width*816//1920} · "
                  f"{len(SAMPLES)} independent PNGs · 48 kHz\n", file=out)
            if frames:
                print(f"Verified {film.FRAMES:,} frames at 24 fps and both {film.FRAMES/film.FPS:g}-second streams. "
                      f"All {len(SAMPLES)} PNGs matched their pre-encode frames.\n", file=out)
                for m in sorted((*movies.values(), *homes)):
                    print(f"- {m.name} · {m.stat().st_size/1e6:.0f} MB · SHA-256 `{checksum(m)}`", file=out)
                print(file=out)


# --- For one screen each ---------------------------------------------------------------
# HDR10 for the television and for the phone, and a master to keep. The renderer hands over
# 16-bit PQ (--grade), each part is encoded on the machine that drew it, and the packing
# step puts the bitstreams end to end. Nothing is encoded twice.

class Screen(NamedTuple):
    grade: str
    shape: str                  # what --shape is told, if anything
    frame: tuple                # the size of the picture in the file
    film: tuple                 # and of the film in it; the rest is black
    nits: int                   # the brightest of the grade: mastering display and MaxCLL
    black: float                # the darkest of that display
    average: int                # MaxFALL, until `join_reel` knows the film's own
    crf: float
    peak: int                   # Mbit in any one second, or 0 for as many as it takes
    pixels: str
    suffix: str
    tracks: tuple               # title, source, codec, kbit/s: the first is the one that is on
    patches: tuple = ()         # nits, for the test clip


# Samsung does not list FLAC among the sound its televisions play from video files. If the
# test clip stays silent, swap the first two lines.
TV = Screen("tv", "", (3840, 2160), (3840, 1608), 300, .005, 150, 15, 50, "yuv420p10le", ".mkv",
            (("Soundbar (FLAC)", "soundbar", "flac", 0),
             ("Soundbar (AAC)", "soundbar", "aac", 320),
             ("Stereo", "score", "aac", 320),
             ("5.1 Dolby Digital", "surround", "ac3", 640)),
            (.05, .5, 2, 15, 40, 100, 160, 250, 300))
PIXEL = Screen("pixel", "pixel", (2424, 1080), (2424, 1080), 2000, .0005, 600, 15, 45, "yuv420p10le", ".mp4",
               (("Phone speakers", "phone", "flac", 0),
                ("Headphones", "score", "flac", 0),
                ("5.1 Surround", "surround", "aac", 512)),       # plain 5.1, for Spatial Audio: see `choice`
               (.05, .5, 2, 10, 80, 200, 500, 1200, 2000))
ARCHIVE = Screen("archive", "", (3840, 1632), (3840, 1632), 4000, .005, 1000, 7, 0, "yuv444p12le", ".mkv",
                 (("Stereo", "score", "flac", 0), ("5.1 Surround", "surround", "flac", 0)))


class Take(NamedTuple):
    """A piece of the film, in film frames. A card shows something else to its sound."""
    first: int
    end: int
    card: tuple = ()            # lines of writing, or PATCHES, which is silent
    flat: bool = False          # the phone's sound without the compensation for its speakers


class Reel(NamedTuple):
    name: str
    screen: Screen
    width: int                  # as drawn. More than the screen has is supersampling
    rate: int
    cut: tuple = (Take(0, film.FRAMES),)
    plus: bool = False          # a second copy with HDR10+


PATCHES = ("patches",)
# Around each frame at which the grade is measured: 88, 180 and 216, 330, 380, 610, 680, 1060, 1340.
MOMENTS = tuple(Take(*t) for t in ((70, 112), (174, 222), (310, 352), (362, 404), (590, 632), (660, 702),
                                   (1040, 1082), (1316, 1364)))
SPEAKERS = (Take(204, 264, ("PHONE SPEAKERS", "WITH COMPENSATION")),
            Take(204, 264, ("PHONE SPEAKERS", "WITHOUT COMPENSATION"), True))
REELS = {
    "tv24": (Reel("The-Second-Sea-TV-24fps", TV, 3840, 24),),
    "tv60": (Reel("The-Second-Sea-TV-60fps", TV, 3840, 60),),
    "pixel24": (Reel("The-Second-Sea-Pixel-24fps", PIXEL, 4848, 24),),
    "pixel60": (Reel("The-Second-Sea-Pixel-60fps", PIXEL, 3636, 60),),
    "archive": (Reel("The-Second-Sea-Archive", ARCHIVE, 3840, 24),),
    # Rain on open water, and the whale over the city: does 4K at 60 run smoothly, and which look is nicer?
    "tv-test": (Reel("The-Second-Sea-TV-Test", TV, 3840, 24, (Take(0, 96, PATCHES), *MOMENTS), True),
                Reel("The-Second-Sea-TV-Test-60fps", TV, 3840, 60, (Take(60, 120), Take(880, 940)))),
    "pixel-test": (Reel("The-Second-Sea-Pixel-Test", PIXEL, 3636, 60, (Take(0, 96, PATCHES), *MOMENTS, *SPEAKERS), True),
                   Reel("The-Second-Sea-Pixel-Test-120fps", PIXEL, 3636, 120, (Take(36, 132),))),
}

# How far the fastest things move from one film frame to the next, in units of the 1920 the picture is
# wide, from each film frame on. Measured on the finished film: the 97th percentile over the frame.
SHUTTER = ((0, 5.8), (144, 10.5), (166, 13.5), (225, 9), (243, 2.5), (252, 13), (360, 3.5), (486, 1.7), (504, 3),
           (510, 9.7), (573, 5), (588, 1), (783, 2.3), (1029, 1), (1077, 7.4), (1119, 10), (1137, 3.5), (1143, 1.3),
           (1152, .8), (1191, 2.8), (1203, 6), (1215, 9), (1227, 15), (1251, 10), (1263, 7), (1275, 4.6), (1290, 3),
           (1302, 1.9), (1320, 1.3), (1353, 1), (1377, 3), (1383, 8), (1392, 13), (1434, 8), (1443, 4), (1449, 1.6), (1455, .3))
RESTS = (1320, 1374), (1457, 1512)       # here the lens is still, and one flat picture serves a whole run of the renderer...
FLAT = 10                       # ...so its first frame costs this much more than film.COST says, which has the price of the others
CUTS = (0, 144, 252, 360, 504, 1188)    # film frames at which a new shot begins: parts never reach across one
GITHUB = 1.15                   # core-seconds there for one of film.COST; between .8 and 1.5, by the machine
ENCODE = .75                    # core-seconds to encode and to check a million pixels
SETUP, MACHINES_AT_ONCE = 45, 20        # seconds a job needs before it draws; jobs GitHub runs side by side
SHARE = 17*60*4                 # core-seconds in a part: about 17 minutes on four cores
LEAST = 24                      # pictures in a part. Each begins with a keyframe, and those are not to come thick and fast


def drawn(reel):
    """The size the renderer draws."""
    return reel.width, reel.width*(1080 if reel.screen.shape else 816)//(2424 if reel.screen.shape else 1920)


def takes(reel):
    """Every take with its first picture in the file and the one after its last."""
    at = 0
    for take in reel.cut:
        count = (take.end-take.first)*reel.rate//film.FPS
        yield at, at+count, take
        at += count


def length(reel):
    return max(end for _, end, _ in takes(reel))


def moments(reel, frame):
    """How many moments of the open shutter to average at a film frame.

    One is enough where nothing goes further than half a pixel of the finished picture while
    the shutter is open. Elsewhere they lie some 3.5 pixels apart, and four are the most.
    """
    speed = [v for first, v in SHUTTER if first <= frame][-1]
    way = speed*reel.screen.frame[0]/1920*film.FPS/reel.rate/2
    return 1 if way <= .5 else min(4, 1+math.ceil(way/3.5))


def work(reel):
    """Core-seconds on GitHub for every picture, which grow with its size and the moments. And what a part costs on top that begins with it."""
    cost, (w, h), (across, down) = costs(), drawn(reel), reel.screen.frame
    load, extra = [], []
    for at, end, take in takes(reel):
        resting = None
        for n in range(end-at):
            frame = take.first+n*film.FPS//reel.rate
            scale = GITHUB*w*h/(960*408)*(not take.card)
            rest = next((r for r in RESTS if r[0] <= frame < r[1]), None)
            flat = FLAT*scale if rest else 0
            load.append(ENCODE*across*down/1e6+scale*cost[frame]*moments(reel, frame)+flat*(rest != resting))
            extra.append(flat*(rest == resting))
            resting = rest
    return load, extra


def split(reel):
    """Many small parts, with an edge at every cut, as (first, end, core-seconds)."""
    (load, extra), parts = work(reel), []
    for at, until, take in takes(reel):
        edges = [at]
        # A stretch at rest has its own parts, unless the take has only a scrap of it.
        for c in sorted({*CUTS, *itertools.chain(*RESTS)}):
            edge = at+(c-take.first)*reel.rate//film.FPS
            if not take.card and at < edge < until and (c in CUTS or min(edge-edges[-1], until-edge) >= LEAST):
                edges.append(edge)
        for first, stop in zip(edges, [*edges[1:], until]):
            while first < stop:
                rest = extra[first]+sum(load[first:stop])
                goal, end, spent = rest/max(1, round(rest/SHARE)), first, extra[first]
                while end < stop and (spent+load[end] <= goal*1.001 or end-first < LEAST):
                    spent += load[end]
                    end += 1
                if stop-end < LEAST:
                    spent, end = rest, stop
                parts.append((first, end, spent))
                first = end
    return parts


def share(quality):
    """The names of all parts with their core-seconds, the dearest first: the queue for up to twenty machines.

    Where fewer than LEAST pictures are already more than a share, several machines draw
    them, and the packing step encodes them as one.
    """
    names = []
    for reel in REELS[quality]:
        load, extra = work(reel)
        for first, end, spent in split(reel):
            whole, count = f"{reel.rate}fps {first}-{end}", max(1, min(end-first, round(spent/SHARE)))
            edges, done = [first], 0
            for n in range(first, end):
                if done+load[n]/2 > spent*len(edges)/count and len(edges) < count:
                    edges.append(n)
                done += load[n]
            names += [(extra[a]+sum(load[a:b]), whole if b-a == end-first else f"{reel.rate}fps {a}-{b} of {first}-{end}")
                      for a, b in zip(edges, [*edges[1:], end])]
    if len(names) > 256:
        raise RuntimeError(f"{len(names)} parts are more than GitHub takes at once. Raise SHARE")
    return sorted(names, reverse=True)


def screen_part(quality, name):
    """Draw one part of a reel, and encode it here unless other machines draw the rest of it."""
    rate, first, end, *whole = map(int, re.fullmatch(r"(\d+)fps (\d+)-(\d+)(?: of (\d+)-(\d+))?", name).groups(-1))
    reel = next((r for r in REELS[quality] if r.rate == rate), None)
    if not reel or not 0 <= first < end <= length(reel):
        raise SystemExit("Choose a part that --plan has printed")
    PARTS.mkdir(parents=True, exist_ok=True)
    stem = PARTS/name.replace(" ", "_")
    record = {"rate": rate, "first": first, "end": end, "whole": whole}
    if whole[0] >= 0:
        record["light"] = draw(reel, first, end, stem.with_suffix(".mkv"))
    else:
        with tempfile.TemporaryDirectory(dir=film.BUILD) as temp:
            pictures = Path(temp)/"pictures.mkv"
            record["light"] = draw(reel, first, end, pictures)
            shutil.move(pictures.with_suffix(".frames"), stem.with_suffix(".frames"))
            record |= encode(reel, [pictures], stem.with_suffix(".mp4"), end-first)
    stem.with_suffix(".json").write_text(json.dumps(record))


def runs(reel, first, end):
    """What to draw for some pictures of a reel, in stretches for one call of the renderer: numbers at this rate, moments."""
    for at, until, take in takes(reel):
        shift = take.first*reel.rate//film.FPS-at
        for count, group in itertools.groupby(range(max(first, at)+shift, min(end, until)+shift),
                                    lambda n: 0 if take.card else moments(reel, n*film.FPS//reel.rate)):
            yield take, list(group), count


def canvas(reel):
    """The way from the drawn picture to the one in the file.

    The phone's is made smaller in linear light, as a lens would, with a filter that has nothing below
    zero: Lanczos would draw a black line round every bright light, and make some brighter than drawn.
    """
    (w, h), s = drawn(reel), reel.screen
    rows = s.film[1]*w//s.film[0]
    chain = ["setparams=range=pc:color_primaries=bt2020:color_trc=smpte2084:colorspace=gbr"]
    if rows != h:
        chain.append(f"crop={w}:{rows}:0:{(h-rows)//2}")
    if w != s.film[0]:
        chain += ["zscale=t=linear:npl=10000", "format=gbrpf32le",
                  f"zscale=w={s.film[0]}:h={s.film[1]}:f=bicubic:param_a=0:param_b=0"]
    # Ten bits are simply rounded to. The grain the grade puts on the dark is what hides the steps.
    chain += ["zscale=t=smpte2084:npl=10000:m=2020_ncl:r=limited"+(":c=topleft" if "420" in s.pixels else ""), f"format={s.pixels}"]
    if s.film != s.frame:
        chain.append(f"pad={s.frame[0]}:{s.frame[1]}:-1:-1:black")
    return ",".join([*chain, "setsar=1"])


def draw(reel, first, end, out):
    """Some pictures of a reel as the encoder gets them, without loss, and what --light says of each."""
    (w, h), s, light = drawn(reel), reel.screen, []
    command = ["ffmpeg", "-nostdin", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb48le", "-s", f"{w}x{h}",
               "-framerate", reel.rate, "-i", "pipe:0", "-filter_complex", f"[0:v]{canvas(reel)},split=2[keep][checks]",
               "-map", "[keep]", "-c:v", "ffv1", "-level", "3", "-g", "1", "-slices", "16", out,
               "-map", "[checks]", "-c:v", "rawvideo", "-f", "framehash", "-hash", "sha256", out.with_suffix(".frames")]
    lines = out.with_suffix(".light")
    with subprocess.Popen([str(v) for v in command], stdin=subprocess.PIPE) as sink:
        try:
            for take, numbers, count in runs(reel, first, end):
                if take.card:
                    import patches
                    grey = patches.scale(w, h, s.patches) if take.card == PATCHES else patches.card(w, h, take.card)
                    raw, about = patches.signal(grey), patches.light(grey, " ".join(take.card))
                    for n in numbers:
                        sink.stdin.write(raw)
                        light.append(about | {"frame": n})
                    continue
                film.run(film.RENDERER, film.CACHE, w, *(("--shape", s.shape) if s.shape else ()), "--rate", reel.rate,
                         "--shutter", count, "--grade", s.grade, "--light", lines, *numbers, stdout=sink.stdin)
                told = sorted((json.loads(row) for row in lines.read_text().splitlines()), key=lambda row: row["frame"])
                if [row["frame"] for row in told] != numbers:
                    raise RuntimeError("--light does not have one line for every frame")
                light += told
        finally:
            sink.stdin.close()
    lines.unlink(missing_ok=True)
    if sink.returncode or len(light) != end-first:
        raise RuntimeError(f"Only {len(light)} of {end-first} pictures were drawn, or they could not be kept")
    if max(row["max"] for row in light) > 1.02*s.nits:
        raise RuntimeError(f"A picture is brighter than the {s.nits} nits its file will promise")
    return light


def colour(reel):
    """The mastering display (P3 with D65) and the light in the film, in the units of the bitstream."""
    s = reel.screen
    return (13250, 34500, 7500, 3000, 34000, 16000, 15635, 16450, round(s.nits*1e4), round(s.black*1e4)), (s.nits, s.average)


def encode(reel, pictures, out, count):
    """Turn lossless pictures into a stretch of HEVC that can stand anywhere in the film, and prove that it is good.

    It begins with a keyframe and leans on nothing outside. aq-mode 3 gives the dark more data, and
    without SAO and with little deblocking its fine steps stay.
    """
    s, (display, light) = reel.screen, colour(reel)
    settings = {"log-level": 1, "info": 0, "colorprim": "bt2020", "transfer": "smpte2084", "colormatrix": "bt2020nc", "range": "limited",
                "master-display": "G({},{})B({},{})R({},{})WP({},{})L({},{})".format(*display), "max-cll": "{},{}".format(*light),
                "repeat-headers": 1, "open-gop": 0, "keyint": 2*reel.rate, "min-keyint": reel.rate, "scenecut": 0,
                "aq-mode": 3, "sao": 0, "deblock": "-2,-2"}
    if "420" in s.pixels:
        settings |= {"hdr10-opt": 1, "chromaloc": 2}
    if s.peak:
        # Both above what the Main tier of level 5.1 allows, so that every part is in the High tier.
        settings |= {"level-idc": 5.1, "high-tier": 1, "vbv-maxrate": 900*s.peak, "vbv-bufsize": 500*s.peak}
    order = out.with_suffix(".order")
    order.write_text("".join(f"file '{p.resolve()}'\n" for p in pictures))
    even = f"settb=1/{reel.rate},setpts=N"
    source = ("-f", "concat", "-safe", "0", "-i", order)
    # Should a second still be too full, a small buffer leaves no room for that.
    for buffer in (500, 90):
        if s.peak:
            settings["vbv-bufsize"] = buffer*s.peak
        film.run("ffmpeg", "-nostdin", "-v", "error", "-y", *source, "-vf", even, "-fps_mode", "passthrough", "-c:v", "libx265",
                 "-preset", "slow", "-crf", s.crf, "-color_range", "tv", "-color_primaries", "bt2020", "-color_trc", "smpte2084", "-colorspace", "bt2020nc",
                 "-x265-params", ":".join(f"{k}={v}" for k, v in settings.items()), "-tag:v", "hev1", out)
        packed = packets(out)
        # As if it met itself at the join.
        if not s.peak or fullest([p[1] for p in packed]*3, reel.rate) <= s.peak:
            break
    checks = subprocess.run([str(v) for v in (
        "ffmpeg", "-nostdin", "-v", "error", "-i", out, *source, "-filter_complex",
        f"[0:v]{even},split=2[a][b];[1:v]{even}[c];[a][c]psnr=stats_file=-[p]", "-map", "[p]", "-f", "null", "/dev/null",
        "-map", "[b]", "-f", "framehash", "-hash", "murmur3", out.with_suffix(".decoded"))], check=True, text=True, capture_output=True).stdout
    quality = [float(v) if v != "inf" else 100. for v in re.findall(r"psnr_y:(\S+)", checks)]
    turn = [round(p[0]*reel.rate) for p in packed]
    decoded = list(film.frame_hashes(out.with_suffix(".decoded")).values())
    if not len(quality) == len(decoded) == count or sorted(turn) != list(range(count)):
        raise RuntimeError(f"{out.name} does not have its {count} pictures")
    if min(quality) < 32 or sum(quality)/count < 38:
        raise RuntimeError(f"{out.name} is too far from what was drawn: {min(quality):.1f} dB at worst")
    for spare in (order, out.with_suffix(".decoded")):
        spare.unlink()
    return {"psnr": quality, "decoded": decoded, "order": turn}


def packets(movie):
    """The packets of the picture, in the order they are decoded: time, bytes, keyframe or not."""
    rows = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries",
                                               "packet=pts_time,size,flags", "-of", "json", movie]))["packets"]
    return [(float(p["pts_time"]), int(p["size"]), "K" in p["flags"]) for p in rows]


def fullest(sizes, rate):
    """Mbit in the fullest second."""
    now = most = sum(sizes[:rate])
    for a, b in zip(sizes, sizes[rate:]):
        now += b-a
        most = max(most, now)
    return most*8/1e6


def box(name, *parts):
    body = b"".join(parts)
    return struct.pack(">I4s", len(body)+8, name)+body


def units(raw):
    """The bitstream picture by picture, and the one set of parameters that all of it is decoded with."""
    heads, pictures, begun = {}, [[]], False
    for nal in re.split(rb"\x00*\x00\x00\x01", raw)[1:]:
        kind = nal[0] >> 1 & 63
        if begun and (kind in range(32, 40) or kind < 32 and nal[2] & 128):
            pictures.append([])
            begun = False
        begun |= kind < 32
        if kind in (32, 33, 34):
            if heads.setdefault(kind, nal) != nal:
                raise RuntimeError("The parts were not encoded alike: their headers differ")
        else:
            pictures[-1].append(nal)
    return heads, pictures


def carrier(raw, order, reel, light, path):
    """The pictures alone, in the plainest .mp4 there is: each at its own time, and the brightness in the header.

    FFmpeg guesses at the times of a bare bitstream, and guesses wrong when pictures lean on later
    ones. It also leaves the brightness out of the header unless it finds it in one.
    """
    heads, pictures = units(raw)
    if len(pictures) != len(order):
        raise RuntimeError(f"The parts have {len(pictures)} pictures, not {len(order)}")
    sps = heads[33].replace(b"\0\0\3", b"\0\0")
    depth, chroma = (2, 1) if "420p10" in reel.screen.pixels else (4, 3)
    config = box(b"hvcC", b"\1", sps[3:15], struct.pack(">HBBBBHBB", 0xF000, 0xFC, 0xFC | chroma, 0xF8 | depth, 0xF8 | depth, 0, 15, 3),
                 *(struct.pack(">BHH", 128 | kind, 1, len(nal))+nal for kind, nal in sorted(heads.items())))
    display, _ = colour(reel)
    entry = box(b"hvc1", bytes(6), struct.pack(">H", 1), bytes(16), struct.pack(">HHIIIH", *reel.screen.frame, 72 << 16, 72 << 16, 0, 1),
                bytes(32), struct.pack(">Hh", 24, -1), config, box(b"colr", b"nclx", struct.pack(">HHHB", 9, 16, 9, 0)),
                box(b"mdcv", struct.pack(">8H2I", *display)), box(b"clli", struct.pack(">2H", *light)))
    count, tick = len(pictures), 1000
    sizes = [sum(4+len(nal) for nal in picture) for picture in pictures]
    keys = [i+1 for i, picture in enumerate(pictures) if any(16 <= nal[0] >> 1 & 63 < 24 for nal in picture)]
    full = lambda name, *parts, flags=0: box(name, struct.pack(">I", flags), *parts)
    start = box(b"ftyp", b"isom", bytes(4), b"isomhvc1")
    table = box(b"stbl", full(b"stsd", struct.pack(">I", 1), entry), full(b"stts", struct.pack(">3I", 1, count, tick)),
                full(b"ctts", struct.pack(">I", count), *(struct.pack(">Ii", 1, (n-i)*tick) for i, n in enumerate(order)), flags=1 << 24),
                full(b"stss", struct.pack(f">{len(keys)+1}I", len(keys), *keys)), full(b"stsc", struct.pack(">4I", 1, 1, count, 1)),
                full(b"stsz", struct.pack(f">{count+2}I", 0, count, *sizes)), full(b"co64", struct.pack(">IQ", 1, len(start)+16)))
    whole = struct.pack(">I", 0x10000)+bytes(12)+struct.pack(">I", 0x10000)+bytes(12)+struct.pack(">I", 0x40000000)
    moov = box(b"moov", full(b"mvhd", bytes(8), struct.pack(">3I", reel.rate*tick, count*tick, 0x10000), struct.pack(">H", 256), bytes(10), whole, bytes(24), struct.pack(">I", 2)),
               box(b"trak", full(b"tkhd", bytes(8), struct.pack(">3I", 1, 0, count*tick), bytes(16), whole, struct.pack(">2I", *(v << 16 for v in reel.screen.frame)), flags=3),
                   box(b"mdia", full(b"mdhd", bytes(8), struct.pack(">2IHH", reel.rate*tick, count*tick, 0x55C4, 0)),
                       full(b"hdlr", bytes(4), b"vide", bytes(13)), box(b"minf", full(b"vmhd", bytes(8), flags=1),
                           box(b"dinf", full(b"dref", struct.pack(">I", 1), full(b"url ", flags=1))), table))))
    with path.open("wb") as out:
        out.write(start+struct.pack(">I4sQ", 1, b"mdat", 16+sum(sizes)))
        for picture in pictures:
            out.writelines(struct.pack(">I", len(nal))+nal for nal in picture)
        out.write(moov)


def heard(reel, source, path):
    """What is heard through a reel, from one of the mixes. Pieces cut out of the film are faded for 5 ms, or they would click."""
    import numpy as np
    mixes, pieces, edge = {}, [], np.arange(240)[:, None]/240
    for take in reel.cut:
        name = f"{source}-flat" if take.flat and source == "phone" else source
        if name not in mixes:
            mixes[name] = sound(film.BUILD/f"{name}.wav")
            if len(mixes[name]) != film.FRAMES*2000:
                raise RuntimeError(f"{name}.wav is not the sound of the whole film at 48 kHz")
        piece = mixes[name][take.first*2000:take.end*2000]*(take.card != PATCHES)
        if len(reel.cut) > 1:
            piece[:240], piece[-240:] = piece[:240]*edge, piece[-240:]*edge[::-1]
        pieces.append(piece)
    # 24 bits, which is what FLAC keeps, in the upper part of 32.
    whole = np.clip(np.rint(np.concatenate(pieces).astype(float)*2**23), -2**23, 2**23-1).astype("<i4") << 8
    with wave.open(str(path), "wb") as out:
        out.setparams((whole.shape[1], 4, 48000, 0, "NONE", None))
        out.writeframes(whole.tobytes())


def finish(reel, pictures, movie, temp):
    """Put the sound to the pictures: every track with its name in the menu, and the first one on."""
    s, command, names = reel.screen, ["ffmpeg", "-nostdin", "-v", "error", "-y", "-i", pictures], []
    graph, maps, codecs = [], [], []
    for i, (title, source, codec, rate) in enumerate(s.tracks):
        wav = temp/f"{source}.wav"
        if not wav.exists():
            heard(reel, source, wav)
        command += ["-i", wav]
        if source == "surround":                             # as `choice` and `theatre` have it
            graph.append(f"[{i+1}:a]pan={'5.1(side)' if codec == 'ac3' else '5.1'}|"+"|".join(f"c{n}=c{n}" for n in range(6))+f"[a{i}]")
        maps += ["-map", f"[a{i}]" if source == "surround" else f"{i+1}:a"]
        codecs += [f"-c:a:{i}", codec]+([f"-b:a:{i}", f"{rate}k"] if rate else [f"-sample_fmt:a:{i}", "s32", f"-bits_per_raw_sample:a:{i}", 24])
        names += [f"-metadata:s:a:{i}", f"title={title}", f"-metadata:s:a:{i}", f"handler_name={title}", f"-metadata:s:a:{i}", "language=eng",
                  f"-disposition:a:{i}", "0" if i else "default"]
    film.run(*command, *(["-filter_complex", ";".join(graph)] if graph else []), "-map", "0:v:0", *maps, "-c:v", "copy", "-disposition:v:0", "default", *codecs, *names,
             *(("-tag:v", "hvc1", "-movflags", "+faststart", "-strict", "-2") if s.suffix == ".mp4" else ()),
             "-metadata", "title=The Second Sea", "-metadata", f"comment={film.DISCLAIMER} Not for sale or monetization. {film.CREDIT}", movie)


def dynamic(light):
    """HDR10+ in Samsung's JSON, for hdr10plus_tool: profile A, one set of figures for each scene.

    SMPTE ST 2094-40:2020, 8.3 to 8.5. Everything is in tenths of a nit. The list of percentiles has
    three oddities: the second and the third are not percentiles but always 0 and 255, and the last
    one says 99 and means 99.98.
    """
    entries, starts, marks = [], [], (1, 5, 10, 25, 50, 75, 90, 95, 99)
    for number, (_, group) in enumerate(itertools.groupby(light, lambda row: row["scene"])):
        rows = list(group)
        tenths = lambda v: min(100000, max(0, round(v*10)))
        mean = lambda pick: tenths(sum(map(pick, rows))/len(rows))
        values = [mean(lambda row: row["percentiles"][str(p)]) for p in marks]
        values[1:3], values[8] = (0, 255), tenths(max(row["percentiles"]["99.98"] for row in rows))
        about = {"AverageRGB": mean(lambda row: row["average"]),
                 "LuminanceDistributions": {"DistributionIndex": list(marks), "DistributionValues": values},
                 "MaxScl": [tenths(max(row["maxscl"][k] for row in rows)) for k in range(3)]}
        starts.append(len(entries))
        entries += [{"LuminanceParameters": about, "NumberOfWindows": 1, "TargetedSystemDisplayMaximumLuminance": 0,
                     "SceneFrameIndex": n, "SceneId": number, "SequenceFrameIndex": starts[-1]+n} for n in range(len(rows))]
    lengths = [b-a for a, b in zip(starts, [*starts[1:], len(entries)])]
    return {"JSONInfo": {"HDR10plusProfile": "A", "Version": "1.0"}, "SceneInfo": entries,
            "SceneInfoSummary": {"SceneFirstFrameIndex": starts, "SceneFrameNumbers": lengths},
            "ToolInfo": {"Tool": "deliver.py", "Version": "1.0"}}


def with_plus(tool, raw, light, temp):
    """The bitstream with HDR10+ in front of every picture, read back by the same tool."""
    source, data, out, back = (temp/f"plus.{e}" for e in ("hevc", "json", "out.hevc", "back.json"))
    source.write_bytes(raw)
    wanted = dynamic(light)
    data.write_text(json.dumps(wanted))
    film.run(tool, "inject", "-i", source, "-j", data, "-o", out, stdout=subprocess.DEVNULL)
    film.run(tool, "extract", out, "-o", back, stdout=subprocess.DEVNULL)
    told = [[row["LuminanceParameters"] for row in made["SceneInfo"]] for made in (wanted, json.loads(back.read_text()))]
    if told[0] != told[1]:
        raise RuntimeError("The HDR10+ figures did not come back as they went in")
    return out.read_bytes()


def expect(what, found, wanted):
    if found != wanted:
        raise RuntimeError(f"Unexpected {what}: {found} instead of {wanted}")


def validate_screen(reel, movie, light, decoded, starts, temp, plus=False):
    """Read back everything the file promises, and hold every picture and every track against its source."""
    import numpy as np
    s, count = reel.screen, length(reel)
    info = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-show_streams", "-show_data", "-of", "json", movie]))["streams"]
    first = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-select_streams", "v:0", "-read_intervals", "%+#1",
                                                "-show_frames", "-of", "json", movie]))["frames"][0]
    video, sounds = info[0], info[1:]
    expect("picture", (video["codec_name"], video["width"], video["height"], video["pix_fmt"], Fraction(video["avg_frame_rate"])),
           ("hevc", *s.frame, s.pixels, reel.rate))
    expect("tag", video["codec_tag_string"] == "hvc1", s.suffix == ".mp4")
    expect("colours", tuple(video.get(k) for k in ("color_range", "color_space", "color_transfer", "color_primaries")), ("tv", "bt2020nc", "smpte2084", "bt2020"))
    config = bytes.fromhex("".join(row.split(": ", 1)[1][:39] for row in video["extradata"].strip().splitlines()).replace(" ", ""))
    if "420" in s.pixels:
        expect("place of the colours", video.get("chroma_location"), "topleft")
        expect("profile, tier and level", (video["profile"], config[1] & 31, config[1] >> 5 & 1, video["level"]), ("Main 10", 2, 1, 153))
    else:
        expect("profile (Main 4:4:4 12)", (config[1] & 31, config[6] & 15, config[7] >> 3), (4, 8, 1))
    display, _ = colour(reel)
    sides = ("green_x", "green_y", "blue_x", "blue_y", "red_x", "red_y", "white_point_x", "white_point_y", "max_luminance", "min_luminance")
    # Once in the header of the file, for players, and once in the bitstream, for screens.
    for where, data in (("header", video.get("side_data_list", [])), ("bitstream", first.get("side_data_list", []))):
        told = {d["side_data_type"]: d for d in data}
        found = told.get("Mastering display metadata", {})
        expect(f"mastering display in the {where}", tuple(float(Fraction(found.get(k, "0"))) for k in sides),
               tuple(v/(50000 if i < 8 else 10000) for i, v in enumerate(display)))
        found = told.get("Content light level metadata", {})
        expect(f"light in the {where}", (found.get("max_content"), found.get("max_average")), light)
        if where == "bitstream":
            expect("HDR10+", any("2094-40" in name for name in told), plus)
    packed = packets(movie)
    expect("number of pictures", len(packed), count)
    times = sorted(p[0] for p in packed)
    if any(abs(t*reel.rate-i) > .05 for i, t in enumerate(times)):
        raise RuntimeError("Pictures are early, late or unevenly spaced")
    if not all(packed[n][2] for n in starts):
        raise RuntimeError("A part does not begin with a keyframe")
    peak = fullest([p[1] for p in packed], reel.rate)
    if s.peak and peak > s.peak:
        raise RuntimeError(f"One second has {peak:.1f} Mbit. The screen is promised at most {s.peak}")
    seen = temp/"seen.frames"
    film.run("ffmpeg", "-nostdin", "-v", "error", "-xerror", "-y", "-i", movie, "-map", "0:v:0", "-fps_mode", "passthrough", "-f", "framehash", "-hash", "murmur3", seen)
    if [row.split(",")[-1].strip() for row in seen.read_text().splitlines() if row.strip() and row[0] != "#"] != decoded:
        raise RuntimeError("The pictures are not those that were encoded part by part")
    expect("number of tracks", len(sounds), len(s.tracks))
    clear = {}
    for i, (track, (title, source, codec, rate)) in enumerate(zip(sounds, s.tracks)):
        six = source == "surround"
        expect(f"track {i+1}", (track["codec_name"], track["channels"], track["sample_rate"], track.get("channel_layout"), track["disposition"]["default"],
                                track["tags"].get("title" if s.suffix == ".mkv" else "handler_name"), track["tags"].get("language")),
               (codec, 6 if six else 2, "48000", ("5.1(side)" if codec == "ac3" else "5.1") if six else "stereo", int(not i), title, "eng"))
        a, b = sound(movie, i), sound(temp/f"{source}.wav")
        if abs(len(a)-count*48000/reel.rate) > 2048:
            raise RuntimeError(f"{title} ends early or late")
        if codec == "flac":
            expect(f"bits of {title}", track["bits_per_raw_sample"], "24")
            if not np.array_equal(a, b):
                raise RuntimeError(f"{title} lost something")
            clear[title] = "lossless"
        else:
            clear[title] = float(round(fidelity(a, b), 1))
            if clear[title] < 24:
                raise RuntimeError(f"{title} is only {clear[title]} dB from its source")
    return {"peak_mbit": round(peak, 1), "average_mbit": round(sum(p[1] for p in packed)*8e-6*reel.rate/count, 1), "sound": clear}


def dips(quality, edges):
    """How much worse the four pictures around each edge are than the twenty about them, in dB: the worst, and on average."""
    found = [0.]
    for n in edges:
        near, far = quality[n-2:n+2], quality[max(0, n-12):n-2]+quality[n+2:n+12]
        found.append(sum(far)/len(far)-sum(near)/len(near))
    return round(max(found), 2), round(sum(found)/max(1, len(found)-1), 2)


def join_reel(reel, folder, temp):
    """One film from its parts, which stay as they were encoded."""
    records = [(json.loads(p.read_text()), p) for p in sorted(PARTS.glob(f"{reel.rate}fps_*.json"))]
    done = [(r, p) for r, p in records if r["whole"][0] < 0]
    # What several machines have drawn is encoded here, in one go.
    for whole in {tuple(r["whole"]) for r, _ in records if r["whole"][0] >= 0}:
        pieces = sorted(((r, p) for r, p in records if tuple(r["whole"]) == whole), key=lambda v: v[0]["first"])
        if [whole[0], *(r["end"] for r, _ in pieces)] != [*(r["first"] for r, _ in pieces), whole[1]]:
            raise RuntimeError(f"Not everything of {whole[0]}-{whole[1]} was drawn")
        stem = temp/f"{whole[0]}"
        made = {"first": whole[0], "end": whole[1], "light": [row for r, _ in pieces for row in r["light"]]}
        made |= encode(reel, [p.with_suffix(".mkv") for _, p in pieces], stem.with_suffix(".mp4"), whole[1]-whole[0])
        done.append((made, stem.with_suffix(".json")))
    done.sort(key=lambda v: v[0]["first"])
    if [0, *(r["end"] for r, _ in done)] != [*(r["first"] for r, _ in done), length(reel)]:
        raise RuntimeError(f"The parts of {reel.name} do not follow one another: {[(r['first'], r['end']) for r, _ in done]}")
    gather = lambda key: [v for r, _ in done for v in r[key]]
    order = [r["first"]+n for r, _ in done for n in r["order"]]
    raw = b"".join(subprocess.check_output(["ffmpeg", "-v", "error", "-i", p.with_suffix(".mp4"), "-c:v", "copy", "-f", "hevc", "-"]) for _, p in done)
    # No part could know the film's own average, so each has the same guess. The true one goes in here.
    light = gather("light")
    message = lambda average: b"\0\0\1\x4e\1\x90\4"+struct.pack(">2H", reel.screen.nits, average)
    true = reel.screen.nits, max(1, math.ceil(max(row["mean"] for row in light)))
    if raw.count(message(reel.screen.average)) < len(done):
        raise RuntimeError("A part does not say how bright it is")
    raw = raw.replace(message(reel.screen.average), message(true[1]))
    psnr, movie = gather("psnr"), folder/(reel.name+reel.screen.suffix)
    carrier(raw, order, reel, true, temp/"pictures.mp4")
    finish(reel, temp/"pictures.mp4", movie, temp)
    starts = [r["first"] for r, _ in done]
    about = validate_screen(reel, movie, true, gather("decoded"), starts, temp)
    cuts = {at for at, _, _ in takes(reel)} | {at+(c-t.first)*reel.rate//film.FPS for at, _, t in takes(reel) for c in CUTS if not t.card}
    about |= {"pictures": len(order), "fps": reel.rate, "drawn": drawn(reel), "size": reel.screen.frame, "parts": len(done), "MaxCLL": true[0],
              "MaxFALL": true[1], "brightest": round(max(row["max"] for row in light), 1), "psnr": round(sum(psnr)/len(psnr), 1),
              "worst_psnr": round(min(psnr), 1), "dips_at_joins": dips(psnr, [n for n in starts if n not in cuts])}
    # One line a picture, as it was before encoding: in the order of the film, whoever drew it.
    drew = sorted((r["first"], p.with_suffix(".frames")) for r, p in records)
    hashes = [v for _, p in drew for v in film.frame_hashes(p).values()]
    expect("number of fingerprints", len(hashes), len(order))
    (folder/f"{reel.name}.frames").write_text("".join(f"0, {n}, {n}, 1, 0, {v}\n" for n, v in enumerate(hashes)))
    films = {movie.name: about}
    tool = reel.plus and shutil.which(os.getenv("HDR10PLUS_TOOL", "hdr10plus_tool"))
    if tool:
        second = movie.with_stem(movie.stem+"-HDR10plus")
        carrier(with_plus(tool, raw, light, temp), order, reel, true, temp/"plus.mp4")
        finish(reel, temp/"plus.mp4", second, temp)
        films[second.name] = about | validate_screen(reel, second, true, gather("decoded"), starts, temp, True)
    elif reel.plus:
        print(f"::warning::There is no hdr10plus_tool, so there is no copy of {reel.name} with HDR10+. The HDR10 file is complete.")
    return films


def prepare(quality):
    """Everything a machine needs that only this one can make: the mixes for one screen's speakers. And a word from the renderer."""
    reel = REELS[quality][0]
    done = subprocess.run([str(v) for v in (film.RENDERER, film.CACHE, 160, *(("--shape", reel.screen.shape) if reel.screen.shape else ()), "--rate", reel.rate,
                                            "--shutter", 2, "--grade", reel.screen.grade, "--light", os.devnull, 60)], capture_output=True)
    if done.returncode or len(done.stdout) != 160*drawn(reel._replace(width=160))[1]*6:
        raise SystemExit(f"This renderer cannot draw {quality}: {done.stderr.decode()[-300:].strip()}")
    wanted = {source for reel in REELS[quality] for _, source, _, _ in reel.screen.tracks}
    # `phone.py` has one name for both of its mixes, so the plain one is moved aside.
    for source, script, options, out in (("soundbar", "soundbar.py", (), "soundbar.wav"), ("phone", "phone.py", ("--flat",), "phone-flat.wav"),
                                         ("phone", "phone.py", (), "phone.wav")):
        made = film.BUILD/out
        if source not in wanted or made.exists() and not (Path(script).exists() and film.newer(made, script, film.BUILD/"surround.wav")):
            continue
        film.run(sys.executable, script, *options, stdout=sys.stderr)
        if options:
            (film.BUILD/f"{source}.wav").rename(made)


def clock(queue, machines=MACHINES_AT_ONCE):
    """Seconds until the last part is done, when every free machine of four cores takes the next."""
    free = [0]*machines
    for spent, _ in queue:
        heapq.heapreplace(free, free[0]+spent/4+SETUP)
    return max(free)


def plan_screen(quality):
    """The parts in the order of the queue, and a word on how long they will take."""
    prepare(quality)
    queue = share(quality)
    about = (f"{quality}: {len(queue)} parts, about {sum(spent for spent, _ in queue)/3600:.0f} core-hours. "
             f"The longest takes some {queue[0][0]/240:.0f} minutes, all of them {clock(queue)/3600:.1f} hours on {MACHINES_AT_ONCE} machines.")
    print(about, file=sys.stderr)
    if os.getenv("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a") as out:
            print(about, file=out)
    return [name for _, name in queue]


def assemble_screens(folder, quality):
    """The package of the files for one screen each."""
    films = {}
    for reel in REELS[quality]:
        with tempfile.TemporaryDirectory(dir=film.BUILD) as temp:
            films |= join_reel(reel, folder, Path(temp))
    shutil.copyfile("DISCLAIMER.md", folder/"DISCLAIMER.md")
    baked = json.loads(PLAN.read_text())
    metadata = {"revision": baked["revision"], "workflow_revision": os.getenv("GITHUB_SHA"), "preset": quality, "films": films,
                "parts": len(baked["parts"]), "blender": baked["blender"], "ffmpeg": subprocess.check_output(["ffmpeg", "-version"], text=True).splitlines()[0]}
    (folder/"Render.json").write_text(json.dumps(metadata, indent=2)+"\n")
    (folder/"SHA256SUMS").write_text("".join(f"{checksum(p)}  {p.name}\n" for p in sorted(folder.iterdir())))
    if os.getenv("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a") as out:
            print(f"## The Second Sea · {quality}\n", file=out)
            for name, about in films.items():
                print(f"- {name} · {(folder/name).stat().st_size/1e6:.0f} MB · SHA-256 `{checksum(folder/name)}`\n  "
                      + " · ".join(f"{k} {v}" for k, v in about.items()), file=out)
            print(file=out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("quality", choices=[*PRESETS, *REELS], nargs="?", default="fast")
    step = parser.add_mutually_exclusive_group()
    step.add_argument("--plan", action="store_true", help="Print the parts to share out, as JSON")
    step.add_argument("--part", metavar="FIRST-END", help="Render one part that --plan printed")
    step.add_argument("--join", action="store_true", help="Package the parts in build/parts")
    args = parser.parse_args()
    screen = args.quality in REELS

    def planned():
        parts = (plan_screen if screen else plan)(args.quality)
        PLAN.write_text(json.dumps({"revision": revision(), "blender": blender(), "parts": parts})+"\n")
        return parts
    if args.plan:
        parts = planned()
        print(json.dumps(parts))
        return
    if args.part:
        (screen_part if screen else part)(args.quality, args.part)
        return
    if not args.join:
        film.bake()
        if screen:
            shutil.rmtree(PARTS, ignore_errors=True)
            for name in planned():
                screen_part(args.quality, name)
    output = film.BUILD/"delivery"
    # A failed run never mixes new files into a successful earlier package.
    with tempfile.TemporaryDirectory(dir=film.BUILD) as temp:
        folder = Path(temp)/"delivery"
        folder.mkdir()
        if screen:
            assemble_screens(folder, args.quality)
        else:
            assemble(folder, args.quality, args.join)
        if output.exists():
            output.rename(Path(temp)/"prior")
        folder.rename(output)
    print(f"Verified package in {output}")


if __name__ == "__main__":
    main()
