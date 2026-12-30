"""World-space effects for the director. Positions in decimetres, paths in metres."""
import json
import subprocess

import numpy as np
from scipy.signal import butter, sosfilt, fftconvolve

RATE = 48000
HZ = 12
STEP = RATE // HZ
SURFACE = 800                    # the mean sea, as the director counts
# Estimated amplitude transmission (bass, treble), diffuse reflection.
SURFACES = {"metal": (.73, .27, .86), "stone": (.49, .13, .78),
            "rock": (.45, .10, .57), "soft": (.82, .32, .22), "glass": (.84, .52, .72)}
SOURCES = {"Bathysphere pressure motor": "motor", "Lift": "motor",
           "Hydraulics": "motor", "Pressure lock and cradle": "motor", "Off the sill": "motor",
           "Depth plate": "motor", "Depth plate bell": "motor",
           "Crabs": "crabs", "Buoy bell": "bell", "Ice": "ice", "Calf": "calf",
           "Station": "station", "Second bathysphere": "passing",
           "Arm on the window": "window", "Tail on the tunnel": "impact",
           "Tail at rest": "rest"}
# These were written as the wide lens hears them from far off. This much louder they are where they sound.
CLOSE = {"crabs": 2, "bell": 6, "ice": 2.5, "wreck": 6, "mother": 9, "calf": 12}
BENDS = ("mother", "calf")       # a song whose waves are as long as a house is wide goes round the houses


def unit(v):
    return v / max(np.linalg.norm(v), 1e-8)


def direction(pose, bearing):
    """Equal-power stereo and L R C Ls Rs gains in the camera frame."""
    front = unit(np.subtract(pose["target"], pose["position"]))
    right = unit(np.cross(front, [0, 1, 0] if abs(front[1]) < .99999 else [0, 0, 1]))
    roll = np.radians(pose.get("roll", 0))
    right = right*np.cos(roll) - np.cross(front, right)*np.sin(roll)
    side = np.clip(right @ bearing, -1, 1)
    left, right = np.sqrt([(1-side)/2, (1+side)/2])
    rear = np.clip((.3-front @ bearing)/1.3, 0, 1)
    center = .62*(1-abs(side))
    edge = np.sqrt((1-rear)*(1-center*center))
    return np.array([left, right, edge*left, edge*right, np.sqrt(1-rear)*center,
                     np.sqrt(rear)*left, np.sqrt(rear)*right])


def response(pose, medium="water"):
    """One direct path and two groups of scattered returns, plus late decay."""
    sound = pose["sound"]
    delta = np.subtract(sound["source"], pose["position"])/10
    distance = np.linalg.norm(delta)
    wet, shut, deep = pose.get("ear", (1, 0, 0))
    dry = sound.get("dry", False)
    if dry and medium == "water" and wet < .5:
        medium = "air"
    speed = {"water": 1480., "air": 343., "structure": 4800.}[medium]
    gain = 16 / np.hypot(16, distance)
    bands = np.array([1., np.exp(-distance*.003)])
    for mat in [] if dry else sound["walls"]:            # in the open air it goes over whatever floats between
        bands *= SURFACES[mat][:2]
    if sound.get("bends"):
        bands[0] = max(bands[0], .3)
    # The listener inside the pressure hull hears a low structural component.
    if pose["view"] == "passenger" and medium == "water" and not dry:
        bands *= [.86, .48]
    # Little gets through the surface, and what tower, hull or tunnel let in of the open air is dull.
    if dry:
        bands *= [(1-wet)*(1-.65*shut) + .25*wet*np.exp(-deep/18), (1-wet)*(1-.94*shut) + .02*wet]
    elif medium == "water":
        bands *= [wet + .25*(1-wet), wet + .05*(1-wet)]
    direct = [distance/speed, *(gain*bands), *direction(pose, unit(delta))]
    groups = [[], []]
    reflect = []
    for i, depth, length, mat, visible in sound["echoes"]:
        coefficient = SURFACES[mat][2]
        reflect.append(coefficient*np.exp(-depth/55))
        if visible:
            y = 1-(2*i+1)/32
            a, r = i*2.399963, np.sqrt(1-y*y)
            bearing = np.array([r*np.cos(a), y, r*np.sin(a)])
            groups[i%2].append((length, coefficient, direction(pose, bearing)))
    taps = [direct]
    for group in groups:
        if group:
            length = np.mean([p[0] for p in group])
            level = sum(p[1] for p in group)/32 * 12/np.hypot(16, length)
            pan = np.mean([p[2] for p in group], axis=0)
            taps.append([length/speed, level, .62*level, *pan])
        else:
            taps.append([distance/speed, 0, 0, *direct[3:]])
    detour = sound.get("detour", 0)
    # Longer paths around an edge carry mostly low frequencies.
    edge = gain*.33/(1+max(0,detour-distance)) if detour else 0
    taps.append([(detour or distance)/speed, edge, edge*.12, *direct[3:]])
    return np.array(taps), sum(reflect)/32


