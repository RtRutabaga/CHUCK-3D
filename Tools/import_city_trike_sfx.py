"""Import the city tricycle's sounds (Tools/build_city_trike_sfx.py) into /Game/Art/Audio/SFX; use -AllowCommandletAudio.
The rolling loop loops; the squeaks do not."""
from pathlib import Path
import unreal

ROOT = Path(__file__).resolve().parents[1]
for path in sorted((ROOT / 'SourceAssets/Audio/SFX/City').glob('SFX_Trike*.wav')):
    task = unreal.AssetImportTask()
    task.filename = str(path); task.destination_path = '/Game/Art/Audio/SFX'; task.destination_name = path.stem
    task.automated = True; task.replace_existing = True; task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    sound = unreal.load_asset(f'/Game/Art/Audio/SFX/{path.stem}')
    if not isinstance(sound, unreal.SoundWave):
        raise RuntimeError(f'Failed to import {path.stem}')
    sound.set_editor_property('looping', 'Roll' in path.stem)
    unreal.EditorAssetLibrary.save_loaded_asset(sound)
    unreal.log(f'CHUCK_TRIKE_SFX_IMPORTED {path.stem} looping={"Roll" in path.stem}')
