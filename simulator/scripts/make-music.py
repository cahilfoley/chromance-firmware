# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy", "scipy", "imageio-ffmpeg"]
# ///
"""Composes the music for New Year's Eve and saves it as public/midnight.mp3. Run with: uv run scripts/make-music.py

Every sound is made here. The tunes, Auld Lang Syne and Waltzing Matilda, are in the public domain. The timing comes from
midnight_show.cpp: each of the 17 pieces lasts 16 beats, and the music changes with them. Midnight is LEAD seconds into the
file. The first part is silent, which leaves time to line a speaker up with the clock.
"""
import subprocess, sys, tempfile, wave
from pathlib import Path

import imageio_ffmpeg
import numpy as np
from scipy.signal import butter, fftconvolve, sosfilt

SR = 44100
LEAD = 120.0
END = 184.0
PIECES, FINALE, LAST = 8.6, 150.0, 171.5  # seconds after midnight
BEAT = (FINALE - PIECES) / (16 * 17)
rng = np.random.default_rng(2027)
N = int((LEAD + END) * SR)
bus = {name: np.zeros((N, 2)) for name in ("drums", "bass", "music", "wub", "bells", "fx")}
kicks = []

hz = lambda note: 440.0 * 2 ** ((note - 69) / 12)
length = lambda seconds: max(1, int(seconds * SR))
clock = lambda seconds: np.arange(length(seconds)) / SR


def put(name, at, sound, gain=1.0, pan=0.0):
    start = int((at + LEAD) * SR)
    sound = sound[: max(0, N - start)]
    angle = (pan + 1) * np.pi / 4
    bus[name][start : start + len(sound), 0] += sound * gain * np.cos(angle) * 1.414
    bus[name][start : start + len(sound), 1] += sound * gain * np.sin(angle) * 1.414


def band(sound, low=None, high=None, order=2):
    if low: sound = sosfilt(butter(order, low, "hp", fs=SR, output="sos"), sound)
    if high: sound = sosfilt(butter(order, high, "lp", fs=SR, output="sos"), sound)
    return sound


def saw(f, seconds, phase=0.0):
    step = f / SR
    p = (np.arange(length(seconds)) * step + phase) % 1.0
    out = 2 * p - 1
    a, b = p < step, p > 1 - step  # rounds the corner off, which avoids aliasing
    out[a] -= 2 * (p[a] / step) - (p[a] / step) ** 2 - 1
    out[b] -= ((p[b] - 1) / step) ** 2 + 2 * (p[b] - 1) / step + 1
    return out


def shape(seconds, attack=0.005, release=0.05):
    t = clock(seconds)
    return np.minimum(1, t / attack) * np.clip((seconds - t) / release, 0, 1)


def sweep(sound, start, end):
    """A low-pass filter that opens or closes, by fading between fixed ones."""
    cuts = np.geomspace(start, end, 6)
    place = np.linspace(0, 5, len(sound))
    return sum(band(sound, high=c) * np.clip(1 - abs(place - i), 0, 1) for i, c in enumerate(cuts))


# ---------------------------------------------------------------- instruments
def make_kick():
    t = clock(0.34)
    return np.sin(2 * np.pi * (48 * t + 5.2 * (1 - np.exp(-t * 32)))) * np.exp(-t * 9) + 0.25 * rng.normal(size=len(t)) * np.exp(-t * 300)


def make_clap():
    t = clock(0.3)
    hits = sum(np.exp(-np.clip(t - d, 0, 9) * 60) * (t >= d) for d in (0, 0.011, 0.022)) + 0.7 * np.exp(-t * 16)
    return band(rng.normal(size=len(t)) * hits, 900, 7000) * 0.5


KICK, CLAP = make_kick(), make_clap()
HAT = band(rng.normal(size=length(0.06)), 8000) * np.exp(-clock(0.06) * 80)
OPEN = band(rng.normal(size=length(0.25)), 7000) * np.exp(-clock(0.25) * 14)
SNARE = band(rng.normal(size=length(0.16)), 500, 9000) * np.exp(-clock(0.16) * 26) + 0.6 * np.sin(2 * np.pi * 190 * clock(0.16)) * np.exp(-clock(0.16) * 30)
CRASH = band(rng.normal(size=length(2.8)), 3500) * np.exp(-clock(2.8) * 1.7)


def kick(at, gain=0.95):
    kicks.append(at)
    put("drums", at, KICK, gain)


def tom(at, note, gain=0.6):
    t = clock(0.4)
    f = hz(note)
    put("drums", at, np.sin(2 * np.pi * (f * t + f * 0.035 * (1 - np.exp(-t * 25)))) * np.exp(-t * 9), gain)


