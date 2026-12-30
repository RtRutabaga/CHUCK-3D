"""The CC0 pumpkin's 4K PNGs (SourceAssets/Props/Feywild/Pumpkin/manifest.json) reduced to 1K JPGs for M_FeyPumpkin, the normal's green
turned over for Unreal. Run: blender --background --python Tools/make_pumpkin_textures.py   (Claude, 2026-12-30)"""
import bpy, numpy as np
from pathlib import Path
R = (Path(__file__).resolve().parents[1] / 'SourceAssets/Props/Feywild').as_posix() + '/'
for src,dst in (('Color','diff'),('Normal','nor_dx'),('Roughness','rough')):
    im=bpy.data.images.load(R+'Pumpkin/Pumpkin_%s.png'%src); im.colorspace_settings.name='Non-Color'; im.scale(1024,1024)
    a=np.empty(1024*1024*4,np.float32); im.pixels.foreach_get(a); a=a.reshape(-1,4); print('CHUCK_TEX',src,a.mean(0),a.std(0))
    if dst=='nor_dx': a[:,1]=1-a[:,1]
    a[:,3]=1
    o=bpy.data.images.new(dst,1024,1024); o.colorspace_settings.name='Non-Color'; o.pixels.foreach_set(a.ravel()); o.file_format='JPEG'; o.filepath_raw=R+'Hag/fey_pumpkin_%s_2k.jpg'%dst; o.save(quality=95)
