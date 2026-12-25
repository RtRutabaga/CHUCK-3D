# The desert's sand — ideas for look and feel (Claude, 2026-12-22)

The first set and ideas 6 and 8 are built (see the end); the rest is a brainstorm, not approved. Asked: "brainstorm additional ways to make the desert look stunning and
immersive, in particular how the sand looks and feels for the player walking through it."

**What already exists** (`DesertSand.cpp`, `DesertSetting.cpp`, `create_desert_assets.py`):
- Each step makes a small puff of dust, a few grains and a decal print that fades after 24 s, with a recorded footfall.
- Landings make a puff and a pour. Slides make spray, rills and a slide loop.
- Uphill on a slipface he wades at half pace.
- Wind: gust sheets, crest plumes out to 140 m, low grains, warming haze.
- Ripples and bedding are painted in the material.

What is missing is mostly what Chuck's body and the ground do *to each other*. The sand reacts to him, but he does not react
to the sand, and the ground keeps no lasting mark of him.

## 1. Feel underfoot (the biggest win)

1. **Paws sink.** Sink the feet 2-4 cm with foot IK on soft sand: deeper on slipfaces and the lee, shallow on wind-packed
   windward backs. Cheap, and it reads at once from the play camera.
2. **A trail that lasts and reads.** The prints are faint decals. Replace them with a runtime trail: a render target painted
   under his feet. The sand material reads it to press a groove with a raised, lighter rim and a darker damp floor. Moving
   in a straight line, he leaves one continuous drag line behind him (a 65 cm rat leaves a furrow, not footprints). The trail
   lasts the whole visit and slowly fills in under the gusts. Looking back down a dune at his own line is the
   Journey/Sable moment.
3. **Gait on sand.** Shorter, higher steps with a little paw flick that throws sand backwards, and a bit more body bob.
   Uphill on slipfaces the wade becomes a scramble: forepaws down, sand pouring back past him. A short "shake off" idle
   (the shake clip already exists) after a slide or a buried landing.
4. **Slipface sloughing.** Walking along the top of a slipface sends a sheet of sand down the face below each step. A small
   cascade grows and slows, and leaves a darker scar. On the arrival barchan this sells the dune as loose material, not rock.
5. **Crust and pan.** Flat interdune pans have a pale crust that cracks into plates under his steps, with a crisper sound.
   It varies the footing and the sound between dunes and flats.
6. **Sound by surface.** Separate soft, packed, crust and gravel footfalls. A low "booming" hum of singing sand when he
   slides down the big slipfaces (real dunes do this). Footfalls panned to the paw, not 2D.

## 2. Chuck in the desert

7. *Dropped by the user, 2026-12-24 (sand gathering on Chuck). Do not build.*
8. **The jacket and fur in the wind.** The oversized jacket's hem and his fur ruffle with each gust (`Gust` is already
   known), and his ears flatten in strong gusts. A small, always-present sign of the wind.
9. **He squints and leans.** In strong gusts he lowers his head into the wind, and walking upwind is a touch slower.

## 3. The look of the ground

10. **Sparkle.** Tiny glints in the sand facing the low sun: quartz grains. A per-pixel hash in the material, very cheap,
    and right for late afternoon. Strongest just beyond his feet.
11. **Ripple shadows at grazing light.** Ripples are in the normal map now. Add parallax or a self-shadow term so each
    ripple throws a hairline shadow in the low sun. The lit/dark ripple banding is the signature desert image.
12. **Ripples that follow the dune.** Turn the ripples across each slope, and make them finer and sharper near crests and
    absent on slipfaces, where avalanche streaks run down the face instead.
13. **Colour by place.** Paler bleached crests, deeper orange slipface toes, grey-violet shade, dark lag gravel in hollows,
    and a coloured bounce from the low sun into shadowed faces.
14. **Wind streaks behind obstacles.** Paler tails of sand downwind of every boulder, scrub and butte, and scoured hollows
    upwind. It makes the wind feel constant even when no particles are drawn.

## 4. Air and life

15. *Dropped by the user, 2026-12-24 (heat shimmer and mirage). Do not build.*
16. *Dropped by the user, 2026-12-24 (dust devils). Do not build.*
17. *Dropped by the user, 2026-12-24 (animal tracks and scarabs). Do not build.*
18. **Tumbleweed and scrub.** Dry scrub balls that roll with the gusts and catch on rocks.
19. **Light shafts and a low sun.** God rays through blown sand at strong gusts, and long dune shadows that cool the colour
    in them.

