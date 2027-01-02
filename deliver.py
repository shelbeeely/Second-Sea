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
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import tempfile

import film
import reel as reels
import review
from director.delivery import Cut
from director import vfr

CUT = Cut()
FRAMES = CUT.frames
AUDIO = CUT.audio

PRESETS = {"proofs": (1280, 1280), "fast": (1280, 1280),
           "master": (1920, 2560), "uhd": (3840, 3840), "all": (3840, 3840),
           "pixel24": (2424, 4848), "pixel60": (2424, 3640), "pixelvfr": (2424, 2560)}


def dimensions(width, pixel_shape=False):
    return film.picture(width, pixel_shape)
SIZES = {3840: "4K", 2560: "1440p", 1920: "1080p", 1280: "720p"}        # the films of `all`
SAMPLES = (62, 155, 222, 300, 401, 700, 1500) + tuple(CUT.departs+round(t*film.FPS) for t in (3.2, 16, 35, 54, 68)) + (FRAMES-2*film.FPS,)
BASS = 1.58
TRACKS = ("Stereo", "5.1 Surround")       # as the menu for sound shows them
PARTS = film.BUILD/"parts"
PLAN = film.BUILD/"plan.json"
if film.BOLEX:                                   # 2048 x 1536, and there is no more in 16 mm film. Each picture once, as it is developed
    PRESETS = {"proofs": (1024, 1024), "fast": (1024, 1024), "master": (2048, 2048)}
MACHINES, WORTHWHILE = 18, 240          # machines at a time, and core-seconds that justify one


# Seconds a frame takes at 1280 pixels on the machines of GitHub Actions, up to each of these frames.
# From 1030 on as measured in run 52205861770. Before that timed on another machine and scaled to it.
# The wide view opens on the split of city and storm. From 144 on it stands in the storm sea with the lighthouse, timed on another machine.
MEASURED = ((144, 13), (252, 18), (330, 9), (620, 15), (800, 11.8), (1030, 12),
            (1362, 12), (1863, 12.3), (2075, 12), (2440, 12.7), (2652, 8.2), (2885, 13.9), (3278, 11.7), (3439, 8.6),
            (3899, 14.8), (4030, 16), (4156, 14), (4279, 10))


def schedule(quality):
    return vfr.load(FRAMES) if quality == "pixelvfr" else None


def most(quality):
    """How many parts at most. The large pictures go out as many small parts that wait in one queue:
    whichever machine is free takes the next, so a slow one holds up a few minutes and not the film."""
    if PRESETS[quality][1] > 2000:
        return 250  # A matrix holds 256 jobs. Many small parts, or the slow ones run out of time.
    return 2*MACHINES          # two rounds of twenty minutes each for the fast film


def limit(quality):
    """Minutes a part may take before it is given to another machine. Most take under fifteen in the
    large sizes. One machine in a hundred or so is several times slower than the others."""
    if quality.startswith("pixel"):
        # The longest parts of `pixel60` need 75 on a usual machine, and 88 from behind the bathysphere: 250 parts are all there can be.
        return 120 if CUT.name == "follow" else 105 if quality == "pixel60" else 90
    return 45 if PRESETS[quality][1] > 3000 else 60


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


