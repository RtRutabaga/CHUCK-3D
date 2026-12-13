"""Blender 4.5.14 (for its audio decoder and numpy): D6's police (Claude, 2026-12-13).

blender --background --factory-startup --python Tools/build_city_police_sfx.py
  <- SourceAssets/Audio/SFX/City/Source/{Freesound,BigSoundBank}/ (CC0; Tools/Fetch-CityPolice.ps1, manifest-police.json)
  -> SourceAssets/Audio/SFX/City/SFX_*.wav (Tools/import_city_traffic_sfx.py, CHUCK_SFX_ONLY=SFX_Police* / SFX_ShellCase* / SFX_Siren*)

  SFX_PoliceShot_00-06  pistol shots, each one report with its tail (1.1 s at most)
  SFX_ShellCase_00-01   a 9 mm case on concrete (the first bounce run)
  SFX_SirenLoop_00      a US police siren, 10 s, a seamless loop (far off down the street)
"""
from pathlib import Path
import wave

import aud
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'SourceAssets/Audio/SFX/City/Source'
OUT = ROOT / 'SourceAssets/Audio/SFX/City'
SR = 48000
PEAK = 10 ** (-2 / 20)


def load(rel):
    s = aud.Sound(str(SRC / rel)).resample(SR, False)
    a = np.asarray(s.data(), dtype=np.float64)
    return a.mean(axis=1) if a.ndim > 1 else a


def envelope(a, ms=10):
    hop = max(1, int(ms / 1000 * SR))
    return np.sqrt(np.convolve(a ** 2, np.ones(hop) / hop, 'same'))


def bursts(a, rel=.25, gap=.18):
    """Onsets of each separate report (rising over rel of the peak after gap s of quiet)."""
    env = envelope(a); thr = rel * env.max(); out = []; last = -1e9
    for i in np.nonzero(env > thr)[0]:
        if i - last > gap * SR: out.append(i)
        last = i
    return out


def cut(a, start, length):
    s = max(0, start - int(.005 * SR)); return a[s:s + int(length * SR)].copy()


def write(name, a, fades=True):
    a = a - a.mean(); m = np.abs(a).max() or 1.; a = a / m * PEAK
    if fades:
        i = int(.002 * SR); o = min(len(a), int(.15 * SR))
        a[:i] *= np.linspace(0, 1, i); a[-o:] *= np.linspace(1, 0, o) ** 2
    pcm = (np.clip(a, -1, 1) * 32767).astype('<i2')
    with wave.open(str(OUT / f'{name}.wav'), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes(pcm.tobytes())
    print('CHUCK_CITY_POLICE_SFX', name, f'{len(a) / SR:.2f}s')


k = 0
for rel in ['Freesound/fs_163456.mp3', 'Freesound/fs_371440.mp3', 'Freesound/fs_391328.mp3', 'Freesound/fs_253736.mp3', 'Freesound/fs_668348.mp3']:
    a = load(rel); b = bursts(a)
    write(f'SFX_PoliceShot_{k:02d}', cut(a, b[0] if b else 0, 1.1)); k += 1
a = load('BigSoundBank/bsb_0438.mp3')
for on in bursts(a)[:2]:
    write(f'SFX_PoliceShot_{k:02d}', cut(a, on, 1.1)); k += 1
for j, rel in enumerate(['BigSoundBank/bsb_1355.mp3', 'BigSoundBank/bsb_1356.mp3']):
    a = load(rel); b = bursts(a, .15, .4)
    write(f'SFX_ShellCase_{j:02d}', cut(a, b[0] if b else 0, .9))
a = load('Freesound/fs_458566.mp3')
N, X = int(10 * SR), int(1.5 * SR)
seg = a[int(1 * SR):int(1 * SR) + N + X].copy()
ramp = np.linspace(0, 1, X)
seg[:X] = seg[:X] * ramp + seg[N:N + X] * (1 - ramp)
write('SFX_SirenLoop_00', seg[:N], fades=False)
