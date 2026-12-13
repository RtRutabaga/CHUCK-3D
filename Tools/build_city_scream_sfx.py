"""Blender 4.5.14 (for its audio decoder and numpy): D6's screams (Claude, 2026-12-13; the user: "if you can download and
implement some screaming in the background that would be a nice touch").

blender --background --factory-startup --python Tools/build_city_scream_sfx.py
  <- SourceAssets/Audio/SFX/City/Source/Freesound/fs_*.mp3 (CC0; Tools/Fetch-CityScreams.ps1, manifest-screams.json)
  -> SourceAssets/Audio/SFX/City/SFX_*.wav (Tools/import_city_traffic_sfx.py, CHUCK_SFX_ONLY=SFX_*Scream* / SFX_Crowd*)

  SFX_ScreamMan_00-05    six men's screams, trimmed: a businessman as a raptor takes him down
  SFX_ScreamWoman_00-03  four women's screams, trimmed: fleeing
  SFX_CrowdPanicLoop_00  30 s of crowds in panic layered (three recordings, offset), a seamless loop, under it all
  SFX_CrowdPanicLoop_01  another 30 s of the same, from other stretches, for a second source across the street
"""
from pathlib import Path
import wave

import aud
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'SourceAssets/Audio/SFX/City/Source/Freesound'
OUT = ROOT / 'SourceAssets/Audio/SFX/City'
SR = 48000
PEAK = 10 ** (-2 / 20)


def load(sid):
    s = aud.Sound(str(SRC / f'fs_{sid}.mp3')).resample(SR, False)
    a = np.asarray(s.data(), dtype=np.float64)
    return a.mean(axis=1) if a.ndim > 1 else a


def envelope(a, ms=20):
    hop = int(ms / 1000 * SR)
    return np.sqrt(np.convolve(a ** 2, np.ones(hop) / hop, 'same'))


def trim(a, rel=.06, pad=.02):
    env = envelope(a)
    on = np.nonzero(env > rel * env.max())[0]
    return a if not len(on) else a[max(0, on[0] - int(pad * SR)):min(len(a), on[-1] + int(4 * pad * SR))]


def norm(a):
    a = a - a.mean(); return a / (np.abs(a).max() or 1.)


def rms_norm(a, target=.18):
    a = a - a.mean(); r = np.sqrt(np.mean(a ** 2)) or 1.
    return a * (target / r)


def write(name, a, fades=True):
    m = np.abs(a).max() or 1.
    a = a / m * PEAK
    if fades:
        i = int(.004 * SR); o = min(len(a), int(.08 * SR))
        a[:i] *= np.linspace(0, 1, i); a[-o:] *= np.linspace(1, 0, o)
    pcm = (np.clip(a, -1, 1) * 32767).astype('<i2')
    with wave.open(str(OUT / f'{name}.wav'), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes(pcm.tobytes())
    print('CHUCK_CITY_SCREAM_SFX', name, f'{len(a) / SR:.2f}s')


# (2026-12-13, the user: "one of the male screams sounds like a poor recording quality") 03 was 222582, an 8 kHz recording
# (nothing above 1.8 kHz); now a man's cry out of 173945 (48 kHz), 11.7 to 13.4 s in.
for k, sid in enumerate(['220818', '220819', '221544', ('173945', 11.7, 1.7), '460036', '759458']):
    a = load(sid[0])[int(sid[1] * SR):int((sid[1] + sid[2]) * SR)] if isinstance(sid, tuple) else load(sid)
    write(f'SFX_ScreamMan_{k:02d}', trim(a)[:int(2.6 * SR)])
for k, sid in enumerate(['220814', '222585', '222528', '609973']):
    write(f'SFX_ScreamWoman_{k:02d}', trim(load(sid))[:int(2.8 * SR)])

# The crowd: each recording levelled to the same loudness, looped to length, laid over one another at offsets.
N, X = int(30 * SR), int(2.5 * SR)
def stretch(a, start):
    a = rms_norm(trim(a, .02))
    a = np.roll(a, -int(start * SR) % len(a))
    reps = int(np.ceil((N + X) / len(a))) + 1
    return np.tile(a, reps)[:N + X]
def loop(parts):
    mix = sum(stretch(load(sid), s) * g for sid, s, g in parts)
    ramp = np.linspace(0, 1, X)
    mix[:X] = mix[:X] * ramp + mix[N:N + X] * (1 - ramp)
    return mix[:N]
write('SFX_CrowdPanicLoop_00', loop([('491405', 2., 1.), ('435716', 20., .8), ('459101', 1., .6), ('249671', 0., .45)]), fades=False)
write('SFX_CrowdPanicLoop_01', loop([('435716', 70., 1.), ('491405', 17., .7), ('173945', 4., .55), ('459101', 9., .5)]), fades=False)
