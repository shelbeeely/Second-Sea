"""A clip through the whole chain for the Pixel 10, and every value read back out of the file."""
import json
from pathlib import Path
import subprocess as sp
import tempfile
import unittest

import numpy as np

import pixel


def nits(code):
    """Light behind a ten-bit luma code in PQ, limited range."""
    e = np.clip((np.asarray(code, float)-64)/876, 0, 1)**(1/78.84375)
    return 10000*(np.maximum(e-.8359375, 0)/(18.8515625-18.6875*e))**(1/.1593017578125)


class Encode(unittest.TestCase):
    def test_white_grey_and_black_arrive(self):
        with tempfile.TemporaryDirectory() as folder:
            folder = Path(folder)
            # Three fields side by side: black, a grey of 18 % light, white.
            picture = np.zeros((128, 384, 3), np.uint8)
            picture[:, 128:256], picture[:, 256:] = 118, 255
            for name, channels in (("two", 2), ("six", 6)):
                sp.run(["ffmpeg", "-v", "error", "-f", "lavfi", "-i", f"anullsrc=r=48000:cl={'stereo' if channels == 2 else '5.1'}",
                        "-t", "0.5", "-c:a", "pcm_s24le", folder/f"{name}.wav"], check=True)
            for rate in (24, 60):
                out = folder/f"{rate}.mp4"
                if rate == 60:
                    with self.assertRaisesRegex(ValueError, "native 60"):
                        pixel.encode(folder/"in.mp4", out, None, None, None, rate)
                    (folder/"in.mp4").unlink()
                sp.run(["ffmpeg", "-v", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "384x128", "-r", str(rate), "-i", "-",
                        "-vf", "scale=out_color_matrix=bt709:out_range=tv", "-c:v", "libx264", "-qp", "0", "-pix_fmt", "yuv420p",
                        "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709", folder/"in.mp4"],
                       input=picture.tobytes()*(rate//2), check=True)
                pixel.encode(folder/"in.mp4", out, folder/"two.wav", folder/"two.wav", folder/"six.wav", rate)
                raw = sp.check_output(["ffmpeg", "-v", "error", "-i", out, "-map", "0:v", "-f", "rawvideo", "-pix_fmt", "yuv420p10le", "-"])
                y = np.frombuffer(raw, "<u2").reshape(-1, 128*384*3//2)[:, :128*384].reshape(-1, 128, 384)
                self.assertEqual(len(y), rate//2)                   # none is lost at the end
                black, grey, white = (nits(y[len(y)//2, 32:96, x:x+64].mean()) for x in (32, 160, 288))
                self.assertLess(black, .05)
                self.assertAlmostEqual(white, 2000, delta=80)
                self.assertTrue(250 < grey < 450, grey)
                video = json.loads(sp.check_output(["ffprobe", "-v", "error", "-show_streams", "-of", "json", out]))["streams"][0]
                self.assertEqual((video["codec_name"], video["pix_fmt"], video["color_transfer"], video["color_primaries"], video["avg_frame_rate"]),
                                 ("hevc", "yuv420p10le", "smpte2084", "bt2020", f"{rate}/1"))


if __name__ == "__main__":
    unittest.main()
