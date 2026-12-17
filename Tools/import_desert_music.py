"""The desert's three tracks (Claude, 2026-12-17; the user's own, copied unchanged from their downloads).

UnrealEditor-Cmd <uproject> -ExecutePythonScript=<absolute path to this file> -AllowCommandletAudio -unattended -nosplash -NoLiveCoding

- SourceAssets/Audio/Desert_Arrival.wav (supplied as desert_arrival.wav) -> SW_DesertArrival, once: the portal-travel scene
  (DesertArrival.cpp), playing on in the desert to its end
- SourceAssets/Audio/Desert.wav (supplied as desert.wav) -> SW_Desert, looping: the desert after the arrival's track
- SourceAssets/Audio/Desert_Trio.wav (supplied as desert_trio.wav) -> SW_DesertTrio, looping: the final trio encounter (its arena
  is not built yet)
"""
from pathlib import Path
import unreal

ROOT = Path(__file__).resolve().parents[1]
for src, name, loop in (('Desert_Arrival.wav', 'SW_DesertArrival', False), ('Desert.wav', 'SW_Desert', True), ('Desert_Trio.wav', 'SW_DesertTrio', True)):
    task = unreal.AssetImportTask(); task.filename = str(ROOT / 'SourceAssets/Audio' / src); task.destination_path = '/Game/Art/Audio'
    task.destination_name = name; task.automated = True; task.replace_existing = True; task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]); wave = unreal.load_asset('/Game/Art/Audio/' + name)
    if not isinstance(wave, unreal.SoundWave): raise RuntimeError(name + ' import failed')
    wave.set_editor_property('looping', loop); unreal.EditorAssetLibrary.save_loaded_asset(wave, only_if_is_dirty=False)
    unreal.log(f'CHUCK_AUDIO_IMPORTED {name} duration={wave.get_editor_property("duration"):.2f} looping={int(loop)}')
