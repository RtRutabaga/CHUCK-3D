"""The way home's films: frames -> Content/Movies/Home/<name>.mp4 (Claude, 2027-01-01; WorldHeal.h, HomeFilm.h, Tools/Film-Worlds.ps1).

blender --background --factory-startup --python Tools/encode_home_films.py -- <name> [<name> ...]
  <- Unreal/Chuck3D/Saved/Film/<name>/f_0000.png ...   (60 a second)
  name "montage": one beat (.489 s) of each film in MONTAGE, just after its land is whole, in this order
  Also writes SourceAssets/Props/Home/T_Home_<name>.png, a small still of the land whole, for the vortex's splinters.
"""
from pathlib import Path
import sys
import bpy

ROOT = Path(__file__).resolve().parents[1]; FILM = ROOT / 'Unreal/Chuck3D/Saved/Film'; OUT = ROOT / 'Unreal/Chuck3D/Content/Movies/Home'; PIC = ROOT / 'SourceAssets/Props/Home'
RATE = 60; BEAT = 1.955 / 4; WHOLE = {'chult': 6.11, 'waterdeep': 2.6}; MONTAGE = ('temple', 'chult', 'ship', 'phlegethos', 'feywild', 'city', 'cabin', 'desert')
OUT.mkdir(parents=True, exist_ok=True); PIC.mkdir(parents=True, exist_ok=True)


def whole(n): return int(WHOLE.get(n, 3.6) * RATE)


def encode(name, runs):
    for s in list(bpy.data.scenes)[1:]: bpy.data.scenes.remove(s)
    s = bpy.context.scene; s.sequence_editor_clear(); ed = s.sequence_editor_create(); at = 1
    for i, files in enumerate(runs):
        st = ed.strips.new_image(f's{i}', str(files[0]), 1, at); [st.elements.append(f.name) for f in files[1:]]; at += len(files)
    im = bpy.data.images.load(str(runs[0][0])); s.render.resolution_x, s.render.resolution_y = im.size; s.render.resolution_percentage = 100; s.render.fps = RATE; s.frame_start = 1; s.frame_end = at - 1
    s.view_settings.view_transform = 'Standard'; s.sequencer_colorspace_settings.name = 'sRGB'; r = s.render; r.use_sequencer = True; r.image_settings.file_format = 'FFMPEG'; f = r.ffmpeg; f.format = 'MPEG4'; f.codec = 'H264'; f.constant_rate_factor = 'NONE'
    f.video_bitrate = 32000; f.maxrate = 48000; f.minrate = 0; f.buffersize = 64000; f.gopsize = 30; f.use_max_b_frames = True; f.max_b_frames = 2; f.ffmpeg_preset = 'GOOD'; f.audio_codec = 'NONE'; r.filepath = str(OUT / f'{name}.mp4'); bpy.ops.render.render(animation=True)
    print(f'CHUCK_HOME_FILM_ENCODED {name} frames={at - 1} size={im.size[0]}x{im.size[1]} mb={(OUT / (name + ".mp4")).stat().st_size / 1e6:.1f}')


for name in sys.argv[sys.argv.index('--') + 1:]:
    if name == 'montage':
        runs, done = [], 0
        for i, n in enumerate(MONTAGE): end = round((i + 1) * BEAT * RATE) + (12 if i == 0 else 0) + (18 if i == len(MONTAGE) - 1 else 0); k = end - done; done = end; a = whole(n) - 4 - (12 if i == 0 else 0); fs = sorted((FILM / n).glob('f_*.png')); a = min(a, len(fs) - k); runs.append(fs[a:a + k])
        encode(name, runs); continue
    fs = sorted((FILM / name).glob('f_*.png'))
    if not fs: raise SystemExit(f'No frames for {name}')
    encode(name, [fs]); im = bpy.data.images.load(str(fs[min(len(fs) - 1, whole(name) + 40)])); im.scale(1024, 576); im.filepath_raw = str(PIC / f'T_Home_{name}.png'); im.file_format = 'PNG'; im.save()