def spatialize(clip, poses, medium="water"):
    """Interpolate time of flight on the sample clock. A changing delay shifts pitch."""
    def propagation(p):
        if medium == "contact":
            return "structure" if p["view"] == "passenger" else "water"
        return medium

    samples = [response(p, propagation(p)) for p in poses]
    paths = np.stack([s[0] for s in samples])
    n = len(clip) + int(np.ceil(paths[:,:,0].max()*RATE)) + STEP
    buses = np.zeros((7, n))
    x = np.arange(n)
    times = np.arange(len(poses))*STEP
    low = sosfilt(butter(2, 850, fs=RATE, output="sos"), clip)
    high = clip-low
    for tap in paths.transpose(1,0,2):
        if not tap[:,1].any():
            continue
        # Map emission to arrival. Cap discontinuities at editorial cuts so
        # the resampler cannot reverse the waveform.
        arrival = times + RATE*tap[:,0]
        arrival = np.maximum.accumulate(arrival-times*.5)+times*.5
        at = np.interp(x, arrival, times, left=-1, right=len(clip))
        def curve(i):
            return np.interp(at, times, tap[:,i])
        dry = np.interp(at, np.arange(len(clip)), low, left=0, right=0)*curve(1)
        dry += np.interp(at, np.arange(len(clip)), high, left=0, right=0)*curve(2)
        for k in range(7):
            buses[k] += dry*curve(3+k)
    # Deterministic diffuse tail excited in proportion to local enclosure.
    room = np.interp(x, times, [s[1] for s in samples])
    tail = np.arange(2*RATE)/RATE
    out = np.pad(buses, ((0,0),(0,len(tail))))
    rng = np.random.default_rng(71)
    for k in range(2):
        ir = rng.standard_normal(len(tail))*np.exp(-tail*(9-6*room.mean()))
        ir[:int(.025*RATE)] = 0
        ir *= .42/np.linalg.norm(ir)
        wet = fftconvolve(buses[k]*room, ir)
        out[k,:-1] += wet
        out[5+k,:-1] += wet
    return out


def probe(shot, requests):
    data = "".join(json.dumps(r)+"\n" for r in requests)
    lines = subprocess.check_output(["build/director", shot, "session"], text=True, input=data).splitlines()
    rows = [json.loads(line) for line in lines]
    if len(rows) != len(requests) or any("sound" not in row for row in rows):
        raise ValueError("Director did not resolve all sound paths")
    return rows


def depths(times, origin):
    """How many metres of water are over the lens of the chosen cut at these seconds of the film."""
    from director.delivery import Cut
    data = "".join(json.dumps(dict(op="sample", time=float(t)-origin))+"\n" for t in times)
    lines = subprocess.check_output(["build/director", Cut().shot, "session"], text=True, input=data).splitlines()
    return np.maximum(0, [(SURFACE-json.loads(line)["position"][1])/10 for line in lines])


def mix_world(stems, stereo, surround, sub, ear, origin):
    from director.delivery import Cut
    shot = Cut().shot
    # One batch per cut. Overlapping effects on the same object share ray queries.
    requests, jobs = {}, []
    for start, clip, sound, floor in stems:
        first = start//STEP
        keys = []
        for tick in range(first, (start+len(clip))//STEP+2):
            key = (tick, json.dumps(sound, sort_keys=True))
            t = min(tick/HZ, (stereo.shape[1]-1)/RATE)-origin
            requests[key] = dict(op="sample", time=t, sound=sound)
            keys.append(key)
        jobs.append((first*STEP, np.pad(clip*CLOSE.get(sound["anchor"], 1), (start-first*STEP, 0)), keys, floor))
    print(f"Tracing {len(requests)} acoustic samples for {shot}", flush=True)
    rows = dict(zip(requests, probe(shot, list(requests.values()))))
    for (tick, key), row in rows.items():
        row["ear"] = ear(tick/HZ)
        row["sound"]["bends"] = json.loads(key)["anchor"] in BENDS
    for start, clip, keys, floor in jobs:
        name = requests[keys[0]]["sound"]["anchor"]
        medium = "contact" if name in ("motor", "window") else "water"
        processed = spatialize(clip, [rows[k] for k in keys], medium)
        count = min(processed.shape[1], stereo.shape[1]-start)
        dest = slice(start, start+count)
        stereo[:,dest] += processed[:2,:count]
        surround[:,dest] += processed[2:,:count]
        if floor:
            sub[dest] += sosfilt(butter(4,90,fs=RATE,output="sos"),processed[:2,:count].mean(0))*floor
