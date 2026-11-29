"""The shambling mound's sounds (Claude, 2026-11-29; docs/regions/FEYWILD-SHAMBLING-MOUND.md). Synthesised, no recordings.

blender --background --factory-startup --python Tools/build_fey_mound_sfx.py      (Blender 4.5.14, for its numpy)
  -> SourceAssets/Audio/SFX/SFX_FeyMound*.wav and fey-mound-sfx-manifest.json (Tools/import_fey_sfx.py imports them)

  FeyMoundRise        heaving itself up: a long wet creak of straining fibres, the rustle of its strands, a low groan (1.6 s)
  FeyMoundStep_00-02  a shambling step: a soft damp thud into leaf litter and a short rustle
  FeyMoundLash        the tendril lash: a whipping swish and a dry electric crackle running along it
  FeyMoundEngulf      pulled in: a deep wet gulp, then a muffled churning squeeze and groan (1.8 s)
  FeyMoundSpit        spat out: a heave of breath and a wet pop
  FeyMoundBreath      lying in wait or standing: a slow wet rasp, as if it breathes through rot (1.4 s)
"""
from pathlib import Path
import hashlib, json, math, wave

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'SourceAssets/Audio/SFX'
SR = 48000
PEAK = 10 ** (-3 / 20)
rng = np.random.default_rng(20261129)
MANIFEST = {}


def onepole(a, cut_hz, high=False):
    k = math.exp(-2 * math.pi * cut_hz / SR); y = np.empty_like(a); z = 0.
    for i, v in enumerate(a): z = (1 - k) * v + k * z; y[i] = z
    return a - y if high else y


def band(a, lo, hi): return onepole(onepole(a, hi), lo, high=True)


def fade(a, fin=.004, fout=.08):
    a = a.copy(); i = min(len(a), int(fin * SR)); o = min(len(a), int(fout * SR))
    if i: a[:i] *= np.linspace(0, 1, i)
    if o: a[-o:] *= np.linspace(1, 0, o)
    return a


def write(name, a, gain_db=0.):
    a = a - a.mean(); m = np.abs(a).max() or 1.
    a = fade(a / m * PEAK * 10 ** (gain_db / 20))
    pcm = (np.clip(a, -1, 1) * 32767).astype('<i2')
    path = OUT / f'{name}.wav'
    with wave.open(str(path), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes(pcm.tobytes())
    MANIFEST[name] = {'seconds': round(len(a) / SR, 2), 'loop': False, 'sha256': hashlib.sha256(path.read_bytes()).hexdigest()}
    print('CHUCK_FEY_MOUND_SFX', name, f'{len(a) / SR:.2f}s')


def creak(n, t, dur, base, rise, seed_shift=0.):
    rate = base + rise * (t / dur) ** 1.3 + 5. * np.sin(2 * np.pi * 2.3 * t + seed_shift)
    ph = np.cumsum(rate) / SR; clicks = np.zeros(n)
    for e in np.nonzero(np.diff(np.floor(ph)) > 0)[0]: clicks[e] = rng.uniform(.5, 1.)
    ring = np.zeros(n)
    for f, d in ((190., .02), (430., .01), (980., .004)):
        kt = np.arange(int(.06 * SR)) / SR; ring += np.convolve(clicks, np.sin(2 * np.pi * f * kt) * np.exp(-kt / d))[:n]
    return ring


# ---- rising: creak, rustle, groan
dur = 1.6; n = int(dur * SR); t = np.arange(n) / SR
env = np.minimum(1., t / .15) * np.minimum(1., (dur - t) / .3)
groan = np.sin(2 * np.pi * np.cumsum(48. + 14. * (t / dur) + 5. * np.sin(2 * np.pi * 1.3 * t)) / SR) * .7
groan += .3 * np.sin(2 * np.pi * np.cumsum(97. + 20. * (t / dur)) / SR)
rustle = band(rng.standard_normal(n), 1500., 6500.) * (.4 + .6 * np.abs(np.sin(2 * np.pi * 2.1 * t))) * .18
write('SFX_FeyMoundRise', (creak(n, t, dur, 22., 40.) * .8 + onepole(groan, 400.) + rustle) * env, -4.)

# ---- steps: damp thud and rustle
for k in range(3):
    dur = .45; n = int(dur * SR); t = np.arange(n) / SR
    f = 70. - 25. * np.minimum(1., t / .1) + 6 * k
    thud = np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t / .07) * np.minimum(1., t / .004)
    wet = band(rng.standard_normal(n), 250., 1800.) * np.exp(-t / .06) * .45
    rustle = band(rng.standard_normal(n), 2000., 7000.) * np.exp(-np.maximum(0., t - .02) / .12) * .15
    write(f'SFX_FeyMoundStep_{k:02d}', thud + wet + rustle, -9.)

