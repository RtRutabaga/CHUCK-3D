"""The way home's sounds (Claude, 2027-01-01; DesertBlast.cpp, HomeVortex.h). No bell anywhere: the user asked for the "ding" out.

blender --background --factory-startup --python Tools/build_home_sfx.py
  <- sounds already in the project (SourceAssets/Audio/SFX) and synthesis  -> SFX_Home*.wav, home-sfx-manifest.json
     (import: Tools/import_desert_sfx.py with CHUCK_SFX_MANIFEST=home-sfx-manifest.json)

  Boom_00    the blast: a sub that falls away under it, the air struck, a long dark tail;  Boom_01  the same, shorter: the song's hits, a land shut
  Riser_00   2.0 s drawn in to a hit, and cut off by it;  Whoosh_00-02  the lens going by;  Vortex_Loop  inside it
  Mend_00-01 a world shutting: stone and torn air drawn together, quicker and quicker, home at 3.1 s, then the land breathing out
Made by numbers, not by ear: Claude cannot hear them.
"""
from pathlib import Path
import json, wave
import aud
import numpy as np

D = Path(__file__).resolve().parents[1] / 'SourceAssets/Audio/SFX'; SR = 48000; MAN = {}; rng = np.random.default_rng(270101)


def norm(a): return a / (np.abs(a).max() + 1e-9)
def load(n): s = aud.Sound(str(D / f'{n}.wav')); a = s.data().astype(float).mean(1); r = s.specs[0]; return norm(a if r == SR else np.interp(np.arange(0, len(a), r / SR), np.arange(len(a)), a))
def fit(a, n): return a[:n] if len(a) >= n else np.concatenate([a, np.zeros(n - len(a))])
def band(a, lo, hi): F = np.fft.rfft(a); f = np.fft.rfftfreq(len(a), 1 / SR); return np.fft.irfft(F / (1 + (lo / np.maximum(f, 1)) ** 4) / (1 + (f / hi) ** 4), len(a))
def noise(n, lo, hi): return norm(band(rng.standard_normal(n), lo, hi))
def fade(a, i=.004, o=.15): a = a.copy(); n, m = max(1, int(i * SR)), int(o * SR); a[:n] *= np.linspace(0, 1, n); a[-m:] *= np.linspace(1, 0, m) ** 1.5; return a
def env(n, pts): x, y = zip(*pts); return np.interp(np.arange(n) / SR, x, y)
def pitch(a, k): return np.interp(np.arange(0, len(a) - 1, k), np.arange(len(a)), a)
def drive(a, g): return np.tanh(norm(a) * g) / np.tanh(g)
def clear(a, g): a = norm(a); return a + g * band(a, 350, 7000)
def sweep(n, f0, f1, k=3.): u = np.arange(n) / n; return np.sin(2 * np.pi * np.cumsum(f1 + (f0 - f1) * np.exp(-u * k)) / SR)
def at(out, a, t, g=1.):
    i = int(t * SR); m = min(len(a), len(out) - i)
    if m > 64: out[i:i + m] += g * fade(a[:m], .002, min(.05, m / SR * .4))
    return out


def room(a, secs, wet, hi=3200):
    n = len(a); m = int(secs * SR); ir = band(rng.standard_normal(m), 90, hi) * np.exp(-np.arange(m) / SR * 5.5 / secs); ir /= np.sqrt((ir ** 2).sum()); return a + wet * np.fft.irfft(np.fft.rfft(a, 2 * n + m) * np.fft.rfft(ir, 2 * n + m), 2 * n + m)[:n]


def moving(n, c, width):
    """Noise through a band whose centre moves (c: Hz at each sample), by crossfading fixed bands an octave's third apart."""
    fs = 60 * 2 ** (np.arange(0, 27) / 3); w = np.log2(np.clip(c, 61, 20000)); out = np.zeros(n)
    for f in fs:
        g = np.exp(-((w - np.log2(f)) / width) ** 2)
        if g.max() > .02: out += g * noise(n, f / 1.25, f * 1.25)
    return norm(out)