def plan(quality):
    """Contiguous parts of equal work. Only `proofs`, which has no film, draws stills."""
    if quality == "proofs":
        return ["stills"]
    cost = costs()
    timing = schedule(quality)
    if timing:
        cost = [weight*(timing.index(i+1)-timing.index(i)) for i, weight in enumerate(cost)]
    if film.BOLEX:
        # It draws all of a picture small, and then closely what its lens sees of it. Of the rooms, of Jack's swim and of what he
        # sees through the window there is only all of it, and that has to be drawn as closely (Gate::whole in src/bolex.h).
        whole = {"jack": range(252, CUT.departs+1834), "follow": range(CUT.opening, CUT.joins)}.get(CUT.name, ())
        width = PRESETS[quality][1]
        cost = [c*((min(3840, 2.7*width)/width)**2 if i in whole else 1.35) for i, c in enumerate(cost)]
    total = sum(cost)
    work = total*(PRESETS[quality][1]/960)**2
    if quality == "pixel60":
        work *= 60 / film.FPS
    count = max(1, min(most(quality), round(work/WORTHWHILE)))
    if PRESETS[quality][1] > 2000:
        # Half an hour of drawing each. A machine half as fast is still done before the limit.
        count = max(1, min(most(quality), round(work/4/1800)))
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

    with ThreadPoolExecutor(max_workers=1) as pool:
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
    out = PARTS/(f"{timing.index(first):05d}.mkv" if timing else f"{output_tick(first, rate):04d}.mkv")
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
    picture, internal_height = film.picture(internal, strip=film.STRIP)
    if pixel_shape:
        crop = f"crop={round(internal_height*2424/1080)}:{internal_height},"
    encode = ["ffmpeg", "-nostdin", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
              "-s", f"{picture}x{internal_height}", "-framerate", rate, "-i", "pipe:0",
              "-filter_complex", f"[0:v]{crop}scale={dimensions(width, pixel_shape)[0]}:{output_height}:flags=lanczos+accurate_rnd,"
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


def join(movies, pixel_shape=False, rate=film.FPS, timing=None, on_film=None):
    """Encode the finished parts in one pass, exactly as one machine would.

    `movies` has the width of each. The parts are as wide as the widest, and their
    pictures have to come out of that one unchanged. `on_film`: the same pieces of film
    uncut, edges, holes, track and all, with the sound that is on them.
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
            film.render(0, FRAMES, width, max(movies), movie, pixel=pixel_shape, input_fps=120 if timing else rate, timing=timing, score=AUDIO/"score.wav", projected=film.STRIP)
        if on_film:
            leader = PARTS/"leader.nut"
            with leader.open("wb") as out:
                black = subprocess.Popen(["build/renderer", "--leader", str(max(movies)), str(-reels.AHEAD), "0"], stdout=subprocess.PIPE)
                film.run("ffmpeg", "-nostdin", "-v", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "x".join(map(str, film.picture(max(movies)))),
                         "-framerate", film.FPS, "-i", "pipe:0", "-c:v", "utvideo", "-f", "nut", "-", stdin=black.stdout, stdout=out)
            if black.wait():
                raise RuntimeError("No leader")
            reels.hear(order, AUDIO/"optical.wav", leader=leader)
            film.render(0, FRAMES, max(movies), max(movies), on_film, score=AUDIO/"optical.wav")
    finally:
        film.RENDERER = renderer
    if list(film.frame_hashes((on_film or movies[max(movies)]).with_suffix(".frames")).values()) != hashes:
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
    expected = (*(film.picture(width, strip=film.STRIP and movie.stem.endswith("on-film")) if film.BOLEX else dimensions(width, pixel_shape)), None if timing else f"{rate}/1", count, "h264", "yuv420p", "aac", 48000, 2)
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
    if not timing and not film.BOLEX and hashes[0] != hashes[count-1]:             # no two pieces of film have the same grain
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
    on_film = folder/"The-Second-Sea-on-film.mp4" if film.STRIP and quality != "proofs" else None
    if quality == "all":
        movies = {w: folder/f"The-Second-Sea-{name}.mp4" for w, name in SIZES.items()}
    if (quality == "all" or on_film) and not joined:         # every size, and the piece of film, are made from the same lossless pictures
        shutil.rmtree(PARTS, ignore_errors=True)
        part(quality, f"0-{FRAMES}")
    movie = movies[width]
    if quality != "proofs":
        if joined or quality == "all" or on_film:
            machines = join(movies, on_film=on_film)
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
            if on_film:
                pool.submit(validate, on_film, width).result()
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
                "height": film.picture(width, strip=False)[1], "internal_width": internal, "samples": SAMPLES if quality == "proofs" else (),
                "films": [m.name for m in (*movies.values(), *homes, on_film) if m and m.exists()],
                "frames_verified": len(frames or {}), "fps": film.FPS, "parts": machines,
                "blender": baked["blender"],
                "ffmpeg": subprocess.check_output(["ffmpeg", "-version"], text=True).splitlines()[0]}
    (folder/"Render.json").write_text(json.dumps(metadata, indent=2)+"\n")
    lines = [f"{checksum(p)}  {p.relative_to(folder)}\n"
             for p in sorted(folder.rglob("*")) if p.is_file()]
    (folder/"SHA256SUMS").write_text("".join(lines))
    if os.getenv("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a") as out:
            print(f"## The Second Sea · {CUT.name} · {quality}\n\n{width} × {film.picture(width, strip=False)[1]}"
                  + ("" if frames else f" · {len(SAMPLES)} stills")+"\n", file=out)
            if frames:
                print(f"Verified {FRAMES:,} frames at 24 fps and both {FRAMES/film.FPS:g}-second streams.\n", file=out)
                for m in sorted(m for m in (*movies.values(), *homes, on_film) if m):
                    print(f"- {m.name} · {m.stat().st_size/1e6:.0f} MB · SHA-256 `{checksum(m)}`", file=out)
                print(file=out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("quality", choices=PRESETS, nargs="?", default="fast")
    step = parser.add_mutually_exclusive_group()
    step.add_argument("--plan", action="store_true", help="Print the parts to share out, as JSON")
    step.add_argument("--limit", action="store_true", help="Print the minutes a part may take")
    step.add_argument("--part", metavar="FIRST-END", help="Render one part, or `stills`")
    step.add_argument("--join", action="store_true", help="Package the parts in build/parts")
    args = parser.parse_args()
    if args.limit:
        print(limit(args.quality))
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
