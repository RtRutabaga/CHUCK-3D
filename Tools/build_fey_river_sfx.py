"""Blender 4.5.14 (for its audio decoder and numpy): recorded water for the river into the Feywild (Claude, 2026-12-01; the
user: "download an implement better sound effects for this than what we currently have").

blender --background --factory-startup --python Tools/build_fey_river_sfx.py
  <- SourceAssets/Audio/SFX/Feywild/Source/BigSoundBank/bsb_{2756,3217,0871,3132,3430,1519,1520,1521,1513}.mp3
     (Joseph Sardin, CC0, fetched by Tools/Fetch-FeySounds.ps1 and recorded in its manifest)
  -> SourceAssets/Audio/SFX/SFX_FeyRiver*.wav, SFX_FeyBodySplash_*.wav, SFX_FeyPaddle_*.wav and
     fey-river-sfx-manifest.json (imported by Tools/import_fey_sfx.py)

  FeyRiverTorrent_Loop   two mountain torrents (Pyrenees, Auvergne) layered: the river's wash round him (was the ship's
                         surf loop, SFX_ShipWater_00)
  FeyRiverFalls_Loop     a mill weir's roar and an installation waterfall, slowed to sound bigger and lowpassed (was the
                         synthesised SFX_FeyFalls_00, pitched down at runtime)
  FeyRiverUnder_Loop     a hydrophone in a waterfall: the river heard with his head under
  FeyBodySplash_00-05    three big splashes (a heavy stone into a tank), each as recorded and slowed (was the synthesised
                         SFX_StreamSplash_*)
  FeyPaddle_00-07        a board slapped and pulled through water, rowed quickly: the eight cleanest separate strokes,
                         quickened a little for small paws
Every cut is chosen by level (steadiest stretch for the loops, onsets for the one-shots), not by ear: Claude cannot hear
them, so none has been auditioned.
"""
from pathlib import Path
import hashlib, json, wave

import aud
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'SourceAssets/Audio/SFX/Feywild/Source/BigSoundBank'
OUT = ROOT / 'SourceAssets/Audio/SFX'
SR = 48000
PEAK = 10 ** (-3 / 20)
MANIFEST = {}


def load(n):
    s = aud.Sound(str(SRC / f'bsb_{n}.mp3')).resample(SR, False)
    a = np.asarray(s.data(), dtype=np.float64)
    return a.mean(axis=1) if a.ndim > 1 else a


def cut(a, t0, t1): return a[int(t0 * SR):int(t1 * SR)].copy()


def speed(a, k):
    n = max(2, int(len(a) / k)); x = np.linspace(0, len(a) - 1, n)
    return np.interp(x, np.arange(len(a)), a)


def lowpass(a, hz):
    # one pole, vectorised by blocks would be faster; the loops are short enough for scipy-free lfilter by hand
    k = np.exp(-2 * np.pi * hz / SR); y = np.empty_like(a); z = 0.
    for i, v in enumerate(a): z = (1 - k) * v + k * z; y[i] = z
    return y


def highpass(a, hz): return a - lowpass(a, hz)


def fade(a, fin=.005, fout=.08):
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


def steadiest(a, seconds, skip=2.):
    """The stretch of the given length whose level varies least (handling noise and gusts are spikes in the level)."""
    env, win = rms_track(a); k = int(seconds / win); s0 = int(skip / win)
    best, at = 1e9, s0
    for i in range(s0, len(env) - k - s0):
        seg = env[i:i + k]; v = seg.std() / (seg.mean() + 1e-9)
        if v < best: best, at = v, i
    return cut(a, at * win, at * win + seconds), at * win