def write(name, a, src, loop=False, db=-1.):
    a = norm(a - a.mean()) * 10 ** (db / 20)
    with wave.open(str(D / f'SFX_Home{name}.wav'), 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((a * 32767).astype('<i2').tobytes())
    P = np.abs(np.fft.rfft(a)) ** 2; f = np.fft.rfftfreq(len(a), 1 / SR); sh = [P[(f >= x) & (f < y)].sum() / P.sum() for x, y in ((0, 90), (90, 350), (350, 1400), (1400, 24000))]
    MAN[f'SFX_Home{name}'] = {'loop': loop, 'seconds': round(len(a) / SR, 3), 'source': src}; print('CHUCK_HOME_SFX', name, f'{len(a) / SR:.2f}s rms {20 * np.log10(np.sqrt((a ** 2).mean())):.1f} dB ends {abs(a[:20]).max():.3f} {abs(a[-20:]).max():.3f} sub/low/mid/high', ' '.join(f'{x:.2f}' for x in sh))


OWN = 'the project\'s own sounds, synthetic'
crack = [load('SFX_TempleSlabCrack_00'), load('SFX_TempleSlabCrack_01')]; fall = [load('SFX_TempleSlabFall_00'), load('SFX_TempleSlabFall_01')]; brk = load('SFX_SealBreak_00'); rumble = [load(f'SFX_EarthRumble_0{i}') for i in range(4)]
for name, secs, f0, big in (('Boom_00', 5.5, 92, 1.), ('Boom_01', 3.4, 78, .7)):
    n = int(secs * SR); t = np.arange(n) / SR; s = sweep(n, f0, 27, 5.) * np.exp(-t * (1.1 if big == 1 else 1.7)); hit = noise(n, 70, 900) * np.exp(-t * 9) + .7 * noise(n, 900, 7000) * np.exp(-t * 26); tail = noise(n, 50, 420) * np.exp(-t * 1.5) * (1 - np.exp(-t * 20))
    y = 1.1 * s + .95 * norm(hit) + .5 * tail; at(y, pitch(fall[0], .6), .0, .8); at(y, pitch(brk, .55), .02, .55 * big); at(y, pitch(rumble[1], .7), .15, .4 * big)
    write(name, fade(drive(clear(room(y, 2.6, .35), 1.1), 1.8), .001, 1.2), OWN)
n = int(2.0 * SR); u = np.arange(n) / n; y = moving(n, 120 * 2 ** (5.2 * u ** 1.6), .55) * (.04 + u ** 2.4) + .55 * np.sin(2 * np.pi * np.cumsum(45 + 130 * u ** 2.2) / SR) * u ** 1.8 + .45 * fit(pitch(brk, .8)[::-1][-n:], n) * u ** 1.5
y *= 1 + .35 * np.sin(2 * np.pi * np.cumsum(5 + 22 * u ** 2) / SR) * u; write('Riser_00', fade(drive(y, 1.5), .2, .025), OWN, db=-2.)
for k, (secs, c, lo, hi) in enumerate(((1.2, .5, 260, 2600), (.95, .42, 420, 4200), (1.5, .55, 170, 1700))):
    n = int(secs * SR); t = np.arange(n) / SR; x = (t - c * secs) / (.16 * secs); g = np.where(x < 0, np.exp(-np.abs(x) ** 1.3), np.exp(-np.abs(x) * .75)); f = lo + (hi - lo) * np.exp(-((t - c * secs * .94) / (.2 * secs)) ** 2); y = moving(n, f, .8) * g + .5 * noise(n, 60, 190) * g ** 1.6; write(f'Whoosh_0{k}', fade(drive(y, 1.3), .02, .2), 'synthetic', db=-2.)
# inside it: three winds that wander, a low chord of almost one note, a far roar; its end folded into its beginning
L = 14; X = 2; n = (L + X) * SR; t = np.arange(n) / SR; wander = lambda a, b, s: a * (b / a) ** (.5 + .5 * np.interp(t, np.arange(0, L + X + 3, 1.3), np.convolve(np.random.default_rng(s).uniform(-1, 1, len(np.arange(0, L + X + 3, 1.3))), (.3, .5, .3), 'same')))
y = .9 * moving(n, wander(170, 620, 1), .6) * (.7 + .3 * np.sin(t * 1.9)) + .5 * moving(n, wander(700, 2400, 2), .35) * (.6 + .4 * np.sin(t * 2.7 + 1)) + .22 * moving(n, wander(2600, 7000, 3), .4) * (.5 + .5 * np.sin(t * 1.3 + 2)) + .75 * noise(n, 40, 130)
y = norm(y) + .16 * sum(np.sin(2 * np.pi * f * t + 1.7 * np.sin(t * r)) for f, r in ((54.9, .5), (55.3, .7), (82.2, .4), (110.3, .6)))
x = X * SR; w = np.linspace(0, 1, x); b = y[:L * SR].copy(); b[:x] = y[:x] * np.sin(w * np.pi / 2) + y[L * SR:] * np.cos(w * np.pi / 2); write('Vortex_Loop', drive(b, 1.4), OWN, True, -3.)
for k in range(2):
    n = int(5.2 * SR); u = np.clip(np.arange(n) / SR / 3.1, 0, 1); pull = np.where(np.arange(n) < 3.1 * SR, 1., 0.); y = np.zeros(n); q = .25
    while q < 3.08:   # pieces of the land, grinding home
        v = (q / 3.1) ** 1.5; a = (crack + fall)[rng.integers(0, 4)]; i = rng.integers(0, max(1, len(a) - int(.5 * SR))); g = a[i:i + int(rng.uniform(.08, .4) * SR)]; at(y, pitch(norm(g), rng.uniform(.65, 1.3)), q, (.16 + .5 * v) * rng.uniform(.5, 1)); q += rng.uniform(.5, 1.2) * (.3 * (1 - v) + .035)
    grind = norm(band(fit(np.tile(rumble[2 + k], 4), n), 60, 900)) * u ** 1.2 * pull; air = moving(n, 200 * 2 ** (3.4 * u ** 2), .6) * u ** 2.2 * pull
    y = .8 * norm(y) + .5 * grind + .55 * air; i = int(3.1 * SR); m = n - i; t = np.arange(m) / SR; seal = 1.2 * sweep(m, 84, 34, 6.) * np.exp(-t * 3.) + .9 * noise(m, 80, 700) * np.exp(-t * 14) + .32 * noise(m, 250, 1900) * np.exp(-((t - .5) / .5) ** 2)
    y[i:] += 1.1 * norm(seal); write(f'Mend_0{k}', fade(drive(clear(room(y, 1.6, .25), 1.), 1.5), .08, .8), OWN, db=-2.)
(D / 'home-sfx-manifest.json').write_text(json.dumps({'sounds': MAN}, indent=1) + '\n', newline='\n')
