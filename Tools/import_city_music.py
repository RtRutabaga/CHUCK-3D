"""The city's music (Claude, 2026-12-08; docs/regions/CITY.md). The user's four tracks:

UnrealEditor-Cmd <uproject> -ExecutePythonScript=<absolute path to this file> -AllowCommandletAudio -unattended -nosplash -NoLiveCoding

- SourceAssets/Audio/City_ZephyrosLaunch.wav -> SW_CityThrow, once (the throw, CityThrow.cpp)
- SourceAssets/Audio/City_Night.wav -> SW_CityNight, looping (the night city)
- SourceAssets/Audio/City_Sewer.wav -> SW_CitySewer, looping (the sewer)
- SourceAssets/Audio/City_Day.wav -> SW_CityDay, looping (the day city)
"""
from pathlib import Path
import unreal

ROOT = Path(__file__).resolve().parents[1]
for src, name, loop in (('City_ZephyrosLaunch.wav', 'SW_CityThrow', False), ('City_Night.wav', 'SW_CityNight', True),
                        ('City_Sewer.wav', 'SW_CitySewer', True), ('City_Day.wav', 'SW_CityDay', True)):
    task = unreal.AssetImportTask(); task.filename = str(ROOT / 'SourceAssets/Audio' / src); task.destination_path = '/Game/Art/Audio'
    task.destination_name = name; task.automated = True; task.replace_existing = True; task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]); wave = unreal.load_asset('/Game/Art/Audio/' + name)
    if not isinstance(wave, unreal.SoundWave): raise RuntimeError(name + ' import failed')
    wave.set_editor_property('looping', loop); unreal.EditorAssetLibrary.save_loaded_asset(wave, only_if_is_dirty=False)
    unreal.log(f'CHUCK_AUDIO_IMPORTED {name} duration={wave.get_editor_property("duration"):.2f} looping={int(loop)}')
