#!/usr/bin/env python3
"""Makes the cat's voice, from nothing but sums, into src/sound_data.h: IMA ADPCM, 4 bits, 11025 a second. Usage: tools/make_sounds.py [WAV_FOLDER]
With DOG=1 the dog's, into src/sound_data_dog.h. The names stay: Meow is a bark there, Purr a happy pant and Hiss a growl."""
import os, sys, wave
import numpy as np
np.random.seed(4)
SR, OUT, TAU = 44100, 11025, 2 * np.pi
T = lambda s: np.arange(int(s * SR)) / SR
noise = lambda s: np.random.randn(int(s * SR))
def smooth(p, v, t): return np.interp(t, p, v)
def env(t, a, dec): return np.minimum(1, t / a) * np.exp(-t / dec)
def band(x, lo, hi):
    X = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / SR)
    return np.fft.irfft(X / (1 + np.exp(-(f - lo) / (lo * .12 + 10))) / (1 + np.exp(np.clip((f - hi) / (hi * .12 + 10), -50, 50))), len(x))
def meow(s=.62, base=560, peak=820, end=420, vib=7, rough=.03, wide=1.):
    # a voice: many overtones, shaped by a mouth that opens and closes
    t = T(s); u = t / s; f0 = smooth([0, .18, .45, 1], [base, peak, peak * .93, end], u) * (1 + .012 * np.sin(TAU * vib * t) * u)
    f0 = np.convolve(np.pad(f0, 400, mode='edge'), np.ones(801) / 801, 'valid'); ph = TAU * np.cumsum(f0) / SR + rough * np.cumsum(np.random.randn(len(t))) * .05
    F1 = smooth([0, .12, .4, .75, 1], [320, 480, 1050 * wide, 800, 420], u); F2 = smooth([0, .12, .4, .75, 1], [2500, 2500, 1750, 1150, 850], u)
    x = np.zeros(len(t))
    for h in range(1, 16):
        f = f0 * h; g = np.exp(-((f - F1) / 260) ** 2) + .75 * np.exp(-((f - F2) / 330) ** 2) + .28 * np.exp(-((f - 3300) / 500) ** 2) + .04
        x += g * np.sin(h * ph) * (f < 5000) / h ** .35
    return x * smooth([0, .08, .35, .7, 1], [0, .65, 1, .7, 0], u)
def purr(s=1.6):  # higher than a real one, or a small speaker would not play it
    t = T(s); p = np.maximum(0, np.sin(TAU * 25 * t)) ** 3
    return (band(noise(s), 180, 1100) * p * 3 + np.sin(TAU * 200 * t) * p * .5) * smooth([0, .15, .5, .6, 1], [0, 1, .9, .6, 0], t / s)
def hiss(s=.8): t = T(s); return band(noise(s), 1800, 5200) * smooth([0, .06, .6, 1], [0, 1, .7, 0], t / s)
def munch(): return np.concatenate([np.pad(band(noise(.13), 500, 3800) * env(T(.13), .01, .05), (0, int(.17 * SR))) for _ in range(3)])
def bubbles(s=1.4):
    x = band(noise(s), 700, 4500) * .12
    for i in range(16):
        at, d, f = np.random.rand() * (s - .12), .05 + np.random.rand() * .05, 350 + np.random.rand() * 700
        t = T(d); y = np.sin(TAU * np.cumsum(np.linspace(f, f * 1.8, len(t))) / SR) * env(t, .005, d / 2); j = int(at * SR); x[j:j + len(y)] += y * .7
    return x * smooth([0, .1, .85, 1], [0, 1, 1, 0], T(s) / s)
