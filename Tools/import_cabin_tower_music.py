"""The cabin's two tracks and Zephyros' tower's (Claude, 2026-12-14; the user's own, copied unchanged from their downloads).

UnrealEditor-Cmd <uproject> -ExecutePythonScript=<absolute path to this file> -AllowCommandletAudio -unattended -nosplash -NoLiveCoding

- SourceAssets/Audio/Zephyros_TowerClouds.wav ("Wizard's Tower in the Clouds") -> SW_ZephyrosTowerClouds, looping: up at the tower
- SourceAssets/Audio/Cabin.wav -> SW_Cabin, looping: the cabin and its woods
- SourceAssets/Audio/Cabin_Awakened.wav -> SW_CabinAwakened, looping: the cabin after its awakening (the activation, not built yet)
"""
from pathlib import Path
import unreal

ROOT = Path(__file__).resolve().parents[1]
for src, name in (('Zephyros_TowerClouds.wav', 'SW_ZephyrosTowerClouds'), ('Cabin.wav', 'SW_Cabin'), ('Cabin_Awakened.wav', 'SW_CabinAwakened')):
    task = unreal.AssetImportTask(); task.filename = str(ROOT / 'SourceAssets/Audio' / src); task.destination_path = '/Game/Art/Audio'
    task.destination_name = name; task.automated = True; task.replace_existing = True; task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]); wave = unreal.load_asset('/Game/Art/Audio/' + name)
    if not isinstance(wave, unreal.SoundWave): raise RuntimeError(name + ' import failed')
    wave.set_editor_property('looping', True); unreal.EditorAssetLibrary.save_loaded_asset(wave, only_if_is_dirty=False)
    unreal.log(f'CHUCK_AUDIO_IMPORTED {name} duration={wave.get_editor_property("duration"):.2f} looping=1')
