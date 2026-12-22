"""Original score and Foley. No sampler, synthesizer plug-ins or sound files.

All times are seconds except the MIDI pitches. Tracks are accumulated in 64-bit
stereo, then sent to a generated pair of impulse responses before soft limiting.
"""
from pathlib import Path
import argparse
import json
import numpy as np
from scipy.signal import butter, sosfilt, fftconvolve
from scipy.io import wavfile

SR = 48000
DURATION = 45
N = SR * DURATION
TAU = 2 * np.pi
BEAT = .75
# Start, bass, string voicing, gain. 80 bpm, four beats to a bar.
# V2 harmonic arc: open fifths and suspended colour at the headland,
# denser minor/major ambiguity through the breach, then a chromatic
# submerged-city turn at the reveal. This replaces the legacy progression.
CHORDS = [
    (0, 33, (45, 52, 59), .24),
    (4.5, 40, (47, 54, 57), .27),
    (6, 33, (45, 52, 59, 64), .34),
    (10.5, 38, (46, 53, 58), .32),
    (13.5, 34, (41, 48, 55, 62), .43),
    (15, 29, (41, 48, 56, 60, 65), .70),
    (18, 36, (43, 50, 55, 59, 64), .77),
    (21, 31, (43, 50, 56, 60, 65), .62),
    (24, 34, (41, 48, 55, 60), .46),
    (27, 38, (46, 53, 58, 62), .57),
    (30, 29, (41, 48, 55, 58, 64), .73),
    (33, 36, (43, 50, 55, 59, 65), .79),
    (36, 31, (41, 48, 54, 58, 64), .62),
    (39, 26, (38, 45, 52, 56, 62), .82),
    (42, 33, (40, 47, 54, 59, 64), .42)
]
CALL = [(6.75, 69), (7.5, 74), (9, 76)]
REPLY = [(24, 57), (24.75, 62), (26.25, 64)]
RETURN = [(37.5, 69), (38.25, 74), (39.75, 76)]
# V2 counterline: fewer, longer phrases with a lower, more elegiac
# register; the signal motif remains separate and recognizable.
MELODY = [
    (1.5, 57, .28), (3.75, 64, .24), (5.25, 59, .20),
    (10.5, 53, .34), (12, 60, .27), (13.5, 62, .34),
    (15.75, 60, .62), (17.25, 67, .55), (19.5, 65, .46),
    (21, 62, .42), (22.5, 59, .34),
    (27.75, 58, .36), (29.25, 65, .48), (31.5, 69, .57),
    (33, 67, .53), (34.5, 64, .45), (36, 60, .43),
    (40.5, 56, .62), (42, 59, .48), (43.5, 64, .28)
]


def hz(midi):
    return 440 * 2 ** ((midi - 69) / 12)


def clock(length):
    return np.arange(round(SR * length)) / SR


def smooth(t):
    t = np.clip(t, 0, 1)
    return t * t * (3 - 2 * t)


def band(x, low, high):
    return sosfilt(butter(2, [low, high], btype="bandpass", fs=SR, output="sos"), x)


