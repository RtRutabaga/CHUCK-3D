"""Blender 4.5.14 (for its audio decoder and numpy): recorded sand and wind for the Collided Desert (Claude, 2026-12-18; the
user: "better send effects such as when walking and natural subtle wind on the sand and better realistic sand effects when
going down the dunes").

blender --background --factory-startup --python Tools/build_desert_sfx.py
  <- SourceAssets/Audio/SFX/Desert/Source/Freesound/fs_{705743,383490,851733,627070,467301,697217,402710}.mp3
     (CC0, fetched by Tools/Fetch-DesertSounds.ps1 and recorded in its manifest)
  -> SourceAssets/Audio/SFX/SFX_Desert*.wav and desert-sfx-manifest.json (imported by Tools/import_desert_sfx.py)

  DesertStep_00-11     single footfalls in dry sand (felix.blume's sneakers on dry sand, Daphne_in_Wonderland's steps on
                       sand), each cut at an onset, quickened and brightened a little for a small animal's light feet
  DesertSlide_Loop     sand giving way and running under him on a slipface: thick sand movements layered with a slow pour
  DesertPour_00-03     short runs of sand (a shovel emptied slowly, a pour): his landings and the slide's start
  DesertWind_Loop      wind over an open desert plain, layered with a second desert wind (no birds, no crickets): the
                       desert's air, gusting in the game by its volume
Every cut is chosen by level (steadiest stretch for the loops, onsets for the one-shots), not by ear: Claude cannot hear
them, so none has been auditioned.
"""
from pathlib import Path
import hashlib, json, wave

import aud
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'SourceAssets/Audio/SFX/Desert/Source/Freesound'
OUT = ROOT / 'SourceAssets/Audio/SFX'
SR = 48000
PEAK = 10 ** (-3 / 20)
MANIFEST = {}


def load(n):
    s = aud.Sound(str(SRC / f'fs_{n}.mp3')).resample(SR, False)
    a = np.asarray(s.data(), dtype=np.float64)
    return a.mean(axis=1) if a.ndim > 1 else a


def cut(a, t0, t1): return a[int(t0 * SR):int(t1 * SR)].copy()


def speed(a, k):
    n = max(2, int(len(a) / k)); x = np.linspace(0, len(a) - 1, n)
    return np.interp(x, np.arange(len(a)), a)


def lowpass(a, hz):
    k = np.exp(-2 * np.pi * hz / SR); y = np.empty_like(a); z = 0.
    for i, v in enumerate(a): z = (1 - k) * v + k * z; y[i] = z
    return y


def highpass(a, hz): return a - lowpass(a, hz)


def fade(a, fin=.004, fout=.06):
    a = a.copy(); i = min(len(a), int(fin * SR)); o = min(len(a), int(fout * SR))
    if i: a[:i] *= np.linspace(0, 1, i)
    if o: a[-o:] *= np.linspace(1, 0, o)
    return a


def loop(a, xf=1.5):
    n = int(xf * SR); body = a[:-n].copy(); tail = a[-n:]
    w = np.sqrt(np.linspace(0, 1, n)); body[:n] = body[:n] * w + tail * np.sqrt(1 - w ** 2)
    return body


def rms_track(a, win=.5):
    h = int(win * SR); m = len(a) // h
    return np.sqrt((a[:m * h].reshape(m, h) ** 2).mean(axis=1)), win


def steadiest(a, seconds, skip=1.):
    env, win = rms_track(a); k = int(seconds / win); s0 = int(skip / win)
    best, at = 1e9, s0
    for i in range(s0, max(s0 + 1, len(env) - k - s0)):
        seg = env[i:i + k]; v = seg.std() / (seg.mean() + 1e-9)
        if v < best: best, at = v, i
    return cut(a, at * win, at * win + seconds), at * win


def norm(a): return a / (np.sqrt((a ** 2).mean()) + 1e-9)


