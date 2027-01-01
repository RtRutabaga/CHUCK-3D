"""The red dragon's sounds for the trio's last fight (Claude, 2026-12-31; the user: "Find and implement more impressive cinematic
sounds for the dragon in the final encounter").

blender --background --factory-startup --python Tools/build_red_dragon_sfx.py
  <- SourceAssets/Audio/SFX/RedDragon/Source (CC0: Tools/Fetch-RedDragonSounds.ps1) and sounds already in the project
  -> SourceAssets/Audio/SFX/SFX_RedDragon*.wav, red-dragon-sfx-manifest.json (Tools/import_desert_sfx.py, CHUCK_SFX_MANIFEST)

  Roar_00      as it first comes in: the long one, over a falling sub, the valley answering;  Roar_01-03  each pass, off the floor, leaving
  Growl_00-02  down on the floor;  Intake_00  the breath drawn before the fire (1.35 s, cut off by it)
  FireBurst_00 the fire catching;  Fire_Loop  while it burns;  FireTail_00  it dying away
  Wing_00-03   a beat of the wings;  FlyBy_00  passing overhead (nearest at 1.7 s);  Land_00  its weight coming down;  Spit_00-02
A roar is several animals at once, each where the others are weak: a deep monster for the body, trolls and a cow's bellow drawn
long and low for the voice, rasp for the breath, a sub for the weight; driven together, then the room. Made by numbers and
spectrograms, not by ear: Claude cannot hear them.
"""
from pathlib import Path
import io, json, tempfile, wave, zipfile
import aud
import numpy as np

D = Path(__file__).resolve().parents[1] / 'SourceAssets/Audio/SFX'; SRC = D / 'RedDragon/Source'; SR = 48000; MAN = {}; rng = np.random.default_rng(1231); TMP = Path(tempfile.mkdtemp())
ZIPS = [zipfile.ZipFile(p) for p in sorted(SRC.glob('*.zip'))]


def load(n):
    p = next((q for q in (SRC / n, D / n) if q.exists()), None)
    if p is None:
        z, m = next((z, m) for z in ZIPS for m in z.namelist() if m.rsplit('/', 1)[-1] == n and not m.startswith('__MACOSX')); p = TMP / n; p.write_bytes(z.read(m))
    s = aud.Sound(str(p)); a = s.data().astype(float).mean(1); r = s.specs[0]
    return norm(a if r == SR else np.interp(np.arange(0, len(a), r / SR), np.arange(len(a)), a))


def norm(a): return a / (np.abs(a).max() + 1e-9)
def fit(a, n): return a[:n] if len(a) >= n else np.concatenate([a, np.zeros(n - len(a))])
def band(a, lo, hi): F = np.fft.rfft(a); f = np.fft.rfftfreq(len(a), 1 / SR); return np.fft.irfft(F / (1 + (lo / np.maximum(f, 1)) ** 4) / (1 + (f / hi) ** 4), len(a))
def noise(n, lo, hi): return norm(band(rng.standard_normal(n), lo, hi))
def fade(a, i=.004, o=.15): a = a.copy(); n, m = max(1, int(i * SR)), int(o * SR); a[:n] *= np.linspace(0, 1, n); a[-m:] *= np.linspace(1, 0, m) ** 1.5; return a
def env(n, pts): x, y = zip(*pts); return np.interp(np.arange(n) / SR, x, y)
def at(out, a, t, g=1.):
    i = int(t * SR); m = min(len(a), len(out) - i); e = min(m, int(.05 * SR)); b = a[:m].copy(); b[m - e:] *= np.linspace(1, 0, e); out[i:i + m] += g * b; return out   # (no piece ends with a click)


def clear(a, g): a = norm(a); return a + g * band(a, 450, 9000)   # (so much more above the chest: a small speaker has no bass to give)
def drive(a, g): return np.tanh(norm(a) * g) / np.tanh(g)
def body(a, th=.06): w = np.flatnonzero(np.abs(norm(a)) > th); return a[w[0]:w[-1]]


def bend(a, curve):
    """Played at a changing speed (curve over its own length; under 1 lower and longer)."""
    c = np.interp(np.linspace(0, 1, 400), *zip(*curve)); t = [0.]; n = len(a)
    steps = 1 / np.interp(np.linspace(0, 1, n), np.linspace(0, 1, 400), c); pos = np.concatenate([[0], np.cumsum(steps)]); return np.interp(np.arange(0, pos[-1] - 1), pos[:-1], a)


