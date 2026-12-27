"""Optional Tk viewer for the native director's binary PPM stream."""
import json
import math
from pathlib import Path
import subprocess
import os
import time
import tkinter as tk

ROOT = Path(__file__).resolve().parents[1]


class Viewer:
    def __init__(self, path):
        self.path = path
        self.window = tk.Tk()
        self.screen = tk.Label(self.window)
        self.screen.pack()
        self.keys = set()
        self.process = None
        self.load()
        self.window.bind("<KeyPress>", lambda e: self.keys.add(e.keysym.lower()))
        self.window.bind("<KeyRelease>", lambda e: self.keys.discard(e.keysym.lower()))
        self.window.bind("<FocusOut>", lambda e: self.keys.clear())
        self.window.bind("<Button-1>", self.start_drag)
        self.window.bind("<B1-Motion>", self.drag)
        self.window.bind("<Return>", self.save)
        self.window.bind("<F5>", self.load)
        self.window.bind("<Escape>", lambda e: self.window.destroy())
        self.last = time.monotonic()
        self.window.after(1, self.tick)
        try:
            self.window.mainloop()
        finally:
            self.stop()

    def stop(self):
        if self.process:
            self.process.terminate()
            self.process.wait()

    def load(self, event=None):
        self.stop()
        self.cam = json.loads(self.path.read_text())["keys"][0].copy()
        x, y, z = [a-b for a, b in zip(self.cam["target"], self.cam["position"])]
        self.radius = math.hypot(x, y, z)
        self.yaw = math.atan2(x, -z)
        self.pitch = math.atan2(y, math.hypot(x, z))
        self.process = subprocess.Popen(
            [ROOT / "build/director", self.path, "live"],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        self.window.title("Second Sea | drag to look · WASD + QE · Enter saves · F5 reloads")

    def start_drag(self, event):
        self.anchor = event.x, event.y

    def drag(self, event):
        self.yaw += (event.x - self.anchor[0]) * .004
        self.pitch -= (event.y - self.anchor[1]) * .004
        self.pitch = min(1.565, max(-1.565, self.pitch))
        self.start_drag(event)

    def save(self, event):
        path = ROOT / "build" / f"camera-{time.time_ns()}.json"
        path.write_text(json.dumps(self.cam, indent=2) + "\n")
        self.window.title(f"Saved {path.name}")
        print(path, flush=True)

    def tick(self):
        now = time.monotonic()
        dt = min(.15, now-self.last)
        self.last = now
        def axis(a, b):
            return int(a in self.keys) - int(b in self.keys)
        speed = (100 if "shift_l" in self.keys else 22) * dt
        s, c = math.sin(self.yaw), math.cos(self.yaw)
        f = math.cos(self.pitch)
        direction = (s*f, math.sin(self.pitch), -c*f)
        for i, (d, side, up) in enumerate(zip(direction, (c, 0, s), (0, 1, 0))):
            self.cam["position"][i] += speed * (
                d * axis("w", "s") + side * axis("d", "a") + up * axis("e", "q"))
            self.cam["target"][i] = self.cam["position"][i] + d*self.radius
        self.cam["roll"] = self.cam.get("roll", 0) + 40*dt*axis("x", "z")
        self.cam["fov"] = min(140, max(10, self.cam["fov"] + 40*dt*axis("o", "i")))
        request = json.dumps({"op": "live", "camera": self.cam})
        self.process.stdin.write((request+"\n").encode())
        self.process.stdin.flush()
        stream = self.process.stdout
        header = [stream.readline() for _ in range(3)]
        if header[0] != b"P6\n":
            self.window.destroy()
            raise RuntimeError("director exited, check shot and asset paths")
        w, h = map(int, header[1].split())
        self.image = tk.PhotoImage(data=b"".join(header)+stream.read(w*h*3), format="PPM")
        if os.environ.get("SECOND_SEA_PREVIEW"):
            self.image = self.image.zoom(max(1, 960 // w))
        self.screen.configure(image=self.image)
        self.window.after(1, self.tick)


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument("shot", nargs="?", type=Path, default=Path("shots/descent.json"))
    parser.add_argument("--preview", choices=["geometry", "draft"])
    parser.add_argument("--hide-signs", action="store_true")
    args = parser.parse_args()
    if args.preview:
        os.environ["SECOND_SEA_PREVIEW"] = args.preview
    if args.hide_signs:
        os.environ["SECOND_SEA_HIDE_SIGNS"] = "1"
    Viewer(args.shot)