def write(name, a, gain_db=0., loops=False, source=''):
    a = a - a.mean(); m = np.abs(a).max() or 1.
    a = a / m * PEAK * 10 ** (gain_db / 20)
    if not loops: a = fade(a)
    pcm = (np.clip(a, -1, 1) * 32767).astype('<i2')
    path = OUT / f'{name}.wav'
    with wave.open(str(path), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes(pcm.tobytes())
    MANIFEST[name] = {'seconds': round(len(a) / SR, 2), 'loop': loops, 'source': source, 'sha256': hashlib.sha256(path.read_bytes()).hexdigest()}
    print('CHUCK_FEY_RIVER_SFX', name, f'{len(a) / SR:.2f}s', source)


# ---------------------------------------------------------------- the wash: two torrents layered (wider, less one place)
LOOP_S = 24.
t1, a1 = steadiest(load('2756'), LOOP_S + 1.5)
t2, a2 = steadiest(load('3217'), LOOP_S + 1.5)
t1 = t1 / (np.sqrt((t1 ** 2).mean()) + 1e-9); t2 = t2 / (np.sqrt((t2 ** 2).mean()) + 1e-9)
write('SFX_FeyRiverTorrent_Loop', loop(t1 + .7 * t2), -1., True, f'bsb_2756 from {a1:.1f} s + bsb_3217 from {a2:.1f} s')

# ---------------------------------------------------------------- the falls: a weir and a waterfall, slowed and darkened
w1, b1 = steadiest(load('0871'), (LOOP_S + 1.5) * .78)
w2, b2 = steadiest(load('3132'), (LOOP_S + 1.5) * .85)
w1 = speed(w1, .78); w2 = speed(w2, .85); n = min(len(w1), len(w2))
w1 = w1[:n] / (np.sqrt((w1 ** 2).mean()) + 1e-9); w2 = w2[:n] / (np.sqrt((w2 ** 2).mean()) + 1e-9)
write('SFX_FeyRiverFalls_Loop', loop(lowpass(w1 + .8 * w2, 5200)), -1., True, f'bsb_0871 from {b1:.1f} s at 0.78x + bsb_3132 from {b2:.1f} s at 0.85x, lowpassed 5.2 kHz')

# ---------------------------------------------------------------- under: the hydrophone
u, c0 = steadiest(load('3430'), 16. + 1.5, 1.)
write('SFX_FeyRiverUnder_Loop', loop(highpass(u, 40.)), -1., True, f'bsb_3430 from {c0:.1f} s')


# ---------------------------------------------------------------- one-shots by onset
def onsets(a, min_gap=.22, rel=.18, ms=8):
    h = int(ms / 1000 * SR); env = np.sqrt(np.convolve(a ** 2, np.ones(h) / h, 'same'))
    floor = np.median(env); thr = floor + rel * (env.max() - floor)
    out, last = [], -1e9
    for i in np.nonzero((env[1:] > thr) & (env[:-1] <= thr))[0]:
        if i - last > min_gap * SR: out.append(i); last = i
    return out, env


k = 0
for n in ('1519', '1520', '1521'):
    a = load(n); on, env = onsets(a, .5, .25)
    s0 = max(0, on[0] - int(.015 * SR)); body = a[s0:s0 + int(2.2 * SR)]
    for sp in (1., .86):
        write(f'SFX_FeyBodySplash_{k:02d}', speed(body, sp), 0., False, f'bsb_{n} from {s0 / SR:.2f} s at {sp}x'); k += 1

row = load('1513'); on, env = onsets(row, .3, .2)
cands = []
for i in on:
    s0 = max(0, i - int(.01 * SR)); seg = row[s0:s0 + int(.42 * SR)]
    if len(seg) < int(.42 * SR): continue
    pk = env[i:i + int(.12 * SR)].max(); tail = env[i + int(.3 * SR):i + int(.42 * SR)].mean()
    cands.append((tail / (pk + 1e-9), -pk, s0, seg))   # (cleanest: the stroke dies away before the next)
cands.sort(key=lambda c: (c[0], c[1]))
for j, (_, _, s0, seg) in enumerate(cands[:8]):
    write(f'SFX_FeyPaddle_{j:02d}', speed(seg, 1.12), 0., False, f'bsb_1513 from {s0 / SR:.2f} s at 1.12x')

(OUT / 'fey-river-sfx-manifest.json').write_text(json.dumps({'sources': 'Feywild/Source/manifest.json (BigSoundBank, CC0)', 'sounds': MANIFEST}, indent=1) + '\n', encoding='utf-8')
print('CHUCK_FEY_RIVER_SFX_BUILT', len(MANIFEST))