def boom(at, gain=1.0):
    t = clock(2.4)
    low = np.sin(2 * np.pi * (36 * t + 5 * (1 - np.exp(-t * 9)))) * np.exp(-t * 2.2)
    mid = np.sin(2 * np.pi * (72 * t + 7 * (1 - np.exp(-t * 14)))) * np.exp(-t * 4)  # small speakers have no deep bass
    put("fx", at, low + 0.7 * mid + band(rng.normal(size=len(t)), 60, 900) * np.exp(-t * 3) * 0.8, 0.75 * gain)
    put("fx", at, CRASH, 0.35 * gain, 0.2)
    kicks.append(at)


def crackle(at, seconds, count, gain=0.12):
    for when in at + rng.random(count) ** 1.3 * seconds:
        snap = band(rng.normal(size=length(0.035)), 2500) * np.exp(-clock(0.035) * 150)
        put("fx", when, snap, gain * rng.uniform(0.3, 1), rng.uniform(-0.9, 0.9))


def riser(at, seconds, gain=0.25):
    t = clock(seconds)
    put("fx", at, sweep(rng.normal(size=len(t)), 300, 9000) * (t / seconds) ** 2, gain)
    tone = np.sin(2 * np.pi * np.cumsum(220 * 2 ** (2 * t / seconds)) / SR)
    put("fx", at, tone * (t / seconds) ** 3, gain * 0.35)


def whoosh(at, seconds, pan, gain=0.22):
    t = clock(seconds)
    noise = band(rng.normal(size=len(t)), 500, 5000) * np.sin(np.pi * t / seconds) ** 2
    put("fx", at, noise * (1 - t / seconds), gain, -pan)
    put("fx", at, noise * (t / seconds), gain, pan)


def pad(at, seconds, notes, gain=0.1, cut=(1500, 1500), attack=0.02, release=0.12):
    for channel in (-0.7, 0.7):
        sound = sum(saw(hz(n) * (1 + d), seconds, rng.random()) for n in notes for d in (-0.006, 0.0008, 0.0055))
        put("music", at, sweep(sound, *cut) * shape(seconds, attack, release), gain * 0.36, channel)


def stab(at, notes, gain=0.16, seconds=0.3):
    sound = sum(saw(hz(n) * (1 + d), seconds, rng.random()) for n in notes for d in (-0.007, 0.006))
    put("music", at, band(sound, 150, 5200) * np.exp(-clock(seconds) * 7) * shape(seconds), gain * 0.5)


def pluck(at, note, gain=0.2, pan=0.0, seconds=0.4):
    t = clock(seconds)
    raw = saw(hz(note), seconds) + 0.6 * saw(hz(note) * 1.004, seconds, 0.4)
    put("music", at, (band(raw, high=5500) * np.exp(-t * 18) + band(raw, high=1300) * np.exp(-t * 7)) * shape(seconds, 0.002), gain * 0.7, pan)


def bell(at, note, gain=0.16, pan=0.0, seconds=1.6):
    t = clock(seconds)
    f = hz(note)
    tone = np.sin(2 * np.pi * f * t + 1.6 * np.exp(-t * 6) * np.sin(2 * np.pi * f * 3.01 * t)) * np.exp(-t * 3.2)
    put("bells", at, tone * shape(seconds, 0.002), gain, pan)


def lead(at, note, seconds, gain=0.2, pan=0.0):
    t = clock(seconds)
    f = hz(note)
    wobble = 0.004 * np.sin(2 * np.pi * 5.5 * t) * np.clip((t - 0.15) * 4, 0, 1)
    p = np.cumsum(f * (1 + wobble)) / SR
    tone = sum(np.sin(2 * np.pi * k * p * d) / k ** 1.1 for k in range(1, 9) for d in (1, 1.003))
    put("bells", at, band(tone, high=6000) * shape(seconds, 0.012, 0.07), gain * 0.5, pan)


def bass(at, note, seconds, gain=0.34):
    raw = saw(hz(note), seconds) + saw(hz(note + 12), seconds) * 0.5
    t = clock(seconds)
    put("bass", at, (band(raw, high=900) + 0.8 * np.sin(2 * np.pi * hz(note) * t)) * shape(seconds, 0.004, 0.04), gain * 0.7)


def donk(at, note, gain=0.3):  # the hollow off-beat bass of Melbourne bounce
    t = clock(0.2)
    f = hz(note)
    put("bass", at, np.sin(2 * np.pi * f * t + 3.5 * np.exp(-t * 28) * np.sin(2 * np.pi * f * 2 * t)) * np.exp(-t * 13) * shape(0.2, 0.002), gain)


