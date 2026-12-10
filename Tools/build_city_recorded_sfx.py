"""Blender 4.5.14 (for its audio decoder and numpy): the night city's recorded traffic sounds (Claude, 2026-12-09; the user:
"if there's any useful free resources for cars, raccoons, or elsewhere, feel free to implement").

blender --background --factory-startup --python Tools/build_city_recorded_sfx.py
  <- SourceAssets/Audio/SFX/City/Source/BigSoundBank/bsb_*.mp3 (Joseph Sardin, CC0; Tools/Fetch-CitySounds.ps1, manifest.json)
  -> SourceAssets/Audio/SFX/City/SFX_*.wav (Tools/import_city_traffic_sfx.py)

  SFX_CarHorn_00, _02   "Recent car horn #1", "Car horn #4" (a car bearing down on him), trimmed
  SFX_CarHorn_01        "Bus horn", its first blast
  SFX_CarSkid_00        "Screeching tires #1": under the hit
  SFX_CarPass_00, _01   "Car passing 50km/h #12", "#3": 4 s round the loudest moment (a car going by him close)
  SFX_HighwayWet_00     "Highway": 24 s, a seamless loop (its tail crossfaded into its head), heard near the highway
  SFX_RaccoonGrowl_00-02 "Growling cat #1-#3" (Feywild/Source/BigSoundBank, fetched for the Feywild), trimmed and a
                        little higher: the raccoons' warning growl before a lunge (BigSoundBank has no raccoon)
The tyre-and-engine loops on the nearest cars and the hit's thump stay synthesised (Tools/build_city_traffic_sfx.py).
"""
from pathlib import Path
import wave

import aud
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'SourceAssets/Audio/SFX/City/Source/BigSoundBank'
OUT = ROOT / 'SourceAssets/Audio/SFX/City'
SR = 48000
PEAK = 10 ** (-2 / 20)


def load(sid, src=SRC):
    s = aud.Sound(str(src / f'bsb_{sid}.mp3')).resample(SR, False)
    a = np.asarray(s.data(), dtype=np.float64)
    return a.mean(axis=1) if a.ndim > 1 else a


def envelope(a, ms=20):
    hop = int(ms / 1000 * SR)
    return np.sqrt(np.convolve(a ** 2, np.ones(hop) / hop, 'same'))


def trim(a, rel=.05, pad=.02):
    env = envelope(a)
    on = np.nonzero(env > rel * env.max())[0]
    return a if not len(on) else a[max(0, on[0] - int(pad * SR)):min(len(a), on[-1] + int(4 * pad * SR))]


def first_burst(a, rel=.15, gap=.12):
    """The first sound in a recording of several (up to the first quiet longer than gap seconds)."""
    a = trim(a); env = envelope(a); quiet = env < rel * env.max()
    run, need = 0, int(gap * SR)
    for i, q in enumerate(quiet):
        run = run + 1 if q else 0
        if run > need and i > int(.25 * SR): return a[:i - need + int(.03 * SR)]
    return a


def write(name, a, gain_db=0., fades=True):
    a = a - a.mean(); m = np.abs(a).max() or 1.
    a = a / m * PEAK * 10 ** (gain_db / 20)
    if fades:
        i = int(.004 * SR); o = min(len(a), int(.06 * SR))
        a[:i] *= np.linspace(0, 1, i); a[-o:] *= np.linspace(1, 0, o)
    pcm = (np.clip(a, -1, 1) * 32767).astype('<i2')
    with wave.open(str(OUT / f'{name}.wav'), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes(pcm.tobytes())
    print('CHUCK_CITY_RECORDED_SFX', name, f'{len(a) / SR:.2f}s')


write('SFX_CarHorn_00', trim(load('0257')))
write('SFX_CarHorn_02', trim(load('0260')))
write('SFX_CarHorn_01', first_burst(load('3594')))
write('SFX_CarSkid_00', trim(load('2368'))[:int(1.6 * SR)])
for k, sid in enumerate(['2996', '2987']):
    a = load(sid); peak = int(np.argmax(envelope(a, 100)))
    write(f'SFX_CarPass_{k:02d}', a[max(0, peak - int(2.4 * SR)):peak + int(1.6 * SR)])
hw = load('0122'); n, x = int(24 * SR), int(2 * SR)
seg = hw[int(10 * SR):int(10 * SR) + n + x].copy()
ramp = np.linspace(0, 1, x)
seg[:x] = seg[:x] * ramp + seg[n:n + x] * (1 - ramp)
write('SFX_HighwayWet_00', seg[:n], fades=False)
FEY = ROOT / 'SourceAssets/Audio/SFX/Feywild/Source/BigSoundBank'
for k, sid in enumerate(['1885', '1886', '1887']):
    a = trim(load(sid, FEY))[:int(1.8 * SR)]
    # up about three semitones (a smaller throat than the cat's): resampled shorter
    idx = np.arange(0, len(a) - 1, 1.19)
    write(f'SFX_RaccoonGrowl_{k:02d}', np.interp(idx, np.arange(len(a)), a))
