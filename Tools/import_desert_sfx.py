"""Import the Collided Desert's recorded sand and wind (Claude, 2026-12-18; Tools/build_desert_sfx.py).

UnrealEditor-Cmd <uproject> "-ExecutePythonScript=<absolute path to this file>" -unattended -nosplash -NoLiveCoding -AllowCommandletAudio

  SourceAssets/Audio/SFX/<the sounds listed in desert-sfx-manifest.json>.wav -> /Game/Art/Audio/SFX ("loop": true ones loop).
Nothing else is imported or changed.
"""
from pathlib import Path
import json
import os
import unreal

ROOT = Path(__file__).resolve().parents[1]
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
ASSETS = unreal.EditorAssetLibrary
DEST = '/Game/Art/Audio/SFX'
SOUNDS = json.loads((ROOT / 'SourceAssets/Audio/SFX' / os.environ.get('CHUCK_SFX_MANIFEST', 'desert-sfx-manifest.json')).read_text())['sounds']
ONLY = [x for x in os.environ.get('CHUCK_DESERT_SFX_ONLY', '').split(',') if x]   # (2026-12-23) name prefixes: just these
for name, info in sorted(SOUNDS.items()):
    if ONLY and not name.startswith(tuple(ONLY)): continue
    task = unreal.AssetImportTask()
    task.filename = str(ROOT / f'SourceAssets/Audio/SFX/{name}.wav'); task.destination_path = DEST; task.destination_name = name
    task.automated = True; task.replace_existing = True; task.save = True
    TOOLS.import_asset_tasks([task])
    wave = unreal.load_asset(f'{DEST}/{name}')
    if not isinstance(wave, unreal.SoundWave): raise RuntimeError(f'{name} import failed')
    wave.set_editor_property('looping', bool(info['loop']))
    ASSETS.save_loaded_asset(wave, only_if_is_dirty=False)
    unreal.log(f'CHUCK_DESERT_AUDIO_IMPORTED {name} duration={wave.get_editor_property("duration"):.2f} loop={info["loop"]}')
unreal.log(f'CHUCK_DESERT_AUDIO_READY sounds={len(SOUNDS)}')
