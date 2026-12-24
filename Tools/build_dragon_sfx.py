"""Sounds for the desert's frozen world (Claude, 2026-12-24): the blue dragon's voice and lightning, and ice under the rat.

python (with numpy; Blender 4.5.14's own has it) Tools/build_dragon_sfx.py
  <- SourceAssets/Audio/SFX/ (already in the project: its CC0 storm recordings, its own synthetic beasts, its CC0 slab cracks)
  -> SourceAssets/Audio/SFX/SFX_Dragon*.wav, SFX_Ice*.wav and dragon-sfx-manifest.json (Tools/import_desert_sfx.py, CHUCK_SFX_MANIFEST)

  DragonGrowl_00-02   low in the chest, now and then while it watches him
  DragonRoar_00-01    when it first sees him on the ice
  DragonCharge_00     the wind-up: sparks gathering, faster and faster, over a rising hum (1.5 s)
  DragonBreath_00-02  the strike: a near thunderclap's crack, the arc's harsh buzz for as long as it runs (.75 s), the rumble after
  IceStep_00-07       claws ticking on hard ice; IceSlide_Loop  sliding down it; IceGroan_00-03  the pool's ice ringing, as lake ice does
Nothing is downloaded. Made by numbers, not by ear: Claude cannot hear them.
"""
from pathlib import Path
import json, wave
import numpy as np

D = Path(__file__).resolve().parents[1] / 'SourceAssets/Audio/SFX'; SR = 48000; MAN = {}; rng = np.random.default_rng(1224)


def load(n):
    with wave.open(str(D / f'{n}.wav')) as w:
        assert w.getsampwidth() == 2, n
        a = np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(float).reshape(-1, w.getnchannels()).mean(1) / 32768; r = w.getframerate()
    return a if r == SR else np.interp(np.arange(0, len(a), r / SR), np.arange(len(a)), a)


def band(a, lo, hi):
    F = np.fft.rfft(a); f = np.fft.rfftfreq(len(a), 1 / SR); return np.fft.irfft(F / (1 + (lo / np.maximum(f, 1)) ** 4) / (1 + (f / hi) ** 4), len(a))


def slow(a, k): return np.interp(np.arange(0, len(a) - 1, k), np.arange(len(a)), a)          # k < 1: lower and longer
def norm(a): return a / (np.abs(a).max() + 1e-9)
def fit(a, n): return a[:n] if len(a) >= n else np.concatenate([a, np.zeros(n - len(a))])
def fade(a, i=.004, o=.15): a = a.copy(); n, m = max(1, int(i * SR)), int(o * SR); a[:n] *= np.linspace(0, 1, n); a[-m:] *= np.linspace(1, 0, m) ** 1.5; return a


