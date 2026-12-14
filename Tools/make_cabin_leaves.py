"""The cabin forest's leaf textures, painted here with Pillow, no downloads (Claude, 2026-12-13; docs/regions/CABIN.md).

python Tools/make_cabin_leaves.py  ->  SourceAssets/Setting/Cabin/T_CabinFirSpray.png, T_CabinLeaves.png  (RGBA: colour, opacity)

T_CabinFirSpray: four cells, two by two: Douglas fir spray, western hemlock spray / western white pine tufts, hanging beard moss (the
user's woods, 2026-12-14). Each grows from the cell's bottom middle to its top (the moss hangs, so its card points down).
T_CabinLeaves: four cells, two by two: evergreen huckleberry sprig, salal sprig / rhododendron whorl (seen from above, round its
middle), sword fern frond. Each grows from the cell's bottom middle except the whorl.
"""
import math
import random
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter

OUT = Path(__file__).resolve().parents[1] / 'SourceAssets/Setting/Cabin'
SS = 2


def bleed(im):
    """The colour spread under the transparent pixels, so a mip's edge does not go black."""
    rgb = im.convert('RGB'); a = im.getchannel('A'); back = Image.new('RGB', im.size, (44, 62, 34))
    base = Image.composite(rgb, back, a.point(lambda v: 255 if v > 8 else 0))
    blur = base.filter(ImageFilter.GaussianBlur(10)); full = Image.composite(rgb, blur, a.point(lambda v: 255 if v > 100 else 0))
    full.putalpha(a); return full


