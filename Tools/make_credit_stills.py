"""The credits' background pictures (DockEnding.cpp): in-engine stills cropped clear of the HUD to 1600x800.
python -I Tools/make_credit_stills.py -> SourceAssets/UI/Credits/<Place>.jpg, then Tools/import_credits.py."""
from pathlib import Path
from PIL import Image
R = Path(__file__).resolve().parents[1]; W = R / 'Unreal/Chuck3D/Saved/Screenshots/WindowsEditor'; L = R / 'Local/shots'; OUT = R / 'SourceAssets/UI/Credits'; OUT.mkdir(parents=True, exist_ok=True)
STILLS = {'Waterdeep': L / 'credits-docks/Harbour.png', 'Tavern': L / 'credits-tavern/Room.png', 'Sewer': W / 'Sewer/View6.png', 'Chult': W / 'Chult/Canyon_Bridge.png', 'Temple': W / 'Chult/RunGauntlet.png', 'Ship': W / 'Ship/Outside.png', 'Phlegethos': W / 'Phlegethos/Skulls_Road.png',
          'Feywild': L / 'feywild-look/vista.png', 'Zephyros': W / 'FeyMap/Life_Tower_HallSpot.png', 'City': L / 'city-look/JazzAlong.png', 'Cabin': L / 'cabin/Front.png', 'Desert': W / 'Desert/49b_Hoodoos.png'}
for name, src in STILLS.items():
    if not src.exists(): print('CREDIT_STILL_MISSING', name, src); continue
    m = Image.open(src).convert('RGB'); w, h = m.size; hud = W in src.parents
    if hud: m = m.crop((0, int(h * .115), w, h))   # (the bar, the count and the meter are along the top)
    w, h = m.size; tall = min(h, w // 2); wide = tall * 2; m = m.crop(((w - wide) // 2, (h - tall) // 2, (w + wide) // 2, (h + tall) // 2)).resize((1600, 800), Image.LANCZOS); m.save(OUT / f'{name}.jpg', quality=92); print('CREDIT_STILL', name, m.size)
