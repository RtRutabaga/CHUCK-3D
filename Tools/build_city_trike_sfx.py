"""Blender 4.5.14 (for its audio decoder and numpy): the city tricycle's sounds (Claude, 2026-12-10; the user: "download
squeaky tricycle wheel audio for it (not too loud)").

blender --background --factory-startup --python Tools/build_city_trike_sfx.py
  <- SourceAssets/Audio/SFX/City/Source/BigSoundBank/bsb_3324.mp3, bsb_1275.mp3 (Joseph Sardin, CC0; Tools/Fetch-TrikeSounds.ps1)
  -> SourceAssets/Audio/SFX/City/SFX_Trike*.wav (Tools/import_city_trike_sfx.py)

  SFX_TrikeSqueak_00-07  single squeaks cut from "Repetitive squeaking #2" (the loudest eight, each from its onset to the
                         next quiet, faded out): CityTrike plays one at each half turn of the pedals, pitched by speed
  SFX_TrikeRoll_00       "Plastic pedal tractor" (a plastic pedal toy on concrete): 6 s, a seamless loop, under the squeaks
                         by speed
"""
from pathlib import Path
import wave

import aud
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'SourceAssets/Audio/SFX/City/Source/BigSoundBank'
OUT = ROOT / 'SourceAssets/Audio/SFX/City'
SR = 48000
PEAK = 10 ** (-3 / 20)


def load(sid):
    a = np.asarray(aud.Sound(str(SRC / f'bsb_{sid}.mp3')).resample(SR, False).data(), dtype=np.float64)
    return a.mean(axis=1) if a.ndim > 1 else a


def envelope(a, ms=8):
    hop = max(1, int(ms / 1000 * SR))
    return np.sqrt(np.convolve(a ** 2, np.ones(hop) / hop, 'same'))


def write(name, a, peak=PEAK):
    a = a - a.mean()
    a = a / max(1e-9, np.abs(a).max()) * peak
    with wave.open(str(OUT / f'{name}.wav'), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes((np.clip(a, -1, 1) * 32767).astype('<i2').tobytes())
    print('CHUCK_TRIKE_SFX', name, f'{len(a) / SR:.2f}s')


# ---- squeaks: onsets where the envelope rises through a threshold after a quiet
sq = load('3324')
env = envelope(sq)
hi, lo = .35 * env.max(), .12 * env.max()
events, i, n = [], 0, len(sq)
while i < n:
    if env[i] > hi:
        s = i
        while s > 0 and env[s] > lo * .6: s -= 1
        e = i
        while e < n and env[e] > lo: e += 1
        if .05 * SR < e - s < .6 * SR: events.append((env[s:e].max(), s, e))
        i = e + int(.03 * SR)
    else:
        i += 1
print('CHUCK_TRIKE_SQUEAK_EVENTS', len(events))
events.sort(reverse=True)
for k, (_, s, e) in enumerate(sorted(events[:8], key=lambda t: t[1])):
    a = sq[max(0, s - int(.005 * SR)):min(n, e + int(.04 * SR))].copy()
    fade = min(len(a) // 3, int(.04 * SR))
    a[-fade:] *= np.linspace(1, 0, fade)
    a[:int(.003 * SR)] *= np.linspace(0, 1, int(.003 * SR))
    write(f'SFX_TrikeSqueak_{k:02d}', a)

# ---- rolling: 6 s from the middle of the toy's ride, its tail crossfaded into its head
ro = load('1275')
env = envelope(ro, 50)
seconds, fade = 6., .5
L, F = int(seconds * SR), int(fade * SR)
best, at = -1, 0
for s in range(int(2 * SR), len(ro) - L - F - int(2 * SR), int(.25 * SR)):
    w = env[s:s + L + F]
    score = w.mean() / (w.std() + 1e-9)          # (loud and steady)
    if score > best: best, at = score, s
a = ro[at:at + L + F].copy()
x = np.linspace(0, 1, F)
a[:F] = a[:F] * x + a[L:L + F] * (1 - x)
write('SFX_TrikeRoll_00', a[:L])
