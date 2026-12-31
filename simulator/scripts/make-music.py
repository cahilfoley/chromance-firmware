# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy", "scipy", "imageio-ffmpeg"]
# ///
"""Mixes the music for New Year's Eve and saves it as public/midnight.mp3. Run with: uv run scripts/make-music.py

A DJ set of three tracks by Of Far Different Nature (https://fardifferent.carrd.co), all CC0 and all in A minor. The timing
comes from midnight_show.cpp. Before midnight the set runs at 120 beats a minute, so that every second is a beat. At
midnight the drop comes, and from then on it follows the show: 17 pieces of 4 bars, and a finale of 10.

Midnight is LEAD seconds into the file. The first minute is silent, which leaves time to line a speaker up with the clock.
"""
import subprocess, sys, tempfile, urllib.request, wave
from pathlib import Path

import imageio_ffmpeg
import numpy as np
from scipy.signal import butter, fftconvolve, sosfilt

SR = 44100
LEAD, END = 120.0, 184.0
PIECES, FINALE, LAST = 8.6, 150.0, 171.5  # seconds after midnight
BEAT = (FINALE - PIECES) / (16 * 17)
FFMPEG = imageio_ffmpeg.get_ffmpeg_exe()
SITE = "https://opengameart.org/sites/default/files/Of%20Far%20Different%20Nature%20-%20"
TRACKS = {  # address, tempo, when its first bar begins, gain
    "vengeance": (SITE + "Vengeance%20%28CC0%29.mp3", 128.0, 0.0, 1.0),
    "bouncer": (SITE + "Bouncer%20%28CC0%29.mp3", 128.0, 0.032, 1.0),
    "contact": (SITE + "Ai%20Contact%20%28CC0%29.mp3", 140.0, 0.0, 1.12),
}
# The set, in bars. Track, first bar, number of bars.
BEFORE = [("bouncer", 0, 8), ("vengeance", 0, 22)]  # exactly a minute
OPENING = ("vengeance", 22, 4)
SHOW = [
    ("vengeance", 26, 12),  # Ring volleys, Comet chase, Popping cubes
    ("bouncer", 8, 16),  # Colour sweeps, Pinwheel, a breather for the Tumbling cubes, a build-up through the Hexagon tunnel
    ("vengeance", 4, 4),  # Pictures
    ("contact", 8, 12),  # The year again, Climbing arrows, Equaliser: the heavy one
    ("vengeance", 12, 4),  # Kaleidoscope
    ("bouncer", 24, 12),  # Double helix, Searchlights, Rainbow swirl
    ("vengeance", 0, 4),  # Cubes and rings
    ("vengeance", 18, 4),  # Build-up
    ("vengeance", 22, 10),  # Finale
]
rng = np.random.default_rng(2027)
N = int((LEAD + END) * SR)
mix, extra = np.zeros((N, 2)), np.zeros((N, 2))
clock = lambda seconds: np.arange(int(seconds * SR)) / SR


def read(path, *filters):
    raw = subprocess.run([FFMPEG, "-loglevel", "error", "-i", path, *filters, "-ac", "2", "-ar", str(SR), "-f", "f32le", "-"], capture_output=True, check=True)
    return np.frombuffer(raw.stdout, np.float32).reshape(-1, 2).astype(float)


def band(sound, low=None, high=None):
    if low: sound = sosfilt(butter(2, low, "hp", fs=SR, output="sos"), sound, axis=0)
    if high: sound = sosfilt(butter(2, high, "lp", fs=SR, output="sos"), sound, axis=0)
    return sound


def add(target, at, sound, gain=1.0):
    start = int(round((at + LEAD) * SR))
    sound = sound[: max(0, N - start)]
    target[start : start + len(sound)] += (sound if sound.ndim == 2 else sound[:, None]) * gain


cache = Path(tempfile.gettempdir()) / "chromance-music"
cache.mkdir(exist_ok=True)
stretched = {}


def bars(name, first, count, bar_seconds):
    """Cut some bars out of a track at another tempo, with its pitch kept."""
    url, tempo, begin, gain = TRACKS[name]
    path = cache / f"{name}.mp3"
    if not path.exists():
        request = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
        path.write_bytes(urllib.request.urlopen(request, timeout=60).read())
    speed = 240 / tempo / bar_seconds
    if (name, speed) not in stretched:
        stretched[name, speed] = read(path, "-af", f"rubberband=tempo={speed:.8f}:transients=crisp:pitchq=quality") * gain
    edge = int(0.006 * SR)  # a short fade at each cut, so that it doesn't click
    start = int(round((begin / speed + first * bar_seconds) * SR)) - edge
    sound = stretched[name, speed][max(0, start) : start + edge + int(round(count * bar_seconds * SR))].copy()
    if start < 0: sound = np.vstack([np.zeros((-start, 2)), sound])
    ramp = np.linspace(0, 1, edge)[:, None]
    sound[:edge] *= ramp
    sound[-edge:] *= ramp[::-1]
    return sound