def stretch(a, k, n=4096):
    """k times as long at the same pitch (phase vocoder)."""
    h = n // 4; w = np.hanning(n); a = np.concatenate([np.zeros(n), a, np.zeros(n)]); pos = np.arange(0, len(a) - n - h, h / k); out = np.zeros(int(len(pos) * h + n)); ph = None; om = 2 * np.pi * h * np.arange(n // 2 + 1) / n
    for i, p in enumerate(pos):
        p = int(p); A = np.fft.rfft(a[p:p + n] * w); B = np.fft.rfft(a[p + h:p + h + n] * w)
        if ph is None: ph = np.angle(A)
        out[i * h:i * h + n] += np.fft.irfft(np.abs(A) * np.exp(1j * ph)) * w; d = np.angle(B) - np.angle(A) - om; ph = ph + om + d - 2 * np.pi * np.round(d / (2 * np.pi))
    return norm(out)


def voice(n, rate, lo=120, hi=3200):
    """A throat: pulses at rate(t) Hz, none quite like the last, through a chest and a mouth."""
    f = np.interp(np.linspace(0, 1, n), *zip(*rate)) * (1 + .09 * np.interp(np.arange(n), np.arange(0, n, 900), rng.standard_normal(len(np.arange(0, n, 900))))); p = np.cumsum(f) / SR
    hit = np.flatnonzero(np.diff(np.floor(p)) > 0); x = np.zeros(n); x[hit] = rng.uniform(.5, 1, len(hit)); m = int(.03 * SR); q = np.arange(m) / SR
    ring = sum(g * np.sin(2 * np.pi * fr * q) * np.exp(-q * dc) for fr, dc, g in ((145, 60, 1), (330, 80, .8), (720, 120, .6), (1500, 190, .4), (2600, 260, .25)))
    N = n + m; y = np.fft.irfft(np.fft.rfft(x, N) * np.fft.rfft(ring, N), N)[:n]; return norm(band(y + .25 * y.std() * 3 * rng.standard_normal(n) * np.abs(norm(y)), lo, hi))


def room(a, secs=2.6, wet=.3, echoes=((.43, .26), (.91, .14), (1.52, .07)), hi=2600):
    """Open ground with far walls: a dark tail and the answers coming back."""
    n = len(a) + int(secs * SR); m = int(secs * SR); ir = band(rng.standard_normal(m), 60, hi) * np.exp(-np.arange(m) / SR * 5.2 / secs); ir[:int(.02 * SR)] = 0; ir /= np.sqrt((ir ** 2).sum())
    out = fit(a, n); tail = np.fft.irfft(np.fft.rfft(a, 2 * n) * np.fft.rfft(ir, 2 * n), 2 * n)[:n]; out = out + wet * tail; far = band(a, 70, 1500)
    for t, g in echoes: at(out, far, t, g)
    return out


