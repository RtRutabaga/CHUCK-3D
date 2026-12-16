"""The cabin's activation follows its music (2026-12-15, the user: "after this plays out following the song").

Reads the user's track SourceAssets/Audio/Cabin_Awakened.wav and writes Unreal/Chuck3D/Source/Chuck3D/CabinAwakenedBeat.h:
its loudness every tenth of a second (0..1, the loudest tenth 1) and its kick-like onsets, so the light show's pulse, the
pieces' shudders and the mirror fold land on the track. Pure Python (wave, array); run it again if the track changes.
"""
import array
import math
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'SourceAssets/Audio/Cabin_Awakened.wav'
OUT = ROOT / 'Unreal/Chuck3D/Source/Chuck3D/CabinAwakenedBeat.h'
STEP = .1


def main():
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
    rows = ',\n'.join('        ' + ','.join(f'{v:.3f}f' for v in loud[i:i + 20]) for i in range(0, len(loud), 20))
    hit_rows = ',\n'.join('        ' + ','.join(str(v) for v in hits[i:i + 40]) for i in range(0, len(hits), 40))
    OUT.write_text('// Written by Tools/make_cabin_awakened_beat.py from SourceAssets/Audio/Cabin_Awakened.wav (the user\'s track). Do not edit by hand.\n'
                   '#pragma once\n\nnamespace CabinAwakenedBeat\n{\n'
                   f'    constexpr float Step = {STEP}f, Length = {n / rate:.2f}f;\n'
                   f'    inline const float Loud[] = {{\n{rows}\n    }};\n'
                   f'    inline const unsigned char Hit[] = {{\n{hit_rows}\n    }};\n'
                   '    inline float LoudAt(float T) { const int32 I = FMath::Clamp(int32(T / Step), 0, int32(UE_ARRAY_COUNT(Loud)) - 1); return Loud[I]; }\n'
                   '    // seconds since the last onset at or before T (large before the first)\n'
                   '    inline float SinceHit(float T) { for (int32 I = FMath::Clamp(int32(T / Step), 0, int32(UE_ARRAY_COUNT(Hit)) - 1), K = 0; I >= 0 && K < 40; --I, ++K) if (Hit[I]) return T - I * Step; return 9.f; }\n'
                   '}\n', encoding='utf-8')
    print(f'CHUCK_CABIN_BEAT tenths={len(loud)} hits={sum(hits)} length={n / rate:.2f}')


if __name__ == '__main__':
    main()
