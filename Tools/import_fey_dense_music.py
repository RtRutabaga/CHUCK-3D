"""The dense woods' track (Claude, 2026-11-28; docs/regions/FEYWILD-DEEPWOOD-ROUTE.md).

UnrealEditor-Cmd <uproject> -ExecutePythonScript=<absolute path to this file> -AllowCommandletAudio -unattended -nosplash -NoLiveCoding

Imports the user's SourceAssets/Audio/Feywild_densewood.wav as /Game/Art/Audio/SW_FeywildDense, looping. The same import is
in Tools/create_feywild_assets.py's district tracks; this runs it alone.
"""
from pathlib import Path
import unreal

ROOT = Path(__file__).resolve().parents[1]
task = unreal.AssetImportTask(); task.filename = str(ROOT / 'SourceAssets/Audio/Feywild_densewood.wav'); task.destination_path = '/Game/Art/Audio'
task.destination_name = 'SW_FeywildDense'; task.automated = True; task.replace_existing = True; task.save = True
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]); wave = unreal.load_asset('/Game/Art/Audio/SW_FeywildDense')
if not isinstance(wave, unreal.SoundWave): raise RuntimeError('SW_FeywildDense import failed')
wave.set_editor_property('looping', True); unreal.EditorAssetLibrary.save_loaded_asset(wave, only_if_is_dirty=False)
unreal.log(f'CHUCK_AUDIO_IMPORTED SW_FeywildDense duration={wave.get_editor_property("duration"):.2f}')