def fir():
    rng = random.Random(5); N = 1024 * SS; im = Image.new('RGBA', (N, N), (0, 0, 0, 0)); d = ImageDraw.Draw(im)

    def needle(x, y, a, ln, shade):
        g = [int(v * shade) for v in (58, 88, 50)]; w = max(2, int(3.1 * SS))
        d.line([(x, y), (x + math.cos(a) * ln, y - math.sin(a) * ln)], fill=(*g, 255), width=w)

    def twig(x, y, a, ln, depth):
        steps = max(8, int(ln / (5.2 * SS))); px, py = x, y; bend = rng.uniform(-.004, .004)
        for i in range(steps):
            t = i / steps; a += bend; nx, ny = px + math.cos(a) * ln / steps, py - math.sin(a) * ln / steps
            d.line([(px, py), (nx, ny)], fill=(74, 56, 38, 255), width=max(2, int((5.5 - 2.6 * depth) * (1 - .6 * t) * SS)))
            nl = (24 - 4 * depth) * SS * (1 - .45 * t ** 3)
            for s in (-1, 1):
                for _ in range(2):
                    needle(nx, ny, a + s * rng.uniform(.75, 1.25), nl * rng.uniform(.75, 1.1), rng.uniform(.62, 1.15) * (1. + .25 * t))
            if depth < 2 and i > 1 and i % (15 if depth == 0 else 13) == 0 and t < .93:
                side = 1 if (i // 13) % 2 else -1
                for s in ((side, -side) if depth == 0 else (side,)):
                    twig(nx, ny, a + s * rng.uniform(.75, .95), ln * (.5 if depth == 0 else .42) * (1 - t * .72) * rng.uniform(.85, 1.1), depth + 1)
            px, py = nx, ny
        for s in (-.4, 0, .4): needle(px, py, a + s, 20 * SS, 1.25)

    twig(N / 2, N - 4, math.pi / 2, N * .93, 0)
    return bleed(im.resize((1024, 1024), Image.LANCZOS))


def hemlock(d, N, rng):
    """Flat and lacy: short blunt needles of uneven length, many fine alternate twigs, the tips nodding."""
    def twig(x, y, a, ln, depth):
        steps = max(7, int(ln / (6 * SS))); px, py = x, y; bend = rng.uniform(-.006, .006) * (1 + depth)
        for i in range(steps):
            t = i / steps; a += bend; nx, ny = px + math.cos(a) * ln / steps, py - math.sin(a) * ln / steps
            d.line([(px, py), (nx, ny)], fill=(84, 64, 44, 255), width=max(2, int((4.6 - 1.4 * depth) * (1 - .6 * t) * SS)))
            for s in (-1, 1):
                k = rng.uniform(.7, 1.2) * (1 + .2 * t); nl = rng.choice((8, 12, 17)) * SS; b = a + s * rng.uniform(1., 1.45)
                d.line([(nx, ny), (nx + math.cos(b) * nl, ny - math.sin(b) * nl)], fill=(int(66 * k), int(100 * k), int(52 * k), 255), width=int(4.2 * SS))
            if depth < 2 and i > 1 and i % (9 if depth == 0 else 8) == 0 and t < .95:
                s = 1 if (i // (9 if depth == 0 else 8)) % 2 else -1
                twig(nx, ny, a + s * rng.uniform(.8, 1.05), ln * (.5 if depth == 0 else .36) * (1 - t * .7) * rng.uniform(.8, 1.15), depth + 1)
            px, py = nx, ny
    twig(N / 2, N - 4, math.pi / 2, N * .86, 0)


def pine(d, N, rng):
    """Western white pine: open bare twigs, each ending in a brush of long thin blue-green needles in fives."""
    def twig(x, y, a, ln, w):
        px, py = x, y; steps = 10; pts = []
        for i in range(steps):
            a += rng.uniform(-.05, .05); nx, ny = px + math.cos(a) * ln / steps, py - math.sin(a) * ln / steps
            d.line([(px, py), (nx, ny)], fill=(98, 82, 62, 255), width=max(3, int(w * (1 - .05 * i)))); px, py = nx, ny; pts.append((px, py, a))
        for (qx, qy, b) in pts[4:]:
            for _ in range(5):
                c = b + rng.uniform(-.85, .85); k = rng.uniform(.75, 1.2)
                for _ in range(5):
                    e = c + rng.uniform(-.09, .09); nl = rng.uniform(95, 135) * SS
                    d.line([(qx, qy), (qx + math.cos(e) * nl, qy - math.sin(e) * nl)], fill=(int(66 * k), int(98 * k), int(74 * k), 255), width=int(2.6 * SS))
        return pts
    main = twig(N / 2, N - 4, math.pi / 2, N * .8, 11 * SS)
    for i, s in ((2, -1), (3, 1), (5, -1), (6, 1), (7, -1)):
        x, y, a = main[i]; twig(x, y, a + s * rng.uniform(.75, 1.), N * (.4 - .03 * i), 8 * SS)


def moss(d, N, rng):
    """Beard moss: hanging strands, long in the middle, forked and ragged."""
    for i in range(105):
        u = rng.uniform(-.42, .42); x = N / 2 + u * N; y = N - 4; ln = N * (.95 - 1.5 * abs(u)) * rng.uniform(.3, 1.) + N * .06; a = math.pi / 2; k = rng.uniform(.7, 1.2); steps = int(ln / (9 * SS))
        for j in range(steps):
            t = j / steps; a += rng.uniform(-.11, .11) + (math.pi / 2 - a) * .12; nx, ny = x + math.cos(a) * ln / steps, y - math.sin(a) * ln / steps
            col = (int(112 * k), int(122 * k), int(62 * k), 255); d.line([(x, y), (nx, ny)], fill=col, width=max(3, int(9 * SS * (1 - t) ** .7)))
            for s in (-1, 1):
                if rng.random() < .5: b = a + s * rng.uniform(.5, 1.1); nl = rng.uniform(8, 24) * SS * (1 - .5 * t); d.line([(nx, ny), (nx + math.cos(b) * nl, ny - math.sin(b) * nl)], fill=col, width=3 * SS)
            x, y = nx, ny


def leaf(d, x, y, a, ln, w, col, vein, notch=0.):
    """A pointed oval leaf from (x, y) along a, half width w, with a paler midrib."""
    left, right = [], []
    for i in range(13):
        t = i / 12; h = w * math.sin(math.pi * t ** .8) ** .9; cx, cy = x + math.cos(a) * ln * t, y - math.sin(a) * ln * t
        nx, ny = -math.sin(a), -math.cos(a); left.append((cx + nx * h, cy + ny * h)); right.append((cx - nx * h, cy - ny * h))
    d.polygon(left + right[::-1], fill=(*col, 255))
    half = tuple(int(c * .82) for c in col); d.polygon(right + [(x + math.cos(a) * ln * t, y - math.sin(a) * ln * t) for t in (1, .5, 0)], fill=(*half, 255))
    d.line([(x, y), (x + math.cos(a) * ln * .95, y - math.sin(a) * ln * .95)], fill=(*vein, 255), width=max(2, int(w * .09)))


def cell(draw):
    N = 1024 * SS; im = Image.new('RGBA', (N, N), (0, 0, 0, 0)); draw(ImageDraw.Draw(im), N, random.Random(9)); return bleed(im.resize((1024, 1024), Image.LANCZOS))


def huckle(d, N, rng):
    def spray(x, y, a, ln, w, sub=True):
        steps = int(ln / (30 * SS)); px, py = x, y
        for i in range(steps):
            t = i / steps; a += rng.uniform(-.05, .05); nx, ny = px + math.cos(a) * ln / steps, py - math.sin(a) * ln / steps
            d.line([(px, py), (nx, ny)], fill=(96, 52, 38, 255), width=max(2, int(w * (1 - .6 * t))))
            for s in (-1, 1):
                k = rng.uniform(.75, 1.2); c = (int(52 * k), int(84 * k), int(38 * k)) if rng.random() > .12 else (104, 62, 38)
                leaf(d, nx, ny, a + s * rng.uniform(.8, 1.2), 62 * SS * rng.uniform(.75, 1.15) * (1 - .35 * t), 17 * SS, c, (112, 138, 84))
            if sub and i > 2 and i % 4 == 0: spray(nx, ny, a + (1 if i % 8 else -1) * rng.uniform(.55, .85), ln * .42 * (1 - .5 * t), w * .5, False)
            px, py = nx, ny
        leaf(d, px, py, a, 40 * SS, 11 * SS, (84, 112, 52), (120, 146, 90))
    for a, ln in ((1.57, .9), (1.1, .72), (2.05, .72), (.72, .5), (2.42, .5)): spray(N / 2, N - 4, a, N * ln, 9 * SS)


def salal(d, N, rng):
    for a0, ln in ((1.57, .78), (1.02, .62), (2.12, .62)):
        a = a0; px, py = N / 2, N - 4; steps = 7
        for i in range(steps):
            a += rng.uniform(-.14, .14); nx, ny = px + math.cos(a) * N * ln / steps, py - math.sin(a) * N * ln / steps
            d.line([(px, py), (nx, ny)], fill=(92, 60, 40, 255), width=7 * SS)
            s = 1 if i % 2 else -1; k = rng.uniform(.8, 1.15)
            leaf(d, nx, ny, a + s * rng.uniform(.7, 1.1), 158 * SS * rng.uniform(.8, 1.05), 49 * SS, (int(60 * k), int(98 * k), int(44 * k)), (132, 158, 96))
            px, py = nx, ny
        leaf(d, px, py, a, 140 * SS, 44 * SS, (78, 116, 52), (140, 164, 100))


def rhodo(d, N, rng):
    for ring, (n, ln, k) in enumerate(((8, .47, .8), (5, .36, 1.12))):
        for i in range(n):
            a = 2 * math.pi * (i + ring * .5) / n + rng.uniform(-.12, .12); v = k * rng.uniform(.88, 1.1)
            leaf(d, N / 2 + math.cos(a) * 12 * SS, N / 2 - math.sin(a) * 12 * SS, a, N * ln * rng.uniform(.85, 1.02), 66 * SS, (int(62 * v), int(96 * v), int(42 * v)), (150, 168, 100))
    d.ellipse([N / 2 - 22 * SS, N / 2 - 22 * SS, N / 2 + 22 * SS, N / 2 + 22 * SS], fill=(134, 140, 74, 255))


def sword(d, N, rng):
    x = N / 2; d.line([(x, N - 2), (x, 20 * SS)], fill=(88, 66, 34, 255), width=8 * SS); n = 46
    for i in range(n):
        t = i / n; y = N * (.96 - .93 * t); ln = 205 * SS * (min(1., .55 + t * 2.4) if t < .2 else 1.) * (1 - max(0, t - .3) / .7) ** .75 + 9 * SS
        for s in (0, 1):
            k = rng.uniform(.8, 1.1); a = .22 + .25 * t if s == 0 else math.pi - .22 - .25 * t
            leaf(d, x, y + s * 6 * SS, a, ln, 13.5 * SS * (1 - .45 * t), (int(52 * k), int(86 * k), int(36 * k)), (96, 122, 66))


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True); atlas = Image.new('RGBA', (2048, 2048)); atlas.paste(fir(), (0, 0))
    for i, fn in ((1, hemlock), (2, pine), (3, moss)): atlas.paste(cell(fn), ((i % 2) * 1024, (i // 2) * 1024))
    atlas.save(OUT / 'T_CabinFirSpray.png')
    atlas = Image.new('RGBA', (2048, 2048))
    for i, fn in enumerate((huckle, salal, rhodo, sword)): atlas.paste(cell(fn), ((i % 2) * 1024, (i // 2) * 1024))
    atlas.save(OUT / 'T_CabinLeaves.png'); print('CHUCK_CABIN_LEAVES written')
