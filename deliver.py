"""Create the same verified, portable render package locally and in CI.

One machine:    python3 deliver.py fast
Many machines:  python3 deliver.py fast --plan          (after one bake; prints the parts)
                python3 deliver.py fast --part 0-91     (once for each part, anywhere)
                python3 deliver.py fast --join          (with every part in build/parts)
What it will cost:  CORES=2 python3 deliver.py fast --minutes

`draft` is for every day, at a quarter of the pixels and so of the minutes. `fast` is for a film that is ready. `master` is the film at 1920. `all` renders it once at 3840 and
makes four sizes of that. Every film is an .mp4 with stereo sound and 5.1 to choose from,
and `all` has each as an .mkv for a home cinema too.

All parts must share one bake. Blender's ocean differs in the last bit from run
to run, so parts from separate bakes would not match where they meet.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
from itertools import cycle
import json
import os
from pathlib import Path
from queue import Queue
import shlex
import shutil
import subprocess
import tempfile
from threading import Thread

import film
import review
from director.delivery import Cut
from director import vfr

CUT = Cut()
FRAMES = CUT.frames
AUDIO = CUT.audio

PRESETS = {"proofs": (1280, 1280), "draft": (640, 640), "fast": (1280, 1280),
           "master": (1920, 2560), "uhd": (3840, 3840), "all": (3840, 3840),
           "pixel24": (2424, 4848), "pixel60": (2424, 3640), "pixelvfr": (2424, 2560)}


def dimensions(width, pixel_shape=False):
    return (width, round(width*1080/2424)) if pixel_shape else (width, width*816//1920)
SIZES = {3840: "4K", 2560: "1440p", 1920: "1080p", 1280: "720p"}        # the films of `all`
SAMPLES = (62, 155, 222, 300, 401, 700, 1500) + tuple(CUT.departs+round(t*film.FPS) for t in (3.2, 16, 35, 54, 68)) + (FRAMES-2*film.FPS,)
BASS = 1.58
TRACKS = ("Stereo", "5.1 Surround")       # as the menu for sound shows them
PARTS = film.BUILD/"parts"
PLAN = film.BUILD/"plan.json"
CORES = int(os.environ.get("CORES", 4))  # of one machine of GitHub Actions: 4 in a public repository, 2 in a private one
MOST = 250                              # parts. A matrix holds 256 jobs
PART = 30                               # minutes of drawing in one part. Each part costs 1.3 more to set up and to round up


# Seconds a frame takes at 1280 pixels on the machines of GitHub Actions, up to each of these frames.
# From 1030 on as measured in run 52205861770. Before that timed on another machine and scaled to it.
# The wide view opens on the split of city and storm. From 144 on it stands in the storm sea with the lighthouse, timed on another machine.
MEASURED = ((144, 13), (252, 18), (330, 9), (620, 15), (800, 11.8), (1030, 12),
            (1362, 12), (1863, 12.3), (2075, 12), (2440, 12.7), (2652, 8.2), (2885, 13.9), (3278, 11.7), (3439, 8.6),
            (3899, 14.8), (4030, 16), (4156, 14), (4279, 10))


def schedule(quality):
    return vfr.load(FRAMES) if quality == "pixelvfr" else None


def limit(quality):
    """Minutes a part may take before another machine draws it again. What was drawn by then is lost, and paid for,
    so this is for a machine that hangs. The slowest are not half as fast as the usual ones."""
    longest = max(sum(part) for part in shares(quality))/60
    return round(min(120, max(60, 2.5*longest)))


def minutes(quality):
    """What a whole run is billed for, about, without the tests. Every job is rounded up to a minute."""
    parts = shares(quality)
    longest = max(map(sum, parts))/60
    if 1.2*longest > 120:
        raise SystemExit(f"{quality} is too large for machines with {CORES} cores: one part would take {longest:.0f} minutes and is stopped after 120")
    return round(sum(map(sum, parts))/60 + 1.3*len(parts) + 11)        # 11: the bake, the package and what tidies up


def costs():
    """What each frame costs, in core-seconds at 960 pixels, by the measured times."""
    at = [0, *(end for end, _ in MEASURED)]
    assert at[-1] == FRAMES
    seconds = [each for (end, each), first in zip(MEASURED, at) for _ in range(first, end)]
    if CUT.name != "extended":
        seconds[0:144] = [11]*144                        # Jack over the city itself, some .6 of a frame of the ride
    if CUT.name == "jack":
        # The cabin and the shaft, the slides, the city from close by, and the landing. Timed on another machine and scaled.
        for first, end, each in ((252, CUT.opening, 15.5), (CUT.opening, 690, 6), (690, 1080, 1.6), (1080, CUT.departs, .3), (FRAMES-CUT.ascent, FRAMES, 3),
                                 (FRAMES-209, FRAMES, 11)):                 # the tail on the tunnel, and at rest
            seconds[first:end] = [each]*(end-first)
        city = slice(CUT.departs, FRAMES-CUT.ascent)
        seconds[city] = [1.3*each for each in seconds[city]]
    if CUT.name == "follow":
        # Behind Jack to the door and aboard, and behind the craft down the shaft.
        for first, end, each in ((252, CUT.opening, 15.5), (CUT.opening, 594, 15), (594, CUT.joins, 22)):
            seconds[first:end] = [each]*(end-first)
        seconds[CUT.joins:CUT.departs] = [11]*(CUT.departs-CUT.joins)          # the city from close by, where the wide lens waits
        # Behind the bathysphere, up to twice as dear as the wide lens. Timed in the whole render of 2026-12-28.
        first = 2284
        for end, each in ((2393, 13), (2536, 10), (2683, 19), (2782, 17), (2881, 23), (3116, 21), (3234, 15), (3379, 23),
                          (3497, 26), (3590, 31), (3683, 15), (3776, 17), (4041, 9), (FRAMES, 11.5)):
            seconds[first:end] = [each]*(end-first)
            first = end
    return [4*(960/1280)**2*each for each in seconds]


def seconds(quality):
    """What each frame of the film takes one machine, in seconds."""
    timing = schedule(quality)
    scale = (PRESETS[quality][1]/960)**2/CORES * (60/film.FPS if quality == "pixel60" else 1)
    return [scale*cost*(timing.index(i+1)-timing.index(i) if timing else 1) for i, cost in enumerate(costs())]


def shares(quality):
    """The seconds of every frame, part by part."""
    each = seconds(quality)
    if quality == "proofs":
        return [[each[i] for i in SAMPLES]]
    return [each[slice(*map(int, part.split("-")))] for part in plan(quality)]


def plan(quality):
    """Contiguous parts of equal work, half an hour each: the cheapest that a slow machine still finishes in time.
    They wait in one queue, and whichever machine is free takes the next. Only `proofs`, which has no film, draws stills."""
    if quality == "proofs":
        return ["stills"]
    cost = seconds(quality)
    total = sum(cost)
    count = max(1, min(MOST, round(total/60/PART)))
    # The smallest longest part that `count` parts can have.
    def cut(most_):
        edges, done = [0], 0
        for i, c in enumerate(cost):
            if done and done+c > most_:
                edges.append(i)
                done = 0
            done += c
        return edges
    low, high = max(max(cost), total/count), total
    for _ in range(40):
        middle = (low+high)/2
        low, high = (low, middle) if len(cut(middle)) <= count else (middle, high)
    edges = cut(high)
    return [f"{a}-{b}" for a, b in zip(edges, edges[1:]+[FRAMES])]


def blender():
    if hasattr(film, "blender_version"):
        return film.blender_version()
    return subprocess.check_output([film.BLENDER, "-v"], text=True).splitlines()[0]


def revision():
    found = subprocess.run(["git", "-c", "safe.directory=*", "rev-parse", "HEAD"], text=True, capture_output=True)
    return found.stdout.strip() if found.returncode == 0 else None


def stills(folder, width, internal, pixel_shape=False):
    """Sample frames, each from its own process, so none can lean on its neighbours."""
    folder.mkdir(parents=True, exist_ok=True)
    def draw(index):
        first = index + CUT.offset
        film.render(first, first+1, width, internal, folder/f"{index:04d}.png",
                    still=True, pixel=pixel_shape, shot=CUT.shot)

    with ThreadPoolExecutor(max_workers=workers(internal)) as pool:
        list(pool.map(draw, SAMPLES))


def output_tick(frame, rate):
    """First output sample at or after a 24 fps edit boundary, shared by adjacent jobs."""
    return (frame * rate + film.FPS - 1) // film.FPS


def part(quality, name):
    width, internal = PRESETS[quality]
    pixel_shape = quality.startswith("pixel")
    if name == "stills":
        stills(PARTS/"proofs", width, internal, pixel_shape)
        return
    first, end = map(int, name.split("-"))
    if not 0 <= first < end <= FRAMES:
        raise SystemExit("Choose a part inside the film, such as 0-91")
    PARTS.mkdir(parents=True, exist_ok=True)
    rate = 60 if quality == "pixel60" else film.FPS
    timing = schedule(quality)
    begin, until = (timing.index(n) if timing else output_tick(n, rate) for n in (first, end))
    out = PARTS/f"{begin:05d}.mkv"
    # The delivery-size pictures exactly, with the checksums film.py takes of them.
    # Encoding the film here would leave a keyframe and a dip in quality at every
    # join. Ut Video is lossless and quick to read back, which the encoder needs.
    internal_height = dimensions(internal, pixel_shape)[1]
    output_height = dimensions(width, pixel_shape)[1]
    crop = ""
    if timing:
        render = timing.raw(CUT.shot, CUT.offset, first, end, internal)
        rate = 120  # transport clock only, the MP4 muxer restores exact PTS
    elif rate == 60:
        render = ["build/director", CUT.shot, "raw60", output_tick(first+CUT.offset, rate),
                  output_tick(end+CUT.offset, rate), internal]
    else:
        render = CUT.raw(first, end, internal)
    internal_height = round(internal * 816 / 1920)
    if pixel_shape:
        crop = f"crop={round(internal_height*2424/1080)}:{internal_height},"
    encode = ["ffmpeg", "-nostdin", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
              "-s", f"{internal}x{internal_height}", "-framerate", rate, "-i", "pipe:0",
              "-filter_complex", f"[0:v]{crop}scale={width}:{output_height}:flags=lanczos+accurate_rnd,"
              "format=rgb24,split=2[scene][checks]",
              "-map", "[scene]", "-c:v", "utvideo", "-pix_fmt", "gbrp", out,
              "-map", "[checks]", "-c:v", "rawvideo", "-f", "framehash", "-hash", "sha256",
              out.with_suffix(".frames")]
    # The director draws one frame after the other and keeps one core busy with it. So every core has a director of its
    # own, and they take turns at the frames.
    jobs, size = workers(internal), internal*internal_height*3
    alone = {**os.environ, "OMP_NUM_THREADS": str(max(1, film.JOBS//jobs))}
    directors = [subprocess.Popen([*map(str, render), str(turn), str(jobs)], stdout=subprocess.PIPE, env=alone) for turn in range(jobs)]
    try:
        with subprocess.Popen([str(v) for v in encode], stdin=subprocess.PIPE) as encoder:
            drawn = 0
            for picture in pictures(directors, size):
                encoder.stdin.write(picture)
                drawn += 1
        if encoder.returncode:
            raise RuntimeError(f"The encoder exited with {encoder.returncode}")
        if drawn != until-begin:
            raise RuntimeError(f"{drawn} pictures came from the directors and not {until-begin}")
        if any([director.wait() for director in directors]):
            raise RuntimeError(f"The directors exited with {[director.returncode for director in directors]}")
    finally:
        for director in directors:
            director.kill()
            director.wait()


def pictures(directors, size):
    """Their frames in the order of the film. Each may be two ahead, so that a dear frame does not hold up the others."""
    def read(director, line):
        while len(picture := director.stdout.read(size)) == size:
            line.put(picture)
        line.put(None)
    lines = [Queue(maxsize=2) for _ in directors]
    for each in zip(directors, lines):
        Thread(target=read, args=each, daemon=True).start()
    for line in cycle(lines):
        picture = line.get()
        if picture is None:
            return
        yield picture


def workers(internal):
    """How many directors have room beside each other: each needs the city, and up to 95 bytes a pixel."""
    room = .66*os.sysconf("SC_PHYS_PAGES")*os.sysconf("SC_PAGE_SIZE")
    return max(1, min(film.JOBS, int(room/(1.2e9+95*internal*internal*816/1920))))


def part_manifest(expected):
    pieces, hashes = [], []
    for piece in sorted(PARTS.glob("*.mkv")):
        if int(piece.stem) != len(hashes):
            break
        hashes += film.frame_hashes(piece.with_suffix(".frames")).values()
        pieces.append(f"file '{piece.name}'\n")
    if len(hashes) != expected:
        raise RuntimeError(f"No part starts at frame {len(hashes)}")
    order = PARTS/"order.txt"
    order.write_text("".join(pieces))
    return order, hashes, len(pieces)


def join(movies, pixel_shape=False, rate=film.FPS, timing=None):
    """Encode the finished parts in one pass, exactly as one machine would.

    `movies` has the width of each. The parts are as wide as the widest, and their
    pictures have to come out of that one unchanged.
    """
    order, hashes, machines = part_manifest(len(timing.ticks) if timing else output_tick(FRAMES, rate))
    reel = PARTS/"reel"
    # The reel stands in for the renderer. It hands over the same raw pictures.
    reel.write_text("#!/bin/sh\nexec ffmpeg -nostdin -v error -f concat -i "
                    f"{shlex.quote(str(order.resolve()))} -fps_mode passthrough -f rawvideo -pix_fmt rgb24 -\n")
    reel.chmod(0o755)
    renderer, film.RENDERER = film.RENDERER, reel
    try:
        for width, movie in movies.items():
            film.render(0, FRAMES, width, max(movies), movie, pixel=pixel_shape, input_fps=120 if timing else rate, timing=timing, score=AUDIO/"score.wav")
    finally:
        film.RENDERER = renderer
    if list(film.frame_hashes(movies[max(movies)].with_suffix(".frames")).values()) != hashes:
        raise RuntimeError("The joined pictures differ from the rendered parts")
    return machines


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
    film.run("ffmpeg", "-nostdin", "-v", "error", "-y", "-i", movie, "-i", AUDIO/"surround.wav",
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
    film.run("ffmpeg", "-nostdin", "-v", "error", "-y", "-i", movie, "-i", AUDIO/"surround.wav",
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
    clear = fidelity(sound(movie, 1), sound(AUDIO/"surround.wav"))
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
    source, report = sound(AUDIO/"surround.wav").copy(), []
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


def validate(movie, width, pixel_shape=False, rate=film.FPS, timing=None):
    """Decode every frame and check that neither muxed stream ended early."""
    film.run("ffmpeg", "-v", "error", "-xerror", "-nostdin", "-i", movie,
             "-map", "0:v:0", "-map", "0:a:0", "-f", "null", "-")
    info = json.loads(subprocess.check_output(
        ["ffprobe", "-v", "error", "-show_streams", "-of", "json", movie]))
    video, audio = info["streams"][:2]
    count = len(timing.ticks) if timing else output_tick(FRAMES, rate)
    if timing:
        timing.verify(movie)
    expected = (width, dimensions(width, pixel_shape)[1], None if timing else f"{rate}/1", count, "h264", "yuv420p", "aac", 48000, 2)
    actual = (video["width"], video["height"], None if timing else video["avg_frame_rate"], int(video["nb_frames"]),
              video["codec_name"], video["pix_fmt"], audio["codec_name"], int(audio["sample_rate"]),
              audio["channels"])
    duration = FRAMES/film.FPS if timing else count/rate
    if expected != actual or abs(float(video["duration"])-duration) > .001 or abs(float(audio["duration"])-FRAMES/film.FPS) > .001:
        raise RuntimeError(f"Unexpected movie streams: {actual}")
    # Every frame lands on its own output tick, joins included.
    stamps = subprocess.check_output(["ffprobe", "-v", "error", "-select_streams", "v", "-show_entries",
                                      "packet=pts_time", "-of", "csv=p=0", movie], text=True).split()
    if not timing and any(abs(float(t.strip(","))*rate-i) > .01
           for i, t in enumerate(sorted(stamps, key=lambda t: float(t.strip(","))))):
        raise RuntimeError("Frames are early, late or unevenly spaced")
    hashes = film.frame_hashes(movie.with_suffix(".frames"))
    return check_frames(hashes, count, rate, timing)


def check_frames(hashes, count, rate, timing):
    # A few are black: the first of the opening and the last of the end.
    repeats = 14
    if list(hashes) != list(range(count)):
        raise RuntimeError(f"Expected {count} consecutive frame indices from zero, got {len(hashes)} indices")
    duplicates = count - len(set(hashes.values()))
    if duplicates > output_tick(repeats, 120 if timing else rate):
        raise RuntimeError(f"Too many duplicate pictures: {duplicates} of {count}")
    if not timing and hashes[0] != hashes[count-1]:
        raise RuntimeError("The black endpoints differ")
    return hashes


def assemble_pixel(folder, quality, joined=False):
    """Render the Pixel frame, make its listening mixes, then encode and verify HDR10."""
    # Keep these optional dependencies out of the distributed frame-render workers.
    import phone
    import pixel

    width, internal = PRESETS[quality]
    timing = schedule(quality)
    rate = "VFR" if timing else 24 if quality == "pixel24" else 60
    source = folder/"Pixel-10-reference.mp4"
    movie = folder/f"The-Second-Sea-Pixel-{rate}.mp4"
    if timing:
        order, expected, machines = part_manifest(len(timing.ticks))
        phone.render(AUDIO, speakers_only=True)
        pixel.encode(order, movie, film.BUILD/"phone-speakers.wav", timing=timing)
        frames = check_frames(film.frame_hashes(movie.with_suffix(".frames")), len(expected), rate, timing)
        if list(frames.values()) != expected:
            raise RuntimeError("The joined pictures differ from the rendered parts")
    else:
        if joined:
            machines = join({width: source}, pixel_shape=True, rate=rate, timing=timing)
        else:
            film.render(0, FRAMES, width, internal, source, pixel=True)
            machines = 1

        frames = validate(source, width, pixel_shape=True, rate=rate, timing=timing)
        review.sheet(source, folder/"Contact-Sheet.png", len(frames))
        phone.render(AUDIO)
        pixel.encode(source, movie, film.BUILD/"phone-speakers.wav",
                     film.BUILD/"headphones.wav", AUDIO/"surround.wav", rate, timing=timing)
        shutil.copyfile(source.with_suffix(".frames"), movie.with_suffix(".frames"))
        source.unlink()

        for name in ("score.wav", "surround.wav", "phone-speakers.wav", "headphones.wav"):
            source = (AUDIO if name in ("score.wav", "surround.wav") else film.BUILD) / name
            if source.exists():
                shutil.copyfile(source, folder/name)
    report = pixel.validate(movie, rate, FRAMES, timing=timing)
    shutil.copyfile("DISCLAIMER.md", folder/"DISCLAIMER.md")
    (folder/"Pixel-Validation.json").write_text(json.dumps(report, indent=2)+"\n")
    baked = json.loads(PLAN.read_text()) if joined else {"revision": revision(), "blender": blender()}
    metadata = {"cut": CUT.name, "revision": baked["revision"], "workflow_revision": os.getenv("GITHUB_SHA"),
                "preset": quality, "width": width, "height": dimensions(width, True)[1],
                "internal_width": internal, "fps": rate, "source_fps": rate,
                "frames_verified": len(frames), "parts": machines,
                "films": [movie.name], "hdr": "HDR10 PQ / BT.2020 / HEVC Main 10",
                "mastering_peak_nits": 2000, "blender": baked["blender"],
                "ffmpeg": subprocess.check_output(["ffmpeg", "-version"], text=True).splitlines()[0]}
    (folder/"Render.json").write_text(json.dumps(metadata, indent=2)+"\n")
    lines = [f"{checksum(p)}  {p.relative_to(folder)}\n"
             for p in sorted(folder.rglob("*")) if p.is_file()]
    (folder/"SHA256SUMS").write_text("".join(lines))
    if os.getenv("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a") as out:
            print(f"## The Second Sea · {CUT.name} · Pixel 10 · {rate} fps\n\n"
                  f"{width} × {dimensions(width, True)[1]} · HDR10 PQ · HEVC Main 10\n\n"
                  f"Verified {report['frames']:,} frames, {len(report['audio'])} audio track(s) and {FRAMES/film.FPS:.3f} seconds.\n",
                  file=out)
            print(f"- {movie.name} · {movie.stat().st_size/1e6:.0f} MB · SHA-256 "
                  f"`{checksum(movie)}`", file=out)


def assemble(folder, quality, joined=False):
    if quality.startswith("pixel"):
        return assemble_pixel(folder, quality, joined)
    width, internal = PRESETS[quality]
    frames = None
    machines = 1
    movies = {width: folder/"The-Second-Sea.mp4"}
    surround, homes = False, []
    if quality == "all":
        movies = {w: folder/f"The-Second-Sea-{name}.mp4" for w, name in SIZES.items()}
        if not joined:                                       # every size is made from the same lossless pictures
            shutil.rmtree(PARTS, ignore_errors=True)
            part(quality, f"0-{FRAMES}")
    movie = movies[width]
    if quality != "proofs":
        if joined or quality == "all":
            machines = join(movies)
        else:
            film.render(0, FRAMES, width, internal, movie)
        # The original cut has no sound for six speakers.
        if (AUDIO/"surround.wav").exists():
            surround = True
            for m in movies.values():
                choice(m)
            homes = [theatre(m) for m in movies.values()] if quality == "all" else []
        with ThreadPoolExecutor(max_workers=3) as pool:
            sheet = pool.submit(review.sheet, movies[min(movies)], folder/"Contact-Sheet.png", FRAMES)
            checked = {w: pool.submit(validate, m, w) for w, m in movies.items()}
            heard = [pool.submit(check, m) for check, made in ((validate_choice, surround), (validate_theatre, homes))
                      if made for m in movies.values()]
            frames, _ = checked[width].result(), sheet.result()
            for step in (*checked.values(), *heard):
                step.result()
    if quality == "proofs":
        if joined:
            shutil.copytree(PARTS/"proofs", folder/"proofs")
        else:
            stills(folder/"proofs", width, internal)
    for name in ("score.wav", "surround.wav"):
        source = (AUDIO if name in ("score.wav", "surround.wav") else film.BUILD) / name
        if source.exists():
            shutil.copyfile(source, folder/name)
    shutil.copyfile("DISCLAIMER.md", folder/"DISCLAIMER.md")
    baked = json.loads(PLAN.read_text()) if joined else {"revision": revision(), "blender": blender()}
    metadata = {"cut": CUT.name, "revision": baked["revision"],
                "workflow_revision": os.getenv("GITHUB_SHA"), "preset": quality, "width": width,
                "height": width*816//1920, "internal_width": internal, "samples": SAMPLES if quality == "proofs" else (),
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
            print(f"## The Second Sea · {CUT.name} · {quality}\n\n{width} × {width*816//1920}"
                  + ("" if frames else f" · {len(SAMPLES)} stills")+"\n", file=out)
            if frames:
                print(f"Verified {FRAMES:,} frames at 24 fps and both {FRAMES/film.FPS:g}-second streams.\n", file=out)
                for m in sorted((*movies.values(), *homes)):
                    print(f"- {m.name} · {m.stat().st_size/1e6:.0f} MB · SHA-256 `{checksum(m)}`", file=out)
                print(file=out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("quality", choices=PRESETS, nargs="?", default="fast")
    step = parser.add_mutually_exclusive_group()
    step.add_argument("--plan", action="store_true", help="Print the parts to share out, as JSON")
    step.add_argument("--limit", action="store_true", help="Print the minutes a part may take")
    step.add_argument("--minutes", action="store_true", help="Print about how many machine minutes a run is billed for")
    step.add_argument("--part", metavar="FIRST-END", help="Render one part, or `stills`")
    step.add_argument("--join", action="store_true", help="Package the parts in build/parts")
    args = parser.parse_args()
    if args.limit:
        print(limit(args.quality))
        return
    if args.minutes:
        print(minutes(args.quality))
        return
    if args.plan:
        parts = plan(args.quality)
        PLAN.write_text(json.dumps({"revision": revision(), "blender": blender(), "parts": parts})+"\n")
        print(json.dumps(parts))
        return
    if args.part:
        part(args.quality, args.part)
        return
    if not args.join:
        film.bake()
        if args.quality != "proofs":
            film.run("make", "director")
            PARTS.mkdir(exist_ok=True)
            if any(PARTS.iterdir()):
                raise SystemExit("Move existing build/parts before a one-machine director render")
            part(args.quality, f"0-{FRAMES}")
            PLAN.write_text(json.dumps({"revision": revision(), "blender": blender()}))
            args.join = True
    if args.quality != "proofs":
        CUT.conform(speakers_only=args.quality == "pixelvfr")
    output = film.BUILD/"delivery"
    # A failed run never mixes new files into a successful earlier package.
    with tempfile.TemporaryDirectory(dir=film.BUILD) as temp:
        folder = Path(temp)/"delivery"
        folder.mkdir()
        assemble(folder, args.quality, args.join)
        if output.exists():
            output.rename(Path(temp)/"prior")
        folder.rename(output)
    print(f"Verified package in {output}")


if __name__ == "__main__":
    main()
