"""Run from the repo root with the private album MP3 as the only argument."""
from pathlib import Path
import subprocess
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from score import SR, smooth

raw = subprocess.check_output(["ffmpeg", "-v", "error", "-i", sys.argv[1],
                               "-map", "0:a:0", "-ar", str(SR), "-ac", "2", "-f", "f32le", "-"])
audio = np.frombuffer(raw, "<f4").reshape(-1, 2)
if not 112 * SR <= len(audio) <= 114 * SR:
    raise ValueError("Expected the 1:53 recording")
t = np.arange(110 * SR) / SR
gain = smooth(t / 3) * smooth((110 - t) / 8)
cue = audio[:len(t)] * gain[:, None]
subprocess.run(["ffmpeg", "-y", "-v", "error", "-f", "f32le", "-ar", str(SR),
                "-ac", "2", "-i", "-", "-c:a", "libopus", "-b:a", "192k",
                "-metadata", "title=Welcome to Rapture (Second Sea cue)",
                "assets/welcome.opus"], input=cue.astype("<f4").tobytes(), check=True)
