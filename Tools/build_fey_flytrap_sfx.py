"""The dense woods' giant flytraps' sounds (Claude, 2026-11-28; docs/regions/FEYWILD-DEEPWOOD-ROUTE.md). Synthesised, no
recordings.

blender --background --factory-startup --python Tools/build_fey_flytrap_sfx.py      (Blender 4.5.14, for its numpy)
  -> SourceAssets/Audio/SFX/SFX_FeyTrap*.wav and fey-flytrap-sfx-manifest.json (Tools/import_fey_sfx.py imports them)

  FeyTrapCreak_00-01   the tell as its jaws gape: a slow vegetable creak (a stick-slip groan of rubbing fibres, its pitch
                       rising as it strains) over a soft leafy rustle
  FeyTrapSnap_00-01    the strike: a wet, fleshy clap (a sharp broadband crack into a damp low thud) and a short slurp
  FeyTrapHold          him inside: a muffled churning squelch and the pod's low groan, as if heard through it (1.2 s)
  FeyTrapSpit          spat out: a wet pop and a breathy rush of air
"""
from pathlib import Path
import hashlib, json, math, wave

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'SourceAssets/Audio/SFX'
SR = 48000
PEAK = 10 ** (-3 / 20)
rng = np.random.default_rng(20261128)
MANIFEST = {}


def onepole(a, cut_hz, high=False):
    k = math.exp(-2 * math.pi * cut_hz / SR); y = np.empty_like(a); z = 0.
    for i, v in enumerate(a): z = (1 - k) * v + k * z; y[i] = z
    return a - y if high else y


def band(a, lo, hi): return onepole(onepole(a, hi), lo, high=True)


def fade(a, fin=.004, fout=.06):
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
    print('CHUCK_FEY_TRAP_SFX', name, f'{len(a) / SR:.2f}s')


# ---- the creak: stick-slip pulses (a train of tiny clicks whose rate rises), each ringing a little in the stalk
for k in range(2):
    dur = .75 + .1 * k; n = int(dur * SR); t = np.arange(n) / SR
    rate = 38. + 55. * (t / dur) ** 1.4 + 6. * np.sin(2 * np.pi * 3.1 * t + k)
    ph = np.cumsum(rate) / SR; clicks = np.zeros(n)
    edges = np.nonzero(np.diff(np.floor(ph)) > 0)[0]
    for e in edges: clicks[e] = rng.uniform(.6, 1.)
    ring = np.zeros(n)
    for f, d in ((310. + 40 * k, .012), (720., .006), (1450., .003)):
        kern_t = np.arange(int(.05 * SR)) / SR; kern = np.sin(2 * np.pi * f * kern_t) * np.exp(-kern_t / d)
        ring += np.convolve(clicks, kern)[:n]
    env = np.minimum(1., t / .08) * np.minimum(1., (dur - t) / .15)
    rustle = band(rng.standard_normal(n), 1800., 6000.) * .12 * env
    write(f'SFX_FeyTrapCreak_{k:02d}', (ring * env + rustle), -7.)

# ---- the snap: a crack, a damp thud, a short slurp
for k in range(2):
    dur = .55; n = int(dur * SR); t = np.arange(n) / SR
    crack = band(rng.standard_normal(n), 900., 7000.) * np.exp(-t / .012)
    f = 95. - 45. * np.minimum(1., t / .12)
    thud = np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t / .09) * np.minimum(1., t / .003)
    slurp_t = np.maximum(0., t - .07)
    slurp = np.sin(2 * np.pi * (600. - 380. * np.minimum(1., slurp_t / .18) + 40 * k) * slurp_t) * np.exp(-((slurp_t - .07) / .06) ** 2) * (t > .07) * .3
    wet = band(rng.standard_normal(n), 300., 2500.) * np.exp(-np.maximum(0., t - .03) / .07) * np.minimum(1., t / .02) * .35
    write(f'SFX_FeyTrapSnap_{k:02d}', crack * .8 + thud * .9 + slurp + wet, -2.)

# ---- the hold: muffled churn and groan through the pod
dur = 1.2; n = int(dur * SR); t = np.arange(n) / SR
churn = band(rng.standard_normal(n), 80., 520.) * (.55 + .45 * np.sin(2 * np.pi * 4.3 * t) ** 2)
groan = np.sin(2 * np.pi * np.cumsum(62. + 9. * np.sin(2 * np.pi * .9 * t)) / SR) * .5
squelch = np.zeros(n)
for at in (.18, .52, .83):
    s_t = np.maximum(0., t - at); squelch += np.sin(2 * np.pi * (240. - 120. * np.minimum(1., s_t / .1)) * s_t) * np.exp(-((s_t - .05) / .04) ** 2) * (t > at)
env = np.minimum(1., t / .1) * np.minimum(1., (dur - t) / .25)
write('SFX_FeyTrapHold', onepole((churn + groan + squelch * .6) * env, 700.), -6.)

# ---- the spit: a wet pop, then a breathy rush
dur = .7; n = int(dur * SR); t = np.arange(n) / SR
pop = np.sin(2 * np.pi * np.cumsum(180. + 500. * np.exp(-t / .02)) / SR) * np.exp(-t / .05)
rush = band(rng.standard_normal(n), 400., 3500.) * np.minimum(1., t / .03) * np.exp(-np.maximum(0., t - .05) / .2) * .6
write('SFX_FeyTrapSpit', pop + rush, -3.)

(OUT / 'fey-flytrap-sfx-manifest.json').write_text(json.dumps({'sources': 'Synthesised (Tools/build_fey_flytrap_sfx.py); no recordings.', 'sounds': MANIFEST}, indent=1) + '\n', encoding='utf-8')
print('CHUCK_FEY_TRAP_SFX_READY', len(MANIFEST))
