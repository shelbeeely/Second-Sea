"""Encode and validate the native Pixel 10 HDR10 MP4 deliverable.

The renderer supplies the native 2424x1080 composition. FFmpeg converts its
Rec.709 SDR reference into a 10-bit PQ HDR10 signal, then HEVC encodes it.
HDR10 is static-metadata HDR; this module deliberately does not invent HDR10+
dynamic metadata.
"""
import json
from fractions import Fraction
from pathlib import Path
import subprocess

import film

DISCLAIMER = film.DISCLAIMER
CREDIT = film.CREDIT
WIDTH, HEIGHT = 2424, 1080
MASTER_DISPLAY = (
    "G(13250,34500)B(7500,3000)R(34000,16000)"
    "WP(15635,16450)L(20000000,1)"
)


def run(*args):
    subprocess.run([str(x) for x in args], check=True)


def encode(source, output, speakers, headphones=None, surround=None, rate=24, timing=None):
    if not timing and rate not in (24, 60):
        raise ValueError("Pixel delivery supports 24 or 60 fps")
    # The renderer's SDR output is Rec.709. Decode it to linear light, put its white at the
    # 2,000 nits the display is mastered for, convert primaries to BT.2020 and encode as PQ.
    video_filter = (
        "zscale=tin=bt709:pin=bt709:min=bt709:rin=limited:t=linear:p=bt709:m=gbr:r=full:npl=2000,"
        + "format=gbrpf32le,"
        + "zscale=tin=linear:pin=bt709:min=gbr:rin=full:p=2020:t=smpte2084:m=2020_ncl:r=limited:npl=2000,"
        + "format=yuv420p10le"
    )
    x265 = (
        "hdr-opt=1:repeat-headers=1:colorprim=9:transfer=16:colormatrix=9:"
        f"master-display={MASTER_DISPLAY}"
    )
    if timing:
        # Read full-range RGB straight from lossless parts. Hash the decoded
        # pixels in the same pass as the RGB to PQ conversion.
        video_filter = video_filter.replace("min=bt709:rin=limited", "min=gbr:rin=full")
        # Matroska rounds 120 Hz part boundaries to milliseconds. Rebuild
        # ordinal transport ticks before hashing and encoding. mux_args then
        # assigns the actual VFR timestamps independently of those boundaries.
        inputs = ["-f", "concat", "-i", source, "-i", speakers,
                  "-filter_complex_threads", "2", "-filter_complex",
                  f"[0:v]settb=1/120,setpts=N,split[scene][raw];[raw]format=rgb24[checks];[scene]{video_filter}[hdr]",
                  "-map", "[hdr]", "-map", "1:a:0"]
        checks = ["-map", "[checks]", "-c:v", "rawvideo", "-threads", "1",
                  "-fps_mode", "passthrough", "-f", "framehash", "-hash", "sha256",
                  Path(output).with_suffix(".frames")]
    else:
        video = next(s for s in probe(source)["streams"] if s["codec_type"] == "video")
        if video["avg_frame_rate"] != f"{rate}/1":
            raise ValueError(f"Pixel{rate} requires a native {rate} fps reference")
        inputs = ["-i", source, "-i", speakers, "-i", headphones, "-i", surround,
                  "-filter:v", video_filter, "-map", "0:v:0", "-map", "1:a:0",
                  "-map", "2:a:0", "-map", "3:a:0"]
        checks = []
    comment = f"{DISCLAIMER} Not for sale or monetization. {CREDIT}"
    run(
        "ffmpeg", "-nostdin", "-v", "error", "-xerror", "-y",
        *inputs,
        "-c:v", "libx265", "-preset", "medium", "-crf", "15",
        "-maxrate", "45M", "-bufsize", "90M", "-pix_fmt", "yuv420p10le",
        "-x265-params", x265, "-tag:v", "hvc1",
        "-color_primaries", "bt2020", "-color_trc", "smpte2084",
        "-colorspace", "bt2020nc", "-color_range", "tv",
        "-fps_mode:v", "passthrough",
        *(timing.mux_args() if timing else []),
        "-c:a:0", "flac", "-sample_fmt:a:0", "s32",
        "-bits_per_raw_sample:a:0", "24",
        "-metadata:s:a:0", "title=Phone speakers (compensated)",
        "-metadata:s:a:0", "handler_name=Phone speakers (compensated)",
        "-metadata:s:a:0", "language=eng",
        "-disposition:a:0", "default",
        *([] if timing else [
            "-c:a:1", "flac", "-sample_fmt:a:1", "s32",
            "-bits_per_raw_sample:a:1", "24",
            "-c:a:2", "aac", "-profile:a:2", "aac_low", "-b:a:2", "512k",
            "-ar:a:2", "48000",
            "-metadata:s:a:1", "title=Headphones (stereo)",
            "-metadata:s:a:1", "handler_name=Headphones (stereo)",
            "-metadata:s:a:2", "title=5.1 Surround (Spatial Audio)",
            "-metadata:s:a:2", "handler_name=5.1 Surround (Spatial Audio)",
            "-metadata:s:a:1", "language=eng",
            "-metadata:s:a:2", "language=eng",
            "-disposition:a:1", "0",
            "-disposition:a:2", "0",
        ]),
        "-metadata", "title=The Second Sea — Pixel 10 HDR",
        "-metadata", f"comment={comment}",
        "-movflags", "+faststart", output, *checks,
    )