## 5. Camera and screen

20. **Buffeting.** A low-frequency nudge of the camera in strong gusts, and grains streaking past close to the lens.
21. **Low camera on dune tops.** When he stands on a crest, the camera settles lower and wider for the view.

## Recommended first set

The four that most change how walking feels, cheapest first:
1. Paws sink, with foot IK (1).
2. Sparkle and ripple self-shadow (10, 11).
3. The lasting render-target trail with the slow fill-in (2).
4. Slipface sloughing when he walks along a crest (4).

Then the jacket and fur in the wind (8) and the surface sounds (6).

## Built 2026-12-23 (Claude): the first set

- **Paws sink (1).** `DesertSandSink` (DesertSand.cpp) gives a depth from the floor under him: 0 off loose sand, else
  1.2-3.8 cm, more on lee and steep faces. `AChuckCharacter` lowers the mesh by it, eased, and the foot IK reads the
  ground from that lowered height. Off while in the air or without foot IK.
- **Lasting trail (2).** `RT_DesertTrail` (2048², RG16F, wrapped) covers a 61 m window round him, 3 cm a texel;
  `MPC_DesertSand` Trail = (centre x, y, window, on). `ADesertSandFx` stamps each print (R .6) and a body furrow every 3 cm
  (8×9 cm, R .2; a slide 10×18) into it, recentres it in strips as he moves, and fades it a little every half second,
  faster in gusts (half gone in ~10 min calm, ~1.5 min in strong gusts). The two sand materials read it: a groove up to 3 cm
  whose walls bend the light, a floor 30% darker without ripples or their shadows, a paler lip. The old decal prints are now
  only the fallback when the target is missing.
- **Sparkle and ripple shadows (10, 11).** Quartz glints are real specular (roughness .12 on 1.5% of pixel-sized cells,
  picked anew as the eye moves), so none show in shadow. Each ripple's lee darkens when the low sun grazes it.
- **Sloughing (4).** A step at a brink (level just upwind, a drop of 70 cm or more a couple of metres on) sends, three times
  in four, a sheet of sand down the face (at most four at once): grains and dust hug the face, a soft pour sound plays, and
  a darker scar (the target's G) is left down it.
- **Test:** `-ChuckDesertSand` (DesertTest.cpp phase 11): along a brink, then back across his trail; stills 90-92;
  passes on stamps, sloughs, sink and the trail read back from the target. The full desert test also requires the trail
  and the sink.
- **Not yet:** the scar down the face has not been seen in a still; the trail is drawn only by him (not orcs, knights or
  the hare); no sinking deeper while standing still; the wind does not fill a print from one side.

## Built 2026-12-23 (Claude): wind on Chuck, sound by surface

- **Jacket, fur and ears in the wind (8).** `ADesertSandFx::TickWindOn`: the gust less what stands within 7 m upwind of him.
  It drives `MPC_ChuckWind` and `FChuckAnimParams::WindWeight`. The jacket's hem streams downwind (`M_ChuckJacketWind`, his own
  textures, put on his Jacket and Seam slots only in the desert; `M_Chuck_V1` is untouched). A pale ruffle runs through the coat
  (nodes added to `M_Fur`; no change at wind 0). The ears bend with it and lie back in strong gusts. The fur's strands
  themselves do not move. `Tools/create_chuck_wind.py`.
- **Sound by surface (6).** Loose sand, packed sand (windward backs), crust (patches of the flat pan), gravel (the foot of the
  opening area's rock) and turf (the other worlds' ground, which was silent), each heard from the paw. A long, fast slide
  brings in a low 88 Hz hum. All made from CC0 recordings already in the project (`Tools/build_desert_sfx.py`); chosen by
  measurement, not by ear.

## Built 2026-12-24 (Claude): the second set

- **Ripples follow the dune (12):** three ripple directions blended by the ground's own cross-slope, closer together near a brink.
- **Avalanche streaks (12):** tongues of slid sand down every slipface, along the steepest way.
- **Colour by place (13):** brinks bleached, scoured hollows darker with fine gravel. The heights either side of each point set it
  (`SandTone` in `DesertSetting.cpp`, in the sand's vertex colours).
- **Wind tails (14):** a tapering bank of real sand downwind of boulders and bushes (`BuildTails`), up to 45 cm high.
- Dune brinks and feet near him are cut into 37 cm triangles laid along the brink, so the long shadows no longer end in teeth.
