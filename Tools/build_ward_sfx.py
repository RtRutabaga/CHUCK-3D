"""Blender 4.5.14 (for its audio decoder and numpy): the merchants' ward's sounds (Claude, 2026-12-30; the user: "suitable
environmental noises for the merchants ward, background conversations and things like that").

blender --background --factory-startup --python Tools/build_ward_sfx.py
  <- SourceAssets/Audio/SFX/Ward/Source/bsb_*.mp3 (Joseph Sardin, CC0; Tools/Fetch-WardSounds.ps1, Ward/manifest.json)
  -> SourceAssets/Audio/SFX/SFX_Ward*.wav, ward-sfx-manifest.json
Then: CHUCK_SFX_MANIFEST=ward-sfx-manifest.json, Tools/import_desert_sfx.py.

The talk is real people's, in French, two recordings of different places laid over each other and softened: a murmur, no line of
it to be followed (NPC lines come only from the user or the 2D game). Loops are seamless (the tail crossfaded into the head).
"""
from pathlib import Path
import json
import wave
import aud
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'SourceAssets/Audio/SFX/Ward/Source'; OUT = ROOT / 'SourceAssets/Audio/SFX'
SR = 48000; DONE = {}


def load(sid, stereo=False):
    a = np.asarray(aud.Sound(str(SRC / f'bsb_{sid}.mp3')).resample(SR, False).data(), dtype=np.float64)
    if a.ndim == 1: a = a[:, None]
    if stereo: return a if a.shape[1] == 2 else np.repeat(a[:, :1], 2, 1)
    return a.mean(axis=1, keepdims=True)


def band(a, lo, hi):   # soft edges, half an octave
    f = np.fft.rfftfreq(len(a), 1 / SR); g = 1 / (1 + (lo / np.maximum(f, 1.)) ** 4) / (1 + (f / hi) ** 4)
    return np.fft.irfft(np.fft.rfft(a, axis=0) * g[:, None], len(a), axis=0)


def rms(a): return np.sqrt((a ** 2).mean())


def level(a):   # ride the loud moments down, so that no one voice or knock comes round again with the loop
    n = SR // 5; e = np.sqrt(np.convolve((a ** 2).mean(1), np.ones(n) / n, 'same')) + 1e-6; m = np.median(e)
    return a * np.minimum(1., (m * 1.5 / e) ** .8)[:, None]


def loop(a, start, secs, fade=2.5):
    i, n, k = int(start * SR), int(secs * SR), int(fade * SR); a = a[i:i + n + k].copy(); assert len(a) == n + k
    t = np.linspace(0, np.pi / 2, k)[:, None]; head = a[:k] * np.sin(t) + a[n:n + k] * np.cos(t); return np.concatenate([head, a[k:n]])


def write(name, a, db, looped, peak=-1.5):
    a = a - a.mean(0); a = a * (10 ** (db / 20) / rms(a)); p = np.abs(a).max(); top = 10 ** (peak / 20); a = np.tanh(a / top) * top if p > top else a
    if not looped:
        k = int(.008 * SR); a[:k] *= np.linspace(0, 1, k)[:, None]; k = min(len(a) // 3, int(.12 * SR)); a[-k:] *= np.linspace(1, 0, k)[:, None]
    with wave.open(str(OUT / f'{name}.wav'), 'wb') as w: w.setnchannels(a.shape[1]); w.setsampwidth(2); w.setframerate(SR); w.writeframes((a * 32767).astype('<i2').tobytes())
    DONE[name] = {'loop': looped, 'seconds': round(len(a) / SR, 2)}; print('CHUCK_WARD_SFX', name, DONE[name], 'peak %.2f rms %.1f dB' % (np.abs(a).max(), 20 * np.log10(rms(a))))


def cut(a, t0, t1): return a[int(t0 * SR):int(t1 * SR)].copy()
def norm(a): return a / rms(a)


# the square's murmur, all round him
crowd = norm(level(loop(load('2730', True), 40, 52))) + .7 * norm(level(loop(load('3515', True), 20, 52)))
write('SFX_WardCrowd_Loop', band(crowd, 140, 6500), -25, True)
street = norm(level(loop(load('2728', True), 90, 46))) + .5 * norm(level(loop(load('3378', True), 60, 46)))
write('SFX_WardStreet_Loop', band(street, 160, 5200), -27, True)
# knots of talk where people stand
for i, (a, ta, b, tb, n) in enumerate((('2968', 30, '0684', 10, 31), ('2970', 70, '0684', 60, 37), ('3095', 20, '2968', 150, 34), ('3095', 90, '2970', 170, 29))):
    write(f'SFX_WardTalk_Loop_{i:02d}', band(norm(level(loop(load(a), ta, n))) + .55 * norm(level(loop(load(b), tb, n))), 170, 5000), -22, True)
write('SFX_WardInn_Loop', band(level(loop(load('0480'), 20, 48)), 120, 950), -22, True)   # through a shut door
write('SFX_WardChildren_Loop', band(loop(load('1082'), 60, 55), 300, 6000), -24, True)
# now and then
one = load('0490'); write('SFX_WardLaugh_00', band(cut(one, 0, 2.2), 150, 6000), -20, False); write('SFX_WardLaugh_01', band(cut(one, 2.9, 4.9), 150, 6000), -20, False); write('SFX_WardLaugh_02', band(cut(load('0475'), 0, 2.6), 150, 6000), -20, False)
write('SFX_WardHooves_00', band(cut(load('0979'), 22, 54), 90, 8000), -21, False)
write('SFX_WardNeigh_00', cut(load('0863'), 0, 2.0), -19, False); write('SFX_WardNeigh_01', cut(load('1541'), 0, 1.1), -19, False)
write('SFX_WardBell_00', cut(load('3446'), 0, 7.2), -22, False)
pig = load('0476'); write('SFX_WardPigeon_00', cut(pig, 0, 2.4), -23, False); write('SFX_WardPigeon_01', cut(pig, 5.8, 7.6), -23, False); write('SFX_WardPigeon_02', cut(load('0840'), 0, 1.6), -23, False)
write('SFX_WardBroom_00', cut(load('0163'), 0, 6.), -25, False); write('SFX_WardBroom_01', cut(load('0163'), 6., 11.8), -25, False)
nail = load('0005'); write('SFX_WardHammer_00', band(cut(nail, 0, 5.2), 120, 7000), -23, False); write('SFX_WardHammer_01', band(cut(nail, 5.2, 10.4), 120, 7000), -23, False)
coin = load('0194'); write('SFX_WardCoins_00', cut(coin, 0, 2.2), -24, False); write('SFX_WardCoins_01', cut(coin, 7.0, 9.6), -24, False)
write('SFX_WardDog_00', band(cut(load('2352'), 0, 5.6), 200, 4500), -22, False)
dish = load('1200'); write('SFX_WardDishes_00', cut(dish, 12., 13.4), -24, False); write('SFX_WardDishes_01', cut(dish, 7.0, 8.4), -24, False)
(OUT / 'ward-sfx-manifest.json').write_text(json.dumps({'source': 'BigSoundBank, Joseph Sardin, CC0 1.0 (Ward/manifest.json)', 'sounds': DONE}, indent=1) + '\n')
