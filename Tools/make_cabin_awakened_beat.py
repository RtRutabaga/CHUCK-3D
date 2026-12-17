"""The cabin's activation follows its music (2026-12-15, the user: "after this plays out following the song").

Reads the user's track SourceAssets/Audio/Cabin_Awakened.wav and writes Unreal/Chuck3D/Source/Chuck3D/CabinAwakenedBeat.h:
its loudness every tenth of a second (0..1, the loudest tenth 1) and its kick-like onsets, so the light show's pulse, the
pieces' shudders and the mirror fold land on the track. Pure Python (wave, array); run it again if the track changes.
(2026-12-16) Also the Entities' nods: the steady beat (period and phase) that best fits those onsets (NodAt), and the same
for the cabin's own track (SourceAssets/Audio/Cabin.wav -> CabinMusicBeat.h), which they nod to once the cabin is whole again.
"""
import array
import math
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TRACKS = [('Cabin_Awakened.wav', 'CabinAwakenedBeat'), ('Cabin.wav', 'CabinMusicBeat')]
STEP = .1


def write(src_name, ns):
    SRC = ROOT / 'SourceAssets/Audio' / src_name
    OUT = ROOT / 'Unreal/Chuck3D/Source/Chuck3D' / (ns + '.h')
    w = wave.open(str(SRC)); rate, chans, width, n = w.getframerate(), w.getnchannels(), w.getsampwidth(), w.getnframes()
    if width != 2: raise SystemExit('16-bit PCM expected')
    a = array.array('h', w.readframes(n)); hop = int(rate * STEP)
    loud = []
    for s in range(0, n // hop):
        seg = a[s * hop * chans:(s + 1) * hop * chans:chans * 4]
        loud.append(math.sqrt(sum(x * x for x in seg) / max(1, len(seg))) / 32768.)
    top = max(loud) or 1.; loud = [v / top for v in loud]
    # onsets: a tenth clearly louder than the half second before it
    hits = [1 if i > 5 and loud[i] > 1.25 * (sum(loud[i - 5:i]) / 5.) + .04 else 0 for i in range(len(loud))]
    # the steady beat: the period (.40-1.20 s) and phase whose grid lies closest to the onsets (each miss capped at .12 s)
    ons = []
    for i, h in enumerate(hits):
        if h and (not ons or i * STEP - ons[-1] > .15): ons.append(i * STEP)
    best = (1e9, .6, 0.)
    for k in range(800):
        per = .40 + k * .001
        for j in range(50):
            ph = per * j / 50; err = 0.
            for t in ons:
                x = ((t - ph) / per) % 1.; err += min(min(x, 1. - x) * per, .12)
            if err < best[0]: best = (err, per, ph)
    _, period, phase = best
    rows = ',\n'.join('        ' + ','.join(f'{v:.3f}f' for v in loud[i:i + 20]) for i in range(0, len(loud), 20))
    hit_rows = ',\n'.join('        ' + ','.join(str(v) for v in hits[i:i + 40]) for i in range(0, len(hits), 40))
    OUT.write_text(f'// Written by Tools/make_cabin_awakened_beat.py from SourceAssets/Audio/{src_name} (the user\'s track). Do not edit by hand.\n'
                   f'#pragma once\n\nnamespace {ns}\n{{\n'
                   f'    constexpr float Step = {STEP}f, Length = {n / rate:.2f}f;\n'
                   f'    inline const float Loud[] = {{\n{rows}\n    }};\n'
                   f'    inline const unsigned char Hit[] = {{\n{hit_rows}\n    }};\n'
                   '    inline float LoudAt(float T) { const int32 I = FMath::Clamp(int32(T / Step), 0, int32(UE_ARRAY_COUNT(Loud)) - 1); return Loud[I]; }\n'
                   '    // seconds since the last onset at or before T (large before the first)\n'
                   '    inline float SinceHit(float T) { for (int32 I = FMath::Clamp(int32(T / Step), 0, int32(UE_ARRAY_COUNT(Hit)) - 1), K = 0; I >= 0 && K < 40; --I, ++K) if (Hit[I]) return T - I * Step; return 9.f; }\n'
                   f'    constexpr float BeatPeriod = {period:.3f}f, BeatPhase = {phase:.3f}f;   // the steady beat fitted to the onsets\n'
                   '    // a nod\'s depth at T, 0..1: 1 on each beat, 0 half way between\n'
                   '    inline float NodAt(float T) { return .5f + .5f * FMath::Cos(UE_TWO_PI * (T - BeatPhase) / BeatPeriod); }\n'
                   '}\n', encoding='utf-8')
    print(f'CHUCK_CABIN_BEAT {ns} tenths={len(loud)} hits={sum(hits)} beat={period:.3f}@{phase:.3f} length={n / rate:.2f}')


def main():
    for src, ns in TRACKS: write(src, ns)


if __name__ == '__main__':
    main()
