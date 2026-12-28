"""Extract the eight private stills from the supplied 36692 gameplay capture."""
from pathlib import Path
import subprocess
import sys

out = Path("local-assets/projector")
out.mkdir(parents=True, exist_ok=True)
for index, time in enumerate((226,230,237,242,247,251,256,265),1):
    data = subprocess.check_output(["ffmpeg","-v","error","-ss",str(time),"-i",sys.argv[1],
                                    "-frames:v","1","-vf","scale=960:540:flags=lanczos",
                                    "-pix_fmt","rgb24","-f","rawvideo","-"])
    if len(data)!=960*540*3:
        raise ValueError(f"Cannot read slide {index} at {time}s")
    (out/f"{index}.rgb").write_bytes(data)
