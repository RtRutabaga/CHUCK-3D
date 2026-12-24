"""Blender 4.5.14 (for its audio decoder and numpy): recorded plate, tread and steel for the desert's knights (Claude,
2026-12-23; the user: "download and implement better sound for them").

blender --background --factory-startup --python Tools/build_knight_sfx.py
  <- SourceAssets/Audio/SFX/Desert/Source/Knight/ (CC0, Tools/Fetch-KnightSounds.ps1)
  -> SourceAssets/Audio/SFX/SFX_Knight*.wav and knight-sfx-manifest.json (Tools/import_desert_sfx.py, CHUCK_SFX_MANIFEST)

  KnightStep_00-09    a heavy boot on stone with the harness moving over it (Vrymaa's courtyard and corridor walks), one tread each
  KnightAlert_00-02   he starts after the rat: the harness jolting (the armour take's quick steps) and a blade's ring
  KnightSwing_00-04   StarNinjas' sword swings
  KnightSkid_00-04    a scratch turned by the plate: StarNinjas' clashes, darker and shorter
Every cut is chosen by its onset, level and how quiet it is before and after, not by ear: Claude cannot hear them.
"""
from pathlib import Path
import json, wave
import aud
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'SourceAssets/Audio/SFX/Desert/Source/Knight'; OUT = ROOT / 'SourceAssets/Audio/SFX'; SR = 48000
MAN = {}


def load(f):
    a = np.asarray(aud.Sound(str(SRC / f)).resample(SR, False).data(), dtype=np.float64)
    return a.mean(axis=1) if a.ndim > 1 else a


def band(a, lo, hi):   # gentle spectral shelves (no ringing at these slopes)
    F = np.fft.rfft(a); f = np.fft.rfftfreq(len(a), 1 / SR)
    return np.fft.irfft(F * (1 / (1 + (lo / np.maximum(f, 1)) ** 4)) * (1 / (1 + (f / hi) ** 4)), len(a))


def fade(a, i=.004, o=.12):
    a = a.copy(); n = int(i * SR); m = min(len(a), int(o * SR)); a[:n] *= np.linspace(0, 1, n); a[-m:] *= np.linspace(1, 0, m) ** 1.5; return a


def write(name, a, source, db=-3.):
    a = a / (np.abs(a).max() + 1e-9) * 10 ** (db / 20)
    with wave.open(str(OUT / f'{name}.wav'), 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((a * 32767).astype('<i2').tobytes())
    MAN[name] = {'loop': False, 'seconds': round(len(a) / SR, 3), 'source': source}
    print('CHUCK_KNIGHT_SFX', name, f'{len(a) / SR:.2f}s rms {np.sqrt((a ** 2).mean()):.3f}')


def treads(a, count, t0, t1, tag, length=.62):
    n = 480; e = np.sqrt(np.array([np.mean(a[i:i + n] ** 2) for i in range(0, len(a) - n, n)])); c = []
    for i in range(int(t0 * 100), min(int(t1 * 100), len(e) - 70)):
        if e[i] > 2.2 * e[i - 4:i].mean() and e[i] >= .18 * e.max() and (not c or i - c[-1][1] > 45):
            pre = e[i - 12:i - 1].mean() / e[i:i + 12].max(); post = e[i + 50:i + 60].mean() / e[i:i + 12].max()
            c.append((pre + post, i))   # (the cleanest: quiet before it and by its end)
    return [(a[i * n - int(.012 * SR):i * n + int(length * SR)], f'{tag} at {i / 100:.2f} s') for _, i in sorted(c)[:count]]


yard, hall, plate = load('fs_770068.mp3'), load('fs_770066.mp3'), load('fs_770065.mp3')
harness = treads(plate, 6, .3, 16., 'Freesound 770065', .5)
for k, (x, s) in enumerate(treads(yard, 6, 1.5, 44., 'Freesound 770068') + treads(hall, 4, .5, 48., 'Freesound 770066')):
    h, hs = harness[k % len(harness)]; x = x / np.abs(x).max(); h = h / np.abs(h).max(); y = x.copy(); d = int(.03 * SR); m = min(len(h), len(y) - d); y[d:d + m] += .55 * h[:m]
    write(f'SFX_KnightStep_{k:02d}', fade(band(y, 55, 9000)), f'{s} + {hs}')
rings = [load(f'clashes/sword_clash.{i}.ogg') for i in (9, 6, 7)]
for k, t in enumerate((1.95, 7.35, 12.7)):
    x = plate[int(t * SR):int((t + 1.35) * SR)]; x = x / np.abs(x).max(); r = band(rings[k], 300, 6000); r = r / np.abs(r).max(); y = x.copy(); d = int(.22 * SR); m = min(len(r), len(y) - d); y[d:d + m] += .4 * r[:m]
    write(f'SFX_KnightAlert_{k:02d}', fade(band(y, 80, 9000), .01, .3), f'Freesound 770065 at {t} s + sword_clash')
for k, i in enumerate((1, 2, 5, 7, 8)): write(f'SFX_KnightSwing_{k:02d}', fade(band(load(f'swords/sword - StarNinjas/sword.{i}.ogg'), 120, 8000)), f'StarNinjas sword.{i}')
for k, i in enumerate((1, 3, 4, 8, 10)): write(f'SFX_KnightSkid_{k:02d}', fade(band(load(f'clashes/sword_clash.{i}.ogg')[:int(.7 * SR)], 200, 6500), .002, .3), f'StarNinjas sword_clash.{i}')
(OUT / 'knight-sfx-manifest.json').write_text(json.dumps({'license': 'CC0 1.0: Vrymaa (Freesound), StarNinjas (OpenGameArt); Tools/Fetch-KnightSounds.ps1', 'sounds': MAN}, indent=1) + '\n', encoding='utf-8')
