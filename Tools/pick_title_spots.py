"""The start screen's places (Claude, 2026-12-30): Unreal/Chuck3D/Source/Chuck3D/TitleSpots.inl from -ChuckTitleSurvey's logs
(TitleScene.h) and the picks made from its stills (Saved/Screenshots/<platform>/Title/<point>_<n>.png).

python Tools/pick_title_spots.py <picks.txt> <log> [<log> ...]

picks.txt: one line per checkpoint, '<point> <n> [fill]': that still's place, and a soft light on him (candelas) where it is dark. '#' begins a note. A checkpoint left out has none (Stand).
"""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'Unreal/Chuck3D/Source/Chuck3D/TitleSpots.inl'
spots = {}
for log in sys.argv[2:]:
    for line in Path(log).read_text(encoding='utf-8', errors='replace').splitlines():
        m = re.search(r'CHUCK_TITLE_SPOT (\S+) (\d+) (\S+) (\S+) (\S+) (\S+) (\d) (\S+) (\S+) (\S+)', line)
        if m: spots[(m[1], int(m[2]))] = m.groups()[2:]
rows = []
for line in Path(sys.argv[1]).read_text(encoding='utf-8').splitlines():
    w = line.split('#')[0].split()
    if not w: continue
    x, y, z, yaw, lean, angle, dist, height = spots[(w[0], int(w[1]))]
    f = lambda v: f'{float(v):.1f}f'
    rows.append(f'        {{TEXT("{w[0]}"), {f(x)}, {f(y)}, {f(z)}, {f(yaw)}, {"true" if lean == "1" else "false"}, {f(angle)}, {f(dist)}, {f(height)}, {f(w[2] if len(w) > 2 else 0)}}},')
head = [l for l in OUT.read_text(encoding='utf-8').splitlines() if l.startswith('//')]
OUT.write_text('\n'.join(head + rows) + '\n', encoding='utf-8', newline='\n')
print('CHUCK_TITLE_PICKED rows', len(rows), 'leaning', sum(', true, ' in r for r in rows))