def write(name, a, gain_db=0., loops=False, source=''):
    a = a - a.mean(); m = np.abs(a).max() or 1.
    a = a / m * PEAK * 10 ** (gain_db / 20)
    if not loops: a = fade(a)
    pcm = (np.clip(a, -1, 1) * 32767).astype('<i2')
    path = OUT / f'{name}.wav'
    with wave.open(str(path), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes(pcm.tobytes())
    MANIFEST[name] = {'seconds': round(len(a) / SR, 2), 'loop': loops, 'source': source, 'sha256': hashlib.sha256(path.read_bytes()).hexdigest()}
    print('CHUCK_DESERT_SFX', name, f'{len(a) / SR:.2f}s', source)


def onsets(a, min_gap=.25, rel=.2, ms=6):
    h = int(ms / 1000 * SR); env = np.sqrt(np.convolve(a ** 2, np.ones(h) / h, 'same'))
    floor = np.median(env); thr = floor + rel * (np.percentile(env, 99.5) - floor)
    out, last = [], -1e9
    for i in np.nonzero((env[1:] > thr) & (env[:-1] <= thr))[0]:
        if i - last > min_gap * SR: out.append(i); last = i
    return out, env


def steps(a, tag, count, length=.3, sp=1.12):
    """The cleanest separate footfalls: loud for their onset and quiet again before the next."""
    on, env = onsets(highpass(a, 120.), .3, .22)
    cands = []
    for i in on:
        s0 = max(0, i - int(.008 * SR)); seg = a[s0:s0 + int(length * SR)]
        if len(seg) < int(length * SR): continue
        pk = env[i:i + int(.08 * SR)].max(); tail = env[i + int(.22 * SR):i + int(length * SR)].mean()
        before = env[max(0, i - int(.12 * SR)):i].mean()
        cands.append(((tail + before) / (pk + 1e-9), -pk, s0, seg))
    cands.sort(key=lambda c: (c[0], c[1]))
    return [(s0, highpass(speed(seg, sp), 90.)) for _, _, s0, seg in cands[:count]]


# ---------------------------------------------------------------- footsteps
k = 0
for n, count in (('705743', 8), ('383490', 4)):
    for s0, seg in steps(load(n), n, count):
        write(f'SFX_DesertStep_{k:02d}', seg, 0., False, f'fs_{n} from {s0 / SR:.2f} s at 1.12x, highpassed 90 Hz'); k += 1

# ---------------------------------------------------------------- the slide: thick sand moving, a slow pour under it
LOOP_S = 12.
s1, a1 = steadiest(load('851733'), LOOP_S + 1.5)
s2, a2 = steadiest(load('627070'), LOOP_S + 1.5)
n = min(len(s1), len(s2))
write('SFX_DesertSlide_Loop', loop(highpass(norm(s1[:n]) + .6 * norm(s2[:n]), 70.)), -1., True, f'fs_851733 from {a1:.1f} s + fs_627070 from {a2:.1f} s')

# ---------------------------------------------------------------- short runs of sand
k = 0
for n in ('467301', '627070'):
    a = load(n); on, env = onsets(a, 1.2, .25)
    for i in on[:2]:
        s0 = max(0, i - int(.01 * SR)); seg = a[s0:s0 + int(1.4 * SR)]
        if len(seg) < int(.8 * SR): continue
        write(f'SFX_DesertPour_{k:02d}', highpass(seg, 80.), 0., False, f'fs_{n} from {s0 / SR:.2f} s'); k += 1
    if k >= 4: break

# ---------------------------------------------------------------- the wind
LOOP_W = 36.
w1, b1 = steadiest(load('697217'), min(LOOP_W + 1.5, 39.), .5)
w2, b2 = steadiest(load('402710'), min(LOOP_W + 1.5, 40.), .5)
n = min(len(w1), len(w2))
write('SFX_DesertWind_Loop', loop(highpass(norm(w1[:n]) + .7 * norm(w2[:n]), 45.), 2.), -1., True, f'fs_697217 from {b1:.1f} s + fs_402710 from {b2:.1f} s')

# ---------------------------------------------------------------- (2026-12-23, DESERT-SAND-IDEAS 6) the other grounds, from the same recordings
RNG = np.random.default_rng(1223)
BODY = [seg for n in ('705743', '383490') for _, seg in steps(load(n), n, 6)]


def ticks(a, count, lo, hi, spread, length=.3):
    """Small hard grains: the sharpest few ms of recorded sand, quickened, scattered over the footfall."""
    out = np.zeros(int(length * SR)); src = highpass(a, 1800.); env = np.convolve(np.abs(src), np.ones(48) / 48, 'same')
    peaks = np.argsort(env)[-4000:]
    for _ in range(count):
        at = int(RNG.choice(peaks)); n = int(RNG.uniform(lo, hi) * SR); g = src[max(0, at - 60):max(0, at - 60) + n]
        if len(g) < 32: continue
        g = g * np.exp(-np.linspace(0, 6, len(g))); t = int(RNG.beta(1.4, 3.) * spread * SR); g = g[:max(0, len(out) - t)]
        out[t:t + len(g)] += g / (np.abs(g).max() + 1e-9) * RNG.uniform(.3, 1.)
    return out


def peak(a): return a / (np.abs(a).max() + 1e-9)


for k in range(6):
    b = BODY[k % len(BODY)]; m = int(.3 * SR); b = np.pad(b, (0, max(0, m - len(b))))[:m]; fall = np.exp(-np.arange(m) / SR * 26.)
    # packed: short and dull, the sand hardly giving; crust: that, with the thin skin breaking; gravel: grit turning and clicking
    dull = peak(lowpass(b, 1500.) * fall)
    write(f'SFX_DesertPacked_{k:02d}', dull + .16 * peak(b * fall), -1., False, 'the sand footfalls, shortened and dulled')
    write(f'SFX_DesertCrust_{k:02d}', .7 * dull + .55 * ticks(b, 9, .003, .008, .09), -1., False, 'the packed footfall with quick breaking grains cut from it')
    write(f'SFX_DesertGravel_{k:02d}', .55 * dull + .3 * peak(b) + .8 * lowpass(ticks(speed(b, .62), 16, .008, .024, .2), 5200.), -1., False, 'the footfalls with larger, slower grains cut from them')
GRASS = ROOT / 'SourceAssets/Audio/SFX/Dinos/Source/Kenney-impact'
for k in range(5):   # another world's turf (the Feywild's mass, Chult's floor, the castle's wood): Kenney's CC0 grass footsteps
    s = aud.Sound(str(GRASS / f'footstep_grass_00{k}.ogg')).resample(SR, False); a = np.asarray(s.data(), dtype=np.float64); a = a.mean(axis=1) if a.ndim > 1 else a
    write(f'SFX_DesertTurf_{k:02d}', highpass(speed(a, 1.1), 80.), -1., False, f'Kenney impact-sounds footstep_grass_00{k} (CC0) at 1.1x')
# the singing sand: a big slipface's low hum, which real dunes give at some 70-105 Hz with its harmonics. The recorded slide's own
# noise passed through narrow resonances (in one FFT over the whole loop, so it closes on itself without a seam)
base = cut(s1, 0., 10.); f = np.fft.rfftfreq(len(base), 1. / SR); shape = np.zeros_like(f)
for h, g in ((1, 1.), (2, .55), (3, .3), (4, .16), (5, .08)): shape += g * np.exp(-.5 * ((f - 88. * h) / (1.1 + .5 * h)) ** 2)
ph = RNG.uniform(0, 2 * np.pi, len(f)); mag = np.abs(np.fft.rfft(base)); near = np.convolve(mag, np.ones(400) / 400, 'same') + 1e-9
write('SFX_DesertBoom_Loop', np.fft.irfft(mag / near * shape * np.exp(1j * ph), len(base)), -3., True, 'fs_851733 through resonances at 88 Hz and its harmonics')

(OUT / 'desert-sfx-manifest.json').write_text(json.dumps({'sources': 'Desert/Source/manifest.json (Freesound, CC0)', 'sounds': MANIFEST}, indent=1) + '\n', encoding='utf-8')
print('CHUCK_DESERT_SFX_BUILT', len(MANIFEST))
