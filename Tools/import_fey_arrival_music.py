"""The river journey's music (Claude, 2026-12-30; docs/regions/FEYWILD.md, "The river cutscene").

Run in the editor: UnrealEditor-Cmd <project> -ExecutePythonScript=Tools/import_fey_arrival_music.py

Imports SourceAssets/Audio/Feywild_Arrival.wav (the user's own track, copied unchanged, 146 s) as /Game/Art/Audio/SW_FeywildArrival,
played once from its start by FeyRiverScene.cpp, which fades it out as the player takes over. (Before it: the last part of SW_FallToChult.)
"""
from pathlib import Path
import unreal

ROOT = Path(__file__).resolve().parents[1]
task = unreal.AssetImportTask(); task.filename = str(ROOT / 'SourceAssets/Audio/Feywild_Arrival.wav'); task.destination_path = '/Game/Art/Audio'
task.destination_name = 'SW_FeywildArrival'; task.automated = True; task.replace_existing = True; task.save = True
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]); wave = unreal.load_asset('/Game/Art/Audio/SW_FeywildArrival')
if not isinstance(wave, unreal.SoundWave): raise RuntimeError('SW_FeywildArrival import failed')
wave.set_editor_property('looping', False); unreal.EditorAssetLibrary.save_loaded_asset(wave, only_if_is_dirty=False)
unreal.log(f'CHUCK_WD imported SW_FeywildArrival duration={wave.get_editor_property("duration"):.2f}')
