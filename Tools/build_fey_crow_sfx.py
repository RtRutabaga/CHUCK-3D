"""Blender 4.5.14 (for its audio decoder and numpy): real caws for the Deepwood crows (Claude, 2026-11-29; the user:
"find download an implement real crow caws for the crows in deep wood").

blender --background --factory-startup --python Tools/build_fey_crow_sfx.py
  <- SourceAssets/Audio/SFX/Feywild/Source/BigSoundBank/bsb_2764-2767.mp3 ("Crow #1-#4") and bsb_0754.mp3 ("Crows"),
     Joseph Sardin, CC0, fetched by Tools/Fetch-FeySounds.ps1 and recorded in its manifest
  -> SourceAssets/Audio/SFX/SFX_FeyCrowCall_00-05.wav and fey-crow-sfx-manifest.json (Tools/import_fey_sfx.py)

  FeyCrowCall_00-03   each short recording, its silence trimmed (found by level, not by hand)
  FeyCrowCall_04-05   the two loudest separate calls in the longer crows recording
The synthesised SFX_FeyCrowCaw_00/01 (gen_fey_delights_sfx.py) are no longer played.
"""
from pathlib import Path
import hashlib, json, sys, wave

import aud
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'SourceAssets/Audio/SFX/Feywild/Source/BigSoundBank'
OUT = ROOT / 'SourceAssets/Audio/SFX'
SR = 48000
PEAK = 10 ** (-3 / 20)
MANIFEST = {}


def load(path):
    s = aud.Sound(str(path)).resample(SR, False)
    a = np.asarray(s.data(), dtype=np.float64)
    return a.mean(axis=1) if a.ndim > 1 else a


def envelope(a, ms=10):
    hop = int(ms / 1000 * SR)
    return np.sqrt(np.convolve(a ** 2, np.ones(hop) / hop, 'same')), hop


def trim(a, rel=.06, pad=.03):
    env, _ = envelope(a)
    on = np.nonzero(env > rel * env.max())[0]
    if not len(on): return a
    return a[max(0, on[0] - int(pad * SR)):min(len(a), on[-1] + int(2 * pad * SR))]


def highpass(a, hz=180.):
    k = np.exp(-2 * np.pi * hz / SR); y = np.empty_like(a); z = 0.
    for i, v in enumerate(a): z = (1 - k) * v + k * z; y[i] = z
    return a - y


def write(name, a, gain_db=0.):
    a = a - a.mean(); m = np.abs(a).max() or 1.
    a = a / m * PEAK * 10 ** (gain_db / 20)
    i = int(.004 * SR); o = min(len(a), int(.05 * SR))
    a[:i] *= np.linspace(0, 1, i); a[-o:] *= np.linspace(1, 0, o)
    pcm = (np.clip(a, -1, 1) * 32767).astype('<i2')
    path = OUT / f'{name}.wav'
    with wave.open(str(path), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes(pcm.tobytes())
    MANIFEST[name] = {'seconds': round(len(a) / SR, 2), 'loop': False, 'sha256': hashlib.sha256(path.read_bytes()).hexdigest()}
    print('CHUCK_FEY_CROW_SFX', name, f'{len(a) / SR:.2f}s')


for k, sid in enumerate(['2764', '2765', '2766', '2767']):
    raw = load(SRC / f'bsb_{sid}.mp3')
    print('CHUCK_FEY_CROW_SOURCE', sid, f'{len(raw) / SR:.2f}s')
    write(f'SFX_FeyCrowCall_{k:02d}', trim(highpass(raw)))

# The longer recording: the loudest calls with quiet on either side (a call is a burst of 0.2-0.7 s).
crows = highpass(load(SRC / 'bsb_0754.mp3'))
print('CHUCK_FEY_CROW_SOURCE 0754', f'{len(crows) / SR:.2f}s')
env, _ = envelope(crows, 20)
gate = env > .25 * env.max()
calls, i = [], 0
while i < len(gate):
    if gate[i]:
        j = i
        while j < len(gate) and (gate[j] or gate[min(len(gate) - 1, j + int(.08 * SR))]): j += 1
        if .15 * SR < j - i < .9 * SR: calls.append((env[i:j].max(), i, j))
        i = j + 1
    else: i += 1
calls.sort(reverse=True)
print('CHUCK_FEY_CROW_CALLS', len(calls), [(round(a / SR, 2), round((b - a) / SR, 2)) for _, a, b in calls[:6]])
if len(calls) < 2: raise RuntimeError('too few calls found in bsb_0754')
for k, (_, a, b) in enumerate(calls[:2]):
    write(f'SFX_FeyCrowCall_{4 + k:02d}', crows[max(0, a - int(.04 * SR)):b + int(.12 * SR)])

(OUT / 'fey-crow-sfx-manifest.json').write_text(json.dumps({'sources': 'Feywild/Source/manifest.json: bsb_2764-2767 (Crow #1-#4), bsb_0754 (Crows); Joseph Sardin, CC0.', 'sounds': MANIFEST}, indent=1) + '\n', encoding='utf-8')
print('CHUCK_FEY_CROW_SFX_READY', len(MANIFEST))
