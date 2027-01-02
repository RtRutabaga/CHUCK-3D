"""Blender 4.5.14 (its bundled numpy): the lost tiefling's blue skin and yellow eyes (Claude, 2027-01-02).

blender --background --factory-startup --python Tools/build_tiefling_textures.py
  -> SourceAssets/NPCs/Humans/Textures/tiefling_skin_diffuse.png, tiefling_eye.png

The user's picture (References/Chult/tiefling.png): a strong mid blue all over. From MPFB's CC0 young_caucasian_male skin:
drained to its luminance (pores, creases, lips kept), the darks toward a deeper, more violet blue. The eyes: the CC0 pale eye's
iris a clear yellow with its dark rim and pupil kept, the whites a pale yellow. humans.json points Tiefling at both. Deterministic.
"""
from pathlib import Path
import bpy
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
DATA = Path(bpy.utils.user_resource('EXTENSIONS')) / '.user/user_default/mpfb/data'
OUT = ROOT / 'SourceAssets/NPCs/Humans/Textures'


def load(path):
    img = bpy.data.images.load(str(path)); w, h = img.size
    px = np.empty(w * h * 4, dtype=np.float32); img.pixels.foreach_get(px)
    return px.reshape(h, w, 4)


def save(px, path):
    h, w, _ = px.shape
    img = bpy.data.images.new(path.stem, w, h, alpha=True)
    img.pixels.foreach_set(np.clip(px, 0, 1).astype(np.float32).ravel())
    img.filepath_raw = str(path); img.file_format = 'PNG'; img.save()


def sm(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)


skin = next((DATA / 'skins/young_caucasian_male').glob('*diffuse*.png'))
px = load(skin)
L = px[..., 0] * .3 + px[..., 1] * .59 + px[..., 2] * .11
L = L / max(1e-4, float(np.median(L[L > .05])))                    # 1 = the middle of his skin
deep, mid, pale = np.array([.1, .19, .38]), np.array([.29, .49, .74]), np.array([.46, .65, .86])
a, b = sm(.25, 1., L)[..., None], sm(1., 1.5, L)[..., None]
out = px.copy(); out[..., :3] = (deep * (1 - a) + mid * a) * (1 - b) + pale * b
save(out, OUT / 'tiefling_skin_diffuse.png')

e = load(DATA / 'eyes/materials/ice_eye.png'); h, w, _ = e.shape
v, u = np.mgrid[0:h, 0:w]; u = (u + .5) / w; v = (v + .5) / h
d = np.minimum(np.hypot(u - .707, v - .703), np.hypot(u - .293, v - .297))   # the two irises' centres (soft_eye_texture)
Le = e[..., 0] * .3 + e[..., 1] * .59 + e[..., 2] * .11
white = sm(.122, .14, d)[..., None]
iris = np.clip(Le * 1.5, 0, 1)[..., None] * np.array([1., .8, .06])
sclera = (Le * .92 * (1 - .2 * sm(.16, .3, d)))[..., None] * np.array([1., .93, .6])
e[..., :3] = iris * (1 - white) + sclera * white
save(e, OUT / 'tiefling_eye.png')
print('CHUCK_TIEFLING_TEXTURES', skin.name, px.shape)