def lay(at, piece, bar_seconds):
    add(mix, at - 0.006, bars(*piece, bar_seconds))
    return at + piece[2] * bar_seconds


# ---------------------------------------------------------------- the set
at = -60.0
for piece in BEFORE: at = lay(at, piece, 2.0)
fade = int(6 * SR)
start = int((LEAD - 60) * SR)
mix[start : start + fade] *= np.linspace(0.1, 1, fade)[:, None]
lay(0.0, OPENING, 4 * BEAT)
at = PIECES
for piece in SHOW: at = lay(at, piece, 4 * BEAT)
assert abs(at - (FINALE + 40 * BEAT)) < 1e-6
# The wall goes quiet just before the last burst. After it, the tune rings out.
cut = int((LEAD + FINALE + 40 * BEAT) * SR)
mix[cut : int((LEAD + LAST) * SR)] = 0
end = bars("vengeance", 12, 4, 4 * BEAT)
add(mix, LAST, end * np.linspace(1, 0, len(end))[:, None] ** 1.5, 0.8)
hit = bars("vengeance", 22, 1, 4 * BEAT)[: int(1.9 * BEAT * SR)]
hit[-2000:] *= np.linspace(1, 0, 2000)[:, None]
add(mix, LAST - 0.006, hit)

# ---------------------------------------------------------------- accents for what the wall does
t = clock(0.4)
KICK = np.sin(2 * np.pi * (48 * t + 5.5 * (1 - np.exp(-t * 30)))) * np.exp(-t * 8) + 0.2 * rng.normal(size=len(t)) * np.exp(-t * 250)
CRASH = band(rng.normal(size=(int(3 * SR), 2)), 3000) * np.exp(-clock(3) * 1.6)[:, None]
t = clock(2.6)
BOOM = np.sin(2 * np.pi * (40 * t + 6 * (1 - np.exp(-t * 9)))) * np.exp(-t * 2) + 0.6 * band(rng.normal(size=len(t)), 60, 1200) * np.exp(-t * 3)
for n in range(10, 0, -1):  # a hit for every number
    add(extra, -n, KICK, 0.75 + 0.03 * (10 - n))
    add(extra, -n, CRASH[: int(0.5 * SR)] * np.exp(-clock(0.5) * 9)[:, None], 0.16)
add(extra, 0, BOOM, 0.6)
for i in range(4): add(extra, 3 + 1.4 * i, CRASH, 0.12)  # the digits of the year
for piece in (1, 4, 9, 13, 16): add(extra, PIECES + (piece - 1) * 16 * BEAT, CRASH, 0.2)
for when in (0, FINALE, LAST): add(extra, when, CRASH, 0.32)
add(extra, FINALE, BOOM, 0.45)
add(extra, LAST, BOOM, 0.8)
for i in range(5): add(extra, LAST + 0.35 * i, CRASH[: SR], 0.12)

# ---------------------------------------------------------------- mastering
echo = band(rng.normal(size=(int(3 * SR), 2)), 250, 7000) * np.exp(-clock(3) * 2.2)[:, None]
echo /= np.sqrt((echo**2).sum(0))
send = np.zeros((N, 2))
for when, seconds in ((-0.35, 0.35), (PIECES - 0.6, 0.35), (FINALE + 39 * BEAT, BEAT), (LAST, 0.9)):  # tails that fill the gaps
    a, b = int((when + LEAD) * SR), int((when + seconds + LEAD) * SR)
    send[a:b] = mix[a:b]
wet = np.stack([fftconvolve(send[:, c], echo[:, c])[:N] for c in range(2)], 1)
out = np.tanh((mix + extra + 0.35 * wet) * 0.95)
out *= 0.89 / abs(out).max()
out[-SR:] *= np.linspace(1, 0, SR)[:, None]

path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).parent.parent / "public" / "midnight.mp3"
with tempfile.NamedTemporaryFile(suffix=".wav") as file:
    with wave.open(file.name, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes((out * 32767).astype("<i2").tobytes())
    # A constant bit rate, so that players can jump to an exact moment.
    subprocess.run([FFMPEG, "-y", "-loglevel", "error", "-i", file.name, "-codec:a", "libmp3lame", "-b:a", "256k",
                    "-metadata", "title=Chromance at midnight", "-metadata", "artist=Of Far Different Nature (CC0)", str(path)], check=True)
print(path, f"{path.stat().st_size / 1e6:.1f} MB")
