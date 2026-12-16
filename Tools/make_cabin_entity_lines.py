"""The cabin's four Entities' lines as images (Claude, 2026-12-15; docs/regions/CABIN.md "The Entities").

python Tools/make_cabin_entity_lines.py   (PIL; no Unreal)

The 2D game's lines (chuck/data/dialogue/cabin.json, copied byte for byte into SourceAssets/Setting/Cabin/entity_lines.json)
are Yi syllables and Latin letters buried in stacked combining marks. Unreal's subtitle font has no Yi and the game cannot
ship Windows' fonts, so each line is drawn once here from the system's Segoe UI and Microsoft Yi Baiti into a white,
outlined PNG (T_CabinEntityLine0..3), which the HUD shows in the subtitle's place. PIL here has no text shaping, so the
marks are stacked by hand: above, below or through their letter by their combining class, each further mark beyond the
last. No glyph is replaced or dropped (the grapheme joiner has no ink).
"""
import json
import unicodedata
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'SourceAssets' / 'Setting' / 'Cabin'
KEYS = ['cabin_entity_big_couch', 'cabin_entity_couch', 'cabin_entity_chair_north', 'cabin_entity_chair_south']
SIZE = 60
LATIN = ImageFont.truetype('C:/Windows/Fonts/segoeui.ttf', SIZE)
YI = ImageFont.truetype('C:/Windows/Fonts/msyi.ttf', int(SIZE * 1.05))
MARKS = ImageFont.truetype('C:/Windows/Fonts/segoeui.ttf', SIZE)


def font_of(c):
    return YI if 0xA000 <= ord(c) <= 0xA4CF else LATIN


def clusters(text):
    out = []
    for c in text:
        if unicodedata.category(c).startswith('M') and out: out[-1][1].append(c)
        else: out.append([c, []])
    return out


def draw_line(text):
    w, h = 4000, 900; img = Image.new('RGBA', (w, h), (0, 0, 0, 0)); d = ImageDraw.Draw(img)
    x, base = 40, h // 2   # base: the letters' baseline
    asc = LATIN.getbbox('h')[1]   # (top of a tall letter, from the drawing origin)
    for ch, marks in clusters(text):
        f = font_of(ch); top_origin = base - f.getmetrics()[0]
        bb = f.getbbox(ch); adv = f.getlength(ch)
        d.text((x, top_origin), ch, font=f, fill=(255, 255, 255, 255), stroke_width=4, stroke_fill=(0, 0, 0, 210))
        ink_top = top_origin + (bb[1] if ch.strip() else asc); ink_bot = top_origin + (bb[3] if ch.strip() else base - top_origin)
        cx = x + adv * .5; above, below = ink_top - 3, ink_bot + 3
        for m in marks:
            if m == '\u034f': continue   # the grapheme joiner: no ink
            cls = unicodedata.combining(m); mb = MARKS.getbbox(m)
            if mb[2] - mb[0] <= 0: mb = MARKS.getbbox('\u25cc' + m); mb = (mb[0] + MARKS.getlength('\u25cc'), mb[1], mb[2], mb[3])
            mw, mh = mb[2] - mb[0], mb[3] - mb[1]
            wide = 2.0 if cls in (233, 234) else 1.0
            if cls == 1 or m == '\u0489':   # through the letter (strokes, the millions sign round it)
                ox, oy = cx - mw * .5, (ink_top + ink_bot) * .5 - mh * .5
            elif cls in (202, 220, 233):
                ox, oy = cx + (adv * .5 if wide > 1 else 0) - mw * .5, below; below += mh + 2
            elif cls == 216:   # the horn: at the letter's upper right
                ox, oy = x + adv - mw * .4, ink_top - mh * .3
            else:
                ox, oy = cx + (adv * .5 if wide > 1 else 0) - mw * .5 + (adv * .25 if cls == 232 else 0), above - mh; above -= mh + 2
            d.text((ox - mb[0], oy - mb[1]), m, font=MARKS, fill=(255, 255, 255, 255), stroke_width=3, stroke_fill=(0, 0, 0, 190))
        x += adv
    box = img.getbbox(); pad = 12
    img = img.crop((box[0] - pad, min(box[1], base - SIZE) - pad, box[2] + pad, max(box[3], base + SIZE // 3) + pad))
    return img, base - (min(box[1], base - SIZE) - pad)


def header(lines):
    """The same strings for the game (its talk log and tests), as escapes so no editor or compiler can change a byte."""
    esc = lambda s: ''.join(c if 32 <= ord(c) < 127 and c not in '\\"' else f'\\u{ord(c):04X}' for c in s)
    rows = ',\n'.join(f'        TEXT("{esc(lines[k][0])}")' for k in KEYS)
    (ROOT / 'Unreal/Chuck3D/Source/Chuck3D/CabinEntityLines.h').write_text(
        '// Written by Tools/make_cabin_entity_lines.py from SourceAssets/Setting/Cabin/entity_lines.json (the 2D game\'s cabin.json):\n'
        '// the four Entities\' lines, byte for byte, in the order of its KEYS. Do not edit by hand.\n#pragma once\n\n'
        'namespace CabinEntityLines\n{\n    inline const TCHAR* const Lines[] = {\n' + rows + '\n    };\n}\n', encoding='utf-8')


def main():
    lines = json.loads((SRC / 'entity_lines.json').read_text(encoding='utf-8'))
    header(lines)
    for i, key in enumerate(KEYS):
        img, baseline = draw_line(lines[key][0])
        path = SRC / f'T_CabinEntityLine{i}.png'; img.save(path)
        print(f'CHUCK_CABIN_ENTITY_LINE {i} {key} size={img.size} baseline={baseline} chars={len(lines[key][0])}')


if __name__ == '__main__':
    main()