def write(name, a, src, loop=False, db=-3.):
    a = norm(a) * 10 ** (db / 20)
    with wave.open(str(D / f'{name}.wav'), 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((a * 32767).astype('<i2').tobytes())
    MAN[name] = {'loop': loop, 'seconds': round(len(a) / SR, 3), 'source': src}; print('CHUCK_DRAGON_SFX', name, f'{len(a) / SR:.2f}s rms {np.sqrt((a ** 2).mean()):.3f}')


def sparks(n, rate):
    """Snapping sparks: rate(t 0..1) a second, each a few ms of hard noise."""
    out = np.zeros(n + 2000); p = np.clip(rate(np.linspace(0, 1, n)) / SR, 0, 1)
    for i in np.flatnonzero(rng.random(n) < p): m = int(rng.uniform(.0008, .006) * SR); out[i:i + m] += rng.standard_normal(m) * np.exp(-np.linspace(0, 5, m)) * rng.uniform(.2, 1) ** 2
    return band(out[:n], 900, 12000)


for k in range(3): a, b = norm(slow(load(f'SFX_FeyBeastGrowl_0{k}'), .62)), norm(slow(load('SFX_TRexGrowl_00'), (.8, .72, .88)[k])); n = max(len(a), len(b)); write(f'SFX_DragonGrowl_0{k}', fade(band(fit(a, n) + .7 * fit(b, n), 35, 5200), .06, .4), 'FeyBeastGrowl, TRexGrowl lowered')
for k in range(2): a, b = norm(slow(load(f'SFX_TRexRoar_0{k}'), .82)), norm(slow(load(f'SFX_FeyBeastRoar_0{k}'), .66)); n = max(len(a), len(b)); write(f'SFX_DragonRoar_0{k}', fade(band(fit(a, n) + .8 * fit(b, n), 35, 8000), .03, .5), 'TRexRoar, FeyBeastRoar lowered')
n = int(1.5 * SR); t = np.arange(n) / SR; u = t / 1.5
hum = sum(np.sin(2 * np.pi * h * np.cumsum(70 + 60 * u ** 2) / SR + h) / h for h in range(1, 14)); inhale = band(rng.standard_normal(n), 250, 1800)
write('SFX_DragonCharge_00', fade(.8 * norm(sparks(n, lambda x: 14 + 420 * x ** 2.5)) * (.3 + .7 * u) + .32 * norm(hum) * u ** 2 + .3 * norm(inhale) * u * (1 - u ** 6), .05, .04), 'synthetic')
for k in range(3):
    cl = norm(load(f'SFX_StormThunderNear_0{k + 1}')); on = max(0, int(np.argmax(np.abs(cl) > .35)) - 300); n = int(3. * SR); cl = fit(cl[on:], n); t = np.arange(n) / SR
    live = np.clip(1 - (t - .72) / .1, 0, 1); gate = .35 + .65 * (np.sin(2 * np.pi * 118 * t + 2 * np.cumsum(rng.standard_normal(n)) / 900) > .1); buzz = band(rng.standard_normal(n) * gate, 400, 9000)
    roar = fit(norm(slow(load(f'SFX_BeholderRoar_0{k % 2}'), .75)), n)
    write(f'SFX_DragonBreath_0{k}', fade(cl + (.42 * norm(buzz) + .5 * norm(sparks(n, lambda x: 260 + 0 * x))) * live + .25 * roar * np.exp(-t * 1.2), .001, .9), f'StormThunderNear_0{k + 1} (CC0), BeholderRoar, synthetic arc', db=-1.5)
cr = [norm(load(f'SFX_TempleSlabCrack_0{i}')) for i in range(2)]
for k in range(8):
    n = int(.16 * SR); t = np.arange(n) / SR; c = cr[k % 2]; i = int(rng.integers(0, len(c) - n)); y = .35 * norm(band(c[i:i + n], 1800, 9000)) * np.exp(-t * 60)
    for d in (0, rng.uniform(.006, .016), rng.uniform(.018, .034)):                      # three claws, one after another, on something hard and thick
        j = int(d * SR); m = n - j; f = rng.uniform(2600, 4300); q = np.arange(m) / SR; y[j:] += rng.uniform(.4, .9) * (np.sin(2 * np.pi * f * q) * np.exp(-q * 420) + .5 * np.sin(2 * np.pi * f * 1.73 * q) * np.exp(-q * 620) + .5 * band(rng.standard_normal(m), 3000, 11000) * np.exp(-q * 700))
    write(f'SFX_IceStep_0{k}', fade(y + .5 * np.sin(2 * np.pi * 190 * t) * np.exp(-t * 55), .0008, .05), 'TempleSlabCrack (CC0), synthetic', db=-6.)
n, x = 6 * SR, SR // 2; m = n + x; lfo = lambda f: .5 + .5 * np.interp(np.arange(m) / SR * f, np.arange(64), rng.uniform(-1, 1, 64))
s = norm(band(rng.standard_normal(m), 2300, 6500)) * (.35 + .65 * lfo(9)) + .8 * norm(band(rng.standard_normal(m), 130, 420)) * (.6 + .4 * lfo(4)) + .25 * norm(sparks(m, lambda q: 30 + 0 * q))
h = np.linspace(0, 1, x); y = s[:n].copy(); y[:x] = s[:x] * np.sqrt(h) + s[n:] * np.sqrt(1 - h); write('SFX_IceSlide_Loop', y, 'synthetic', True, -6.)
for k in range(4):                                                                        # a plate of ice carries the high notes faster than the low: each crack arrives as a falling chirp
    n = int(2.6 * SR); t = np.arange(n) / SR; y = np.zeros(n)
    for e, a in ((0, 1), (rng.uniform(.16, .3), .45), (rng.uniform(.45, .8), .2)): q = np.maximum(t - e, 0); f = 90 + (2400 + 700 * k) / (1 + (q * (26 - 3 * k)) ** 1.6); y += a * (t >= e) * np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-q * 5.5) * np.minimum(1, q * 900)
    write(f'SFX_IceGroan_0{k}', fade(band(y, 80, 4200) + .3 * norm(band(rng.standard_normal(n), 60, 200)) * np.exp(-t * 6), .001, .5), 'synthetic', db=-6.)
(D / 'dragon-sfx-manifest.json').write_text(json.dumps({'license': 'original (synthetic) and CC0 recordings already in the project; Tools/build_dragon_sfx.py', 'sounds': MAN}, indent=1) + '\n')