def sticks(at, gain=0.3, pan=0.35):  # clapsticks
    t = clock(0.09)
    put("drums", at, (np.sin(2 * np.pi * 1750 * t) + 0.6 * np.sin(2 * np.pi * 2630 * t)) * np.exp(-t * 60), gain, pan)


def wub(at, beats, note, rate, gain=0.5, bite=1.0):
    """The wobble: a fat detuned bass behind a filter that opens `rate` times a beat, driven hard. A clean sub sits below.
    The growl is louder than the rest, because small speakers have no deep bass."""
    seconds = beats * BEAT * 0.98
    t = clock(seconds)
    f = hz(note)
    raw = sum(saw(f * d, seconds, k * 0.23) for k, d in enumerate((0.992, 1, 1.009))) + 0.8 * np.sign(np.sin(2 * np.pi * f * 2 * t)) + 0.5 * saw(f * 4.02, seconds)
    phase = (t / BEAT * rate) % 1.0
    opened = np.minimum(1, phase * 9) * (1 - phase) ** 1.2  # snaps open and falls shut
    cuts = np.geomspace(110, 5200 * bite, 7)
    place = np.clip(opened * 1.25, 0, 1) * 6
    voice = np.zeros(len(t))
    for i, cut in enumerate(cuts):
        ring = band(raw, cut * 0.75, cut * 1.15) * 1.5 if cut > 200 else 0  # the filter whistles a little where it cuts
        voice += (band(raw, high=cut, order=4) + ring) * np.clip(1 - abs(place - i), 0, 1)
    voice = np.tanh(voice * 1.7) * (0.25 + 0.75 * np.minimum(1, opened * 2))
    put("wub", at, (voice * 0.5 + 1.5 * band(voice, 280) + 0.55 * np.sin(2 * np.pi * f * t)) * shape(seconds, 0.004, 0.02), gain)


def half_time(at, beats=16, gain=1.0):  # a heavy, slow beat
    for b in range(beats):
        if b % 4 == 0: kick(at + b * BEAT, gain); kick(at + (b + 1.5) * BEAT, 0.8 * gain)
        if b % 4 == 2: put("drums", at + b * BEAT, SNARE, 1.0 * gain); put("drums", at + b * BEAT, CLAP, 0.9 * gain)
        for q in range(4): put("drums", at + (b + q / 4) * BEAT, HAT, 0.2 + 0.12 * (q == 2), -0.3)


def growl(at, seconds, note, rate, gain=0.2):  # a didgeridoo: one low note, with a mouth that opens and closes
    t = clock(seconds)
    raw = saw(hz(note) * 1.0, seconds) + 0.5 * saw(hz(note) * 1.003, seconds, 0.3)
    mouth = 0.5 - 0.5 * np.cos(2 * np.pi * rate * t)
    voice = band(raw, high=420) * 0.9 + band(raw, 420, 900) * mouth * 1.8 + band(raw, 1100, 1900) * mouth ** 3 * 2.2
    put("music", at, voice * (0.55 + 0.45 * mouth) * shape(seconds, 0.05, 0.1), gain)


# ---------------------------------------------------------------- harmony and tune
C, G, Am, F = (36, [60, 64, 67, 72]), (43, [59, 62, 67, 74]), (33, [60, 64, 69, 72]), (41, [60, 65, 69, 72])
DARK, BRIGHT = [Am, F, C, G], [F, G, Am, G]
VERSE = [(0, 60, 1.5), (1.5, 60, .5), (2, 60, 1), (3, 64, 1), (4, 62, 1.5), (5.5, 60, .5), (6, 62, 1), (7, 64, 1),
         (8, 60, 1.5), (9.5, 60, .5), (10, 64, 1), (11, 67, 1), (12, 69, 3), (15, 69, 1),
         (16, 67, 1.5), (17.5, 64, .5), (18, 64, 1), (19, 60, 1), (20, 62, 1.5), (21.5, 60, .5), (22, 62, 1), (23, 64, 1),
         (24, 60, 1.5), (25.5, 57, .5), (26, 57, 1), (27, 55, 1), (28, 60, 3)]
