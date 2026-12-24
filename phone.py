"""Make the two dedicated stereo listening mixes for the Pixel 10.

The headphone mix is the authored stereo fold-down of the six-channel score.
The phone-speaker mix reduces sub-bass the tiny transducers cannot reproduce,
adds restrained harmonic cues in its place, and protects speech-sized detail.
"""
from pathlib import Path
import numpy as np
from scipy.io import wavfile

import score

BUILD = Path("build")


def load(path, channels):
    rate, data = wavfile.read(path)
    if rate != score.SR or data.ndim != 2 or data.shape[1] != channels:
        raise RuntimeError(f"Unexpected audio in {path}: {rate} Hz, {data.shape}")
    if data.dtype == np.int16:
        scale = 32768.0
    elif data.dtype == np.int32:
        scale = float(2**31)
    else:
        raise RuntimeError(f"Unexpected PCM format in {path}: {data.dtype}")
    return data.T.astype(np.float64) / scale


def master(signal):
    """Keep the mix at the film's -16 LUFS target without hard clipping."""
    signal = np.tanh(signal * 1.12) / 1.12
    level = score.loudness(signal)
    signal *= 10 ** ((score.LOUDNESS - level) / 20)
    peak = float(np.max(np.abs(signal)))
    if peak > .89:
        signal *= .89 / peak
    if not np.isfinite(signal).all():
        raise RuntimeError("The phone mix contains non-finite samples")
    return signal


def render():
    stereo = load(BUILD / "score.wav", 2)
    six = load(BUILD / "surround.wav", 6)
    if stereo.shape[1] != six.shape[1]:
        raise RuntimeError("Stereo and 5.1 score lengths differ")

    # The headphone mix stays a true two-channel mix. Do not pre-binauralize it:
    # Android and Spatial Audio must receive the separate AAC 5.1 track instead.
    headphones = score.folded(six)
    if np.max(np.abs(headphones - stereo)) > .025:
        raise RuntimeError("The 5.1 fold-down no longer agrees with the stereo master")

    # A phone speaker cannot reproduce the deepest octave. Keep a little of it,
    # replace some of its lost perceptual weight with quiet harmonics, and retain
    # the original stereo image and transient timing.
    bass = score.low(headphones, 135)
    detail = headphones - score.low(headphones, 7200)
    speakers = headphones - .82 * bass + .24 * np.tanh(4.5 * bass) + .035 * detail

    outputs = {
        "phone-speakers.wav": master(speakers),
        "headphones.wav": master(headphones),
    }
    for name, data in outputs.items():
        wavfile.write(BUILD / name, score.SR, data.T.astype("<f4"))
        print(f"{name}: {score.loudness(data):.1f} LUFS, "
              f"{20*np.log10(max(np.max(np.abs(data)), 1e-9)):.1f} dBFS")


if __name__ == "__main__":
    render()
