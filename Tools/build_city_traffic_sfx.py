"""The night city's traffic sounds (Claude, 2026-12-09; docs/regions/CITY.md "Hazards and creatures": traffic). Synthesised,
Python standard library only. (2026-12-09: the horns, a skid, pass-bys and the highway's sound are now recorded CC0,
Tools/build_city_recorded_sfx.py.)

python Tools/build_city_traffic_sfx.py  -> SourceAssets/Audio/SFX/City/SFX_*.wav (48 kHz mono 16-bit)

  SFX_CarWet_00/01  3 s seamless loops: tyres on a wet road (spray hiss over a low road roar) and a petrol engine's hum.
                    CityTraffic plays them on the nearest cars, with Doppler from their speed toward him.
  SFX_BusWet_00     3 s seamless loop: the same, heavier, with a diesel's slow throb.
  SFX_CarDry_00/01, SFX_BusDry_00  (2026-12-12) the same on the day city's dry avenue: little spray, more tyre roar.
  SFX_CarHit_00     the hit: a body thump, a crumple of plastic and a metallic ring.
"""
import math
import random
import struct
import wave
from pathlib import Path

OUT = Path(__file__).resolve().parents[1] / 'SourceAssets/Audio/SFX/City'
OUT.mkdir(parents=True, exist_ok=True)
RATE = 48000


def write(name, samples, peak=.85):
    m = max(1e-9, max(abs(s) for s in samples))
    data = b''.join(struct.pack('<h', int(max(-1., min(1., s / m * peak)) * 32767)) for s in samples)
    with wave.open(str(OUT / f'{name}.wav'), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE); w.writeframes(data)
    print('CHUCK_CITY_SFX', name, f'{len(samples) / RATE:.2f}s')


class OnePole:
    def __init__(self, cutoff):
        self.a = 1 - math.exp(-2 * math.pi * cutoff / RATE); self.y = 0.
    def __call__(self, x):
        self.y += self.a * (x - self.y); return self.y


def loop(seconds, seed, engine_hz, throb_hz, hiss, roar, engine, harmonics):
    """A seamless loop: render a little longer and crossfade the tail into the head."""
    rng = random.Random(seed)
    n, fade = int(seconds * RATE), int(.35 * RATE)
    lo1, lo2, hi1, hi2, rumble = OnePole(5200), OnePole(900), OnePole(380), OnePole(140), OnePole(70)
    out, ph, wob = [], 0., 0.
    for i in range(n + fade):
        t = i / RATE
        x = rng.uniform(-1, 1)
        spray = lo1(x) - lo2(lo1(x))                      # 900 Hz - 5.2 kHz: water off the tread
        road = hi1(x) - hi2(x)                            # 140-380 Hz: the roar of the tyres
        wob += (rng.uniform(-1, 1) - wob) * .0004
        f = engine_hz * (1 + .02 * math.sin(2 * math.pi * .7 * t) + .5 * wob)
        ph += 2 * math.pi * f / RATE
        eng = sum(a * math.sin(k * ph + k * k) for k, a in harmonics)
        eng *= 1 + .35 * math.sin(2 * math.pi * throb_hz * t)
        out.append(hiss * spray * (1 + .25 * math.sin(2 * math.pi * 1.3 * t)) + roar * road + engine * eng + .3 * roar * rumble(x))
    for i in range(fade):   # crossfade the overhang onto the start
        w = i / fade
        out[i] = out[i] * w + out[n + i] * (1 - w)
    return out[:n]


write('SFX_CarWet_00', loop(3., 11, 58., 0., 1., .55, .14, [(1, 1.), (2, .5), (3, .3), (4, .2)]), .7)
write('SFX_CarWet_01', loop(3., 12, 71., 0., 1.1, .5, .12, [(1, 1.), (2, .6), (4, .25), (6, .1)]), .7)
write('SFX_BusWet_00', loop(3., 13, 31., 4.5, .9, .8, .35, [(1, 1.), (2, .7), (3, .5), (5, .3), (7, .15)]), .8)
# (2026-12-12) the day's dry road: the spray down to a whisper of tread, the roar and the engine up
write('SFX_CarDry_00', loop(3., 21, 58., 0., .12, .8, .2, [(1, 1.), (2, .5), (3, .3), (4, .2)]), .7)
write('SFX_CarDry_01', loop(3., 22, 71., 0., .14, .75, .18, [(1, 1.), (2, .6), (4, .25), (6, .1)]), .7)
write('SFX_BusDry_00', loop(3., 23, 31., 4.5, .12, 1., .45, [(1, 1.), (2, .7), (3, .5), (5, .3), (7, .15)]), .8)


def horn(f1, f2, seconds, seed):
    rng = random.Random(seed)
    out, p1, p2 = [], 0., 0.
    for i in range(int(seconds * RATE)):
        t = i / RATE
        env = min(1., t / .02) * min(1., (seconds - t) / .08)
        p1 += 2 * math.pi * f1 / RATE; p2 += 2 * math.pi * f2 / RATE
        s = math.tanh(2.5 * (math.sin(p1) + .8 * math.sin(p2) + .25 * math.sin(3 * p1) + .2 * math.sin(3 * p2)))
        out.append(env * (s + .02 * rng.uniform(-1, 1)))
    return out


# (2026-12-09: the horns are now recorded, Tools/build_city_recorded_sfx.py; these synthesised ones are no longer written)


def hit(seed):
    rng = random.Random(seed)
    lp, out, ph = OnePole(1800), [], 0.
    for i in range(int(.7 * RATE)):
        t = i / RATE
        f = 50 + 90 * math.exp(-t * 18)
        ph += 2 * math.pi * f / RATE
        thump = math.sin(ph) * math.exp(-t * 9)
        crumple = lp(rng.uniform(-1, 1)) * math.exp(-t * 14) * (1 + .6 * (rng.random() < .02))
        ring = sum(a * math.sin(2 * math.pi * fr * t) * math.exp(-t * d) for fr, a, d in ((812, .25, 7), (1273, .18, 9), (1811, .12, 11), (2507, .07, 14)))
        out.append(1.1 * thump + 1.6 * crumple + ring)
    return out


write('SFX_CarHit_00', hit(31), .9)