MATILDA = [(0, 67, 1), (1, 67, .5), (1.5, 67, .5), (2, 67, 1), (3, 64, 1), (4, 72, 1), (5, 72, .5), (5.5, 72, .5), (6, 71, 1), (7, 69, 1),
           (8, 67, 1), (9, 67, .5), (9.5, 67, .5), (10, 69, 1), (11, 67, 1), (12, 67, 1), (13, 65, 1), (14, 64, 1), (15, 62, 1),
           (16, 64, .5), (16.5, 64, .5), (17, 64, .5), (17.5, 64, .5), (18, 62, 1), (19, 62, 1), (20, 60, .5), (20.5, 64, .5), (21, 57, .5), (21.5, 59, .5), (22, 60, 1.5), (23.5, 55, .5),
           (24, 60, 1), (25, 64, 1), (26, 67, 1), (27, 65, .5), (27.5, 64, .5), (28, 62, 1), (29, 62, .5), (29.5, 62, .5), (30, 60, 2)]
TUNE_CHORDS = [C, F, C, G, C, Am, C, G]


def drums(at, beats=16, clap=True, hats=1, gain=1.0):
    for b in range(beats):
        kick(at + b * BEAT, 0.95 * gain)
        if clap and b % 2: put("drums", at + b * BEAT, CLAP, 0.55 * gain)
        if b % 4 in (0, 3): sticks(at + (b + 0.5 * (b % 4 == 3)) * BEAT, 0.3 * gain)
        if hats: put("drums", at + (b + 0.5) * BEAT, OPEN, 0.24 * gain, 0.2)
        for q in range(4 if hats > 1 else 0): put("drums", at + (b + q / 4) * BEAT, HAT, (0.16 + 0.1 * (q == 2)) * gain, -0.3)


def bassline(at, chords, pattern=(0.5,)):
    for bar, (root, _) in enumerate(chords):
        for b in range(4):
            donk(at + (bar * 4 + b + 0.5) * BEAT, root + 12)
            for off in pattern: bass(at + (bar * 4 + b + off) * BEAT, root + (12 if off == 0.75 else 0), 0.42 * BEAT if len(pattern) == 1 else 0.22 * BEAT)


def fill(at, beats=1):
    for i in range(beats * 4): put("drums", at + i * BEAT / 4, SNARE, 0.2 + 0.3 * i / (beats * 4))


# ---------------------------------------------------------------- before midnight: the wall pulses once a second
for i, chord in enumerate([C, G, C, F, C, G, F, C]):  # 4 s each, from -48
    pad(-48 + 4 * i, 4.3, chord[1][:3], 0.07 + 0.004 * i, (500 + 90 * i, 700 + 110 * i), 0.8, 0.8)
    put("bass", -48 + 4 * i, np.sin(2 * np.pi * hz(chord[0] + 12) * clock(4)) * shape(4, 0.3, 0.5), 0.13)
growl(-60, 44, 36, 1.0, 0.13)
pad(-62, 14.6, [48, 55, 60], 0.06, (250, 600), 5, 1.5)
bell(-49, 67, 0.15)
for at, note, beats in VERSE:  # a music box, as the glass fills
    bell(-48 + at, note + 12, 0.2, 0.25 * np.sin(at), 2.2)
    if beats >= 1.5: bell(-48 + at + 0.5, note + 24, 0.05, -0.5)
for s in range(-60, -10):  # a clock that gets nearer
    put("drums", s, HAT, 0.2 + 0.25 * (s + 60) / 50, -0.4 if s % 2 else 0.4)
    if s >= -48:
        sticks(s, 0.25)
        if s % 4 == 3: sticks(s + 0.5, 0.2)
        put("drums", s, KICK, 0.12 + 0.4 * (s + 48) / 38)
for i in range(16):
    pad(-16 + i, 1.02, [55, 62, 67], 0.05 + 0.006 * i, (400 + 160 * i, 560 + 160 * i), 0.02, 0.05)
    for q in range(4): pluck(-16 + i + q / 4, 55 + 12 * (q % 2), 0.05 + 0.008 * i, 0.4 * (-1) ** q)
riser(-12, 11.85, 0.42)
for n, note in zip(range(10, 0, -1), [55, 57, 59, 60, 62, 64, 65, 67, 69, 71]):  # climbs up to the C of midnight
    kick(-n, 0.9)
    tom(-n, 43, 0.5)
    stab(-n, [note, note + 12], 0.34, 0.55)
    bell(-n, note + 12, 0.24)
for i in range(32): put("drums", -4 + i / 8, SNARE, 0.05 + 0.4 * (i / 32) ** 2)

# ---------------------------------------------------------------- midnight: a burst of four rings, then the year
boom(0, 1.25)
crackle(0.3, 3.2, 90, 0.2)
pad(0, 3.1, [48, 60, 64, 67, 72, 76], 0.15, (7000, 1500), 0.003, 0.4)
for i, note in enumerate([72, 76, 79, 84]):
    stab(0.45 * i, [note - 12, note], 0.24)
    bell(0.45 * i, note + 12, 0.2, 0.3 * (-1) ** i)
