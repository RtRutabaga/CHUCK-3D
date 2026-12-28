"""The end credits (DockEnding.cpp): the 2D game's own credits track, and a still of each place for behind the names (Tools/make_credit_stills.py)."""
from pathlib import Path
import unreal
ROOT = Path(__file__).resolve().parents[1]; TOOLS = unreal.AssetToolsHelpers.get_asset_tools(); ASSETS = unreal.EditorAssetLibrary


def bring(file, folder, name):
    t = unreal.AssetImportTask(); t.filename = str(file); t.destination_path = folder; t.destination_name = name; t.automated = True; t.replace_existing = True; t.save = False
    TOOLS.import_asset_tasks([t]); a = unreal.load_asset(f'{folder}/{name}')
    if not a: raise RuntimeError(f'{name}: import failed')
    return a


song = bring(ROOT / 'SourceAssets/Audio/CreditsSka.wav', '/Game/Art/Audio', 'SW_CreditsSka'); song.set_editor_property('looping', False)
ASSETS.save_loaded_asset(song, only_if_is_dirty=False); unreal.log('CHUCK_WD_CREDITS song ' + str(song.get_editor_property('duration')))
for f in sorted((ROOT / 'SourceAssets/UI/Credits').glob('*.jpg')):
    tex = bring(f, '/Game/Art/Credits', f'T_Credits_{f.stem}'); tex.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS); tex.set_editor_property('never_stream', True)
    ASSETS.save_loaded_asset(tex, only_if_is_dirty=False); unreal.log(f'CHUCK_WD_CREDITS {f.stem}')
unreal.log('CHUCK_WD_CREDITS_READY')
