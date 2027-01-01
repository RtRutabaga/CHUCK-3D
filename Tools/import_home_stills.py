"""The small stills in the vortex's splinters: SourceAssets/Props/Home/T_Home_*.png -> /Game/Art/Home (Claude, 2027-01-01).
UnrealEditor-Cmd <uproject> -ExecutePythonScript=Tools/import_home_stills.py"""
from pathlib import Path
import unreal
for p in sorted((Path(__file__).resolve().parents[1] / 'SourceAssets/Props/Home').glob('T_Home_*.png')):
    t = unreal.AssetImportTask(); t.filename = str(p); t.destination_path = '/Game/Art/Home'; t.destination_name = p.stem; t.automated = t.replace_existing = t.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]); a = unreal.load_asset(f'/Game/Art/Home/{p.stem}')
    if not isinstance(a, unreal.Texture2D): raise RuntimeError(p.stem)
    a.set_editor_property('address_x', unreal.TextureAddress.TA_CLAMP); a.set_editor_property('address_y', unreal.TextureAddress.TA_CLAMP); a.set_editor_property('never_stream', True); unreal.EditorAssetLibrary.save_loaded_asset(a, only_if_is_dirty=False); unreal.log(f'CHUCK_HOME_STILL {p.stem}')