# ---- the lash: swish and crackle
dur = .6; n = int(dur * SR); t = np.arange(n) / SR
sw_env = np.exp(-((t - .14) / .07) ** 2)
swish = band(rng.standard_normal(n), 500., 4000.) * sw_env
crack = np.zeros(n)
for at in np.sort(rng.uniform(.08, .5, 26)):
    i = int(at * SR); L = int(.004 * SR)
    if i + L < n: crack[i:i + L] += rng.uniform(.4, 1.) * rng.standard_normal(L) * np.exp(-np.arange(L) / (.0012 * SR))
crack = band(crack, 1500., 9000.) * np.minimum(1., t / .06) * np.exp(-np.maximum(0., t - .3) / .12)
write('SFX_FeyMoundLash', swish * .9 + crack * .9, -3.)

# ---- engulfed: gulp, churn, groan
dur = 1.8; n = int(dur * SR); t = np.arange(n) / SR
gulp_t = t; gulp = np.sin(2 * np.pi * (150. - 100. * np.minimum(1., gulp_t / .15)) * gulp_t) * np.exp(-((gulp_t - .08) / .06) ** 2)
churn = band(rng.standard_normal(n), 70., 480.) * (.5 + .5 * np.sin(2 * np.pi * 3.2 * t) ** 2) * np.minimum(1., np.maximum(0., t - .1) / .2)
groan = np.sin(2 * np.pi * np.cumsum(55. + 8. * np.sin(2 * np.pi * .7 * t)) / SR) * .45
sq = np.zeros(n)
for at in (.35, .8, 1.25):
    s_t = np.maximum(0., t - at); sq += np.sin(2 * np.pi * (200. - 110. * np.minimum(1., s_t / .1)) * s_t) * np.exp(-((s_t - .05) / .045) ** 2) * (t > at)
env = np.minimum(1., (dur - t) / .3)
write('SFX_FeyMoundEngulf', onepole((gulp * 1.2 + churn + groan + sq * .7) * env, 900.), -4.)

# ---- spat out: heave and pop
dur = .8; n = int(dur * SR); t = np.arange(n) / SR
heave = band(rng.standard_normal(n), 120., 1200.) * np.exp(-((t - .15) / .1) ** 2) * .8
pop_t = np.maximum(0., t - .22); pop = np.sin(2 * np.pi * np.cumsum(160. + 420. * np.exp(-pop_t / .02)) / SR) * np.exp(-pop_t / .05) * (t > .22)
rush = band(rng.standard_normal(n), 400., 3000.) * np.exp(-np.maximum(0., t - .25) / .18) * (t > .22) * .5
write('SFX_FeyMoundSpit', heave + pop + rush, -3.)

# ---- breath: slow wet rasp
dur = 1.4; n = int(dur * SR); t = np.arange(n) / SR
br_env = np.sin(np.pi * np.minimum(1., t / dur)) ** 1.5
rasp = band(rng.standard_normal(n), 180., 1400.) * br_env * (1. + .4 * np.sin(2 * np.pi * 17. * t))
bubble = np.zeros(n)
for at in np.sort(rng.uniform(.2, 1.2, 7)):
    s_t = np.maximum(0., t - at); bubble += np.sin(2 * np.pi * (320. + 200. * rng.random()) * s_t) * np.exp(-s_t / .02) * (t > at)
write('SFX_FeyMoundBreath', rasp + bubble * .15, -12.)

(OUT / 'fey-mound-sfx-manifest.json').write_text(json.dumps({'sources': 'Synthesised (Tools/build_fey_mound_sfx.py); no recordings.', 'sounds': MANIFEST}, indent=1) + '\n', encoding='utf-8')
print('CHUCK_FEY_MOUND_SFX_READY', len(MANIFEST))
