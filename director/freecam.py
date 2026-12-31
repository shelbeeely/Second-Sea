"""Optional Tk viewer for the native director's binary PPM stream.

With the film's own ride it is the director's chair: the film runs, and at any moment the menu Eyes, or Tab, changes whose
eyes these are. Only the lens changes, the world goes on. To fly or drag is to leave them, from the place where they are."""
import json
import math
from pathlib import Path
import subprocess
import os
import time
import tkinter as tk

ROOT = Path(__file__).resolve().parents[1]
FREE = "free"


class Viewer:
    def __init__(self, path):
        self.path = path
        self.window = tk.Tk()
        self.screen = tk.Label(self.window)
        self.screen.pack()
        self.keys = set()
        self.process = None
        self.eyes, self.time, self.runs, self.cuts = tk.StringVar(value=FREE), tk.DoubleVar(), False, []
        self.everyone = self.begins = None
        self.load()
        if self.everyone:
            self.chair()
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
        self.aim()
        self.process = subprocess.Popen(
            [ROOT / "build/director", self.path, "live"],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        self.window.title("Second Sea | drag to look · WASD + QE · Enter saves · F5 reloads")
        shot = json.loads(self.path.read_text())
        ride = shot.get("production", {}).get("ride", {})
        if "boarding" in ride:
            boarding = ride["boarding"]
            self.begins = boarding["wideStart"]/24 + boarding["duration"]          # the director's time is 0 there
            self.lasts = self.begins + shot["keys"][-1]["time"] + ride["ascent"]["seconds"]
            self.everyone = self.ask({"op": "povs"})["povs"]

    def ask(self, request):
        """What the director says to one question, in a session of its own."""
        said = subprocess.run([ROOT / "build/director", self.path, "session"], input=json.dumps(request)+"\n",
                              text=True, stdout=subprocess.PIPE, check=True).stdout
        return json.loads(said)

    def chair(self):
        menu = tk.Menu(self.window)
        eyes = tk.Menu(menu, tearoff=False)
        for who in (*self.everyone, FREE):
            eyes.add_radiobutton(label=who.capitalize(), variable=self.eyes, value=who, command=lambda who=who: self.look(who))
        menu.add_cascade(label="Eyes", menu=eyes)
        self.window.config(menu=menu)
        tk.Scale(self.window, variable=self.time, from_=0, to=self.lasts-1/24, resolution=1/24, orient="horizontal", takefocus=0,
                 label="Second of the film").pack(fill="x")
        self.window.bind("<space>", lambda e: setattr(self, "runs", not self.runs))
        self.window.bind("<Tab>", lambda e: self.turn(1))
        self.window.bind("<BackSpace>", lambda e: self.turn(-1))
        self.time.set(self.begins)
        self.look(self.everyone[0])

    def turn(self, step):
        who = self.eyes.get()
        k = self.everyone.index(who)+step if who in self.everyone else 0
        self.look(self.everyone[k % len(self.everyone)])
        return "break"

    def look(self, who):
        """Through these eyes from now on. What is chosen is written down as a cut that film.py can draw."""
        self.eyes.set(who)
        self.window.title(f"Second Sea | {who} · Tab for the next · space runs · WASD leaves them")
        if who == FREE:
            return
        now = round(self.time.get(), 2)
        self.cuts = [(at, was) for at, was in self.cuts if at < now] + [(now, who)]
        path = ROOT / "build/cut.txt"
        path.write_text(" ".join(f"{was}@{at:g}" if k else was for k, (at, was) in enumerate(self.cuts)) + "\n")

    def leave(self):
        """Out of their head, and on from there."""
        if self.eyes.get() == FREE:
            return
        lens = self.ask({"op": "sample", "time": self.time.get()-self.begins, "pov": self.eyes.get()})
        self.cam = {key: lens[key] for key in ("position", "target", "fov") if key in lens} | {"roll": lens.get("roll", 0)}
        self.cam["fov"] = min(140, max(10, self.cam["fov"]))
        self.aim()
        self.look(FREE)

    def aim(self):
        x, y, z = [a-b for a, b in zip(self.cam["target"], self.cam["position"])]
        self.radius = math.hypot(x, y, z)
        self.yaw = math.atan2(x, -z)
        self.pitch = math.atan2(y, math.hypot(x, z))

    def start_drag(self, event):
        self.anchor = event.x, event.y

    def drag(self, event):
        self.leave()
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
        if self.keys & set("wasdeqxzoi"):
            self.leave()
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
        request = {"op": "live"}
        if self.everyone:
            if self.runs:
                self.time.set(min(self.time.get()+dt, self.lasts-1/24))
            request["time"] = self.time.get()-self.begins
        request |= {"camera": self.cam} if self.eyes.get() == FREE else {"pov": self.eyes.get()}
        request = json.dumps(request)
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