def probe(path, *, count=True):
    raw = subprocess.check_output([
        "ffprobe", "-v", "error", *(["-count_frames"] if count else []), "-show_streams",
        "-show_format", "-of", "json", path
    ], text=True)
    return json.loads(raw)


def validate(path, rate=24, source_frames=film.FRAMES, timing=None):
    # Decode every stream, not merely the first/default audio track.
    run("ffmpeg", "-nostdin", "-v", "error", "-xerror", "-i", path,
        "-map", "0:v:0", "-map", "0:a", *(["-fps_mode:v", "passthrough", "-enc_time_base:v", "1:120"] if timing else []), "-f", "null", "-")
    info = probe(path, count=not timing)
    video = next(s for s in info["streams"] if s["codec_type"] == "video")
    audio = [s for s in info["streams"] if s["codec_type"] == "audio"]
    if timing:
        timing.verify(path)
    expected_frames = len(timing.ticks) if timing else (source_frames * rate + film.FPS - 1) // film.FPS
    actual = (
        int(video["width"]), int(video["height"]), None if timing else video["avg_frame_rate"],
        int(video.get("nb_read_frames", video.get("nb_frames", 0))),
        video["codec_name"], video["profile"], video["pix_fmt"],
        video.get("color_transfer"), video.get("color_primaries"), video.get("color_space"),
    )
    expected = (
        WIDTH, HEIGHT, None if timing else f"{rate}/1", expected_frames, "hevc", "Main 10",
        "yuv420p10le", "smpte2084", "bt2020", "bt2020nc",
    )
    if actual != expected:
        raise RuntimeError(f"Unexpected Pixel video streams: {actual}")
    tracks = 1 if timing else 3
    audio_shape = [(s["codec_name"], int(s["channels"]), int(s["sample_rate"])) for s in audio]
    if audio_shape != [("flac", 2, 48000), ("flac", 2, 48000), ("aac", 6, 48000)][:tracks]:
        raise RuntimeError(f"Unexpected Pixel audio tracks: {audio_shape}")
    titles = [s.get("tags", {}).get("title") or s.get("tags", {}).get("handler_name") for s in audio]
    if titles != ["Phone speakers (compensated)", "Headphones (stereo)", "5.1 Surround (Spatial Audio)"][:tracks]:
        raise RuntimeError(f"Unexpected Pixel audio track names: {titles}")
    if any(int(s.get("bits_per_raw_sample", 0)) != 24 for s in audio[:2]):
        raise RuntimeError("The phone and headphone FLAC tracks must be 24-bit")
    if not timing and (audio[2].get("profile") != "LC" or audio[2].get("channel_layout") not in ("5.1", "5.1(side)")):
        raise RuntimeError("The surround track must be AAC-LC in a 5.1 layout")
    if [s.get("disposition", {}).get("default", 0) for s in audio] != [1, 0, 0][:tracks]:
        raise RuntimeError("Phone speakers must be the default audio track")
    if any(abs(float(s["duration"]) - source_frames/film.FPS) > .03 for s in [video, *audio]):
        raise RuntimeError("Pixel picture and audio do not share the selected duration")
    side = video.get("side_data_list", [])
    mastering = next((s for s in side if "Mastering display metadata" in s.get("side_data_type", "")), None)
    if mastering is None:
        # Some FFmpeg versions expose HEVC mastering data only on decoded frames.
        first = json.loads(subprocess.check_output([
            "ffprobe", "-v", "error", "-select_streams", "v:0", "-read_intervals", "%+#8",
            "-show_frames", "-of", "json", path]))
        mastering = next((entry for frame in first["frames"] for entry in frame.get("side_data_list", [])
                          if entry.get("side_data_type") == "Mastering display metadata"), None)
    if mastering is None:
        raise RuntimeError("The HEVC stream is missing HDR10 mastering-display metadata")
    if abs(Fraction(mastering.get("max_luminance", 0)) - 2000) > 1:
        raise RuntimeError(f"Unexpected HDR10 mastering peak: {mastering.get('max_luminance')}")
    fmt = info["format"].get("tags", {})
    if DISCLAIMER not in fmt.get("comment", "") or CREDIT not in fmt.get("comment", ""):
        raise RuntimeError("The fan-work disclaimer or statue credit is missing")
    return {
        "width": WIDTH, "height": HEIGHT, "fps": rate, "frames": expected_frames,
        "video": "HEVC Main 10 / HDR10 PQ", "audio": audio_shape,
        "mastering_peak_nits": 2000, "duration_seconds": source_frames/film.FPS,
    }