def render(cache, output):
    rng = np.random.default_rng(17446)
    mix = np.zeros((2, N))
    send = np.zeros(N)
    T = clock(DURATION)
    events = []

    def place(name, start, signal, gain, pan=0, room=.23, pitch=None):
        k = int(round(start * SR))
        begin, end = max(0, -k), min(len(signal), N - k)
        if end <= begin:
            return
        clip = signal[begin:end] * gain
        dest = slice(k+begin, k+end)
        mix[0, dest] += clip * np.sqrt(.5 - pan*.5)
        mix[1, dest] += clip * np.sqrt(.5 + pan*.5)
        send[dest] += clip * room
        events.append(dict(source=name, start=start, end=(k + end)/SR, midi=pitch))

    def noise(n, lo, hi):
        y = band(rng.normal(size=n), lo, hi)
        return y / max(1.e-9, y.std())

    def piano(at, key, amp, metallic=False):
        # V2 struck-muted-brass / tuned-metal patch. A short breathy onset,
        # inharmonic partials and a warm resonant body replace the old felt-piano.
        f = hz(key)
        t = clock(3.9)
        sound = np.zeros_like(t)
        ratios = [1, 2.01, 3.92, 5.43, 7.08, 8.91, 11.2, 13.7]
        strengths = [1, .34, .25, .16, .105, .072, .045, .024]
        for ratio, strength in zip(ratios, strengths):
            detune = 1 + .0018*np.sin(TAU*.31*t + ratio)
            phase = TAU*np.cumsum(f*ratio*detune)/SR
            decay = np.exp(-t*(1.05 + .11*ratio + .00022*f))
            partial = np.sin(phase + .12*np.sin(TAU*3.1*t))
            sound += strength*decay*partial
        attack = smooth(t/.018)
        body = .78 + .22*np.exp(-t*2.8)
        sound *= attack * smooth((3.9-t)/.62) * body
        breath = noise(len(t), 700, 5200)*np.exp(-t*34)*smooth(t/.003)
        sound += .035*breath
        place("Beacon brass" if metallic else "Muted brass / tuned metal",
              at, sound, .073*amp, .32*np.sin(key*1.32),
              .68 if metallic else .52, key)

    def bowed(at, duration, key, level, pan, bass):
        # V2 low-string / bowed-metal ensemble: independent slow beating voices,
        # filtered bow friction and a formant-rich upper partial structure.
        length = duration + 3.2
        t = clock(length)
        env = smooth(t/1.35)*smooth((length-t)/1.72)
        drift = rng.uniform(0, TAU)
        vibrato = .003*np.sin(TAU*t*4.4+drift)+.0018*np.sin(TAU*t*.37+drift)
        base = np.cumsum((1+vibrato)*TAU*hz(key)/SR)
        wav = np.zeros_like(t)
        voices = [(.997, -0.7), (1.0, 0.0), (1.004, 0.9)]
        for voice_ratio, offset in voices:
            phase = base*voice_ratio + offset
            for h, weight in enumerate([1,.52,.31,.20,.13,.085,.052,.03],1):
                wav += weight*np.sin(phase*h + .18*np.sin(TAU*.19*t+h))
        bow = noise(len(t), 180, 2600)*(.018 if bass else .032)
        wav = (wav + bow) * (.90 + .10*np.sin(TAU*.23*t+drift))
        place("Submerged low strings" if bass else "Bowed brass ensemble",
              at-.82, env*wav, level*(.105 if bass else .047),
              pan, .36 if bass else .62, key)

    for k, (at, bass, voicing, amp) in enumerate(CHORDS):
        length = CHORDS[k+1][0]-at if k+1 < len(CHORDS) else 3.6
        bowed(at, length, bass, amp, 0, True)
        for j, key in enumerate(voicing):
            bowed(at+j*.061, length, key, amp, [-.47,.49,-.66,.26,.71][j], False)
        piano(at, bass+12, amp*.74)
    for at, key, amp in MELODY:
        piano(at, key, amp)
    for at, key in CALL+REPLY+RETURN:
        piano(at, key, .98 if at < 10 else .76, True)

    # Whale voices follow smoothly varying instantaneous frequencies. Slight
    # beating and a formant above the fundamental distinguish calf and adult.
    def voice(at, length, pitches, amp, pan):
        t = clock(length)
        f = np.interp(t, np.linspace(0, length, len(pitches)), pitches)
        vib = 1+.012*np.sin(t*25)+.009*np.sin(t*30.2)
        ph = TAU*np.cumsum(f*vib)/SR
        env = np.sin(np.pi*t/length)**1.41
        song = np.sin(ph)+.34*np.sin(2*ph+.3)+.23*np.sin(3*ph)+.13*np.sin(4.016*ph)
        song += .025*noise(len(t), 430, 1000)
        place("Cetacean", at, song*env, amp, pan, .56)

    voice(11.32, 3.45, [57,72,79,82,74,55], .112, -.29)
    voice(16.02, 5.02, [65,78,100,111,110,98,68], .127, -.33)
    voice(23.46, 4.68, [169,214,220,287,294,293,310,330,297,198], .118, .12)
    voice(29.01, 3.65, [228,372,445,439,366,330,361], .062, -.51)
    voice(33.68, 4.1, [117,144,147,147,111,87], .085, .36)

    # The final reveal has its own mechanical descent signature: a low
    # pressure-motor glide, a three-note downward brass/piano answer and
    # discrete cable-lock impacts. Every oscillator and noise source is seeded.
    bowed(39.72, 4.25, 31, .92, -.08, True)
    bowed(40.02, 3.65, 38, .63, .31, False)
    for at, key, amp in [(40.32, 57, .48), (41.07, 53, .39), (42.18, 50, .52)]:
        piano(at, key, amp, metallic=(key == 50))

    t = clock(4.7)
    glide = 78 - 39*smooth(t/4.7)
    phase = TAU*np.cumsum(glide)/SR
    motor = .72*np.sin(phase) + .24*np.sin(phase*2.013+.4) + .11*np.sin(phase*3.97)
    motor *= smooth(t/.34)*smooth((4.7-t)/.55)
    motor += .075*noise(len(t), 74, 480)*smooth(t/.12)*smooth((4.7-t)/.5)
    place("Bathysphere pressure motor", 40.05, motor, .19, -.12, .66)

    for at, strength in [(40.18,.9),(40.91,.57),(41.68,.73),(42.47,.49),(43.22,.34)]:
        t = clock(1.18)
        body = np.sin(TAU*(92*t-17*t*t))*np.exp(-5.8*t)
        ring = np.sin(TAU*617*t)*np.exp(-8.4*t)
        clank = (body*.78+ring*.34+noise(len(t),390,3100)*.12)*smooth(t/.002)
        place("Pressure lock and cable ratchet", at, clank, .11*strength,
              -.38 if int(at*10)%2 else .38, .48)

    # The bell is struck at peak excursions of Bullet's independent clapper.
    motion = np.fromfile(cache/"buoy.bin", "<f4").reshape(144,4)
    distance = np.abs(motion[:, 3]-motion[:, 2])
    last = -28
    for idx in range(1, 143):
        if idx-last > 20 and distance[idx] > .175 and distance[idx] >= max(distance[idx-1],distance[idx+1]):
            t = clock(2.6)
            s = sum(np.sin(TAU*f*t)*np.exp(-t*d)*a for f,d,a in
                    [(428, 2.1, .77),(703,2.2,.59),(1070,3.8,.28),(1872,5.7,.16)])
            place("Buoy bell", idx/24, s*smooth(t/.001), .054, -.48, .45)
            last = idx

    # Stereo surf beds, close rain and small, scattered metal ticks.
    for ch in range(2):
        rain = 1-.988*smooth((T-14)/21)
        sea = .66+.24*np.sin(1.11*T+ch*.41)+.12*np.sin(.59*T)
        mix[ch] += noise(N,1350,7400)*rain*.011
        mix[ch] += noise(N,188,1540)*rain*.010
        mix[ch] += noise(N,51,410)*sea*(.022-.011*smooth((T-22)/14))
        mix[ch] += noise(N,24,82)*(.009+.005*np.sin(.84*T))
        impulse = np.zeros(N)
        hits = rng.integers(0,N,6850)
        impulse[hits] = rng.uniform(.06,.8,len(hits))**2
        t = clock(.035)
        droplet = (np.sin(TAU*(2630*t+89000*t*t))+.71*noise(len(t),1000,5430))*np.exp(-255*t)
        mix[ch] += fftconvolve(impulse,droplet)[:N]*rain*.058
    for at, peak, length, level in [(3.63,.48,5.44,.075),(14.45,1.69,7.4,.124),(28,.82,4.8,.056),(35.6,.51,3.8,.04)]:
        t = clock(length)
        env = smooth(t/peak)*smooth((length-t)/(length-peak))
        place("Swell", at, noise(len(t),28,117)*env, level*.54, 0,.17)
        for pan in [-.8,.8]:
            place("Spindrift",at,noise(len(t),175,2590)*env,level*(.29 if at==14.45 else .12),pan,.19)
    for at in [6.74,7.49,8.99]:
        t = clock(.18)
        place("Relay",at-.023,noise(len(t),520,3060)*np.exp(-49*t)*smooth(t/.001),.044,.21,.18)
    for at in [15.38,28.47,36]:
        t = clock(2.9)
        place("Downbeat",at,np.sin(TAU*(39*t+5.3*(1-np.exp(-11*t))))*np.exp(-2*t)*smooth(t/.007),.16)
    # Synthesized room: sparse early bounces followed by a diffuse tail.
    for k in [0,1]:
        t = clock(4.3)
        ir = noise(len(t), 112, 5020)*np.exp(-1.52*t)*smooth((t-.019)/.084)
        ir *= .76/np.linalg.norm(ir)
        for ms, level in [(41,.39),(79,.25),(127,.21),(192,.18),(305,.096)]:
            ir[round(SR*(ms+k*9)/1000)] += level
        mix[k] += fftconvolve(send,ir)[:N]
        mix[k] = band(mix[k],26,17850)
    mix *= smooth(T/.42)*smooth((45-T)/2.44)
    mix = .90*np.tanh(mix*1.81)
    wavfile.write(output, SR, np.rint(32767*mix.T).astype("<i2"))
    output.with_suffix(".json").write_text(json.dumps(sorted(events,key=lambda e:e["start"]),indent=2)+"\n")
    print(f"{len(events)} events. Peak {np.abs(mix).max():.4f}. RMS {np.std(mix):.4f}.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--cache", type=Path, default=Path("build/cache"))
    parser.add_argument("--output", type=Path, default=Path("build/score.wav"))
    args = parser.parse_args()
    render(args.cache,args.output)