for i, rate in enumerate([1, 2, 3, 4, 6]): wub(i * 0.52, 1, 36, rate, 0.55, 1.3)
for i, chord in enumerate([F, G, Am, G]):
    at = 3 + 1.4 * i
    boom(at, 0.62)
    pad(at, 1.42, chord[1], 0.13, (4500, 1600), 0.003, 0.08)
    wub(at, 1.4 / BEAT, chord[0], [1, 1.5, 2, 3][i], 0.5, 1.1)
    for q in range(8): pluck(at + q * 0.175, chord[1][q % 4] + 12, 0.13, 0.6 * np.sin(q))
    bell(at, chord[1][3] + 12, 0.24)
fill(8.6 - 2 * BEAT, 2)

# ---------------------------------------------------------------- seventeen pieces
start = lambda piece: PIECES + (piece - 1) * 16 * BEAT


def accent(piece, gain=0.5): put("fx", start(piece), CRASH, 0.3 * gain * 2)


def rings(at, beats, chords, every=1.5, gain=0.26):  # a chord for every ring
    n = 0
    while n * every < beats:
        chord = chords[int(n * every // 4) % len(chords)]
        stab(at + n * every * BEAT, [x + (12 if n % 2 else 0) for x in chord[1]], gain, 0.42)
        n += 1


a = start(1); boom(a, 0.9); drums(a, hats=2)
for n in range(11): wub(a + n * 1.5 * BEAT, min(1.5, 16 - n * 1.5), DARK[int(n * 1.5 // 4)][0], [1 / 1.5, 2, 1 / 1.5, 4 / 1.5][n % 4])  # one for every ring
rings(a, 16, DARK)  # Ring volleys

a = start(2); accent(2); drums(a, hats=2)
for b in range(16): wub(a + b * BEAT, 1, DARK[b // 4][0], [1, 2, 2, 4][b % 4], 0.42)
# Comet chase: notes that run round and round
growl(a, 16 * BEAT, 45, 1 / BEAT, 0.16)
for i in range(64):
    chord = DARK[i // 16][1]
    pluck(a + i * BEAT / 4, chord[[0, 1, 2, 3, 2, 1][i % 6]] + 12, 0.26, np.sin(2 * np.pi * i / 32) * 0.9)

a = start(3); accent(3); drums(a, hats=2); bassline(a, DARK, (0.5, 0.75))  # Popping cubes: two at every beat
for b in range(16): wub(a + (b + 0.5) * BEAT, 0.5, DARK[b // 4][0] + 12 * (b % 4 == 3), 2, 0.42)
for b in range(16):
    chord = DARK[b // 4][1]
    for off, note, side in ((0, chord[b % 3] + 12, -0.6), (0.02, chord[(b + 2) % 4] + 12, 0.6)): pluck(a + (b + off) * BEAT, note, 0.3, side)
    bell(a + b * BEAT, chord[(b * 3) % 4] + 24, 0.14, 0.7 * (-1) ** b, 0.7)

a = start(4); accent(4); half_time(a)  # Colour sweeps: one every beat and a half
for n in range(11): wub(a + n * 1.5 * BEAT, min(1.5, 16 - n * 1.5), BRIGHT[int(n * 1.5 // 4)][0], [1 / 1.5, 3 / 1.5][n % 2], 0.5, 1.2)
for n in range(11):
    whoosh(a + n * 1.5 * BEAT, 2.4 * BEAT, 0.9 * (-1) ** n, 0.3)
    pad(a + n * 1.5 * BEAT, 1.5 * BEAT, BRIGHT[min(3, int(n * 1.5 // 4))][1], 0.13, (700, 5000), 0.02)

a = start(5); accent(5); drums(a, hats=2); bassline(a, BRIGHT, (0.25, 0.5, 0.75))  # Pinwheel
for i, note in enumerate([72, 69, 72, 76, 74, 71, 74, 79, 76, 72, 76, 81, 79, 76, 74, 71]): lead(a + i * BEAT, note, 0.95 * BEAT, 0.2, 0.5 * np.sin(i * np.pi / 4))
for bar in range(4): pad(a + bar * 4 * BEAT, 4 * BEAT, BRIGHT[bar][1], 0.08, (900, 3000))

a = start(6); accent(6); drums(a, 8, hats=0); bassline(a, DARK)  # Tumbling cubes: three sides take turns, faster half way
steps = [b for b in range(8)] + [8 + k / 1.5 for k in range(12)]
for k, b in enumerate(steps):
    chord = DARK[int(b // 4)]
    note = [chord[1][3], chord[1][1], chord[0] + 24][k % 3]
    stab(a + b * BEAT, [note, note + 7 if k % 3 == 2 else note + 12], 0.3)
    tom(a + b * BEAT, [55, 50, 43][k % 3], 0.6)
    wub(a + b * BEAT, 1 if b < 8 else 1 / 1.5, chord[0] + (12, 7, 0)[k % 3], 1 if b < 8 else 1.5, 0.46)
for b in range(8, 16): kick(a + b * BEAT)

a = start(7); drums(a, clap=False, hats=2, gain=0.8)  # Hexagon tunnel: rushing in, faster and faster
riser(a, 16 * BEAT, 0.45)
for q in range(4): growl(a + q * 4 * BEAT, 4 * BEAT, 45, [1, 1.5, 2, 3][q] / BEAT, 0.24)
for b in range(16): wub(a + b * BEAT, 1, 33 + b // 4, [1, 2, 3, 4, 4, 6, 6, 8][b // 2], 0.36 + 0.012 * b, 0.5 + 0.06 * b)  # the wobble speeds up too
n, x = 0, 0.0
while x < 15.8:
    x = (-1 + (1 + 0.08 * n * 1.25) ** 0.5) / 0.04
    if x < 15.8: stab(a + x * BEAT, [57 + (n % 6), 69 + (n % 6)], 0.22, 0.25)
    n += 1

a = start(8)  # Pictures: a heart that beats, a star, a glass, a butterfly
put("fx", a, CRASH, 0.35)
for bar, chord in enumerate([F, C, G, Am]): pad(a + bar * 4 * BEAT, 4.1 * BEAT, chord[1], 0.1, (900, 1800), 0.15, 0.3)
for b in range(4): put("drums", a + b * BEAT, KICK, 0.7); put("drums", a + (b + 0.28) * BEAT, KICK, 0.4)
for i, note in enumerate([84, 91, 88, 96, 91, 88, 84, 91]): bell(a + (4 + i / 2) * BEAT, note, 0.17, 0.8 * (-1) ** i)
for b in (8, 9, 10, 11): bell(a + b * BEAT, 98, 0.2, 0.5, 0.9); bell(a + (b + 0.04) * BEAT, 103, 0.16, -0.5, 0.9)  # clink
for i in range(16): pluck(a + (12 + i / 4) * BEAT, [81, 84, 88, 84][i % 4] + (0, 3)[i // 8 % 2], 0.17, np.sin(i * 0.8))
fill(a + 14 * BEAT, 2)

a = start(9)  # The year again: a boom for every digit
for n, chord in enumerate([F, G, Am, G]):
    at = a + n * 4 * BEAT
    boom(at, 0.75)
    pad(at, 3.9 * BEAT, [chord[0] + 12] + chord[1], 0.15, (6000, 900), 0.003)
    for off in (2, 3, 3.5): kick(at + off * BEAT, 0.8)
    stab(at + 2 * BEAT, chord[1], 0.26)
    for b, rate in enumerate([1, 2, 3, 4]): wub(at + b * BEAT, 1, chord[0], rate, 0.56, 1.2)
    bell(at, chord[1][2] + 12, 0.24)

a = start(10); accent(10); drums(a, hats=2)  # Climbing arrows: always upwards
for b in range(16): wub(a + b * BEAT, 1, DARK[b // 4][0] + [0, 3, 5, 7][b % 4], 2, 0.45)
scale = [57, 60, 62, 64, 67, 69, 72, 74, 76, 79, 81, 84, 86, 88, 91, 93]
for i in range(64): pluck(a + i * BEAT / 4, scale[(i % 8) + (i // 8) % 8], 0.26, -0.8 + 1.6 * (i % 8) / 7)
for bar in range(4): pad(a + bar * 4 * BEAT, 4 * BEAT, DARK[bar][1], 0.08, (700, 3500))

a = start(11); accent(11)  # Equaliser: all drums and bass
half_time(a, gain=1.05)
for b, (rate, up) in enumerate([(1, 0), (3, 0), (2, 12), (4, 0), (1.5, 0), (1.5, 0), (6, 7), (2, 0)] * 2): wub(a + b * BEAT, 1, DARK[b // 4][0] + up, rate, 0.62, 1.4)
for bar in range(4): growl(a + bar * 4 * BEAT, 3.9 * BEAT, DARK[bar][0] + 12, 1.5 / BEAT, 0.26)
for b in range(16): stab(a + b * BEAT, [DARK[b // 4][1][(b * b) % 4] + 12], 0.24, 0.2); tom(a + (b + 0.75) * BEAT, 45 + (b * 5) % 9, 0.35)

a = start(12); accent(12)  # Kaleidoscope: a tune and its mirror image
for b in range(0, 16, 2): kick(a + b * BEAT, 0.7); put("drums", a + (b + 1) * BEAT, CLAP, 0.35)
for bar, chord in enumerate([F, C, G, Am]):
    pad(a + bar * 4 * BEAT, 4.05 * BEAT, chord[1], 0.13, (800, 2600), 0.2)
    bass(a + bar * 4 * BEAT, chord[0], 3.7 * BEAT, 0.26)
    for i, step in enumerate([0, 1, 2, 3, 3, 2, 1, 0]):
        bell(a + (bar * 4 + i / 2) * BEAT, chord[1][step] + 12, 0.17, -0.7); bell(a + (bar * 4 + i / 2) * BEAT, chord[1][3 - step] + 12, 0.17, 0.7)

a = start(13); accent(13); drums(a); bassline(a, BRIGHT)  # Double helix: two voices that wind around each other
for b in range(16): wub(a + b * BEAT, 1, BRIGHT[b // 4][0], [2, 1][b % 2], 0.34, 0.6)
for i in range(32):
    chord = BRIGHT[i // 8][1]
    lead(a + i * BEAT / 2, chord[[0, 1, 2, 3, 2, 1, 0, 1][i % 8]] + 12, 0.46 * BEAT, 0.14, -0.7)
    lead(a + i * BEAT / 2, chord[[3, 2, 1, 0, 1, 2, 3, 2][i % 8]], 0.46 * BEAT, 0.14, 0.7)

a = start(14); accent(14); drums(a, hats=0)
for b in range(16): wub(a + b * BEAT, 1, BRIGHT[b // 4][0], [1, 1, 2, 3][b % 4], 0.45)  # Searchlights: a fanfare
for b, notes, beats in [(0, [65, 69, 72], 1.5), (1.5, [65, 69, 72], .5), (2, [69, 72, 77], 2), (4, [67, 71, 74], 1.5), (5.5, [67, 71, 74], .5), (6, [71, 74, 79], 2),
                        (8, [69, 72, 76], 1.5), (9.5, [69, 72, 76], .5), (10, [72, 76, 81], 2), (12, [71, 74, 79], 3), (15, [67, 71, 74], 1)]:
    pad(a + b * BEAT, beats * BEAT * 0.95, notes, 0.24, (4500, 2200), 0.015, 0.06)
fill(a + 15 * BEAT, 1)


def sing(at, tune, first, last, gain=0.3, high=True):
    for b, note, beats in tune:
        if not first <= b < last: continue
        when = at + (b - first) * BEAT
        lead(when, note + 12, beats * BEAT * 0.97, gain * 0.8)
        lead(when, note, beats * BEAT * 0.97, gain * 0.5, -0.4)
        if high: bell(when, note + 24, 0.05, 0.5)


def backing(at, chords, gain=0.12):
    for bar, chord in enumerate(chords):
        for b in range(8): pad(at + (bar * 4 + b / 2) * BEAT, 0.47 * BEAT, chord[1], gain, (3600, 2400), 0.004, 0.05)
    for bar, chord in enumerate(chords):
        for b, rate in enumerate([2, 2, 3, 4] if bar % 2 else [1, 2, 1, 2]): wub(at + (bar * 4 + b) * BEAT, 1, chord[0], rate, 0.5, 1.1)


for piece, first in ((15, 0), (16, 16)):  # Rainbow swirl, Cubes and rings: Waltzing Matilda
    a = start(piece); accent(piece, 0.8); drums(a, hats=2); sing(a, MATILDA, first, first + 16); backing(a, TUNE_CHORDS[first // 4 : first // 4 + 4])
for b in range(0, 16, 2): put("fx", start(16) + b * BEAT, CRASH, 0.12, 0.6 * (-1) ** (b // 2))

a = start(17)  # Build-up
riser(a, 15.7 * BEAT, 0.6)
for bar, chord in enumerate([F, G, Am, G]): pad(a + bar * 4 * BEAT, 4 * BEAT, chord[1], 0.12, (500 + 900 * bar, 1400 + 1000 * bar), 0.01, 0.03)
b, k = 0.0, 0
while b < 15.6:
    put("drums", a + b * BEAT, SNARE, 0.14 + 0.45 * (b / 16) ** 1.5)
    if b < 12 and b % 1 == 0: kick(a + b * BEAT, 0.75)
    b += 1 if b < 4 else 0.5 if b < 8 else 0.25 if b < 12 else 0.125
for b in range(4, 16): stab(a + b * BEAT, [55 + b, 67 + b], 0.2)

# ---------------------------------------------------------------- the finale: the chorus, then a hit for every ring from the hub
a = FINALE
boom(a, 1.1)
crackle(a, 20, 260, 0.13)
drums(a, 32, hats=2, gain=1.05)
sing(a, MATILDA, 0, 32, 0.34)
backing(a, TUNE_CHORDS, 0.14)
for b in range(4, 32, 4): put("fx", a + b * BEAT, CRASH, 0.24, 0.4 * (-1) ** (b // 4))
for b in range(16, 24):  # cubes
    for side in (-0.7, 0.7): pluck(a + b * BEAT, TUNE_CHORDS[b // 4][1][b % 4] + 12, 0.2, side)
for b in range(32, 40):
    chord = [F, F, G, G, Am, Am, G, G][b - 32]
    kick(a + b * BEAT, 1.0); tom(a + b * BEAT, 45 + (b - 32), 0.7); put("fx", a + b * BEAT, CRASH, 0.2)
    pad(a + b * BEAT, 0.8 * BEAT, chord[1], 0.17, (5000, 2000), 0.003, 0.05)
    wub(a + b * BEAT, 1 if b < 39 else 0.8, chord[0], [1, 1, 2, 2, 3, 3, 4, 6][b - 32], 0.6, 1.4)
    lead(a + b * BEAT, [72, 74, 76, 77, 79, 81, 83, 83][b - 32], 0.85 * BEAT, 0.28)
for i in range(24): put("drums", a + (34 + i / 4) * BEAT, SNARE, 0.08 + 0.35 * i / 24)

# The wall holds its breath, and then the last burst: five rings
boom(LAST, 1.4)
crackle(LAST + 0.2, 7, 220, 0.2)
pad(LAST, 7.5, [48, 60, 64, 67, 72, 76, 79], 0.17, (8000, 500), 0.003, 4.5)
bass(LAST, 36, 5, 0.3)
for i, note in enumerate([72, 76, 79, 84, 88]):
    stab(LAST + 0.35 * i, [note - 12, note], 0.26, 0.5)
    bell(LAST + 0.35 * i, note + 12, 0.24, 0.5 * (-1) ** i, 3)
for i in range(26): bell(LAST + 2 + i * 0.24, [84, 88, 91, 96, 100][int(rng.integers(5))], 0.11 * (1 - i / 28), rng.uniform(-0.9, 0.9), 2)

# ---------------------------------------------------------------- mixing
duck = np.ones(N)  # everything else makes room for the kick drum
dip = 1 - 0.55 * np.exp(-clock(0.32) * 11) * np.clip((0.32 - clock(0.32)) * 12, 0, 1)
for at in kicks:
    i = int((at + LEAD) * SR)
    duck[i : i + len(dip)] = np.minimum(duck[i : i + len(dip)], dip[: N - i])
bus["music"] *= duck[:, None] ** 1.6
bus["bass"] *= duck[:, None]
bus["wub"] *= duck[:, None] ** 1.5
t = clock(2.2)
echo = [band(rng.normal(size=len(t)), 250, 6000) * np.exp(-t * 3.2) for _ in range(2)]
send = 0.5 * bus["music"] + 0.8 * bus["bells"] + 0.35 * bus["fx"] + 0.08 * bus["drums"]
wet = np.stack([fftconvolve(send[:, c], echo[c] / np.sqrt((echo[c] ** 2).sum()))[:N] for c in range(2)], 1)
mix = bus["drums"] * 0.8 + bus["bass"] * 0.7 + bus["wub"] * 1.0 + bus["music"] * 0.95 + bus["bells"] * 0.85 + bus["fx"] * 0.75 + 0.3 * wet
mix = np.stack([band(mix[:, c], 32) for c in range(2)], 1)
mix = np.tanh(mix * 1.05)
mix *= 0.89 / abs(mix).max()
mix[-SR:] *= np.linspace(1, 0, SR)[:, None]

out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).parent.parent / "public" / "midnight.mp3"
with tempfile.NamedTemporaryFile(suffix=".wav") as file:
    with wave.open(file.name, "wb") as w:
        w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes((mix * 32767).astype("<i2").tobytes())
    # A constant bit rate, so that players can jump to an exact moment.
    subprocess.run([imageio_ffmpeg.get_ffmpeg_exe(), "-y", "-loglevel", "error", "-i", file.name, "-codec:a", "libmp3lame",
                    "-b:a", "192k", "-metadata", "title=Chromance at midnight", str(out)], check=True)
print(out, f"{out.stat().st_size / 1e6:.1f} MB")