def bark(base=300, s=.2, rough=1., gap=.12, times=2):
    # a short shout: the voice jumps up and falls, with a lot of breath in it, and the mouth snaps open and shut
    out = []
    for n in range(times):
        t = T(s); u = t / s; f0 = smooth([0, .15, .4, 1], [base * .8, base * 1.55, base * 1.35, base * .7], u) * (1 + .03 * rough * np.sin(TAU * 62 * t)) * (1 - .06 * n)
        ph = TAU * np.cumsum(f0) / SR; F1 = smooth([0, .25, .6, 1], [420, 980, 820, 380], u); F2 = smooth([0, .25, .6, 1], [1100, 1900, 1500, 900], u); x = np.zeros(len(t))
        for h in range(1, 18):
            f = f0 * h; g = np.exp(-((f - F1) / 330) ** 2) + .7 * np.exp(-((f - F2) / 420) ** 2) + .22 * np.exp(-((f - 3200) / 600) ** 2) + .05
            x += g * np.sin(h * ph + .6 * rough * np.sin(ph / 2)) * (f < 5000) / h ** .25
        x = x / np.abs(x).max() + .35 * rough * band(noise(s), 500, 3200) / 1.0 * .5
        out.append(np.pad(x * smooth([0, .04, .3, .75, 1], [0, 1, .9, .35, 0], u), (0, int(gap * SR))))
    return np.concatenate(out)
def pant(times=5, s=.27):  # in and out, quick and happy
    out = []
    for n in range(times):
        for lo, hi, loud in ((700, 2600, 1.), (1100, 3600, .6)):
            t = T(s / 2); u = t / t[-1]; out.append(band(noise(s / 2)[:len(t)], lo, hi) * np.sin(np.pi * u) ** 1.3 * loud)
    return np.concatenate(out)
def growl(s=.85):
    t = T(s); u = t / s; f0 = smooth([0, .5, 1], [95, 118, 88], u); ph = TAU * np.cumsum(f0) / SR; x = sum(np.sin(h * ph + .8 * np.sin(ph * .5)) * (np.exp(-((f0 * h - 520) / 300) ** 2) + .5 * np.exp(-((f0 * h - 1300) / 400) ** 2) + .05) for h in range(2, 24))
    return (x * (.65 + .35 * np.sin(TAU * 27 * t)) + band(noise(s), 300, 1800) * .8) * smooth([0, .12, .7, 1], [0, 1, .85, 0], u)
DOG = os.environ.get('DOG') == '1'
if DOG: S = [('Kitten', bark(620, .12, .4, .09)), ('Meow', bark()), ('Purr', pant()), ('Hiss', growl()), ('Crunch', munch()), ('Bubbles', bubbles())]
else: S = [('Kitten', meow(.42, 900, 1280, 820, 9)), ('Meow', meow()), ('Purr', purr()), ('Hiss', hiss()), ('Crunch', munch()), ('Bubbles', bubbles())]
STEP = [7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
MOVE = [-1, -1, -1, -1, 2, 4, 6, 8]
def code(x):
    v = i = 0; out = []; back = []
    for s in x:
        d = int(s) - v; n = 8 if d < 0 else 0; d = abs(d); st = STEP[i]
        for b, q in ((4, st), (2, st >> 1), (1, st >> 2)):
            if d >= q: n |= b; d -= q
        q = (st >> 3) + (st if n & 4 else 0) + (st >> 1 if n & 2 else 0) + (st >> 2 if n & 1 else 0)
        v = max(-32768, min(32767, v - q if n & 8 else v + q)); i = max(0, min(88, i + MOVE[n & 7])); out.append(n); back.append(v)
    if len(out) & 1: out.append(0)
    return [out[k] | out[k + 1] << 4 for k in range(0, len(out), 2)], back
h = ['// Made by tools/make_sounds.py. Do not edit.', '#pragma once', '#include <stdint.h>', 'namespace sound {', 'static const int16_t kStep[89] = {%s};' % ','.join(map(str, STEP))]
total = 0
for name, x in S:
    X = np.fft.rfft(x); X[int(5000 * len(x) / SR):] = 0; x = np.fft.irfft(X, len(x))[::SR // OUT]
    x = np.tanh(x / np.abs(x).max() * 1.6) * 27000
    data, back = code(x); total += len(data)
    h.append('static const uint8_t k%sData[] = {%s};' % (name, ','.join(map(str, data))))
    if len(sys.argv) > 1:
        w = wave.open(os.path.join(sys.argv[1], name + '.wav'), 'wb'); w.setparams((1, 2, OUT, 0, 'NONE', '')); w.writeframes(np.array(back, '<i2').tobytes()); w.close()
    print(name, len(x) / OUT, 'error', float(np.sqrt(np.mean((np.array(back[:len(x)]) - x) ** 2)) / 27000))
h.append('}')
open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'sound_data_dog.h' if DOG else 'sound_data.h'), 'w').write('\n'.join(h) + '\n'); print(total, 'bytes')
