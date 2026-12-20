"""Blender 4.5.14 (for its audio decoder and numpy): ground breaking away into a rumble (Claude, 2026-12-19; the user: the
Phlegethos falling sound, in its parkour and in the Pit Fiend's encounter, "sounds a little too much like rocks hitting rocks
which is inaccurate ... a more fitting rumbling earth sound", there and for the city's crumbling overpass).

blender --background --factory-startup --python Tools/build_rumble_sfx.py
  <- SourceAssets/Audio/SFX/Rumble/Source/Freesound/fs_{222521,668067}.mp3 (CC0, fetched by Tools/Fetch-RumbleSounds.ps1)
  -> SourceAssets/Audio/SFX/SFX_EarthRumble_00..03.wav and rumble-sfx-manifest.json (imported by Tools/import_rumble_sfx.py)
  EarthRumble_00-01   soil and stone cracking open over a deep rumble (uagadugu's cracking earthquake), the tectonic rumble
                      under it for weight
  EarthRumble_02-03   a deep rumble of the ground giving way (EKVelika's tectonic movements), swelling in fast, the cracking
                      faint over it
Every cut is chosen by level (the loudest stretch, with its onset), not by ear: Claude cannot hear them, so none has been
auditioned.
"""
from pathlib import Path
import hashlib, json, wave
import aud
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'SourceAssets/Audio/SFX/Rumble/Source/Freesound'
OUT = ROOT / 'SourceAssets/Audio/SFX'
SR = 48000
PEAK = 10 ** (-3 / 20)
MANIFEST = {}


def load(n):
    s = aud.Sound(str(SRC / f'fs_{n}.mp3')).resample(SR, False)
    a = np.asarray(s.data(), dtype=np.float64)
    return a.mean(axis=1) if a.ndim > 1 else a


def lowpass(a, hz):
    # (vectorised one-pole: a few passes of a short moving average are close enough and fast)
    n = max(1, int(SR / (2 * np.pi * hz)))
    k = np.ones(n) / n
    for _ in range(3): a = np.convolve(a, k, 'same')
    return a


def highpass(a, hz): return a - lowpass(a, hz)


def env(a, win=.25):
    h = int(win * SR); m = len(a) // h
    return np.sqrt((a[:m * h].reshape(m, h) ** 2).mean(axis=1)), win


def loudest(a, seconds, avoid=()):
    e, win = env(a); k = int(seconds / win); best, at = -1, 0
    for i in range(0, len(e) - k):
        if any(abs(i * win - t) < seconds for t in avoid): continue
        v = e[i:i + k].mean()
        if v > best: best, at = v, i
    # start a little before the window's own rise: where the level first passes half of its peak, back from there
    t0 = at * win; pk = e[at:at + k].max(); j = at
    while j > 0 and e[j - 1] > pk * .35 and (at - j) * win < 1.: j -= 1
    t0 = max(0., j * win - .05)
    return a[int(t0 * SR):int((t0 + seconds) * SR)].copy(), t0


def norm(a): return a / (np.sqrt((a ** 2).mean()) + 1e-9)


def shape(a, fin=.03, fout=.9):
    a = a.copy(); i = int(fin * SR); o = int(fout * SR)
    a[:i] *= np.linspace(0, 1, i) ** .5
    a[-o:] *= np.linspace(1, 0, o) ** 1.5
    return a


def write(name, a, source):
    a = a - a.mean(); m = np.abs(a).max() or 1.
    a = shape(a / m * PEAK)
    pcm = (np.clip(a, -1, 1) * 32767).astype('<i2')
    path = OUT / f'{name}.wav'
    with wave.open(str(path), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes(pcm.tobytes())
    MANIFEST[name] = {'seconds': round(len(a) / SR, 2), 'loop': False, 'source': source, 'sha256': hashlib.sha256(path.read_bytes()).hexdigest()}
    print('CHUCK_RUMBLE_SFX', name, f'{len(a) / SR:.2f}s', source)


crack, deep = load('222521'), load('668067')
LEN = 3.2
c1, t1 = loudest(crack, LEN); c2, t2 = loudest(crack, LEN, (t1,))
d1, u1 = loudest(deep, LEN); d2, u2 = loudest(deep, LEN, (u1,))
deep_lo = [lowpass(d, 400.) for d in (d1, d2)]
write('SFX_EarthRumble_00', norm(c1) + .7 * norm(deep_lo[0]), f'fs_222521 from {t1:.2f} s + fs_668067 from {u1:.2f} s lowpassed 400 Hz')
write('SFX_EarthRumble_01', norm(c2) + .7 * norm(deep_lo[1]), f'fs_222521 from {t2:.2f} s + fs_668067 from {u2:.2f} s lowpassed 400 Hz')
write('SFX_EarthRumble_02', norm(deep_lo[0]) * 1.3 + .35 * norm(highpass(c2, 200.)), f'fs_668067 from {u1:.2f} s lowpassed 400 Hz + fs_222521 from {t2:.2f} s highpassed 200 Hz')
write('SFX_EarthRumble_03', norm(deep_lo[1]) * 1.3 + .35 * norm(highpass(c1, 200.)), f'fs_668067 from {u2:.2f} s lowpassed 400 Hz + fs_222521 from {t1:.2f} s highpassed 200 Hz')
(OUT / 'rumble-sfx-manifest.json').write_text(json.dumps({'sounds': MANIFEST}, indent=2) + '\n')
print('CHUCK_RUMBLE_SFX_DONE', len(MANIFEST))
