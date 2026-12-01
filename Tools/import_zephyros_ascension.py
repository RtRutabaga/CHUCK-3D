"""The Ascension's music (Claude, 2026-11-30; docs/regions/ZEPHYROS-TOWER.md).

UnrealEditor-Cmd <uproject> -ExecutePythonScript=<absolute path to this file> -AllowCommandletAudio -unattended -nosplash -NoLiveCoding

SourceAssets/Audio/Zephyros_Ascension.wav is the user's own track for the Cloud Staircase's Ascension (226 s), kept whole.
The cutscene uses only its first minute and a half, so its first 96 s are written to Unreal/Chuck3D/Saved/ and imported
as /Game/Art/Audio/SW_ZephyrosAscension, played once by FeyAscension.cpp, which fades it out at its end.
"""
from pathlib import Path
import wave
import unreal

ROOT = Path(__file__).resolve().parents[1]
KEEP_SECONDS = 96.0
src = ROOT / 'SourceAssets/Audio/Zephyros_Ascension.wav'
cut = ROOT / 'Unreal/Chuck3D/Saved/AudioCut/SW_ZephyrosAscension.wav'
cut.parent.mkdir(parents=True, exist_ok=True)
with wave.open(str(src), 'rb') as r:
    params = r.getparams(); frames = r.readframes(min(r.getnframes(), int(KEEP_SECONDS * r.getframerate())))
with wave.open(str(cut), 'wb') as w:
    w.setparams(params); w.writeframes(frames)

task = unreal.AssetImportTask(); task.filename = str(cut); task.destination_path = '/Game/Art/Audio'
task.destination_name = 'SW_ZephyrosAscension'; task.automated = True; task.replace_existing = True; task.save = True
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]); wave_asset = unreal.load_asset('/Game/Art/Audio/SW_ZephyrosAscension')
if not isinstance(wave_asset, unreal.SoundWave): raise RuntimeError('SW_ZephyrosAscension import failed')
wave_asset.set_editor_property('looping', False); unreal.EditorAssetLibrary.save_loaded_asset(wave_asset, only_if_is_dirty=False)
unreal.log(f'CHUCK_AUDIO_IMPORTED SW_ZephyrosAscension duration={wave_asset.get_editor_property("duration"):.2f}')
