"""Import the night city's traffic sounds (Tools/build_city_traffic_sfx.py) into /Game/Art/Audio/SFX; use -AllowCommandletAudio.
The wet-road loops loop; the horns and the hit do not. (2026-12-12) So do the dry-road ones. Set CHUCK_SFX_ONLY to a glob
(e.g. SFX_*Dry*) to import only those."""
import os
from pathlib import Path
import unreal

ROOT = Path(__file__).resolve().parents[1]
for path in sorted((ROOT / 'SourceAssets/Audio/SFX/City').glob(os.environ.get('CHUCK_SFX_ONLY', 'SFX_*') + '.wav')):
    task = unreal.AssetImportTask()
    task.filename = str(path); task.destination_path = '/Game/Art/Audio/SFX'; task.destination_name = path.stem
    task.automated = True; task.replace_existing = True; task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    sound = unreal.load_asset(f'/Game/Art/Audio/SFX/{path.stem}')
    if not isinstance(sound, unreal.SoundWave):
        raise RuntimeError(f'Failed to import {path.stem}')
    loops = 'Wet' in path.stem or 'Dry' in path.stem or 'Loop' in path.stem   # (SFX_HighwayWet_00 too; 2026-12-13 SFX_CrowdPanicLoop_*)
    sound.set_editor_property('looping', loops)
    unreal.EditorAssetLibrary.save_loaded_asset(sound)
    unreal.log(f'CHUCK_CITY_SFX_IMPORTED {path.stem} looping={loops}')
