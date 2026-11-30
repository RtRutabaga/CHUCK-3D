"""Zephyros' tower music (Claude, 2026-11-30; docs/regions/ZEPHYROS-TOWER.md).

UnrealEditor-Cmd <uproject> -ExecutePythonScript=<absolute path to this file> -AllowCommandletAudio -unattended -nosplash -NoLiveCoding

Imports SourceAssets/Audio/Zephyros_tower.wav (copied unchanged from the 2D game's chuck/assets/audio/music/zephyros_tower.wav,
its Cloud Staircase/Tower piece) as /Game/Art/Audio/SW_ZephyrosTower, played once by the Ascension (FeyAscension.cpp).
"""
from pathlib import Path
import unreal

ROOT = Path(__file__).resolve().parents[1]
task = unreal.AssetImportTask(); task.filename = str(ROOT / 'SourceAssets/Audio/Zephyros_tower.wav'); task.destination_path = '/Game/Art/Audio'
task.destination_name = 'SW_ZephyrosTower'; task.automated = True; task.replace_existing = True; task.save = True
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]); wave = unreal.load_asset('/Game/Art/Audio/SW_ZephyrosTower')
if not isinstance(wave, unreal.SoundWave): raise RuntimeError('SW_ZephyrosTower import failed')
wave.set_editor_property('looping', False); unreal.EditorAssetLibrary.save_loaded_asset(wave, only_if_is_dirty=False)
unreal.log(f'CHUCK_AUDIO_IMPORTED SW_ZephyrosTower duration={wave.get_editor_property("duration"):.2f}')
