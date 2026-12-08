"""Blender 4.5.14 (its bundled numpy): Zephyros' grey skin (Claude, 2026-12-07).

blender --background --factory-startup --python Tools/build_zephyros_textures.py
  -> SourceAssets/NPCs/Fey/Textures/zephyros_skin_diffuse.png

The user's close reference (References/Feywild/zephyros-face.jpg): a cloud giant's cool slate-grey skin, deeply lined.
From MPFB's CC0 old_caucasian_male skin: drained to its luminance, its fine detail (wrinkles, pores) deepened against a
blurred copy, and tinted a cool grey with a breath of lavender. trio.json points FeyZephyros at it (skin_texture, with
natural: true so the kit still softens his eyes and fines his lashes). Deterministic.
"""
from pathlib import Path
import bpy
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
DATA = Path(bpy.utils.user_resource('EXTENSIONS')) / '.user/user_default/mpfb/data'
OUT = ROOT / 'SourceAssets/NPCs/Fey/Textures'
SKIN = DATA / 'skins/old_caucasian_male'
GREY = np.array([.93, .94, 1.0], np.float32)   # cool, a touch of lavender-blue
DETAIL = 1.6                                     # how much deeper the lines are than in the source


def load(path):
    img = bpy.data.images.load(str(path))
    w, h = img.size
    px = np.empty(w * h * 4, dtype=np.float32); img.pixels.foreach_get(px)
    return px.reshape(h, w, 4)


def save(px, path):
    h, w, _ = px.shape
    img = bpy.data.images.new(path.stem, w, h, alpha=True)
    img.pixels.foreach_set(np.clip(px, 0, 1).astype(np.float32).ravel())
    img.filepath_raw = str(path); img.file_format = 'PNG'; img.save()


def blur(a, k):
    """Box blur by summed-area table, radius k pixels, edges clamped."""
    h, w = a.shape
    p = np.pad(a, k + 1, mode='edge')
    s = p.cumsum(0).cumsum(1)
    y0, y1 = np.arange(h), np.arange(h) + 2 * k + 1
    x0, x1 = np.arange(w), np.arange(w) + 2 * k + 1
    return (s[y1][:, x1] - s[y0][:, x1] - s[y1][:, x0] + s[y0][:, x0]) / float((2 * k + 1) ** 2)


skin_png = next(p for p in SKIN.glob('*.png') if 'diffuse' in p.name or p.name.endswith('.png'))
px = load(skin_png)
L = px[..., 0] * .3 + px[..., 1] * .59 + px[..., 2] * .11
k = max(2, px.shape[1] // 512)
base = blur(L, k * 6)
L = base + (L - base) * DETAIL
L = L / max(1e-4, float(np.median(L[L > .05]))) * .62   # the face's middle grey
px[..., :3] = np.clip(L[..., None] * GREY, 0, 1)
OUT.mkdir(parents=True, exist_ok=True)
save(px, OUT / 'zephyros_skin_diffuse.png')
print('CHUCK_ZEPHYROS_TEXTURES', skin_png.name, px.shape)

# His eyes: pale grey (the kit's softened grey eye, which still read blue-green in the study's light), drained and lifted.
soft = OUT / 'grey_eye_soft.png'   # (written by Tools/build_npc_humans.py's soft_eye_texture on a first build)
if soft.exists():
    e = load(soft)
    Le = e[..., 0] * .3 + e[..., 1] * .59 + e[..., 2] * .11
    e[..., :3] = np.clip((Le * 1.08 + .03)[..., None] * np.array([.98, .99, 1.0], np.float32), 0, 1)
    save(e, OUT / 'zephyros_eye.png')
    print('CHUCK_ZEPHYROS_EYE', e.shape)