def write(name, a, src, loop=False, db=-1.):
    a = norm(a - a.mean()) * 10 ** (db / 20)
    with wave.open(str(D / f'SFX_RedDragon{name}.wav'), 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((a * 32767).astype('<i2').tobytes())
    P = np.abs(np.fft.rfft(a)) ** 2; f = np.fft.rfftfreq(len(a), 1 / SR); sh = [P[(f >= x) & (f < y)].sum() / P.sum() for x, y in ((0, 90), (90, 350), (350, 1400), (1400, 24000))]
    MAN[f'SFX_RedDragon{name}'] = {'loop': loop, 'seconds': round(len(a) / SR, 3), 'source': src}; print('CHUCK_RED_DRAGON_SFX', name, f'{len(a) / SR:.2f}s rms {20 * np.log10(np.sqrt((a ** 2).mean())):.1f} dB  sub/low/mid/high', ' '.join(f'{x:.2f}' for x in sh))


# ---- the roars
deep = body(load('oga_monster_roar.wav')); moo = load('bsb_0546.mp3'); moo = body(moo[int(6.1 * SR):int(8.2 * SR)]); troll = [body(load(f'troll_0{i}.ogg')) for i in (1, 2, 3)]; beast = [body(load(f'roar_0{i}.ogg')) for i in (4, 5, 6)]; rex = [body(load(f'SFX_TRexRoar_0{i}.wav')) for i in (0, 1)]
ROARS = (('Roar_00', 5.0, .78, 1, 0), ('Roar_01', 3.3, .95, 2, 1), ('Roar_02', 2.8, 1.04, 0, 2), ('Roar_03', 3.8, .86, 1, 0))
for name, secs, p, i, j in ROARS:
    n = int(secs * SR); rise = [(0, .86), (.18, 1.08), (.55, 1.), (1, .74)]
    def layer(a, k): a = bend(a, [(x, y * k) for x, y in rise]); return fit(stretch(a, n / len(a)) if len(a) < .97 * n else a, n)
    shape = env(n, [(0, 0), (.09, .55), (.4 * min(1, secs / 4), 1), (.62 * secs, .9), (secs, 0)])
    b = layer(deep[:int(4.5 * SR)], p); t = layer(troll[i], .5 * p); q = layer(beast[j], .56 * p); m = layer(moo, .34 * p); x = layer(rex[i % 2], .8 * p); r = voice(n, [(0, 30), (.2, 46 * p), (.6, 40 * p), (1, 21)], 260, 5200)
    wob = 1 - .22 * (.5 + .5 * np.sin(2 * np.pi * np.cumsum(np.interp(np.linspace(0, 1, n), (0, 1), (27, 15))) / SR))
    y = drive(1. * norm(b) + .75 * norm(band(t, 90, 3800)) + .6 * norm(band(q, 110, 4200)) + .6 * norm(band(m, 60, 2600)) + .5 * norm(band(x, 120, 6000)) + .55 * r, 2.3) * shape * wob
    sub = np.sin(2 * np.pi * np.cumsum(np.interp(np.linspace(0, 1, n), (0, .25, 1), (44, 62, 33))) / SR) * shape; air = noise(n, 1500, 7500) * shape ** 2
    y = norm(y) + .42 * sub + .1 * air
    write(name, fade(drive(clear(room(y, 3.4 if name == 'Roar_00' else 2.4, .34), 1.7), 1.5), .01, .8), 'CC0 Deep Monster Roar, 80 CC0 creature SFX 1 and 2 (OpenGameArt), cow-moos (BigSoundBank), the project\'s T-rex, synthetic')
# ---- growls: slow pulses, breath between
low = [body(load(x)) for x in ('monster_07.ogg', 'roar_02.ogg', 'snore_02.ogg')]
for k in range(3):
    n = int((3.0, 2.5, 3.4)[k] * SR); a = bend(low[k], [(0, .62), (1, .5)]); a = fit(stretch(a, n / len(a)), n); r = voice(n, [(0, 17), (.3, 27), (1, 13)], 90, 2400); sh = env(n, [(0, 0), (.35, 1), (n / SR * .55, .8), (n / SR, 0)])
    write(f'Growl_0{k}', fade(room(drive(clear(.8 * norm(a) + r, 1.5), 1.9) * sh + .12 * noise(n, 700, 4200) * sh ** 2, 1.2, .2, ((.43, .1),)), .02, .5), '80 CC0 creature SFX (OpenGameArt), synthetic')
# ---- the breath drawn: air rushing in and up, the throat rattling, and it stops
n = int(1.35 * SR); u = np.arange(n) / n; y = np.zeros(n)
for lo, hi, a, b in ((180, 600, 0, .7), (500, 1600, .25, .9), (1300, 4800, .5, 1.)): y += noise(n, lo, hi) * np.clip((u - a) / (b - a), 0, 1) ** 1.3
br = body(load('breath_02.ogg')); br = bend(br, [(0, .55), (1, .7)])[::-1]; y = norm(y) * (.25 + .75 * u) + .7 * fit(np.concatenate([np.zeros(max(0, n - len(br))), br]), n) + .5 * voice(n, [(0, 14), (1, 42)], 120, 2200) * u ** .7 + .35 * np.sin(2 * np.pi * np.cumsum(38 + 40 * u ** 2) / SR) * u
write('Intake_00', fade(drive(y, 1.4), .12, .035), '80 CC0 creature SFX 2 (OpenGameArt), synthetic', db=-2.)
# ---- the fire
f1, f2, torch = load('bsb_1340.mp3'), load('bsb_1342.mp3'), load('bsb_0930.mp3'); boom = load('bsb_1023.mp3'); torch = norm(torch[int(8 * SR):int(30 * SR)])
def flutter(n, rate, deep_): return 1 - deep_ * np.clip(.5 + .5 * np.interp(np.arange(n) / SR * rate, np.arange(4000), np.convolve(rng.standard_normal(4000), (.25, .5, .25), 'same')), 0, 1)
def crackle(n, rate):
    o = np.zeros(n + 4000)
    for i in np.flatnonzero(rng.random(n) < rate / SR): m = int(rng.uniform(.001, .009) * SR); o[i:i + m] += rng.standard_normal(m) * np.exp(-np.linspace(0, 6, m)) * rng.uniform(.15, 1) ** 2
    return norm(band(o[:n], 500, 9000))
def blaze(n): a = fit(band(bend(torch, [(0, .5), (1, .5)]), 150, 5200), n); return norm(norm(a) * flutter(n, 13, .6) + 1.1 * noise(n, 38, 210) * flutter(n, 9, .7) + .55 * noise(n, 220, 1300) * flutter(n, 17, .6) + .3 * crackle(n, 55) + .35 * voice(n, [(0, 31), (.5, 37), (1, 31)], 70, 900))
n = int(5.5 * SR); x = int(.7 * SR); s = blaze(n + x); h = np.linspace(0, 1, x); y = s[:n].copy(); y[:x] = s[:x] * np.sqrt(h) + s[n:] * np.sqrt(1 - h); write('Fire_Loop', drive(y, 1.7), 'blowtorch (BigSoundBank), synthetic', True, -2.)
on = lambda a, th=.3: a[max(0, int(np.argmax(np.abs(a) > th)) - 400):]
n = int(2.6 * SR); t = np.arange(n) / SR; y = at(np.zeros(n), bend(on(f1)[:int(2 * SR)], [(0, .6), (1, .75)]), 0, 1.) ; at(y, bend(on(boom), [(0, .7), (1, .7)]), .01, .9); y = norm(y) + 1.1 * np.sin(2 * np.pi * np.cumsum(34 + 52 * np.exp(-t * 5)) / SR) * np.exp(-t * 2.6) + .9 * blaze(n) * env(n, [(0, 0), (.16, 1), (1.2, .7), (2.6, 0)]) + .5 * noise(n, 300, 6000) * np.exp(-((t - .1) / .14) ** 2)
write('FireBurst_00', fade(drive(clear(y, 2.), 2.), .002, .7), 'gasoline-fire-1, explosion-far-away, blowtorch (BigSoundBank), synthetic')
n = int(3. * SR); t = np.arange(n) / SR; y = blaze(n) * np.exp(-t * 2.1) + .5 * noise(n, 120, 900) * np.exp(-t * 1.5) + .4 * crackle(n, 30) * np.exp(-t * .8); write('FireTail_00', fade(room(y, 1.6, .25, ((.43, .15),)), .05, 1.), 'blowtorch (BigSoundBank), synthetic', db=-4.)
# ---- the wings: air thrown down, the skin snapping full
flap = load('oga_dragonflap.wav'); fl = [body(load(f'bsb_{i}.mp3'), .1) for i in (1787, 1789, 1793)]; wh = load('bsb_0573.mp3')
def air(n, c0, w, lo, hi): t = np.arange(n) / SR; return noise(n, lo, hi) * np.exp(-((t - c0) / w) ** 2)
for k in range(4):
    n = int(1.15 * SR); t = np.arange(n) / SR; c = fl[k % 3]; i = int(np.argmax(np.abs(c))); c = bend(c[max(0, i - int(.12 * SR)):i + int(.3 * SR)], [(0, .55 + .05 * k), (1, .5)]); y = 1.2 * air(n, .26, .13, 70, 480) + .6 * air(n, .3, .1, 350, 1700) + .22 * air(n, .33, .08, 1500, 5000)
    at(y, norm(c), .12, .55); w = body(flap)[:int(.9 * SR)]; at(y, band(w, 20, 200), .08, .5); y += .9 * np.sin(2 * np.pi * np.cumsum(40 + 34 * np.exp(-np.maximum(t - .22, 0) * 14)) / SR) * np.exp(-((t - .28) / .12) ** 2); write(f'Wing_0{k}', fade(drive(clear(y, 1.2), 1.6), .03, .3), 'Dragon Flap (OpenGameArt), flags (BigSoundBank), synthetic', db=-2.)
# ---- over his head: the pitch falling as it goes by, its wings' skin roaring in the wind
n = int(4.2 * SR); t = np.arange(n) / SR; c = 1.7; near = 1 / (1 + ((t - c) / .5) ** 2); wind = load('bsb_1632.mp3'); wind = norm(band(bend(wind[int(20 * SR):int(24 * SR)], [(0, .9), (.42, .85), (.55, .6), (1, .5)]), 80, 4000)); up = np.clip((c - t) / .5, -1, 1) * .5 + .5
y = (noise(n, 500, 2600) * up + noise(n, 160, 900) * (1 - up) * 1.2 + noise(n, 45, 200) * 1.3) * near * flutter(n, 11, .45) + .8 * fit(wind, n) * near + .6 * np.sin(2 * np.pi * np.cumsum(64 - 26 / (1 + np.exp(-(t - c) * 7))) / SR) * near
write('FlyBy_00', fade(drive(room(y, 1.4, .25, ((.43, .18),)), 1.7), .25, .8), 'flag-in-the-wind-1 (BigSoundBank), synthetic')
# ---- down
n = int(2.6 * SR); t = np.arange(n) / SR; y = np.zeros(n)
for d, g in ((0, 1.), (.13, .7), (.31, .35)): at(y, bend(load('stomp_01.ogg'), [(0, .5), (1, .42)]), d, g); at(y, bend(body(load('bsb_1808.mp3'), .02), [(0, .5), (1, .5)]), d, .8 * g)
at(y, on(load('SFX_TempleSlabFall_00.wav'), .1), .05, .55); at(y, on(load('SFX_TempleSlabFall_01.wav'), .1), .22, .4); at(y, bend(on(boom), [(0, .6), (1, .6)]), 0, .7); y += 1.2 * np.sin(2 * np.pi * np.cumsum(27 + 45 * np.exp(-t * 7)) / SR) * np.exp(-t * 2.8) + .25 * crackle(n, 70) * np.exp(-t * 1.9) + .3 * noise(n, 200, 1500) * np.exp(-((t - .25) / .3) ** 2)
write('Land_00', fade(drive(clear(room(y, 2.4, .3), 1.2), 2.1), .001, 1.), '80 CC0 creature SFX 2 (OpenGameArt), explosions (BigSoundBank), the project\'s falling slabs, synthetic')
# ---- a ball of it spat: a bark, and it catches
for k in range(3):
    n = int(1.5 * SR); t = np.arange(n) / SR; b = bend((troll[2], beast[0], troll[1])[k], [(0, .62), (1, .42)])[:int(.6 * SR)]; y = drive(fit(b, n) + .6 * voice(n, [(0, 60), (.3, 30), (1, 20)], 200, 4500) * np.exp(-t * 7), 2.2) * np.exp(-np.maximum(t - .1, 0) * 5)
    at(y, bend(on(f2)[:int(.9 * SR)], [(0, .8 + .07 * k), (1, .8)]), .07, .9); y += .8 * blaze(n) * env(n, [(0, 0), (.07, 0), (.16, 1), (1.5, 0)]) ** 1.6 + .8 * np.sin(2 * np.pi * np.cumsum(40 + 60 * np.exp(-t * 9)) / SR) * np.exp(-t * 6); write(f'Spit_0{k}', fade(drive(clear(y, 1.3), 1.8), .002, .5), '80 CC0 creature SFX (OpenGameArt), gasoline-fire-3, blowtorch (BigSoundBank), synthetic')
(D / 'red-dragon-sfx-manifest.json').write_text(json.dumps({'license': 'CC0 recordings (RedDragon/manifest.json), the project\'s own sounds and synthesis; Tools/build_red_dragon_sfx.py', 'sounds': MAN}, indent=1) + '\n')
print('CHUCK_RED_DRAGON_SFX_READY', len(MAN))
