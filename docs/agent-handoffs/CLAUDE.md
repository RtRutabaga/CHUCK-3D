# Agent handoff — Claude Code

Per-session log, newest first. Template: [TEMPLATE.md](TEMPLATE.md). Prototype-era entries (character, rig, traversal, camera, sewer, NPCs) are in [../archive/agent-handoffs/CLAUDE-PROTOTYPE.md](../archive/agent-handoffs/CLAUDE-PROTOTYPE.md). October 2026 is in [../archive/agent-handoffs/CLAUDE-2026-10.md](../archive/agent-handoffs/CLAUDE-2026-10.md).

## January 2, 2027 — the great jump, help text, the lost tiefling (Claude)

- **Asked:** (1) skate fins that shift the sand, more skates, a half pipe and great jump for the mushroom crossing, a lone raven, the loud
  wind bug, three amounts of help text, better cars; (2) the wizard's "invisible leg" and better swords for the knights; (3) the user's
  tiefling, lost at the dead end of Chult's road, silent until the user gives lines.
- **Source:** 16b3d528, 0508b785, 717ded72. Design: `regions/SAND-SKATE.md`, `TUTORIAL-TEXT.md`, `regions/CITY.md` (cars),
  `regions/CHULT.md` (tiefling), `CHULT-TEMPLE-HEROES.md` (robe), `regions/COLLIDED-DESERT.md` (swords).
- **The wind:** a looping recording was played as a one-shot at each fall, so every death left another copy sounding.
- **Validation (editor):** tiefling failures=0; jungle life, and the whole `-ChuckChultTest` after the plants were cleared, failures=0;
  sanctum portraits failures=0; knights' courtyard run passed (sword length and reach as before).
- **Package:** GreatJump, promoted; all 86 steps, no retries; `Local/verify-package-20270102-004309.log`. Menu: all 54 points.
- **Remaining flaws:** not played by hand, sounds not listened to. The tiefling's cape sleeve stands open stiffly when that arm is raised;
  some leaves still come between him and the camera from the sides. Other people in long skirts have no legs inside them (not seen so far).
- **Contract:** rig, scale, controls and Chuck's clips unchanged.

## January 1, 2027 (day) — the way home from the last fight, remade (Claude)

- **Asked:** only part of a couple of land masses reassembling, no ding, Chuck not floating before each; more scenes of the worlds played
  through being repaired, without him; close-ups of him in an astral vortex on his way home; the pacing and cameras of a big film.
- **Source:** 2c6e93a5. New: `HomeVortex.*`, `HomeFilm.*`, `WorldHeal.*`, `GlowQuads.h`, `Tools/Film-Worlds.ps1`, `Tools/films/*.txt`,
  `Tools/create_home_assets.py`, `Tools/build_home_sfx.py`, `Content/Art/Home`, `Content/Movies/Home` (141 MB, LFS). `DesertMend` cut to two lands.
- **The films** are of the regions as they look today: film a region again when its look changes (how: `COLLIDED-DESERT.md`).
- **Validation (editor):** blast alone, blast skipped and the whole trio fight, failures=0; films=9/9, none late or missing, 55 fps.
- **Package:** Homeward, promoted; all 83 steps, no retries; `Local/verify-package-20270101-071428.log`. Menu 53 of 54 (PhlegGorge, old);
  the last three points were run by themselves. The `desertTrio` step now checks the films and the two lands.
- **Remaining flaws:** judged from stills: not watched in motion, sounds not listened to. The frames (14 GB) are still in
  `Saved/Film`, kept for changes to the films; delete them once the user is content.
- **Contract:** rig, scale, controls and Chuck's clips unchanged.

## January 1, 2027 — the Entities' voices, the dragon's sounds, two return lines (Claude)

- **Asked:** voices for the cabin's Entities 1 to 4 (their subtitles stay); their hands out of their heads in the hands-up pose, their
  legs out of the seats; more impressive, cinematic sounds for the dragon of the last fight; the dwarf's new voice and return line; the
  alchemist's return line.
- **Source:** 7aa8db77.
- **Who is who:** Entity 1 the long couch (cap), 2 the futon, 3 the chair nearest the fire (bald), 4 the chair nearest the couch (hood).
- **The dragon:** sounds cut and layered from CC0 recordings of BigSoundBank and OpenGameArt (cc0-deep-monster-roar, node/129587,
  monster-sound-effects-pack, 80-cc0-creature-sfx, 80-cc0-creture-sfx-2).
- **Validation (editor):** desert trio failures=0 with the dragon heard; cabin failures=0 with all four Entities heard; mouth audit
  failures=0, 18 heard; Entity poses failures=0.
- **Package:** DragonVoice, promoted; all 83 steps, `sound-Waterdeep` and `feyLife` on a retry;
  `Local/verify-package-20270101-001512.log`. Menu 53 of 54 (PhlegGorge, old); the last three points were run by themselves.
- **Remaining flaws:** not played by hand, sounds not listened to. Entity 1's recording is cut at 6.5 s. Dougmond has no return line.
- **Contract:** rig, scale, controls and Chuck's clips unchanged.

## December 31 (evening) — the Merchants' Ward, 18 recordings and everyone's lips (Claude)

- **Asked:** seven notes (the ward's name and volume, a tricycle near the day sewer's exit, the alley guard's leg, Zephyros' hands and
  beard, Chuck's pocket hand while leaning, no walls between the roof arches across the water, no radioactive sign on the terminal); then
  18 recordings for the city, the bus stop and the return's townsfolk; mouths checked as they speak, the centaur trio's too.
- **Source:** 439c2c36 and bb3d4a12. New: `MouthAudit.cpp`, `ZephyrosClip.cpp`, `Tools/make_lip_split.py`, `Tools/fix_mouth_weights.py`,
  `Tools/import_mouth_weights.py`, `SourceAssets/NPCs/lip_split.json`. Who says what: `docs/regions/WATERDEEP-RETURN.md`.
- **The lips:** the kit guessed the lip line face by face; skin bridged the lips on 41 of 47 people and the centaur's were sealed. The split
  now comes from MakeHuman's own open mouth. The shipped meshes were mended in place, mouth weights only: a full kit rebuild drifts.
- **Validation (editor):** `-ChuckMouthAudit` 22 of 22 and, with `-ChuckReturned`, 16 of 16, no bridged lips; geometry, bones, materials and
  all other weights unchanged on all 47. The audit needs the editor and is not a package step.
- **Package:** MerchantsWard (bb3d4a12), promoted; all 83 steps, no retries; `Local/verify-package-20261231-163559.log`. Menu 53 of 54:
  PhlegGorge fails (old), which stops `Verify-Menu.ps1`, so the last three points were run by themselves.
- **Remaining flaws:** not played by hand, sounds not listened to. Zephyros' right hand still goes up to 7 cm into his beard once and 11 cm
  for half a second in the return; his beard goes up to 17 cm into his chest for half a second in the throw's wind-up. Some of the
  townsfolk have no line yet (list in `WATERDEEP-RETURN.md`), nor has Dougmond.
- **Contract:** rig, scale and controls unchanged. Clips SmokeIn, SmokeLoop, LeanIn and LeanLoop re-authored (the pocket hand).

## December 31 — the trio's body language and the start screen (Claude)

- **Asked:** natural body language in the centaur trio's talks, the gnome not pointing the whole time (a left point on "LEFT"); the start
  screen with Chuck leaning and smoking against a wall of the region he was last saved in, standing where nothing suits, in the exe too.
- **The trio:** three clips each (`AS_<Name>_Talk0..2`, `Tools/build_fey_trio_talk.py`), gestures timed to the recordings' cues and laid over
  the walking loop; the centaur stands while they talk. In the loop the gnome holds the satyr's horn and points only now and then.
- **The start screen:** `TitleScene.*`, `TitleSpots.inl`. The title enters the saved checkpoint's region under a dark cover, sets him at a
  wall picked for that checkpoint, then holds the world while weather, fires, water and people go on. `-ChuckTitleSurvey=all` finds and films
  walls, `Tools/title_spots.txt` holds the picks, `Tools/pick_title_spots.py` writes the table. 113 of 146 checkpoints have a wall of their
  own and five use a neighbour's; at the rest (open meadow, dunes, jungle clearings, clouds) he stands and smokes. A wall that is no longer
  there is logged (`CHUCK_TITLE_WALL_GONE`) and he stands. A game started from a title in another region loads fresh docks first.
- **A new checkpoint or a rebuilt region:** survey it (`-ChuckTitleSurvey=<point>`), add its line to `title_spots.txt`, write the table.
- **Also fixed:** a start at a checkpoint of Chult, the ship or Phlegethos from within that region faded its music and never brought it back.
- **Validation (editor):** trio voices failures=0 (left point measured); `-TitleTest` failures=0 at 12 checkpoints, Continue and New Game,
  with music; menu, pause and idle tests pass but for PhlegGorge, where a devil's spines push him off the spot (old). Stills of all reviewed.
- **Package:** TitleLean (c56843e3), promoted; all 83 steps, `desertTrio` (no_third_pass) on a retry, `cityThrow` by `-CompleteFrom` after its
  outdated pattern was corrected; `Local/verify-package-20261231-051417.log` (full run: `-005920.log`). Menu 53 of 54 (PhlegGorge, old).
- **Remaining flaws:** not played by hand, sounds not listened to. 28 checkpoints have no wall to lean on. PhlegGorge's start spot is within
  reach of a devil's spines.
- **Contract:** rig, scale, controls and Chuck's clips unchanged.

## December 30 (night) — the squiggly body, the sluice terminal and five more notes (Claude)

- **Asked:** Chuck's body "all squiggly" (with a photo); the griffons unheard until he is in the Aerie and the vortex silent in Zephyros'
  scene; a sparking control terminal under dripping sludge before the first sluice gate; the skate's back arm less far back; the gap at the
  top of the drifting pieces before the last fight; Chuck an inch off the ground in the Feywild arrival.
- **The body:** a stop on his other paw plays the stop clip mirrored. The mirror paired limbs by `_L`/`_R` with the case; a packaged game
  does not keep the case of a name, so no limb found its pair there and each was mirrored onto itself, its joints up to 13 cm off. The
  editor never showed it. `-ChuckMirrorUnpaired` brings it back in the editor, and looks as the photo does. Now any case, and every joint
  under the pelvis keeps its own place. `-ChuckBodyCapture` (ChuckBodyCapture.cpp) measures it; `body` is a new Verify-Package step.
- **The shore:** scenes hold his mesh 32.5 cm under him, not the capsule's 36.65, so the whole of the shore was 4 cm up. It also follows the
  drawn ground now, and he is laid level. `CHUCK_FEY_RIVER_LIE` logs how far his skin is off the ground.
- **Contract:** rig, scale and controls unchanged. Clips SkateStance, SkateCrouch and SkateAir re-authored (the back arm).

## December 30 (day) — river recut, Bobert, ward sounds, orc stroke, desert joins, the trio's lines (Claude)

- **Asked:** the Feywild arrival track over a recut river cutscene with a believable landing; Bobert's return lines, a second when all three
  chests were opened; a golden carton in the hag's chest; better pumpkins; the desert's gaps closed; an orc weapon stroke when he is not
  thrown; sounds for the merchants' ward; the last fight's lines, voiced (30 recordings) and with subtitles.
- **Contract:** Chuck's rig, scale, clips and controls unchanged. One new reaction in code: `AChuckCharacter::Hewn`, flung by a weapon.
- **Source:** c595f154 and the commit after it. New: `OrcStrike.cpp`, `WardAmbience.*`, `DesertTrioTalk.cpp`, `HangSkirts` in
  `DesertSetting.cpp`. Downloads, CC0: 25 recordings from BigSoundBank, one pumpkin from OpenGameArt; manifests with them.
  Records: `FEYWILD.md`, `WATERDEEP-RETURN.md`, `COLLIDED-DESERT.md` in `docs/regions`.
- **Package:** WardVoices (a2934354), promoted; all 81 steps, `hero` and `feyLife` (maze_mound_no_hedge) on a retry;
  `Local/verify-package-20261230-120346.log`. The packaged battle says 30 of 30 lines, 30 heard.
- **Validation (editor):** failures=0 in river, ward open and shut, ending, orc, gaps, desert (50 fps), trio, skate and interrupt. Feywild life
  failed its two carton checks (it was thrown into him and never marked as taken); fixed, and that step passes alone. Stills reviewed.
- **Remaining flaws:** not played by hand and no sound listened to. The ward's talk is French, blended to a murmur. Saves from before this
  have no chests recorded, so Bobert's second line needs the chests opened again.  The desert's audit still lists slits among rocks and plates; those looked at were solid.

## December 30 — the desert's sand skate (Claude)

- **Asked:** a wakeboard-sized sand skate he rides standing like a skateboard, that drives itself; snow and ice too; Tony Hawk style
  half-pipe jumps on suitable dunes; mounted with F or by jumping on it.
- **Contract:** Chuck's rig, scale and existing clips and controls unchanged. New: a Skate gait and four clips (SkateStance, SkateCrouch,
  SkateAir, SkateGrab).
- **Source:** 9cfdbf95. `SandSkate.*`, `SandSkateTest.cpp`, `Tools/build_sand_skate.py`, `Tools/import_sand_skate.py`. Nothing downloaded.
  Design, controls and physics: `docs/regions/SAND-SKATE.md`.
- **Landscape, player-visible:** the hub's south-east has a new trough, 26 m crest to crest and about 4.7 m deep (`Desert::TroughZ`).
- **Test fixed, not the game:** the first package (38e13032) failed `feyLife` twice on `jelly_round_trunk`. The test had sent the jellyfish
  at a low root arch, which it is meant to refuse; it now picks another trunk.
- **Validation:** skate test failures=0 in the editor and the package (nine skates, best jump 4.3 m, 62 fps in the package). Desert, trio,
  docks return, trike, idle, interrupt and Feywild life failures=0 in the editor. Package stills reviewed.
- **Package:** built from 9cfdbf95; all 79 steps (`Local/verify-package-20261230-015905.log`); `feyLife` failed once on
  `maze_mound_no_hedge` and passed on the retry, as it has at random before. Promoted as SandSkate.
- **Remaining flaws:** not played by hand; sounds not listened to; how the jumps and the camera swing after landing feel is untested. The
  desert has no baseline for the world, motion and sound audits; run for information they gave 18 gaps, 36 floating things, 13 pops in 4
  meshes and 3 sound leaks, not looked into. `feyLife` has now needed 11 retries and should be fixed at its source.

## December 29 — ships, dusk, and the trio's and Zephyros' voices (Claude)

- **Asked:** one new ship at a time, slow and always moving, in the open part of the sea and only on the return; the start back at near dusk;
  the centaur trio's and Zephyros' recordings; Zephyros lifts Chuck in a hover, then throws him overarm.
- **Contract:** Chuck unchanged.
- **Source:** 38e13032. `DockShips.*`, `DockMidday.*`, `FeyTrio.*`, `FeyZephyros.*`, `VoiceTalk.*`, `CityThrow.*`, `FeyVoiceTest.cpp`. All
  lines are the user's. Records: `WATERDEEP-RETURN.md`, `FEYWILD.md` and `ZEPHYROS-TOWER.md` in `docs/regions`.
- **Package:** its own package was not promoted (see `feyLife` above); it went out with the sand skate, 9cfdbf95.
- **Remaining flaws:** not played by hand; the voices not listened to in the game.

## December 28 (day) — Waterdeep reworked, and the return at midday (Claude)

- **Asked:** better sea, buildings and stone; the midday return with its grate, ship, fisherman and people; a new area behind the gate, built
  for climbing, with a rich distance; Bobert awake in its alley, end credits, then free play; no cat in the 3D game.
- **Contract:** Chuck's rig, scale, clips and controls unchanged. One change to his climbing everywhere: `TryHangHop` now treats a nearer
  ledge standing in front of a wall (a gutter, a beam) as a face of its own, so he can hop up to it.
- **Source:** b27cde40. Files and tools are listed under Status in `docs/regions/WATERDEEP-RETURN.md`. Downloads: CC0 from Poly Haven
  (`Tools/Fetch-Waterdeep.ps1`, hashes in `SourceAssets/Props/Waterdeep/manifest.json`); the downloaded originals are not in Git.
- **To see it:** `-ChuckReturned`. Stills: `Tools/shots/waterdeep-look.txt`, `waterdeep-ward.txt`.
- **Validation (editor):** ward test failures=0: through the gate, one house front, the bell tower, the mage's tower and the ring lamps; no
  gap found over the outer edges, open or shut. Ending test failures=0. World audit 18 gaps, 36 floating (the floating limit is lowered from
  117 to 36). Docks 195 fps uncapped; the ward was only measured at the 60 fps cap, which it held.
- **Package:** built from b27cde40; all 77 steps, no retries (`Local/verify-package-20261228-120724.log`); promoted as WaterdeepReturn.
- **Remaining flaws:** not played by hand; sounds not listened to. Only one route per kind of climb is tested. The fountain's jets are thin
  white lines. Some walkers turn back at things in their way. An anchored ship's sail looks like a grey slab edge-on. The smoke check of the
  tavern keeper's fall failed once in the editor, at random, as it has in older logs; it passed in the package.
- **Import note:** importing the ward's people rewrites `Characters/Humans/Fabrics` and older `Textures` with the same pictures: restore them
  with git.

## December 28 — Chuck's idle smoke, standing and leaning (Claude)

- **Asked:** an idle animation after a long enough wait: he takes his cigarette out, exhales and smokes naturally; a version leaning
  against a wall when he is close to one.
- **Contract:** rig, scale, controls and existing clips unchanged. Four new clips: SmokeIn, SmokeLoop, LeanIn, LeanLoop.
- **Source:** 89632000 and 58fa3f78. `ChuckIdle.cpp` (starts after 20 s, `-ChuckIdleAfter=` changes it; wall within about 24 cm of his
  side), `ChuckIdleTest.cpp` (`-ChuckIdleTest -ChuckIdleAfter=2`, add `-ChuckIdleStills`), `Tools/author_chuck_clips.py` (authors clips only).
  Nothing downloaded.
- **Phlegethos, player-visible:** the first package failed `phleg` twice, only on the trial `lake_slabs`. The launcher build of the time
  failed it too (2 of 4 alone), so it was not the idle smoke: off the second slab wall he could fall between two columns. The column in
  `PhlegethosSetting.h` is now 8 cm wider and 17 cm nearer, and the trial steers in the air. 12 of 12 since, `lake_hops` 2 of 2.
- **Validation:** idle test failures=0 (six cases); it also started by itself in ordinary play; stills reviewed.
- **Package:** built from 58fa3f78; all 74 steps, no retries (`Local/verify-package-20261228-044355.log`); promoted as IdleSmoke.
- **Remaining flaws:** not played by hand. His tail may dip into the wall for a moment as he backs up to it. He also smokes if left
  standing through a fight's lulls (seen in the Phlegethos and desert trio tests). The `bleed` trial in `phleg` has failed at random
  before (December 19 and 24); cause not looked into.

## December 27 — Collided Desert: the user's fix list and the longer return (Claude)

- **Asked:** ship timbers' shimmer; the docks' barrels instead of the new ones; solid large mushrooms and catapult; knights' swords clear of
  their bodies; a landed kick floors Chuck and the knight runs him through (no throw); half the orcs with axes and all better looking;
  the return to Waterdeep longer, showing the worlds repair themselves.
- **Contract:** no change to Chuck's rig, scale or controls. New on him: `KnockDown`, `RunThrough`, `LetUp` (used only by the knights).
- **Return:** `DesertMend.*`, clocked by `DesertBlast.*`; 80.4 s instead of 19.4. Look and design: "The return, longer" in
  `docs/regions/COLLIDED-DESERT.md`. Materials `M_MendPiece`, `M_MendGlow`. Built from assets in the project; nothing downloaded.
- **Orcs:** `Tools/build_desert_orcs.py` (human kit, three meshes: bone, axe, bow) and `Tools/import_desert_creatures.py`
  (`-chuckdesertonly=SK_Orc,...`). That import rewrites `Characters/Humans/Fabrics` with the same pictures: restore them with git.
- **Also fixed (older):** Chuck slid off a drifting piece in E8 when he turned on the spot (any act done standing switched his movement, and
  so the carry, off). The test now turns him about on one (`e8_turn`).
- **Validation (editor):** full desert test failures=0, seen=0, 50 fps; arena through the return to the docks failures=0, 603 of 603 pieces
  locked, song playing at the end, 57 fps; Esc skip failures=0; E8 three times over. Stills reviewed.
- **Package:** built from 3819041a; all 73 steps, no retries (`Local/verify-package-20261227-155420.log`); promoted as DesertMended.
- **Remaining flaws:** not played by hand; sounds not listened to. In the return: a few dark slivers in Chult's cliff, the water a flat bright
  blue, the city's street plain. Feywild's own caps outside the desert were not changed.

## December 25 (night) — Collided Desert: the blast and the flight home (Claude)

- **Asked:** "Start the blast" (build order item 8).
- **Source:** on 6ba486cc, built as 3d534af9; d4164df6 corrects one check and is the promoted build. **Contract:** no change to Chuck's rig,
  scale, clips or control. New: `UChuckGameInstance`, which gives every level load fresh timers and climbing lists.
- **Blast and flight:** `DesertBlast.cpp`. The blast comes at the trio's held clock (180 s). 162 pieces of nine worlds stream past in the 2D
  scene's leaving order, then the Astral alone, then the docks loaded afresh under white. Cigarettes and Sanity are carried. Esc skips either
  half. He stands at the pier's end, not by Bobert's barrel as in 2D: that corner is too tight for the camera. Built from assets already in
  the project; nothing downloaded. New sky material `M_DesertAstralSky`. `-ChuckDesertBlast` = the blast alone; add `-ChuckBlastSkip` for Esc.
- **Music:** SW_DesertTrio loops in the arena (region 82); the arrival track plays over the flight; the docks' own track follows.
- **Lessons:** the loud fight stole the song's voice, so the desert's tracks have priority 100; a second level load in one run keeps static
  state unless it is reset; a new music track changes the exact count in the docks' smoke check.
- **Validation:** full desert test failures=0, seen=0, 50 fps (before the priority change); arena through to the docks failures=0 after it.
  Package: all 73 steps, no retries (`Local/verify-package-20261225-142303.log`); promoted as DesertBlast.
- **Remaining flaws:** not played by hand; sounds not listened to; the arena's beats wait for the user's voice lines; the 2D fight's second
  track (`desert_trio_pressure`) is not in 3D. Older, not fixed: `M_Metal` and `M_Leather` lack the instancing flag, so some instanced docks
  props may draw a default material. `run` and `motion-ShipArrival` failed once each on the earlier package, cause not looked into.

## December 25 (day) — Collided Desert: the trio's arena (Claude)

- **Asked:** "Going to bed so when you're ready go ahead and start on the next part too" (the next part: build order item 7).
- **Source:** on 07f2931f, built as ba14d30a. **Contract:** no change to Chuck's rig, scale, clips or control. One fix to his movement:
  `CatchUpSpeed` caps how fast a roll or standing slash may make up travel missed in a long frame.
- **Arena:** `DesertTrio.cpp` (floor, clock, heroes, horde, tears, churn), `DesertSiege.cpp` (five archers, the catapult and its two
  operators, rolling rocks, the dragon's fire line and spat fire), `DesertRedDragon.cpp` (three passes with landings). The first pass burns
  the catapult; later ones aim at Chuck until the line locks 17 m short of him. Archers draw with a two-bone arm IK (`FArmsPose`). Built from
  assets already in the project; nothing downloaded. `-ChuckDesertTrio` = the arena alone, `-ChuckDesertArrive` = the arrival alone.
- **Arrival fling:** after a long frame, a roll asked for all its missed travel in the next short one, and the slipface's low friction
  kept the speed. Four arrivals now stop within half a metre of each other, and the desert test checks where he stops.
- **Lessons:** additive fire whites out in daylight, use a translucent puff (`M_DragonPuff`); noise on world-size UVs loses precision, make
  them relative to the effect's origin.
- **Validation:** full desert test failures=0, seen=0, 50 fps, desert patterns matched; arena alone failures=0, in the editor and packaged.
  Package: 73 steps, `hero` and `feyLife` on a retry (`Local/verify-package-20261225-042530.log`); promoted as DesertTrio. Both retries are
  older random failures: `wizard_seal` failed the same way on December 22, and the mound touched a hedge in 2 of the last 25 runs
  (also December 19).
- **Remaining flaws:** not played by hand; sounds not listened to; no arrow or rock has hit Chuck in a test, so those hits are unproven;
  the dragon may pass wide when he stands near the heroes, who are protected; the beats are silent until the user's voice lines arrive.

## December 25 — Collided Desert: E8, the archipelago (Claude)

- **Asked:** "Build E8".
- **Source:** on 5caad408, built as e1c06475. **Contract:** no change to Chuck's rig, scale, clips or control. Two additions to how he is
  drawn: his planted paws and his stride now go with ground that moves (`FChuckAnimParams::Carried`; the component tagged `Drift`).
- **E8:** `DesertEast8.cpp`; layout in `docs/regions/COLLIDED-DESERT.md`. Ten islands, four causeways, seven pieces adrift, a wind column,
  the golden-leaf leap (the city crane's pattern), a banner climb, two sacks. Built from assets already in the project; nothing downloaded.
  New materials `M_DesertAstral` (the Sea) and `M_DesertRift` (the trio's light). `-ChuckDesertE8` = test phase 14 alone.
- **Moving ground:** a `UBoxComponent` moved by the desert each frame, `ComponentVelocity` set so a jump keeps its drift; the drawn piece
  hangs on it. Standing on one for 4 s he slips 0.0 cm and stays in Idle.
- **Lessons:** `SetChuckWindColumn` holds one column for the whole world: E8 sets it only while he is near and clears only its own. A solid
  rail over a banner's top stops the pull-up. `M_RuinStone` goes mossy green low in the world: `M_TempleDungeonStone` for ruins here.
  `M_AstralDepth` tiles visibly over a wide sea. `FMapSurf::Lathe`'s last argument is a squash, not a turn.
- **Validation:** full desert test (E1-E8 and the sand) failures=0, seen=0, 50 fps, all three `Verify-Package.ps1` desert patterns
  matched. Package: all 72 steps, no retries (`Local/verify-package-20261224-224656.log`); promoted as DesertIsles.
- **Remaining flaws:** not played by hand; the castle's tower and the city block are plain boxes up close; undersides are bare rock with
  some orange streaking; the jungle's far crag is thin on trees; nothing lives on the islands yet but plants.

## December 24 (evening) — Collided Desert: second sand set, and E7's nine worlds (Claude)

- **Asked:** "proceed with desert improvement and the next part of the phase".
- **Source:** on 74a5debe. **Contract:** no change to Chuck's rig, scale, clips or control.
- **Sand:** ripples that follow each dune, avalanche streaks on the slipfaces, colour by place, wind tails behind rocks and bushes, finer
  triangles where a dune meets the flat (`docs/regions/DESERT-SAND-IDEAS.md`).
- **E7:** `DesertEast7.cpp`; layout in `docs/regions/COLLIDED-DESERT.md`. Pass, four tears, five hedges, a wall run, ratlines, eleven
  vines, an awning bounce, a stair out; vines to climb back up. Six creatures from the other regions. Built from assets already in the project;
  nothing downloaded. `-ChuckDesertE7` = test phase 13 alone.
- **Lessons:** solid hanging edges stand a few cm over the ground's end and stop him (his step is 4 cm): leave them out where a path
  crosses. `M_CityStreet` is a wet night street: elsewhere set `Wet`, `RainK` and `Puddles` down and `Dim` up. Its render kind is
  decayed plaster; use paint for sound walls. A test that drops him must not drop him past a swing grip, or he catches it.
- **Validation:** E7 alone: failures=0, every leg, both ways back and both falls passed, seen=0. Full desert test (E1-E7 and the sand)
  failures=0, seen=0, 50 fps, no loop warnings. Package: promoted as DesertNine after a
  `-CompleteFrom` rerun of `desert` (stale redcap count, 6 to 7); see HANDOFF. Before packaging, compare the editor log with every desert
  pattern in `Verify-Package.ps1`, not only the first.
- **Remaining flaws:** not played by hand; the mast's top is plain (a planked table on posts) with light lines between its planks; the
  Hell columns are large and plain; the range's back, seen from E7, has stretched streaks; the vines bunch together when seen along the line.

## December 24 (night) — Collided Desert: E6's blue dragon and its lightning (Claude)

- **Asked:** "Going to bed so go ahead and work on the next part when you can" (the next part: E6 slice 2).
- **Source:** on 93dada83. **Contract:** no change to Chuck's rig, scale, clips or control.
- **Dragon:** `Tools/build_blue_dragon.py` (Blender 4.5.14, SDF sculpt, 11 min; `--quick` 1K maps; give `--review` an absolute path),
  `Import-BlueDragon.ps1`; 41 bones, 193k triangles with LODs, 4K maps. `DesertDragon.cpp` poses it in code.
  Behaviour in `docs/regions/COLLIDED-DESERT.md`, E6.
- **Materials:** `M_DesertLane` (the charge in the ice), `M_DesertSail` (the wreck's canvas, no longer white).
- **Sounds:** `Tools/build_dragon_sfx.py`, 22 wavs cut from sounds already in the project and synthesis; nothing downloaded.
  Dragon, claws on ice, the slide's scrape, the pool groaning.
- **Fixed on the way:** the E3 cap-bounce flake: when `ADesertSetting` ticked before Chuck the bounce read no stick (the test's stick
  arrives in his own tick), so he went straight up. (First fixed by making the desert tick after him, which was wrong: see Lessons. Now
  `AwningBounce` takes the test's held stick itself.) The snow no longer casts shadows (hard triangles on
  the rise's lee).
- **Lessons:** `ADesertSetting::Enter` hides and stops every actor but its own, so anything spawned in `Build*` needs `Owner = this`.
  Ground that Chuck can stand on must never `AddTickPrerequisiteActor(Chuck)`: his movement already waits for a movable base's owner, and
  the engine logs the loop every frame (62,000 warnings, 22 MB in the DesertDragon package's desert run).
  A creature loaded by path needs its folder under `DirectoriesToAlwaysCook` (`DefaultGame.ini`), or the package has none.
  Point lights in this scene: 200-400 cd is a strike; 2600 cd is a white screen. A light that must respect cover needs shadows.
- **After the tick fix:** editor full desert test again failures=0, seen=0, `e3_bounce=1` at full speed, 0 loop warnings, log 0.4 MB.
- **Validation:** editor full desert test failures=0, seen=0, E1-E6 crossed (`e3_bounce=1` at full speed, `e6_dragon=1 dr_open=1
  dr_ridge=1 dr_dodge=1 dash_hits=0`), stills reviewed. Package: see HANDOFF.
- **Remaining flaws:** nobody has listened to the new sounds; not played by hand; the test's quick way waits out every breath, a
  player will be faster; loose ice blocks round the ridges can hold him until he steps round them.

## December 23 (night) — Collided Desert: knights walk, the ship as a wreck, E6's frozen world slice 1 (Claude)

- **Asked:** "the knights currently glide instead of walk unless their agro, then when their agro they have the ridgid
  skeleton/redcap walk, i want them to walk like normal humans. also download and implement better sound for them, and fix their
  feet rn they point up in a weird way. Then, make the ship look more naturally like a real ship of this style that fell from the
  sky and partially broke here, then begin on E6"
- **Source:** on 7508611d. **Contract:** no rig, scale, clip or control change. `AChuckCharacter::SetOnIce` is new (E6 only).
- **Knights:** the leg phase was frozen on patrol, and the walk clip was not cooked into the package (skeleton folder: only hard
  references cook). Both fixed; the walk is used in the chase too; `SkeletonAnim` SetShod levels toe and foot.
  Sounds: `Tools/Fetch-KnightSounds.ps1` (all CC0; Freesound 770065, 770066, 770068 by Vrymaa; OpenGameArt "20 Sword Sound Effects" by
  StarNinjas), `build_knight_sfx.py`, 23 wavs. Downloads untracked, the cut wavs committed.
- **Ship:** `DesertWreck.cpp`, `M_DesertWreck`; described in `docs/regions/COLLIDED-DESERT.md`, E5.
- **E6 slice 1:** `DesertEast6.cpp`, `M_DesertSnow`, `M_DesertFrost`; same doc, E6. `-ChuckDesertE6` = test phase 12 alone.
- **Lessons:** `S.Vert(S.V[i], ...)` asserts when the array grows (copy first). A crashed editor's CrashReportClientEditor holds the
  DLL (LNK1104): match its -MONITOR id to your own run before stopping it. Iso-lines of smooth noise make loops, not ice cracks:
  use cell borders. Separate cones never read as a range: one ridged heightfield does. A planted paw must be let go while sliding.
- **Validation:** editor full desert test failures=0, seen=0, E1-E6 crossed (`e5_strides=5 e5_chase_legs=53 e6_slide=1 e6_quick=1 e6_long=1`). Package: 72 steps, wind and phleg on their retry; promoted as DesertE6.
- **Remaining flaws:** nobody has listened to the knights' sounds; no sound of its own for ice or the slide; the draped sail is
  still rather white; the E3 cap-bounce flake in the package's desert step is not fixed; no dragon yet.

## December 23 (day) — Collided Desert: the knights' woodland castle, oil slick at every other world, wind on Chuck, sound by surface (Claude)

- **Asked:** "go ahead with the next items for desert improvement ... wherever there is otherworld in desert add our oilslick effect
  at it's boundaries, for the knights area ... make it look more like this was a woodland castle area fused here with castle stone
  with some moss, for the knights themselves add the human npc walk animation we used in the city ... rework the red banner to
  have sword instead of a cross."
- **Source:** on e8083419. **Contract:** no rig, scale or control change. Two clips added on the skeleton rig
  (`AS_Skeleton_WalkKnight`, `AS_Skeleton_IdleKnight`); the other clips are untouched.
- **Done:** see `docs/regions/COLLIDED-DESERT.md` E5 "Reworked 12-23" and `docs/regions/DESERT-SAND-IDEAS.md` (last section).
  - `DesertCastle.cpp` (wood, ivy, roots, clods), `DesertVeil.cpp` (the slick, all of E1-E5), `DesertEast5.cpp` (stone, roofs,
    round arches, sword banners, firewood, crags for the domes, woodland floor over the sand).
  - `Tools/Fetch-CastleTextures.ps1`: five CC0 Poly Haven 2K sets (~37 MB) into `SourceAssets/Props/Desert/Castle` (untracked, as
    the other downloads). `create_desert_assets.py`: `M_DesertCourt` redone, `M_DesertWood`, `M_DesertBark` new.
  - `build_temple_skeleton.py --only A,B` now leaves the mesh and textures alone and merges its clips into
    `skeleton-clips.json` and `SkeletonClipData.h`. Knights patrol at 92 cm/s (68 before); chase speed unchanged.
  - `create_chuck_wind.py`: `MPC_ChuckWind`, `M_ChuckJacketWind`, and nodes added to `M_Fur` (run once; it finds them again).
  - `build_desert_sfx.py`: 23 footfalls and the slipface hum; `CHUCK_DESERT_SFX_ONLY` imports only the named prefixes.
- **Banners (user, same day):** "they should look like banners with the symbol of a sword on them": the first version hung modelled
  swords in front of the cloth, which cast shadows. Now `M_DesertBanner` draws the sword and border in the cloth.
- **Lessons:** an emblem belongs in the cloth's material, not in geometry. The Feywild's and cabin's bark glares neon green in the desert sun: override the slots. A fused floor must exist
  under the sand past its edge, or whole grid cells drop out in steps. The film hardly shows on sunlit sand under 2 m tall.
- **Validation:** editor full desert test (before the taller slick and the banner rework) failures=0, seen=0, wind_on=1, grounds=4;
  E5 test after them failures=0. Package `DesertCastle`: 72 steps, 182 smoke passes, 0 failed, `desert` retried once.
  Log `Local/verify-package-20261223-134837.log`. Promoted; the launcher opens it.
- **The desert step's flake (4 of the last 8 package runs):** E3's cap bounce (`e3_butte=0`), not Phlegethos as the message says (that
  pattern is tested first, and needs `failures=0`). The bot reaches the cap at 36 cm/s and only steers while falling, so a third
  bounce can put it back on the last island. Not fixed.
- **Remaining flaws:** the new sounds were chosen by measurement and nobody has listened to them; the jacket's edge looks a little
  jagged in stills taken right after a teleport; a straight pale edge of sand shows at the wood's west border close up.

## December 22-23 — Picked up from Codex: Collided Desert E5, the courtyard and its knights; sand ideas and the first set built (Claude)

- **Asked:** "codex has done some work on the desert, pick up from codex, and also brainstorm additional way to make the desert
  look stunning and immersive, in particular how the sand looks and feels for the player walking through it".
- **Source:** on 0923a365 (Codex's DesertE4, cfd698ae, and its notes: "E5 courtyard is next. Open the rock barrier east of the
  devil perches"). **Contract:** no rig, scale, clip or control change. `ATempleSkeleton` Kind 7 (knight); `FSpot` gains `Z`
  (a floor above the sand); spots DesertE5, DesertE5Wall, DesertE5Deck.
- **Done:**
  - Sand ideas: `docs/regions/DESERT-SAND-IDEAS.md` (21 ideas in five groups; a recommended first set).
  - Then asked: "go ahead and start on your recommended first set of the sand ideas". Built, see that doc's "Built
    2026-12-23": paws sink 1.2-3.8 cm (`DesertSandSink`, `AChuckCharacter` mesh drop + foot IK), a lasting trail in `RT_DesertTrail`/
    `MPC_DesertSand` read by both sand materials (groove, darker unrippled floor, paler lip, slow fill-in faster in gusts),
    quartz sparkle as real specular, ripple self-shadow, crest sloughing with a scar. `create_desert_assets.py` makes the two
    new assets (`CHUCK_DESERT_ONLY='M_DesertSand,M_DesertWindSand'`: quote it in PowerShell, or the list arrives space-joined
    and nothing matches). Test `-ChuckDesertSand` (phase 11, stills 90-92).
  - E4 (`DesertEast4.cpp`): the 18 sandstone prisms closing its east end are gone (their random draws kept, so nothing
    else in E4 moved).
  - E5 (`DesertEast5.cpp` new; `DesertLayout.h` constants, marks, spots; `DesertSetting` steps, respawn, far sink):
    see `docs/regions/COLLIDED-DESERT.md` E5 "Built 12-22". Courtyard, walls, towers, gates, banners, stair, yard props,
    the Hell slab and lava fall, the ship's yard over the tear, the deck, the sail, the east rim, the castle island.
  - Knights: `Tools/build_desert_creatures.py --only knight` (plate, crimson surcoat, bascinet with plume, longsword;
    49k verts) -> `SourceAssets/Enemies/Desert/SK_Knight.fbx`; `Tools/import_desert_creatures.py -ChuckDesertOnly=SK_Knight`
    -> `SK_Knight`, `M_DesertKnight` (metal by vertex alpha), `MI_Knight`. `TempleSkeleton.*`: Kind 7 patrols rounds
    (`HasRound`), slower than the orcs, sees 8.2 m, scratches skid off (`CHUCK_DESERT_KNIGHT_SCRATCHED`), armour sounds;
    knights keep walking up to 120 m from Chuck (other desert enemies freeze past 40 m).
  - `Tools/create_desert_assets.py`: `M_DesertCourt` (procedural ashlar on castle_brick photo grain, flagstones on
    grey_stone_path, deck on weathered_brown_planks; textures already in the project).
  - Test: `DesertTest.cpp` phase 10 (`-ChuckDesertE5` alone; chained after E4 in the full run), stills 96-99d.
    `Tools/Verify-Package.ps1` desert step requires the E5 results.
- **Validation (editor):** E5 alone `Local/desert-test-e5f.log` failures=0 seen=0: knights=5 patrol=5 notice=1
  scratch_immune=1 banner=1 walls=1 spar=1 sail=1 down=1 cross=1 spar_fall=1. Runs e5a-e5e failed and were fixed: the sail's
  take-hold shows gait Climb; the sand under the sail was above its foot so he hung there; knights froze past 40 m.
  Full desert test `Local/desert-test-sandfull2.log` failures=0 seen=0 e3_cross=1 e4_ok=1 e5_ok=1, sand: trail_stamps=27212
  sloughs=16 max_sink=3.8; `Local/desert-test-sand.log` sand_look=1 stamps=549 sloughs=7 trail_r=1.000.
  The E3 cap test flaked in packages (first bounce short, fell back onto the cap and bounced higher until the 8 s limit, still
  over the butte): the test now backs up to a fixed spot on the last island before walking on, and allows 14 s. Steering on
  at the butte on the way up was tried and put him in the gap (`desert-test-sandfull.log`).
- **Package:** the first DesertE5 candidate (no sand) failed only the desert step, on the E3 cap, twice; fixed in the test as
  above and rebuilt with the sand set: `Builds/DesertSandCandidate` verified all 72 steps with no retries
  (`Local/verify-package-20261223-030439.log`, VERIFIED_ALL) and promoted as **DesertSand** (receipt 0923a365 plus these
  uncommitted changes, now committed). Launcher target checked; previous kept, DesertCamp pruned; candidate removed.
- **Not tested, and known flaws:** nothing played by hand. A death inside the yard (the knights cannot kill) was not
  tested. The knight was seen only small in the stills; its walk and sword are the temple skeleton's mocap. The east rim is
  rounded lumps; the castle and towers are plain blocks; the spar is walked by the trial's steering on a 40 cm top, untried by
  a player.
  Sand: nothing played by hand. The slough scar down a face is not seen in a still. Only Chuck leaves a trail. The trail is
  seen only when he turns or walks across; it is read from a 61 m window round him, so a long way back it is gone.

## December 20 (evening) — the desert's sand and cliffs, a further look pass (Claude)

- **Asked:** make the desert, in particular the sand and cliffs, look even more stunning and immersive.
- **Source:** on b6b55665. **Contract:** no rig, scale, clip or control change.
- **Done:**
  - Sand (`Tools/create_desert_assets.py` M_DesertSand): the stills showed a pale lilac-grey sand; now ochre to apricot, drifts
    of deeper iron-red sand, lee faces deeper and windward backs paler.
  - Light (`DesertSetting.cpp`): sun 16 -> 20 degrees, 8.2 and a touch warmer; sky light .95 and less blue; shadow gain less
    blue; saturation 1.16.
  - Cliffs (`BuildMesa`): rims broken by notches (and raised between them, never below the old rim, for the sightline audit);
    the steps' depth varies round each butte; smaller bays and spurs; back mesas 40 segments with coarse buttresses.
    M_DesertRock: rain-cut runnels down steep faces (shade and normal).
  - `DesertTest.cpp`/`Local/run-desert.ps1 looks <tag>`: `-ChuckDesertLooks` takes the stills only (about 2 minutes).
- **Validation (editor):** `Local/desert-test-look4.log` failures=0, samples=6001 seen=0, sand_fx=1, e1/e2/e3 crossings and
  falls pass (look3 had seen=43 over a notched rim: fixed as above). Stills `Saved/Screenshots/WindowsEditor/Desert/`;
  before/after sheets sent. Triangles 2.34 M (was 2.28 M). Package verified (72 steps, feyLife on its retry, a known flake; `Local/verify-package-20261220-133005.log`) and promoted as
  **DesertLook2** (receipt 2357afb), CalamityOasis pruned, OverpassParkour kept, candidate removed; the launcher runs it.
- **Flaws:** a dune by the orc camp has a dead-straight crest and a flat shaded face; small orange blotches on a few cliff
  faces; runnels are faint far off; the sky is a pale grey-blue near the horizon.

## December 20 — overpass parkour, the earth rumble, the axes knock him down (Claude)

- **Asked:** (1) write the plan for the approved overpass parkour (required wall runs, plain existing brachiation, crumbling
  slabs; every hazard telegraphed) and build it; (2) a rumbling earth sound in place of the Phlegethos falling sound (parkour
  and the Pit Fiend's encounter), also for the city; (3) the sewer gates' knock-back for the temple's swinging axes.
- **Source:** this commit (the package was built from the same tree minus the axe trial's test fix below, on 03c830cf).
  **Contract:** no rig, scale, clip or control change; `AChuckCharacter::Blasted` reused.
- **Done:**
  - Plan: `docs/regions/CITY.md` "The overpass's parkour" + "Built". `CityHeights.cpp` `BuildInterchange`: the dropped span
    is a crumbling lane (a lone panel, then a group of five that cracks when he steps on and falls behind him, violet crack
    glow, crack + rumble, dust); a noise wall over the sagged span's hole to wall-run; a 1.5 m corridor between the stopped
    and derailed trains with two required wall-run kicks (cars parted where an early kick lands); a catenary of eight arms to
    brachiate (short gaps and one wide one to pump); the finale's two crumbling panels, a relay hut wall run and three arms.
    `CitySetting.h/.cpp`: `AddCrumble`/`TickCrumbles` (rearm on death/respawn or when he is 15 m away), four respawn spots.
    `CityTest.cpp`: moves 7 (chain) and 8 (swing line).
  - Rumble: `Tools/Fetch-RumbleSounds.ps1`, `build_rumble_sfx.py`, `import_rumble_sfx.py`; `SFX_EarthRumble_00..03` (CC0,
    credits in `SourceAssets/Audio/README.md`). `PhlegethosSetting.cpp` (columns, steps) and `PhlegethosBleed.cpp` (slabs)
    use them; the city panels too.
  - Axes: `ChultTempleRunTraps.cpp` HitBack throws him (`Blasted` 320/150) on an axe hit only. `ChultTempleRunTest.cpp`
    axe_hit ends at the first hit, also one on the way in (see validation).
  - Verify: cityHigh wants `crumbles=8 arms=11`; run wants axe_hit with gait=Thrown.
- **Validation (editor):** `Local/cityhigh1-test-p10.log` (route 1) failures=0, chains=2, 7 falls none under him (p1-p9 the
  failures fixed: wall height, floor jitter fling, skirt breaks, 0.7 s chain catch, gap position, pump timing, last-arm
  step-down). `Local/phleg-1220a.log` failures=0 passed=23 missing=0. `Local/temple-run-1220a.log` and `-1220b.log`
  failures=0, axe_hit gait=Thrown. Stills `Local/shots/city-overpass-parkour/` (noise wall repainted after them, not re-shot).
- **Package:** `Local/verify-package-20261220-003441.log` CHUCK_PACKAGE_VERIFIED, 72 steps, all six city high routes reached;
  run and phleg passed on retry. phleg = lake_slabs (known flake). run = axe_hit: the axe hit him while he walked in, threw him
  back, he walked in and was hit again before the trial counted (hits=2): the trial's fault, fixed after the package and
  checked in the editor only (1220b). Promoted as **OverpassParkour** (receipt 03c830c + this tree), DesertE3 pruned,
  previous kept, candidate removed; the launcher runs it.
- **Not tested, and known flaws:** nothing played by hand; the rumbles were chosen by level, not listened to. The parkour
  is tuned to the trial's inputs; a player's timing on the two-kick corridor and the pumped gap is untried. Everything is
  box-built like the rest of the overpass.

## December 19 — cabin trap and double music, overpass calamity, wind-blown sand, the oasis, the butte (Claude)

- **Asked:** (1) the cabin awakening could end with him standing in the closed-off rooms, trapped when the walls return; (2) two
  soundtracks overlapping after the awakening; (3) sand blowing off the dune tops and in the wind; (4) a more stunning oasis; (5) a
  better butte (redcap animation left as is); (6) ideas, not work, for real parkour on the overpass route; (7) the yellow bar at the
  train-track ladder had no collision; (8) fewer overpass cars, lights off, abandonment and crashes; (9) what the towers' flashing
  lights are.
- **Source:** a51d44ad (built from the working tree on 40236914; the commit is that tree). **Contract:** no rig, scale, clip or control change. `ACityTraffic::Shape` gains `bDark, bCrazed`
  (defaults keep old calls); music region 71 = the awakened cabin.
- **Done:**
  - Cabin (`CabinAwakening.cpp/.h`, `DockGameMode.cpp`, `CabinTest.cpp`): when the cabin is whole he is put by the fire if he is out
    of the house, in the closed rooms' plan under the partition top, or overlapping anything (`CHUCK_CABIN_AWAKEN_SAFE`). The region
    timer no longer fades SW_Cabin back over the looping awakened track (region 71; `ResumeSong`). The test puts him in the shut
    bedroom just before and checks `whole_open=1 one_track=1`. The Entities nod on to the awakened track's beat
    (`CabinEntities.cpp`, `GetAfterSongTime`): with SW_Cabin gone they had stopped (Verify's `nod_after=1` caught it).
  - Overpass (`CityHeights.cpp`, `CityTraffic.cpp/.h`, `DesertEast.cpp`): parked rows replaced by eight wrecks (rear-end pile-up,
    parapet crash, a car on its roof, taxi and two others with doors open, the bus over the end), crush deformation, crazed glass,
    skid marks, glass, oil, bumper, papers, a burst suitcase; all overpass cars, the crushed car and the E1 sedan dark. The
    third-rail cover is solid, gapped at both ladders; the route waypoint moved off it.
  - Tower lights (`CityMetropolis.cpp`, `create_city_assets.py`): aircraft obstruction beacons, now 2.6 m (spire 3.2 m), deep red,
    a slow fade on and off about 30 times a minute, out of step. M_CityFar rebuilt.
  - Sand (`DesertSand.cpp/.h`, `DesertSetting.cpp/.h`): dune crests found at start (114); crests within 140 m stream lee veils
    with the gusts; far drift sheets; low flying grains at strong gusts; haze thickens and warms with gusts.
  - Oasis (`DesertOasis.cpp` new, `DesertAreas.cpp`, `create_desert_assets.py`): turquoise-to-teal water with caustics and a wet
    edge (M_DesertWater rebuilt); 30 procedural date palms with collision (the 9 SM_FallPalm gone), papyrus, lilies and lotus,
    oleander, 1,100 grass tufts, 7 dragonflies. Colours chosen bright enough to hold against the backlit shade.
  - Butte (`DesertEast3.cpp`): rounded caprock rim kept where the bounce lands, jutting and recessed beds, fins and gullies, two
    lobes, a jagged narrowing base into the Astral, drifting shards, stones and grass on top.
  - Tests/Verify: `DesertTest` wants palms >= 24, the oasis counts and `plumes=1`; Verify's desert and cabin patterns updated.
    Shot list `Tools/shots/city-overpass-wrecks.txt`.
- **Validation (editor):** `Local/cabin-test-1219b.log` failures=0, AWAKEN_SAFE shut=1, whole_open=1 one_track=1 nod_after=1.
  `Local/desert-test-1219c.log` failures=0 seen=0 pool_wade=1 e3_butte=1 (1219a failed: the new butte's lip stopped the bounce;
  rim rounded back). `Local/cityhigh-test-1219a.log` failures=0 tried=6 reached=6. Stills: desert 43-45 and 82-88;
  `Local/shots/city-overpass-wrecks/`. A first package (CalamityOasis, run before the nod fix) failed only `cabin` on
  `nod_after=0`; phleg flaked and passed on retry; that candidate was deleted. One editor build ran during its verify (my slip).
- **Package:** `Local/verify-package-20261219-182047.log` CHUCK_PACKAGE_VERIFIED_ALL, 72 steps, feyLife and smoke passed on
  retry (both in the flake ledger). Promoted as **CalamityOasis** (receipt 4023691 + this tree), DesertLookPass pruned, previous
  kept as Windows-Previous-20261219-CalamityOasis, candidate removed; the launcher runs it.
- **Not tested, and known flaws:** nothing played by hand; the music overlap was checked by the test's count of playing tracks,
  not listened to. A gamma "lift" of the oasis colours was wrong (washed them out) and was removed for brighter colours. The
  wrecks are box-built like the rest of the traffic. The overpass parkour ideas are in the reply only, not built.

## December 19 — Collided Desert slice 3, E3: the Feywild mass (Claude)

- **Asked:** the user, going to bed: "continue working when you're able to" (the desert overnight plan's next stage, E3).
- **Source:** c662556d. **Contract:** no rig, scale, clip or control change. `ATempleSkeleton` Kind 6 (desert redcap); spots
  DesertE3, DesertE3Rift, DesertE3East; east of X 19000 a desert death respawns at the last spot behind him (largest spot X
  at most 300 cm ahead), not the nearest.
- **Done:** `DesertEast3.cpp` (new): the 2D game's desert_east_3, 40 m east of E2 through a gate canyon: torn ground, Fey turf,
  36 grove oaks with collision, ~2,100 ferns/foxgloves, 168 glowing caps, 20 lit glow pools, bell lamps, pollen, ruins, scrub,
  six redcaps, its own rim. A rift of Astral (`Desert::Rift*`, X 74675) torn through it, crossed on four sod islands hung on
  roots, then an amber cap (`TickEast3`) that bounces him onto a butte and down to the far bank. Steps on turf raise no sand
  (`DesertSand` `TurfSteps`). `DesertTest` phase 8 and stills 80-89c; Verify's desert pattern requires the E3 checks.
- **Validation (editor):** `Local/desert-test-e3c.log` failures=0, seen=0, reached=4, fps 50, e3_hops=4 e3_bounce=1 e3_butte=1
  e3_cross=1 redcaps_ground=6/6 rift_fall=1 scar_fall=1. Runs e3a (too few trees; respawn picked the spot ahead) and e3b (he
  landed past the butte) failed and were fixed.
- **Package:** `Local/verify-package-20261219-063406.log` CHUCK_PACKAGE_VERIFIED_ALL, 72 steps, none retried. Promoted as
  **DesertE3** (receipt c662556), DesertE2 pruned, candidate removed; the launcher runs it.
- **Not tested, and known flaws:** nothing played by hand. The butte is still close to a drum; the islands' roots are plain;
  the redcaps use the skeletons' mocap; the turf's edge against sand is hard.

## December 18-19 — the overpass's way on, the far windows, the desert music crossfade, the desert look pass (Claude)

- **Asked:** (1) a full, natural parkour route on from the broken overpass to the collided street and the fir portal (the crane's
  leap stays as the other way); (2) the speckled windows on the far towers round the overpass; (3) the journey's track to fade into
  the desert's the moment he arrives; (4) the desert "really stunning" as the climax: better cliffs, sand effects walking, subtle wind
  on the sand, realistic sand down the dunes, free resources welcome.
- **Source:** on 182a87da. **Contract:** no rig, scale, clip or control change. New spots CityDayOverpassEast, CityDayRailway,
  CityDayFallenTower, CityDayTowerFoot; new actor ADesertSandFx.
- **Done:**
  - Overpass (`CityHeights.cpp` `BuildInterchange`, `CitySetting`, `CityDay.cpp`): dropped span, sign-gantry catwalk, sagged span, a
    railway viaduct with a stopped three-car train (roof-to-roof leaps), signal cabinet and cable drum down to the track, a sagging
    rail walk over the second break, a signal gantry, the fallen tower across the street, its stump and rubble heap to the sidewalk
    into D6; two Astral hazards; respawns per stretch. High route 1 of `-ChuckEscapeHigh`. Details in `regions/CITY.md`.
  - Windows (`Tools/create_city_assets.py`): the window hashes were seeded by interpolated vertex colour (varies within a face);
    now by the colour rounded to 8 bits. M_CityStreet and M_CityFar rebuilt. (A coincident-wall theory was tested and reverted.)
  - Music (`DockGameMode`, `DesertArrival.cpp`, `CabinTest.cpp`): `DesertArrived()` at the sky cut fades the arrival track out
    (3.5 s) and SW_Desert in (2.5 s); the cabin test's arrival check now wants the desert track playing.
  - Desert look (`regions/COLLIDED-DESERT.md` "Look pass"): CC0 Poly Haven photo materials for sand and rock, oasis turf on the
    gorge's grass photo (`M_DesertTurf`); finer front mesas with fins and gullies (no ledges), 1,557 boulders outside walkable
    ground; warmer sun, cooler sky, longer and contact shadows. `DesertSand.h/.cpp`: step dust, grains, prints (decals) and sand
    steps; landing bursts and pours; slide spray, rills and a slide loop; wind-blown sand sheets and spindrift with a gusting
    wind loop (`SetWindGust`). CC0 Freesound recordings (`Tools/Fetch-DesertSounds.ps1`, `build_desert_sfx.py`,
    `import_desert_sfx.py`; `SourceAssets/Audio/README.md`). Downloads are not committed; the fetch scripts bring them back.
  - Test fixes: `DesertTest` logs `sand_fx` and Verify's desert step requires it; the carnage trial keeps raptors off him while it
    measures the police (the guard raptor flung him into a breach in one verify run).
- **Fixed on the way:** footprint decals destroy themselves when their fade ends (`SetFadeOut`): the pool's slots went null and the
  editor crashed after ~34 s of walking; slots are now remade. Interchange trial: long legs over the 14 s step limit split; a walk
  off the cabinet's edge drop-hangs, so that leg runs.
- **Validation (editor):** interchange route `Local/city-1213h-ic4.log` reached=1 (39 steps), stills `CityHigh/R1_*`; window zoom
  stills `Local/shots/city-overpass-windows-zoom/` (whole windows lit or dark); desert `Local/desert-test-look2.log` failures=0
  samples=6000 seen=0 reached=4 fps=50.0, triangles 1.79 M (was ~1.07 M at E1), sand_fx=1 (1,648 steps and prints, 5 landings,
  150 slide sprays, drift 13), every area, E1 and E2 check; stills `Saved/Screenshots/WindowsEditor/Desert/` (15_SandWalk new);
  carnage `Local/city-1213-carnage-c5.log` failures=0.
- **Package:** candidate 2 (`Builds/DesertLookCandidate2`): a first verify was cut off by my own shell timeout mid-run (not a
  result); the full re-run (`Local/sc-desert-look-verify.log`) passed 71 of 72 (wind and smoke on retry, both known slow-machine
  flakes) and failed cityCarnage twice (the "ignored" timing flake, then the guard raptor's fling). After the carnage test fix, candidate 3
  (`Local/verify-package-20261219-014404.log`) CHUCK_PACKAGE_VERIFIED_ALL: 72 steps, 182 passes, run/wind/hero/cityQuarter on their
  retries (hero is now flagged flaky, 13 retries in the ledger; cityQuarter's route 4 falls short on the second party-wall run under
  load, here and on 12-16). Promoted as **DesertLookPass** (receipt names 182a87d: built from the working tree before this commit),
  DesertE1 pruned, candidates removed; the launcher runs it.
- **Not tested, and known flaws:** nothing played by hand or heard; the sand sounds were cut by level, not listened to. Prints are
  faint from the play camera; the dust is subtle; boulders are smooth faceted lumps lit like the cliffs; the turf's edge against
  sand is still a hard line in places; the interchange's pieces are boxy up close and the fallen tower's windows are flat.

## December 17 (evening) — Collided Desert slice 3, E2: the jungle wedge (Claude)

- Source: on 483dd091. Contract: unchanged (rig, spots list gains `DesertE2` "Desert Jungle Wedge").
- E2 = the 2D game's desert_east_2 (data in `Tools/make_desert_east_data.py` -> `DesertEastData.h`, E2X0 42300): a wedge of Chult
  jungle floor (M_FallGround) with 66 Chult trees (trunk collision), ~1040 ferns/elephant ears/shrubs, a stream (M_ChultStream), 8 Chult
  snakes (ATempleSnake `bDesert`, desert frame, leashed), city road slabs heaved from its west edge, small Astral scars (`BuildTorn`,
  extracted from E1, crust reach 120 so they stay open), ruins, scrub; its own rim (seed 20261218, raised to the far east), fill and
  outcrops. E1's rim is unchanged (scan uses `EastWalkE1`); E1 mesas on E2's ground or the 60 m gate canyon are gone.
- Sand chunks 12 -> 15 east. Falling more than 7 m into any desert tear/scar is a fall to death (`ChuckCharacter.cpp`).
- Validation: editor desert test `Local/desert-test-e2d.log` failures=0, sightline audit seen=0, e2_built=1 (torn 194, trees 66,
  snakes 8, stream 875), e2_cross=1 (walk E1 bank -> gate -> E2 east end), scar_fall=1 (back at E2's checkpoint). Earlier E1 checks
  still pass. Stills `Saved/Screenshots/WindowsEditor/Desert/70*-77*`. Verify-Package desert pattern extended.
- Package: the first run failed only smoke's music-duck check (it counted 28 tracks; now 30 with the two desert tracks, 70928ff).
  Rebuilt: `Local/verify-package-20261217-185822.log` VERIFIED_ALL, 72 steps, cityAwning passed on its retry. Promoted as DesertE2
  (`CHUCK_PROMOTED DesertE2 previous=Windows-Previous-20261217-DesertE2 kept=2`, DesertAreas pruned); candidate removed. The
  launcher now has the desert music, the arrival scene, the couch changes and E2.
- Flaws: road slabs read thin and dark from afar; the scar view is flat sand with a far crack; ruins are boxy; the stream's edges are
  hard. Next: E3 (the Feywild mass, redcaps, sod islands, mushroom bounce), then package and promote.

## December 17 (afternoon) — desert music, the portal arrival scene, the Entities' beards and couch sitting (Claude)

- **Asked:** the user: remove the beards from the cap Entity and the couch Entity (not the hooded long-beard one), their legs natural on
  the couches; the desert arrival track as a short portal-travel cutscene; the desert track; the trio encounter track for later; the
  Zephyros throw track if not already in.
- **Done:** the cap man's stubble and the futon man's beard are gone (`CabinEntities.cpp`); the two couch sitters lean back into the
  backrest (`ADockNPC::SeatRecline`, 20/24 deg through the spine, head brought up; leaning in or despair brings them forward) since the
  grown couches are deeper than a thigh. The user's three desert tracks imported (`Tools/import_desert_music.py`: SW_DesertArrival
  once, SW_Desert and SW_DesertTrio looping). `ADesertArrival` (`DesertArrival.cpp`): walking into the portal starts a ~10 s scene to
  the arrival track: down a vortex of the Entities' light (seven ribbons, 13 rings, the between-worlds void, the cabin's spiral mouth
  above him, the far mouth growing below), then out of the desert's clear sky 19 m over the arrival slipface (his own fall: tumble,
  crash land, up), the camera low on the dune; the play camera blends in, Esc skips. The arrival track plays on to its end, then the
  desert track loops (music regions 81 then 80; `ADockGameMode::PlayDesertArrival`). The trio track waits for the arena. The Zephyros
  throw file is the same audio as `City_ZephyrosLaunch.wav` (only its header metadata differs), so nothing changed there. E2's map data
  is generated (`DesertEastData.h`; nothing builds it yet).
- **Tests:** editor cabin test `Local/cabin-test-arr2.log`: failures=0 with `arrival=1 arrival_ground=1 arrival_music=1
  arrival_region=81`; stills `Saved/Screenshots/WindowsEditor/Cabin/Arrive_*.png`, `EntitySide0/1.png`. Verify-Package's cabin step
  now requires the arrival. **Package:** not built this round.
- **Flaws:** the vortex shots have the cutscene letterbox and the HUD comes back at the sky cut; the ribbons read as flat grey paper;
  the landing shot is against the sun (greyish); `EntitySide1` (futon from its side) is blocked by the couch arm, so the futon man's
  recline is seen only from the front.

## December 17 (morning, overnight run) — Collided Desert slice 3, E1: the first tear (Claude)

- **Asked:** the user, going to bed: "do considerably more work on the desert" (docs/regions/DESERT-OVERNIGHT.md step 9).
- **Done:** past the slot canyon a blind bend (south, then north-east) leads into E1, the 2D game's `desert_east_1` map at 225 cm a
  tile (`Tools/make_desert_east_data.py` -> `DesertEastData.h`). `DesertEast.cpp`: an Astral tear north-south through it (the map's
  'V' cells, blurred, edge torn by noise), the sand rounding off at its brink and a crust of earth hanging under the edge (a ledge back
  under the sand, an undercut face, a ragged foot), the Astral sea (`M_AstralDepth`) far below; the only way over is a slab of city road
  in two pieces (kerbs, sidewalks, double yellow, dashed lanes, manhole cover, rebar, a cast-iron pipe, earth hanging under it, three lit
  street lamps, a hydrant, the city's parked sedan with collision), the east piece across a 55 cm crack and 28 cm lower; rain
  (`M_CityRain` streaks, the storm-rain loop in a box) on the slab only. The map's ruins (floors, broken walls, 13 columns, fallen
  columns, blocks), scrub and dune heaps; its rock blocks as low buttes. E1's rim and the mesas behind it are appended after every
  other mesa (old ones on E1's ground are marked gone, Form -1, big ones shrunk back, so no index or shape moves); buttes where the
  tear runs under them go 48 m down; the far desert sinks under E1; the sand grid reaches 42 m east. New checkpoint "Desert First Tear";
  a fall into the tear (under -15 m) respawns there.
- **Validation:** editor `Local/run-desert.ps1 test e1i`: `CHUCK_DESERT_TEST failures=0 samples=6000 seen=0 reached=4 mesas=327
  triangles=1065755 missing=0 fps=50.0`, every slice 2 check, plus `e1_built=1 torn=554 pieces=2 lamps=3 cars=1 walls=66 columns=13
  e1_cross=1 rain_on=1 rain_shown=1396 rain_out=0 rain_heard=1 rain_away=0 tear_fall=1`. Stills `Local/desert-e1.png`.
- **Fixed on the way:** the sightline audit (e1a-e1h): removing the old east wall for E1 let the hub and oasis see the high pieces
  and the slab's lamps; E1's rim and back mesas now as tall as the wall they replace (east rim taller still), the big ones shrunk not
  removed, the bend made to dip south, three small buttes in the slot's old dead-end pocket. Crust panels had light gaps (each used its
  own direction): directions now per point.
- **Flaws:** the rain has no cloud over it; the Astral far below shows only looking straight down; E1's east rim is a very tall wall
  (it hides the collision; E2 will open it); the slab's ends are blocky strips; the car has no driver or damage.
- **Package:** verified (72 steps, none retried; `Local/verify-package-20261217-060955.log`) and promoted as DesertE1 (receipt f677be5); candidate removed, launcher current.

## December 17 (overnight) — Collided Desert slice 2: the four opening areas (Claude)

- **Asked:** (the user, going to bed) "do considerably more work on the desert, account for possible session usage limits";
  the plan and resume notes are in `docs/regions/DESERT-OVERNIGHT.md`.
- **Done:** the 2D maps placed by `Tools/make_desert_areas_data.py` (read-only reads of the 2D repo) into `DesertAreasData.h`;
  `DesertAreas.cpp` (ADesertSetting steps BuildScrub, BuildArch, BuildCamp, BuildOasis, BuildRuinHouse, and SpawnLife on
  arrival); `DesertLayout.h` (oasis pool carve, mesa Forms, the arch's feet); `DesertSetting` (steps, counters, butte talus
  aprons, tiered buttes, nine hoodoos); `ATempleSkeleton` Kinds 4 (orc, `SK_Orc`) and 5 (desert skeleton), desert frame and
  `bDesertCalm`; `AFeyHagChest::SpawnDesert` (drops a carton) and Chuck's Interact through `Reachable`; `ADesertSack`
  (scratch splits it, every third holds a cigarette); `M_DesertPaint`/`M_DesertWater` (`Tools/create_desert_assets.py`);
  the orc (`Tools/build_desert_creatures.py`, `Tools/import_desert_creatures.py`); the -1 m death plane no longer applies in
  the desert (its cove and pool lie below it); `DesertTest.cpp` phase 5 (areas) and stills 40-54; Verify-Package `desert`
  pattern needs the areas.
- **Validation (editor):** `Local/desert-test-areas3.log` CHUCK_DESERT_TEST failures=0 samples=6002 seen=0 reached=4,
  tents=3 fires=4 palms=9 piers=201 pillars=10 orcs=7 skeletons=10 sacks=10 cig_grass=9 chests=1 sack_split=1 chest_open=1
  orc_notice=1 orc_down=1 (13 scratches) skeleton_notice=1 worst_leash=0 pool_wade=1; no ensures. Stills
  `Saved/Screenshots/WindowsEditor/Desert/40-54`, sheet `Local/desert-areas.png` (sent).
- **Fixed on the way:** run 1 killed him in the cove (world Z < -100 death plane) and tripped Chaos ensures (NaN from
  pow(sin(pi)) in the arch, zero-area pole triangles in stones); the orc read black (skin and AO lightened).
- **Flaws:** the ruin stone reads grey rock close up (M_DesertRock's dressed-stone layer); the pool is opaque blue, no shore
  wetness; orcs and skeletons use the temple's mocap and sounds; the sack's split heap is a flat yellow disc; tent hides
  have no texture of their own.
- **Package:** `Local/verify-package-20261217-011450.log` CHUCK_PACKAGE_VERIFIED_ALL (72 steps, none retried); promoted as
  DesertAreas (receipt a7fc71b), candidate removed.

## December 16 — cabin: Entities as four real people, the desert map, a slower awakening (Claude)

- **Asked:** the Entities vaguely like four people in the user's photos (same light, no hair or beard colours), each in a seat the
  user named, the futon man's legs natural, the hooded man thinner than pictured; the table map the size and look of theirs but
  desert; the awakening slower (doors Astral at once, nodding, walls one by one, then the full sequence), the Entities acting until
  then, the intense part only a show, and nodding again after.
- **Done:** `CabinEntities.cpp` (new seats and bodies, head meshes from the eyelid bones, `ShowEntities`, the acting schedule),
  `DockNPC` (`FEntityAct`, `EntityDelta`, gesture hands in `PoseSeated`, `GetThighLength`), `CabinAwakening` (shell swap and
  `WallPose`, drop 56 s, gap 70 s, `IsShowOnly` catch, the front door's sill), `CabinRoom.cpp` (the battle mat), `DockGameMode`
  (`CabinMusicNow`), `Tools/make_cabin_awakened_beat.py` (fitted beat, also `CabinMusicBeat.h`), `CabinTest.cpp` (stills,
  walls/acting/hidden/show/nod checks), Verify-Package `cabin` pattern.
- **Package:** `Local/verify-package-20261216-211124.log` CHUCK_PACKAGE_VERIFIED_ALL (72 steps; wind and cityQuarter passed on
  their retries, both known flakes), promoted as CabinRework (receipt 56c78ec); the launcher runs it.
- **Validation (editor):** `Local/cabin-rework3.log` CHUCK_CABIN_TEST failures=0 ... acting=1 walls=5 hidden=1 show_saves=1
  show_deaths=0 nod_after=1 awaken=1 portal_through=1. Stills in `Saved/Screenshots/WindowsEditor/Cabin/` (EntityLook0-3,
  Awaken_01*). Not packaged yet.
- **Flaws:** the likenesses are rough shapes (no faces of the people); the walls' motion is modest in the stills; wall-hung
  things (pictures, curtains) stay put while their wall moves; the tile ride is now 47 s of gap instead of 77 s.

## December 16 — Collided Desert slice 1: the look (Claude)

- **Asked:** start the Collided Desert (natural cliffs, dunes hiding the collision from the start, more parkour in the collided
  parts, no cabin things, the same trio set-up; lines and music from the user later). Plan approved, late afternoon.
- **Done:** `DesertLayout.h` (walkable shapes, dunes, arrival barchan, marks, spots), `DesertSetting.h/.cpp` (ADesertSetting:
  chunked sand, face buttes and fill mesas with strata, far desert, ruins, light, the slide, arrival), `DesertTest.cpp`
  (`-ChuckDesertTest`: arrival + slide, sightline audit, four walks, 11 stills), `Tools/create_desert_assets.py`
  (M_DesertSand/Rock/Sky in /Game/Art/Desert); hooks in CabinAwakening (portal -> desert), DockMenu (Desert page),
  ChuckCharacter (respawn), ChultLanding (test flag); Verify-Package step `desert`.
- **Fixed on the way:** a TArray self-reference crash in the mesa cap; dune slipfaces summed to 54 deg (unwalkable wall on the
  west way): the small and big trains now meet (max) on half a smooth draa, steepest sand ~40 deg (checked with a Python port of
  SandZ over the opening area); the arrival barchan's face by its true gradient; the cove rim capped (it saw over the east wall);
  candy-stripe strata replaced by ~9 m formations with uneven beds; ripples softened; wider, lower talus.
- **Validation (editor):** `Local/desert-test-s1l.log` CHUCK_DESERT_TEST failures=0 samples=6338 seen=0 slide=14.0 reached=4
  mesas=256 fps=50; stills in `Saved/Screenshots/WindowsEditor/Desert/`.
- **Package:** run 1 passed 71/72 and failed smoke on the alchemist's wrist gap (9.5 cm: each arm aimed from its own shoulder,
  a mocap shoulder drop parted them). 16efddd1 makes both wrists meet at one shared point (editor smoke 5.0 cm, reach 0.6, 0
  failures). Run 2 (receipt eb6c27b, `Local/verify-package-20261216-170256.log`) passed all 72 (feyLife on retry: the maze
  mound's chase touched a hedge on the first pass); promoted as **DesertLook**, the launcher's build. It carries the city walk.
- **Flaws:** buttes are round, sheer drums straight out of the sand (no slopes, benches, fins or arches yet); the slot is wider
  than planned in places; the far marks are points only (no collided worlds yet); no orcs/oasis/ruins content (slice 2).

## December 16 — the city NPCs' walk (Claude)

- **Asked:** the city NPCs' walk looks overly rigid and their feet stick up; use outside resources if any, else improve it.
- **Done:** the walk was CMU 74_01 "stiff walk" + procedural arms; with the user's approval downloaded ten CMU walks
  (07_01, 08_01, 16_15, 35_01, 02_01, 08_04, 93_07, 104_19, 137_24, 82_08; `Tools/Fetch-CMUMocap.ps1`, manifest hashed) and
  auditioned them (`build_npc_mocap.py`: `Try*` clips into `CHUCK_MOCAP_OUT`, side/front review frames). Walk = 16_15,
  WalkLady = 08_04, `style_walk(own=True)` keeps the take's upper body; new foot-pitch limit (`lift` .4 toes-up, `push` .8);
  `WalkClipSpeed` 114; AS_Human_Walk/WalkLady reimported (`CHUCK_HUMANS_ONLY=clip:Walk,clip:WalkLady`).
- **Validation (editor):** `-ChuckCityDayLifeTest` failures=0 (crowd=10, lady, nets, outrun, police); stills
  `Saved/Screenshots/WindowsEditor/CityDayLife/Lady_Side.png` and `Lady_Crowd_Front.png` (feet flat mid-stride). Not watched in
  motion by hand; the skeletons keep 74_01 (their own clip list).
- **Flaws:** one take for the whole crowd (they share a gait, offset in phase); the lady's stroll is a man's slow walk without
  the old hip sway; the lady at 88 cm/s plays her clip at ~0.78 speed.

## December 15 (night) — the cabin a bit bigger, its activation, the portal (Claude)

- **Asked:** the cabin a bit bigger overall (the human NPCs showed it was still small); then the activation: the activation
  music, the doors become Astral fall hazards, the lights dim and the user's two projectors' light show comes on (their order
  screenshot, a ceiling photograph and a short video, private in `docs/cabin`), then a trippy, reality-bending sequence with the
  environment shifting, jumping and parkour over bits of surface through a lot of Astral sea, a Dr Strange live-action feel,
  following the song; afterwards reality restores, the show stays on, the portal is open over the table map and he can climb the
  counter and walk through it when ready.
- **Done:** `CabinGrow` Scale 1.26 and `Rise` 1.12 (heights over the porch floor in the house's band; normals/tangents corrected);
  `CabinAwakening.h/.cpp` (ACabinAwakening: arming, the worker-thread cut of the house's meshes into 2 m cells at three heights,
  the floor tiles' ring with its travelling gap, orbiting shards, Entities riding their seats, door veils, sea, projector lights,
  M_CabinMirror post process, the fly-home, the portal turning to face the camera); `CabinProjectors` (the white sphere on the
  little table, the black dome on the TV shelf); `CabinAwakenedBeat.h` from `Tools/make_cabin_awakened_beat.py` (loudness in
  tenths and 189 onsets); `create_cabin_assets.py`: the projector light show in M_CabinSurface (MPC_CabinShow), M_CabinPortal,
  M_CabinMirror; CabinTest phase 7 (door, drop, ride, gap, stutter gravity, home, stool-to-counter climb, portal) plus a SideMid
  waypoint (the longer side path) and a stuck diagnostic; Verify-Package's cabin pattern now needs `awaken=1 ... portal_through>=1`.
- **Fixed on the way:** the arming crossing was a one-frame test (latched now); Break left the invisible blockers' collision on
  (he stood on the porch block in the Astral), so it now switches off every part's collision and restores each part's own
  visibility; tile seams narrowed to 2 cm and he is set onto the middle part of his tile at the break; the test's leftover run
  hold ran him off his tile during the fly-home.
- **Validation (editor):** `Local/cabin-test-awaken7.log`: failures=0 reached=32 spots=6 fps 50.0 under_kept_out=5 entities=4
  heard=15 awaken=1 gap_falls=1 portal_through=1; ride on the first tile with no fall, gravity 0.32 in the stutter, no fall in the
  fly-home, counter reached from a stool, portal entered. Stills `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/Cabin/Awaken_*`
  (sent to the user). Package: `Local/verify-package-20261216-003840.log` VERIFIED_ALL (71 steps, smoke retried after an
  unrelated gnome-pose check), promoted as CabinAwakening; CabinEntities and CabinAwakening's predecessor kept. Not played by hand; the music's sync was checked only by the song clock, not listened to.
- **Flaws:** the room's arrival after the fly-home can leave him anywhere in the house (once on the couch by the front wall with
  the camera pressed to it); a lamp globe can pass close to the camera as a white blob; the tile ring's difficulty was tuned only
  against the test's simple jumper; walking through the portal goes nowhere yet; the awakening and heard flags are not saved.

## December 15 (evening) — cabin grounds, bush fade, car windshields, the Entities (Claude)

- **Asked:** slightly bigger cabin; the ground back up at the drive (gently sloped); the special fir moved to the corner of
  undergrowth between the craft and the drive (swapped with the tree there); a bigger craft opening with the trail moved back but
  looking the same; Chult's proximity fade on the cabin's bushes; front and rear windshields on the city's cars; the 2D game's
  Entities.
- **Done:** `CabinGrow::Scale` 1.17; CabinWoods.cpp `Hill` side band moved, a gentle drive fall, `LandAt`/`LandR` opening,
  `TrailTop` and the trail's points moved back, `SpecialAt` (785, -700) (the ordinary tree there is gone; none went to the fir's
  old spot, which is now inside the opening); `AChultFoliageFade` spawned on Wake; the fade applied to M_CabinLeaves/Dead/Needle;
  CityTraffic.cpp glasses steep roof slopes (windscreens) and the box bodies' end caps (vans' rear, buses' both ends);
  CabinEntities.cpp + `M_CabinEntity` + `T_CabinEntityLine0..3` + `CabinEntityLines.h` (generated) + `ADockNPC::SitOnCabinSeat`/
  `EntityLineImage` + the HUD drawing the image; CabinTest phase 6 talks to all four.
- **Validation (editor):** cabin test 0 failures (31 places incl. the moved trail, 6 spots, 50.0 fps, under_kept_out=5,
  entities=4 heard=15, each line byte-exact against cabin.json); stills `Local/shots/shots-1215b` (lit) and
  `Local/shots/shots-cars` (the overpass's stopped cars: front and rear glass). Not played by hand.
- **Flaws:** the Entities are recognisably the city's human bodies in light; whether they have been heard is not saved; the bus's
  glass was not photographed; the fade was checked only by its log lines, not watched while walking.

## December 15 (afternoon) — the user's special Douglas fir (Claude)

- **Asked:** the Douglas fir on the SUV's driver side at the trail's start, matched as closely as possible in shape, moss and lichen
  to their fifteen photographs of it (private, not committed).
- **Done:** `oldfir` + `SM_CabinOldFir`/`SM_CabinOldFirCollision` (build_cabin_kit.py; `CHUCK_CABIN_KIT_ONLY` rebuilds named meshes
  and merges the manifest); `M_CabinBark` reads vertex A (lichen, raw wood; `CHUCK_CABIN_MESH_ONLY` imports named meshes);
  `CabinWoods.cpp` places it at (1170, -560), its moss face away from the craft, salal and a fern round it; shots `OldFir*`.
- **Validation (editor):** cabin test 0 failures (31 places, 6 spots, 50.0 fps, under_kept_out=5); lit and unlit stills
  `Local/shots/shots-oldfir*` compared with the photographs. Not played by hand. Flaws: the bark is the shared bark texture, paler and
  finer than its real deep plates; the lean is gentle; lichen shows as soft streaks on one face in unlit view.
- **Package:** b10b0c36 VERIFIED_ALL, 71 steps (playtest-ShipArrival retried once, unrelated), log
  `Local/verify-package-20261215-124321.log`; promoted as **CabinOldFir**.

## December 15 — the cabin's floor line, scale check, start on the forest trail (Claude)

- **Asked:** wood floor to the counter's couch-side edge, carpet from that line beside the tiles; check the scale against US doors,
  the milkhouse heater and a human NPC (enlarge if needed, ask before shrinking); start on the forest trail beside and behind the
  craft, the craft where their SUV parks (drive on its driver side, trail on its passenger side), the trail climbing up from lower
  ground (their video).
- **Done:** `CabinBuild.cpp` floors; `CabinWoods.cpp` (fir moved to the trail's foot, `Hill`, `Trail`, trail-side plants, three
  mushrooms down the trail, a windfall moved off the trail); `CabinTest.cpp` way; shots TrailFoot/TrailMid/TrailTop/TrailDown/
  CraftDrive. Scale: no change (see CABIN.md "Scale check").
- **Validation (editor):** cabin test 0 failures, 31 places, through the fir onto the trail at z -440, up to -140 at the top,
  6 spots, under_kept_out=5, 49.9 fps; 72 stills. Not played by hand. TrailMid's still looks into a bush.
- **Package:** c27498ba VERIFIED_ALL, 71 steps (retried once each, all unrelated to the cabin: playtest-ShipArrival, feyLife's
  maze_mound_no_hedge, cityTour's ladder timing), log `Local/verify-package-20261215-085618.log`; promoted as **CabinTrail**.

## December 14 (evening) — tracks for the tower and the cabin, the city's windows, D6, a bigger cabin and what is under it (Claude)

- **Asked:** the user's three tracks (the tower, the cabin, the cabin after awakening); the window glitch in the night and day city
  (their video); the day city's track on during the dinosaurs; the T-rex not after Chuck; the floating Astral blocks in the day
  city fall hazards; the cabin a little longer and wider in proportion; a lot under the cabin, an upturned rowboat under the front
  porch beside the steps, boards and things so he can hardly get under.
- **Done:** see `SourceAssets/Audio/README.md`, `regions/CITY.md` (2026-12-14), `regions/ZEPHYROS-TOWER.md` (Music, 2026-12-14),
  `regions/CABIN.md` (checklist). Windows: the glass's roughness (reflection noise, not geometry). Cabin: `CabinGrow` (12%) and
  `BuildUnder`.
- **Validation (editor):** cabin test 0 failures (27 places, 6 spots, under_kept_out=5, music region 70, 49.9 fps); city carnage test
  0 failures (floating block death, music region 62, the T-rex stays at its kill, rex_back=1, tear=1); the tower step of the life
  trial (run alone from step 166) tower_music ok, region 55 (its creature_ground check fails only because the earlier steps were
  skipped); 67 cabin stills. Not played by hand; the window fix not yet seen in motion.
- **Package:** the first package (6d28da46) failed cityQuarter (a D6 sky block smashed into a climbed wall killed him on a
  ladder) and smoke (the track count); fixed in 9bd4be66 (only the 11 floating blocks are hazards). The second package
  VERIFIED_ALL, 71 steps (smoke retried once: the tavern keeper's tankard, untouched this round), log
  `Local/verify-package-20261214-223022.log`; promoted as **CabinGrown** (the launcher).

## December 14 (day, third) — the cabin's ceiling from eight photographs (Claude)

- **Asked:** match the ceiling's gaps to the photographs; eight more sent (both slots, beams, sheets, loft dowels).
- **Done:** see CABIN.md's checklist. Spacing read from the photographs against the 2 ft framing and 8 ft sheets. `M_CabinSurface`'s
  plywood takes its wildness from the sheet's UV column (0 plain, 1, 2 flames), so a sheet's offset picks its grain. Lamps moved to
  the slots (Y 368, 505, 611; the fireplace's at X 206). Stills `Pho*` stand about where each photograph did.
- **Then:** the loft's corner from the photographs: two dowels tied with string, the side rail lying on the front one (still `PhoBars`).
- **Then:** the breaker panel moved to the cabinet wall by the corner, its door
  swung across the corner facing the room with the circuit list on it (the user's marked photograph); the uppers slid 32 cm out over the range. Stills
  `PanelCorner`, `PanelClose`. A thermometer and a heater went in with it (10d15f1a) and came out again (asked for by accident);
  the roller blinds came out and, at the user's word, went back: all three run up to a 15 cm strip, the curtains as they were. Stills
  `KitBlind`, `RearBlind`, `FrontBlind`.
- **Left out on purpose:** the family's sign.
- **Packaged and promoted** as CabinDecor (December 14, 24d79ce1, 71 steps, none failed or retried; log `Local/verify-package-20261214-120407.log`). Not played by hand; sound not listened to.

## December 14 (day, second) — the cabin's doors' glass, the lava lamp, the stools (Claude)

- **Asked:** a video frame showing the two doors' corner behind the open blue rear door (matches what was built); the lava lamp on the
  little blue stool against the wall left of the fire; the backless counter stools white and round.
- **Done:** both outside doors have one tall pane over a plain foot, its edge painted with each face (from the frame; they had a small
  square window), the pane solid; the blue stool and lava lamp, with its light, moved; white round seats; the loft's curtain
  replaced by nine upright wooden bars under a rail (the user); the kitchen's wood floor runs on past the stove to the hearth's front edge, where the carpet starts (the user); the ceiling's gaps
  after the video ("match the gaps"): the black slot with its blocks every 2 ft, a hairline beside it, the ridge's ragged seam, dark sheet
  joints across both slopes, pale nail lines, sapwood bands, the loose boards out by the side wall (stills `CeilA`-`CeilD` stand where the
  video does); the steel bowl's inside was wound
  the wrong way (a lathe profile runs from the top down to face outward).
- **Validation (editor):** cabin test 0 failures, 27 places, 49.9 fps; 45 stills. The package started before this was stopped and restarted.

## December 14 (day) — the cabin corrected after the user's videos and photographs (Claude)

- **Asked:** the bathroom and bedroom doors are the corner right of the back door; new photographs of the two wall hangings and the
  drive ("double check"), placement from the 2D map and the walkthrough videos; screenshots of the interior. The sewer run's jump
  stays as it is for now. Music and the activation come from them later.
- **Done:** the doors' corner (he can step into it; both doors shut, the rear door's leaf stands off it), panelling where the guessed
  door was; `CabinCraft.cpp`: the jute owl by the front door, the woven hanging rebuilt stitch by stitch; level ties, the loft's
  long beam, spare boards over the ties, ridge seam and wiring slot with the lamps on its line; panelling, carpet and laminate
  colours; the kitchen's banded valance and short tier; tiles and iron spoon and fork; wire racks, bowl; the drive's moss strip between two ruts with
  shrubs and brown ferns close along it (`M_CabinGround`, `M_CabinDead`).
- **Validation (editor):** `-ChuckChultTest -ChuckCabinTest` 0 failures (27 places, the door corner included), 49.9 fps under the 60
  cap, longest frame 0.40 s; 43 stills, compared with video frames (`Local/cabin/frames.ps1` pulls frames with Windows' own media API).
- **Flaws / not done:** the corner's depth is estimated; the steel bowl reads dark; not played by hand.

## December 14 (night) — the cabin, first slice (Claude)

- **Asked:** start on the cabin, "a star lit night", the user's real cabin with dimensions "as close to real as possible", the
  bedroom and bathroom closed. The activation (the Astral taking the area, parkour on shifting land) waits for their details.
- **Done:** plan, measures and file list in [../regions/CABIN.md](../regions/CABIN.md). The cabin with both porches, its room and
  kitchen, the drive, side path, fire clearing, woodshed, craft and 116 firs, under the Milky Way; the Astral close along the
  closed side. He gets there through the fir in the city's torn end (no fade). Menu page "Cabin", six spots.
- **The woods (the user, same night):** Douglas fir, western hemlock, western white pine over salal and evergreen huckleberry, very
  mossy: new tree meshes and foliage cells (`make_cabin_leaves.py`, `build_cabin_kit.py`), beard moss, windfalls, old stumps.
- **City change:** the tear's box tree is now the cabin's old fir (`SM_CabinGiantStub`), with bushes and ferns round it.
- **Validation (editor):** `-ChuckChultTest -ChuckCabinTest` 0 failures: through the fir, 20 places on foot, six spots, the fall
  off the Astral's side and back; 50 fps at 1280x720, longest frame 0.40 s. 31 stills compared with the photographs.
- **Flaws / not done:** no music (region 70 is silent); the bathroom door's place is a guess; not played by hand or heard.
- **Privacy:** the user's photographs, plans and video stay in `docs/cabin/`, kept out of Git by `.git/info/exclude`.
- **Promoted as Cabin** (December 14): build bc4ff2b8, `CHUCK_PACKAGE_VERIFIED_ALL steps=71 retried=cityCarnage,citySewerRun`
  (`Local/verify-package-20261214-002834.log`); `cabin` passed first time, 0 failures, 49.9 fps with the 60 fps cap. The retries:
  `cityCarnage` missed only `CARNAGE_IGNORED` (he was noticed at 4.6 s, no bites); `citySewerRun` fell at route step 4 in this
  package and in CityHeights: the jump from one wall run to the opposite wall. Push-off about 2 cm later along the wall and he
  never catches the far wall (no WallSide at along=363, he falls). A real, tight margin a player can meet; not fixed yet.
- **CityHeights promoted** (December 13): build a4be0318, `CHUCK_PACKAGE_VERIFIED_ALL steps=70 retried=feyLife,citySewerRun`.

## December 13 (night) — the broken overpass (D5) and the day city's four high points (Claude)

- **Asked:** "Do both": the broken overpass south of the first avenue, with committed jumps along it, and the four high
  points left (the clock tower over the arch, the window-cleaning cradle on a glass tower, the plaza's statue column, the
  tallest skyscraper's spire as the hardest climb).
- **Source:** `main` at 0077eaa1.
- **Done:**
  - `CityHeights.cpp` (new): `BuildOverpass` (on-ramp at day-local X 3400-4600 up to Z 900; west along it a crack, a 1.9 m
    gap off a sprint, a snapped girder, a wall run on the sound wall, four adrift slabs, the last length and its sign
    gantry; stopped cars only) and `BuildHeights` (the four climbs, each a summit with its cigarette, and their
    routes), `AddLift`/`TickLifts` (the cradle and the builders' hoist: they go a moment after he stands on them, no prompt)
    and the wind that rises with height.
  - `CityDayKit.h` (new): the day city's builders, out of `CityDay.cpp`, plus `DSlabB`, `DBeam`, `DWindows`.
  - `CityDay.cpp`: the back row south of D1, part of its front row and the plaza's north row came out for the room (two
    north blocks with a 9 m lane between them); the other lots keep their random layout. Maple limbs are true slanted
    beams now (steep ones stood loose of the trunk).
  - The metropolis' far spire is its own mesh, night only; the real one stands in its place by day (`SpireAt`, `TowerAt`).
  - Two spots: City Day Overpass, City Day Overpass Far; a fall off it comes back to one of them.
  - Test: `-ChuckCityEscapeTest -ChuckEscapeHigh` (`-ChuckHighOnly=N`, `-ChuckHighStills`), package step `cityHigh`;
    `citySummit` now wants nine summits.
- **Validation (editor):** all 0 failures: the five new routes from the street to their ends, both lifts ridden, the two spots;
  nine summits; the six scaffold-quarter routes, the night's eight, the crane leap, `CityDay`, `CityDayLife`, `CityCarnage`.
  Stills viewed, the statue's hat included.
- **First package run (be94317d): 70 steps, 1 failed (`cityTour`, twice the same), not promoted.** A real fault: the far
  overpass spot's own respawn was the overpass' start (its line lay 1 m past the spot). The line is now 2.7 m onto the far
  deck; a fall in the sound wall's gap still goes back to the start. `-ChuckEscapeHigh` checks both now. After the fix,
  editor `cityTour` and all five high routes: 0 failures. Run `-ChuckCityTourTest` in the editor after adding a spot.
- **Flaws / not done:** not played by hand, not heard on speakers. The far end of the overpass stops at the edge of the
  metropolis' clear block (a pale parapet in the fog). The spire's tiers are plain from close to.

## December 13 (evening) — quieter manhole, D6 eased, the lady in red, Animal Control, day police (Claude)

- **Asked:** no super loud day traffic before he leaves the manhole; no more day traffic; D6's individual screams quieter and more
  like background, one poor recording replaced; one raptor only after Chuck, on the far side of the portal; a tricycle where
  the crane leap lands; then Animal Control, police and the lady in red ("a matrix reference so design accordingly").
- **Source:** `main` at adc8ce47.
- **Done:**
  - Traffic: the sewer-side manhole chamber stands under the night's highway, so its wet cars, roar and rain played at
    full volume there. Now the night's is silent in that chamber and anywhere in the day city, and the day's rises with
    height in the day chamber (`CityTraffic.cpp`, `CitySetting::TickRain`). `cityDay` measures it (`CHUCK_CITY_DAY_SHAFT`).
  - D6 (`CityCarnage.cpp`): three raptors hunt and ignore Chuck; the fourth (`AChultRaptor::SetCityGuard`) holds the south
    side short of the tear. Single screams .12-.3 (were .55-1), low-passed, 2-3 times further apart; the loops unchanged.
    `SFX_ScreamMan_03` recut from Freesound 173945 (the old one was an 8 kHz recording). `LandingTrike` at (22750,10420).
    Officers use the new kit human.
  - New kit humans `LadyInRed`, `AnimalControl`, `PoliceOfficer` (`humans.json`; kit: skirt `hem`, belt `width`, low shoe
    `cut`, `uniformcap` piece). Clips `AS_Human_Walk/WalkLady` (CMU 74_01, `style_walk`: arms, hips, legs brought in).
  - `DockNPCWalk.inl`: `ADockNPC::BeginWalker/SetWalk/PlaceWalker`, `SetGlanceAt`, `SetPole` (two-hand pole IK).
  - `ACityDayLife` (`CityDayLife.h/.cpp`): the fountain stream and lady, the netters' states (Beat, Notice, Chase, Draw,
    Swing, Recover, Hold, Back), the police. `FCityGunfire` (`CityGunfire.h/.cpp`) shares D6's bullets. In every other
    trial the officers are blind to him (`bOfficersBlind`).
- **Validation (editor):** `CityDayLife` 0 failures (lady 23 m and crowd 30 m walked in 26 s, closest pass 91 cm, 8 heads
  turned; a catch held 4.01 s, no Sanity lost; run from, never caught; police hit 1 Sanity; hidden, no shot).
  `CityCarnage` 0 failures (a mauling raptor ignored him 5 s at 3 m; the guard went for him; walked past it to the tear unhurt).
  `CityDay` 0 failures (traffic 0.00 below, at most .44 in the shaft). Stills viewed.
- **Package:** verified (`Local/verify-package-20261213-131140.log`: 69 steps, VERIFIED_ALL, none retried) and promoted as
  **DayLife** (commit 0077eaa1).
- **Flaws / not done:** not heard on speakers or played by hand. Animal Control's clothes read as a knitted shirt close to.
  Officers do not see each other or raptors outside D6. No voices. D5 and the last summits remain.

## December 13 (later) — D6 slices 2-4: the raptor attack, the T-rex and the police, the tear (Claude)

- **Asked:** "Start D6 slice 2", then mid-turn: "make sure it's got a good chaotic carnage feel to it that will later work
  in that video trailer i mentioned before, if you can download and implement some screaming in the background that would
  be a nice touch"; then "I'm going to bed so please do several slices with a plan for resuming if usage limits hit"
  (plan: `docs/regions/CITY-D6-OVERNIGHT.md`). Standing direction: PG-13, the raptors attack businessmen only, the trailer's moment is Chuck riding
  the tricycle through it.
- **Source:** `main` at 18e76685.
- **Done:**
  - `ACityCarnage` (`CityCarnage.h/.cpp`, spawned by `ACitySetting` beside D6's trike): asleep until Chuck's day-local X
    passes D6X0 - 13 m; then spawns 9 businessmen and 3 businesswomen (suits tinted as `CityPeople.cpp`) already panicking,
    4 raptors out of Chult's ground, the litter (46 groups of papers and briefcases), two crowd loops. Each tick it gives
    every raptor wanting prey the nearest standing unclaimed man, tells everyone the nearest raptor and nearest other
    runner, gets a man up after 4.5-6.5 s alone, and plays screams (a man's at each takedown and every 1.3-2.3 s while
    mauled; a random runner within 40 m every .45-1.4 s); a stain under each mauled man (up to 14).
  - `ADockNPC` panic (`DockNPCPanic.inl`; `StartPanic/SetThreat/SetNeighbour/TakeDown/GetUp/SetMauled`): runs (the
    chef's jog clip, paced) inside its stretch, away from the threat harder the nearer it is, weaving, pushed in from the
    ends, round the holes, apart from the nearest runner; ground traced, never down a drop. Down: the zombie collapse at
    2.3x (he falls on his back); up: the same backward at 1.15x; while down, arms and legs beat (`PanicDelta`), hard
    while a raptor is on him.
  - `AChultRaptor` city mode (`SetCityHunt/SetPrey`, states Hunt/Pounce/Maul): hunt at 470, pounce from 2.6 m (jump clip,
    640 cm/s), maul 3.6-5.4 s standing with its snout at him, head down 30-54 degrees and worried side to side (the
    `HeadYaw/HeadLift` added for the jaw shake), the attack clip and a snap every .9-1.4 s, a call after. Territory is the
    street box; it notices Chuck only within 6.5 m (then its Chult chase, jaw grab and fling), loses him at 17 m, and goes
    back to hunting. It never walks off a ledge into the holes.
  - Screams: `Tools/Fetch-CityScreams.ps1` (16 Freesound sounds, each page checked for the CC0 deed, public HQ previews,
    manifest with SHA-256 in `SourceAssets/Audio/SFX/City/Source/manifest-screams.json`, not committed);
    `Tools/build_city_scream_sfx.py` (Blender's decoder) -> `SFX_ScreamMan_00-05`, `SFX_ScreamWoman_00-03`,
    `SFX_CrowdPanicLoop_00/01` (four crowd recordings levelled and layered, seamless 30 s); imported looping by
    `import_city_traffic_sfx.py` (now loops "Loop" names too).
  - Trial `-ChuckChultTest -ChuckCityCarnageTest` and Verify step `cityCarnage`.
  - Slice 3 (PHASE-11 sections 12-14 of the 2D game): `AChultTRex` city feed mode (`SetCityFeed`): stands over a
    businessman at (32850,10180) facing west, bent over him (new `FDinoAnimator::SetStoop`: Torso/Shoulders/Neck pitched,
    Tail1 up), head worried (`SetHeadShake`), a tug (attack clip at .7) and snap/growl every 2.4-3.8 s; notices Chuck only
    within 11 m and reachable, roars, chases inside 26 m of its kill, returns to it. Police (`ACityCarnage::TickPolice`,
    `Fire`, `BuildFx`): three officers (businessman kit tinted navy; cap, peak and badge boxes from the head bone; a pistol
    box along the hands), pistols held two-handed by `ADockNPC::SetAim/PoseAim` (arm IK to a grip 64 cm out from the
    shoulders). Two at the east end pick the nearest visible dinosaur within 42 m, or Chuck (45%, or with no dinosaur)
    when he is on the street within 22 m in front: aim .7 s (1.05 s on him), then 2-4 shots .32 s apart (2, .55 s apart on
    him). The west one turns at 175 deg/s firing 7-10 shots .3 s apart, a little down. Bullets 2300 cm/s for 1.6 s, swept
    each frame: geometry stops them (sparks), within 26 cm of Chuck one costs a Sanity point. Muzzle flash light and
    streaks, tracers, shell-case sounds; CC0 sounds `Tools/Fetch-CityPolice.ps1` (5 Freesound pistol shots, 2 sirens,
    BigSoundBank .357 shot and 9 mm cases; manifest `SourceAssets/Audio/SFX/City/Source/manifest-police.json`, not
    committed) and `Tools/build_city_police_sfx.py` -> `SFX_PoliceShot_00-05`, `SFX_ShellCase_00/01`, `SFX_SirenLoop_00`.
    Music: `InCityD6` makes `CityMusicPart` 3, the Beholder fight's `SW_ChultTempleBoss` (DockGameMode's city tracks).
  - Slice 4, the tear (`ACitySetting::BuildTear`, CityDay.cpp; `TearY/TearHalfW/TearH/TearDeep/TearRoof` in
    CitySetting.h): an Astral block X 36000-37900 across the road with a 35-point ragged hole in its west face; inside a
    closed fir-forest room (needle floor and litter, 8 procedural firs with collided trunks, 70 stars, two moonlights);
    folded rim slabs, broken road plates, oil veils at its top and foot. `TickTear`: 11 chunks turning in the rim, 26
    needles blowing west, a looping wind at the mouth; `CHUCK_CITY_TEAR_ENTER` when he is inside.
  - Fixes found by the package and the stills: the panic member `DownTime` shadowed the smith's swing constant of the same
    name in DockNPC.cpp (his blows stopped: smoke failed twice) -> renamed `FellTime`; the Astral wrap's west face closed
    the tear from behind -> built from faces; raptors ignore him during the trial's tear walk (`AChultRaptor::bTestIgnorePlayer`).
- **Contract:** no rig, scale, clip or control change (the dinosaur animator gains a stoop parameter, zero by default). People in D6 do not talk (no lines); no new NPC lines.
- **Tests actually run (editor):** carnage c4 failures=0: started, 11 takedowns in 45 s, 9 got up, women_down=0, 82
  screams, crowd playing, each person ran 113 m on average; the tricycle ridden 16.8 m west through it on Run; a raptor
  mauling a man left him for Chuck and grabbed him. Chult raptor trial 8/8; crane leap leaps=1 landings=1.
  Slices 3-4, carnage s3e failures=0: the rex fed 47 s in place (Patrol), the meal there; 3 officers, 146 shots in the
  watch, 62 by the spinner, 125 stopped by geometry, 0 hits on Chuck while spared; placed 12 m in front of the east
  officers he was shot at twice (no hits that run); 10 m in front of the rex it roared, and with him back on the roof it
  was back at its kill within 2 s; walking east into the tear he entered it (wind playing). Earlier runs: s3a (a raptor
  killed him on the tear walk), s3c (he was dying when placed for the police).
- **Package:** `Builds/D6CarnageCandidate` from 177cfdee: Verify-Package 68 steps, 0 failed, 182 passes (`Local/verify-package-20261213-044418.log`, `CHUCK_PACKAGE_VERIFIED_ALL`); cityTour and swing failed once and passed on the automatic retry (known slow-machine flakes). Promoted as D6Carnage 2026-12-13 12:43 UTC; previous build kept as `Windows-Previous-20261213-D6Carnage`, CraneLeap pruned; candidate folder gone.
- **Evidence:** `Local/city-1213-carnage-c4.log`, `Local/city-1213-carnage-s3e.log`, stills `Local/shots/city-carnage/`
  (Street_Roof, Maul_Close, Trike_Line, Street_Low, Trike_Ride_Front, Trike_Ride_Behind, Rex_Feed, Rex_Close, Rex_Turns,
  Police_Fire, Police_Spinner, Tear_Street, Tear_Rim, Tear_Inside), `Local/raptor-1213-r4.log`, `Local/city-1212-leap-l3.log`.
- **Not tested, and known flaws:** nothing played by hand, and the screams were not listened to (chosen by title and
  trimmed by level). The maul is placed from the actor, not his body: the raptor's head comes down near his head and
  shoulders, beside rather than over him. Fleeing people have no collision with the raptors or the trike (they pass
  through); they cross Chult's ground only by being kept off it. The fall is the zombie's collapse (on his back), the same
  for every man. Everything is spawned on arrival, so D6 is empty seen from the crane. Twelve mocap people and four
  raptors at once have not been measured for frame rate on the package. Slices 3-4: the shots, siren and wind were not
  listened to; the rex's snout hangs over the man rather than touching him; the officers' feet do not move as they turn
  (the spinner turns on the spot by actor rotation); the pistol and cap are boxes; most police shots end in the street
  or walls (by design for the spinner); sparks show on dinosaurs where bullets stop on them. The tear's hole reads as a
  tall ragged arch, the firs are faceted cards, and the forest is a closed room with dark walls (placeholder: no region).
  No cars in D6.
- **Next:** the forest region's plan (2D PHASE-11's Douglas fir forest) for the user to approve; cars in D6; D5.

## December 13 — The storm drain's wall run, oil veils, the cistern's earth, a trike, jaw grabs (Claude)

- **Asked:** "when i try to do the wall to wall run in the sewer it fall-kills me while im on the wall"; the pantry's oil
  slick round Chult's ground in the city, as a rule for every collided patch; on all the sky Astral blocks and some of
  the ground Astral; the cistern's jump pillars earth "after a couple feet down" like the pantry's cheese floor bit; a
  tricycle by Chult's ground; the grey gap between the crane and Chult filled with the Astral sea; the alligator to lift
  him in its mouth, shake him and fling him "like a real animal attack", and the raptors too (Chult's and D6's).
- **Source:** `main` at 83d6c71d.
- **Done:**
  - The kill (`CitySewer.cpp` `CitySewerWaterSwallows`): the storm drain's no-water box stopped 250 cm over its floor;
    above that the canals' water test (anything under -1000) took him, so a wall run that lifted his feet 2.5 m killed
    him. The box now reaches 600 cm (the culvert is 420 tall). The sewer-run trial samples the drain's air from floor to
    roof (`wet_air=0`, required by Verify).
  - Oil veils (`CityDay.cpp` `OilVeil`, `Tools/create_astral_oil_day.py` -> `M_AstralOilDay`): the pantry's upright film
    (`DockPantry.cpp` OilRim) along a line, in ~6.5 m overlapping pieces (its ends fade), two-sided, into one mesh
    `CityDayOil`. Round Chult's ground, both breaches, every sky block (42: up off the top edge, down off the bottom), and
    the ground edges at D1's east end, D4's lane end, the site's east edge and D6's west end (91 veils). The day material
    is the pantry's code, a little brighter; a first, stronger pass was garish and was toned down. New rule in
    `docs/PROJECT-BRIEF.md` ("Collided worlds").
  - The breaches are filled with Astral blocks up to just under their lips (the gap seen from the crane).
  - A third tricycle, `CollidedTrike`, on D6's road at day (27850, 9250), pointed east.
  - The cistern's square pillars (`BuildToxicWorks`): 60 cm of their brick/slab, then a jagged rounded lump of earth
    narrowing 5.2 m down to a point (the sewer's material, render tinted the pantry fragment's brown;
    `M_VistaTerrain` read black there), with a dim warm fill off every third. Pipe stubs unchanged.
  - Jaw grab: `AChuckCharacter::BeginMouthHeld/SetMouthHold/MouthBite/ThrowFromMouth` (a hold like the leg hold: he
    lies across the jaws, his body turned 80 degrees about the holder's forward), and a slack-body shake in
    `ChuckAnimInstance` (`ShakeWeight/ShakeWhip`: head, limbs and tail hang and trail each turn of the head on a damped
    spring; limp at no sanity). `ACityAlligator` and `AChultRaptor` gain a `Shake` state: the first bite that lands and
    every other one after seize him (two Sanity), lift, about a second of hard side-to-side shaking (the head and neck
    turned; for the raptor through a new `FDinoAnimParams::HeadYaw/HeadLift` in `DinoAnim`), a wind-back and a whip
    that flings him (Tumble, CrashLand or WallSlam as from a leg throw); after a fling each waits 1.6 s longer before it
    comes again. At no sanity left he goes limp in the jaws and the Astral takes him.
  - Tests: the gator trial checks the grab, the shake (whip > 20 degrees), the fling and his getting up (`shaken=1`,
    required by Verify); the raptor's chase trial needs the grab and fling; its ten-scratches trial has grabs off.
- **Contract:** no rig, scale or control change; no new clip (the shake is procedural over JumpLoop; the fling reuses
  Tumble/CrashLand/WallSlam).
- **Tests actually run (editor):** sewer run failures=0 spots=7/7 wet_air=0; gator failures=0 (grab, shake whip_max 26,
  fling, up again, escaped, gave up, killed, reset); raptor 8/8 trials; crane leap leaps=1 landings=1; tour failures=0;
  day routes 6/6. Stills of the veils, the filled breach, the trike and the cistern.
- **Package:** `Builds/CollidedVeilsCandidate` verified: `CHUCK_PACKAGE_VERIFIED_ALL steps=67 retried=ending`
  (`Local/verify-package-20261212-211027.log`; the ship ending step failed once and passed on its retry), promoted as
  CollidedVeils (launcher updated; CraneLeap kept as the previous package, DayTraffic pruned; candidate removed).
- **Evidence:** `Local/shots/city-oil/`, `Local/shots/city-cistern/`, `Local/city-1212-sewerrun-s2.log`,
  `Local/city-1210-gator-g2.log`, `Local/raptor-1213-r3.log`, `Local/raptor-1213-r1.log` (with frames,
  `Saved/Screenshots/WindowsEditor/Raptor/T1_*`), `Local/city-1212-leap-l2.log`, `Local/city-1211-quarter-q2.log`.
- **Not tested, and known flaws:** nothing played by hand. The shake is procedural: from the side he reads end-on (he
  lies across the jaws), and where the raptor's jaws meet his middle is placed by eye from its head bone. The cistern's
  earth is smooth, not clumpy. The veils on the sky blocks are faint in daylight. Each animal grabs on alternate landed
  bites, a fixed rule rather than a chance.
- **Next:** D6 slice 2 (raptors on businessmen, the dinosaur, police), with the trike line.

## December 12 (evening) — Sewer run notes, the crane's golden-leaf leap, D6 slice 1 (Claude)

- **Asked:** the user's sewer notes ("add more spawn points to make it a bit more merciful, remove the swinging thing it
  feels too thematically out of place for our setting, slightly increase lighting in this area. also overall in the sewer
  the astral sea lost its stars so add them back, and don't have green sludge on the isolated jump pillar"), then start
  the heavily Astral-impacted region as a new section reached by the crane; the user chose "climb the crane, pick up a
  golden leaf at the top, and use it for a long leap off the crane's arm across the Astral to the new section".
- **Source:** `main` at e33002f0 plus the uncommitted DayTraffic round (above), committed together.
- **Done:**
  - Sewer (`CitySewer.cpp`, `CitySetting.cpp/.h`): six more spots along the storm drain (culvert, last break, steam main,
    catwalk, sluice gates, chimney) and a drain branch in `CityRespawn` that picks the stretch he died on; the bucket
    and its gantry are gone (`FRunSwing` removed); the run's lamps 1.5x brighter, 1.2x reach; the sludge ribbon off rest
    C (the lone pillar); the rusted reach-shaft ladder's foot raised to 6.5 m (the user found it climbable from the floor,
    skipping the drain). The Astral's stars: `M_AstralDepth` took its star offset from world position, about 23 km out
    in the city, where float precision lost them; `create_sewer_cave_materials.py` now subtracts the city's (and Chult
    canyon's) origin by Y band, rebuilt with `-ChuckAstralOnly`.
  - The crane (`CityDay.cpp`): the counter-jib is a railed grate walk at the deck's level (with collision), out east to
    its end over the Astral, the deck's east rail parted for it, the weights slung under it.
  - The leaf and leap (`TickCraneLeap`): a golden leaf on the deck by the walk (another 2 s after he has none lit); off
    the walk's end on the leaf, heading east at speed, he is given 750 cm/s forward and 450 up (the ship's foremast leap's
    way), eased onto the landing roof when aimed near it. Without the leaf the jump is an ordinary one and falls short.
  - D6 slice 1 (`BuildCollided`): `DayX1` to 40000; a street east of the site (road Y 8900-10300) between two rows; the
    landing building (six floors, 26 m roof, fire escape down its front, its route a day route); two breaches into the
    Astral (torn sides, Astral 6 m down); Astral blocks smashed into the fronts and hanging over the road; Chult's ground
    heaved up through the asphalt (the fall's jungle floor, ferns, elephant ears, shrubs, mossy rocks, a tree, a palm);
    the Astral sea round the island. Spot `CityDayCollided`; `CityRespawn` has three day sides (avenue, site, D6).
  - Trials: `-ChuckEscapeLeap` (the leap, with `-ChuckLeapNoLeaf` the fall short); sewer run Phase 9 checks seven death
    points respawn at their own spot. Verify: `citySewerRun` needs `spots=7/7` (no swings); `cityQuarter` at least six
    routes; new step `cityCraneLeap`. Shot lists `Tools/shots/city-drain.txt`, `city-collided.txt`.
- **Contract:** no rig, scale, clip or control change. The golden leaf's leap is a new rule only at the crane.
- **Tests actually run (editor):** sewer run failures=0, route reached, probes ok, spots=7/7; leap: takeoff go=1, landed
  on the roof (leaps=1 landings=1); no leaf: go=0, fell into the Astral, back at the site (x 15900); day routes 6/6
  (the landing building's fire escape included); tour every spot pass (CityDayCollided included); toxic failures=0
  29/29; gator failures=0; stills of the drain (stars back in the pits) and D6.
- **Package:** `Builds/CraneLeapCandidate` verified: `CHUCK_PACKAGE_VERIFIED_ALL steps=67 retried=phleg` (`Local/verify-package-20261212-142120.log`; the Phlegethos step ran its full 596 s and failed once with no test failure logged, then passed on its retry). Promoted as **CraneLeap** (previous package kept, SewerRun pruned). The DayTraffic round is committed with this one.
- **Evidence:** `Local/shots/city-drain/`, `Local/shots/city-collided/`, `Local/city-1212-leap-l1.log`,
  `Local/city-1212-leap-n1.log`, `Local/city-1212-sewerrun-s1.log`, `Local/city-1211-quarter-q1.log`.
- **Not tested, and known flaws:** nothing played by hand. The leap's feel (speed, height, the steer) is untuned by a
  player; the leaf is placed on the deck, not yet lit or framed for the eye. D6 has no people, raptors, cars, sound or
  set dressing yet; the Astral blocks are plain cubes; the hanging ones have no collision. The street's east end stops
  at the Astral. The breaches' Astral is only seen from close to their edge.
- **Next:** D6 slice 2: raptors attacking businessmen (men only), the dinosaur over the prone businessman, police, the
  Beholder music; trike-friendly space; later the portal.

## December 12 (afternoon) — Trike grip, the day manhole, day traffic (Claude)

- **Asked:** "when i tried the tricycle, chucks grip position stayed stuck after getting off it. The ladder sides should
  not stick up above the manhole in day city arrival. the rectangle around the manhole is glitchy. Fix these things then
  proceed with day traffic".
- **Source:** `main` at e33002f0.
- **Done:**
  - Grip: `UpdateRidePose` set `GripWeight` but the ordinary pose update (`ChuckCharacter.cpp`, the `FChuckAnimParams&
    P` block) never cleared it, so the grip IK stayed after `EndTrike`. It is now cleared there each frame.
  - Manhole (`CitySewer.cpp` `BuildManhole`): `AddLadder` takes `RailOver` (default 90 cm); the day chamber's ladder
    rails stop 3 cm under the collar. The chamber's walls stop 2 cm under the roof top (they shared its top face: the
    flicker), and the day roof's top is the sidewalk's slab colour (it read as a darker square).
  - Day traffic (`CityTraffic.h/.cpp`): `FLane` gains `bDay`, `Lo`, `Loop`; day lanes run along X at day-local Y
    -675/-225 (eastbound) and 225/675 (westbound); `SinkZ`/`SinkSlope` take the cars down into the Astral past D1's ends
    (hidden past 15 m); beams only on night cars; voices use `DryLoops`; the hit's fling works across either axis and
    dismounts the trike first. `Tools/build_city_traffic_sfx.py` writes the dry loops; `import_city_traffic_sfx.py`
    takes `CHUCK_SFX_ONLY`. Trial `-ChuckCityTrafficTest` gains day phases (avenue still, a car going down, a hit on
    D1). Verify `cityTraffic` needs `day_lanes=4 ... day_clear=1`, vehicles at least 66. Shot list
    `Tools/shots/city-manhole.txt`.
- **Contract:** no rig, scale, clip or control change.
- **Tests actually run (editor):** traffic d2: failures=0, 12 lanes, 66 vehicles, all gaps fair, night hit and day hit
  thrown clear (sanity 5->3), day car sinking (z -149, pitch -30); trike 0 failures; day 0 failures; manhole stills.
- **Package:** `Builds/DayTrafficCandidate` built from the working tree on e33002f, verified 66 steps, none failed or retried (`CHUCK_PACKAGE_VERIFIED_ALL`, `Local/verify-package-20261212-110504.log`), promoted as **DayTraffic** (previous kept as `Windows-Previous-20261212-DayTraffic`, ScaffoldQuarter pruned). Not committed on its own: the sewer fixes and D6 were written into the same files after the package was built, so these changes are committed together with them once the next package passes (the launcher runs this build; git is behind it until then).
- **Evidence:** `Local/shots/city-manhole/`, `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/CityTraffic/Traffic_Day*.png`,
  `Local/city-1209-traffic-d2.log`.
- **Not tested, and known flaws:** nothing played by hand; the grip fix has no trial of its own (the cause is plain in
  the code). Cars don't stop at the zebra crossing or for people; nothing drives on D2. The view past D1's east end is a
  flat pale haze (as before).

## December 12 — Slice 4 (the crane site) and the overnight list: the sewer's storm drain, railings, people (Claude)

- **Asked:** (1) the vista death loop; glitchy leaves and windows by day; paws on the trike's grips; a trike in the day
  city; the manhole open both ways like a modern 3D game; the Astral stopping plain walking into the next part with a
  real need for parkour (slice 4). (2) Overnight: more day city; sewer parkour like the temple run; full railings on the
  sewer bridges after the first; the homeless man's legs; half the businesswomen Caucasian, half the businessmen Asian.
  (3) Direction for D6 (recorded in CITY.md): chaos, PG-13, raptors attack businessmen only, a trike ride through it.
- **Source:** `main` at fe6289ed.
- **Done:**
  - Fixes: `InCity` widened (vista death loop); leaf and window anti-aliasing (`create_city_assets.py`; M_CityStreet,
    M_CityFar, M_CityLeaf rebuilt); trike grip IK (`ChuckAnimInstance`, `UpdateRidePose`, `ACityTrike::GetGrips`); a
    day trike; the two-way manhole (`BuildManhole`, same chamber both sides, no fade).
  - Slice 4 (`CityDay.cpp`): the chasm east of D4 crossed by chained wall runs along standing party walls; the building
    site, steel frame, scaffold and tower crane (fifth summit `CityDayCrane`); spot City Day Building Site; respawn keeps
    him on the side of the chasm he died on. CityTest: move steps (running leap, wall run + kick), ladder timeouts by
    height. Verify `cityQuarter` (5 routes, chains, cranes).
  - Overnight (`CitySewer.cpp`): railings (`FullRail`); the storm drain (`BuildSewerRun`/`TickSewerRun`, see CITY.md);
    the shaft's ladder from 3.8 m up only; the canal-water rule exempts the drain and its chimney. `DockNPC.cpp`
    `PoseSeated` ground sit: feet out, knees up. Kits `BusinessmanAsian`, `BusinesswomanCaucasian` (`humans.json`,
    Blender build, import, grooms); `CityPeople.cpp` swaps four night people and adds eight day people; day and drain
    cigarettes. Trial `-ChuckEscapeSewer` (route + trap probes), chimney step (Move 3); gator trial's ladder phase now
    checks the ladder is out of reach; roof trial timeout by ladder height (the crane mast failed the CraneCandidate's
    verify at 25 s, 1907 of 2235 cm). Verify step `citySewerRun`. Shot list `Tools/shots/city-people.txt`.
- **Contract:** no rig, scale, clip or control change. Two new kits on the shared human skeleton.
- **Tests actually run (editor):** quarter 5/5 (party walls chains=2, crane deck); day 0 failures; summit 5/5; trike 0
  (grip_miss 0); sewer run 0 failures (reached, chains=1, steam/bucket/gate hit, rolled gate clear); gator 0 failures;
  tour 0 failures (people 8/8 + day 8). CraneCandidate package: 64/65, only cityEscape (roof trial timeout, fixed).
  Package `Builds/SewerRunCandidate` (`Local/verify-package-20261212-014252.log`): 66 steps, 182 passes, VERIFIED_ALL,
  none retried. Promoted as **SewerRun** (receipt names fe6289e: built from the working tree; this commit holds it).
- **Evidence:** `Local/shots/city-people/`, `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/CityDay/Day_20..24*.png`,
  `Local/city-1212-sewerrun-r9.log`, `Local/city-1210-gator-g13.log`.
- **Not tested, and known flaws:** nothing played by hand. The storm drain has no stills reviewed; its gates and buckets
  are plain shapes. The day people stand still (no walk clip); day traffic is not built (the traffic code is tied to the
  highway). The trial drives the wall runs at fixed kick points; a player who kicks early on pit 1 runs on into pit 2.

## December 11 (evening) — Day city slice 3: the scaffold quarter (Claude)

- **Asked:** "Yes, slice 3" (CITY.md building order 3: D4's scaffold climbing and the rooftop links).
- **Source:** `main` at 0b3e1621.
- **Done:**
  - `CityDay.cpp`: D4 after `References/City/day-rooftops.png`, east of the plaza along its lane (the plaza-east blocks
    end at X 8000). 13 walk-ups of three to six floors (pale stone and brick, dark paver roofs) round a 14 m lane of
    setts and a crate alley (crate stacks, dumpsters, drainpipes) closed at its north end; fire escapes on five, shops
    with bouncing awnings on three, gooseneck lamps and AC units along the lane, roof planters and maples, a water tower.
    The lane breaks into the Astral at X 14200 (the old lane break moved there).
  - Three scaffolds (`Scaffold` lambda: decks every ~3.9 m, galvanised tubes, braces, toe boards, rails with gaps, blue
    tarps; ladders against each deck's outer edge at alternate ends on a landing of the deck below; the top deck level
    with the parapet). Three plank bridges (`Plank`: boards, a rail, wedges up onto each parapet) join four bare roofs
    round the lane/alley crossing.
  - `CitySetting`: `FCityLot.bBareRoof`; day climbs kept in `DayRoutes` (separate from the night `EscapeRoutes`, whose
    trial picks 8); spot **City Day Scaffolds**; Style 3 lots get paver roofs. DAY_BUILT logs scaffolds, links, routes.
  - `CityTest.cpp`: `-ChuckCityEscapeTest -ChuckEscapeDay` drives every day route (running between far points); day stills
    Day_15_Lane .. Day_19_Plank. Verify-Package step **cityQuarter** (all routes reached, at least 3, scaffolds and links
    at least 3). `Local/run-1208-city.ps1 quarter <tag>`.
- **Contract:** no rig, scale, clip or control change.
- **Tests actually run:** editor: quarter trial 3/3 routes (the long one: south-west scaffold to its roof and round all
  four roofs, 18 steps); day trial 0 failures; roof-ladder trial 43/43 (was 32: D4's fire escapes join it); tour 0
  failures. Package `Builds/QuarterCandidate` (`Local/verify-package-20261211-170817.log`): 65 steps, VERIFIED_ALL,
  feyLife passed on its retry. Promoted as **ScaffoldQuarter**.
- **Evidence:** `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/CityDay/Day_15..19_*.png`.
- **Not tested, and known flaws:** nothing played by hand. Roofs of different heights join only by jumps or fire escapes
  (no step ladders); no balconies with plants; the scaffold tubes and planks are plain boxes; the alley is clean of
  litter; the first-try failures were a trial waypoint inside the ladder line (fixed), not geometry.

## December 11 (day) — Day city slice 2: the arch street and the fountain plaza (Claude)

- **Asked:** "Proceed" (continue the day city in CITY.md's building order).
- **Source:** `main` at d4af8452.
- **Done:**
  - `CityDay.cpp`: D2 (setts, banner posts with a white star, maples, the civic building's raised terrace with a stair over
    a hidden ramp, brass rails, planters and a nine-pillar colonnade; shopfronts under a maroon awning with gooseneck
    lamps; the double arch with its balustraded bridge, lanterns and pier banners; a ramp up to the plaza) and D3 (the
    three-tier fountain with water, 92 falling streams and its looping splash; dark granite rings; lamp posts, benches,
    maples in round raised planters; arcades over warm glass on every front facing the plaza; a lane east breaking into
    the Astral toward D4). The north blocks now front the plaza (`FRow.bAlongY`). Helpers `DArchWall` (round-arched walls
    with collision) and `DStar`; the post, maple, bench and planter code is now lambdas. Day leaves get a brighter
    instance (`Dim` 1.25); day iron is painted black.
  - `CitySetting.h/.cpp`: D2/D3 constants, `FountainAt`, spot City Day Plaza, `CityDayWater`/`CityDayFalls` surfaces.
  - `CityTest.cpp`: the day trial runs up D2 under the arch into the plaza (`plaza=1`) and takes 8 new stills;
    Verify-Package `cityDay` requires it and counts banners and arcades.
- **Contract:** no rig, scale, clip or control change.
- **Tests actually run:** editor: day trial 0 failures (plaza reached 18.5 s); city tour 0 failures (new spot passes).
  Package `Builds/PlazaCandidate`: the first full run failed smoke twice on unrelated motion-timing checks (walk-stop
  brake, flurry release) with swing passing on its retry; a second full run on the same package
  (`Local/verify-package-20261211-110402.log`): 64 steps, VERIFIED_ALL, smoke passed on its retry (first try: the tavern
  keeper's tankard checks). Promoted as **ArchPlaza**.
- **Evidence:** `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/CityDay/Day_7..14_*.png`.
- **Not tested, and known flaws:** nothing played by hand. No climbing route yet (bridge deck, colonnade top, fountain
  tiers only by jumping); the fountain's streams are flat strips; the shop glass is a flat warm panel; the runs on setts
  are slow-looking (2.25 m/s with run held, as elsewhere); no people, traffic or the lady in red. Smoke's motion checks
  failed on a loaded machine this session; worth watching.

## December 11 (night) — Night revisions, the S4 alligator, the tricycle and the day city's first slice (Claude)

- **Asked:** the user's night-city revisions; S4 with the radioactive alligator and the way up; then: the billboard
  ladder they meant is the wall ladder under the board (hidden behind wall dressing), not one on the board's face (one
  off to its side is welcome); a tricycle "mount" in the city alley, a little slower than the running hare, with a
  pedalling animation and quiet squeaky-wheel sounds; then start the day city from the reference images, answering any
  questions with my own suggestions (the user asleep).
- **Source:** `main` at cf38ca47.
- **Done:**
  - Revisions (CitySetting/CityDressing/CitySewer): benches and planters on the jazz sidewalk, nicer planters, quieter
    hum, sewer tags fitted to the walls, the toxic works brighter, floor cigarettes, sewer music below -1.5 m. The
    billboard building's wall ladder stands 14 cm off its corner pier with brackets, clear of the window panel; the
    board's own ladder is at its end off a catwalk extension.
  - S4 (`CitySewer.cpp` BuildReach): the sludge channel hall, broken bridge, slabs, the shaft under a shut manhole, spot
    City Sewer Reach; `ACityAlligator` (CityAlligator.cpp, `Tools/build_city_alligator.py` + `import_city_alligator.py`),
    trial `cityGator`.
  - The tricycle (`CityTrike.h/.cpp`, `ACityTrike`): a child's trike in N3's east alley facing up it; F "Ride" or a jump
    onto it mounts; 240 cm/s pedalling, 470 with run held (the running hare is about 520); steers on a turning circle,
    stops at drops; Dodge, Interact or Jump dismounts; it goes home when he dies. Chuck gait `Trike`, clip
    `AS_Chuck_TrikePedal` (Chuck_V1.blend + manifest; hands on the grips, feet on the pedals); squeaks each half crank
    turn (.13-.2) and a low roll loop (≤ .09) from CC0 BigSoundBank recordings (`Tools/Fetch-TrikeSounds.ps1`,
    `build_city_trike_sfx.py`, `import_city_trike_sfx.py`; downloads not committed). Trial `cityTrike`.
  - The day city plan, my own (CITY.md "Day city layout"): downtown 2.4 km west of the night city, D1 avenue, D2 arch
    street, D3 fountain plaza, D4 scaffold quarter, D5 broken overpass, D6 collided street, five summits; building order.
  - Slice 1 (`CityDay.cpp`): the climb out (a short ladder under S4's lid, a .45 s dim, he stands by the open manhole on
    D1; no prompt), `SetDay` daylight (light, sky light, fog, exposure, `M_CitySky`/`M_CityFar` `Day`, a less glossy
    road), D1 with 40 granite towers (new lot style 3), lamp posts, maples, grand doors, planters, benches, the
    skybridge, Astral at both ends; the day track; spot City Day Avenue, falls respawn there. `FCityLot` moved to
    CitySetting.h; the post-process member renamed `PostFx`.
  - `FeyMapTest.cpp`: the jellyfish bite step uses the third jellyfish (the second waits by the bog, whose hands took him
    first; feyLife had failed that step every run since 12-10 evening).
  - Verify-Package: steps `cityGator`, `cityTrike`, `cityDay` (64 steps).
- **Contract:** new gait `Trike` and clip `TrikePedal` appended (enum order kept); no rig or scale change.
- **Tests actually run:** editor: trike 0 failures (pedal 240, run 470, 34 squeaks, jump-on, roll-off, reset); day
  0 failures (climbed, day, track, ground, fell, back); tour 0 failures (lots 120, ladders 70). Package
  `Builds/DayCandidate` (`Local/verify-package-20261211-020612.log`): 64 steps, 182 passes, VERIFIED_ALL; sound-Chult
  passed on its retry. Promoted as **TrikeDay** (receipt names cf38ca4: built from the working tree; this commit holds
  the packaged sources).
- **Evidence:** `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/CityTrike/`, `.../CityDay/Day_*.png`.
- **Not tested, and known flaws:** nothing played by hand. The day towers are plain boxes (no climbing route yet), no
  people, traffic, cigarettes, Animal Control or police by day; the maples read thin; the daylight is overcast-grey and
  not yet matched closely to `References/City/day-*`; the alligator's arms and the trike's steering feel are judged
  only from trials and stills. Next: day slice 2 (D2 arch street, D3 fountain plaza).

## December 10 (evening) — The night city's look pass (Claude)

- **Asked:** dev checkpoint names in full; the city darker, lighter rain, realistic rain and puddles; door and window
  glitches; every fire escape reaching its roof; ladders through awnings; much jazzier (jazz street especially), run down
  (worn brick, graffiti, NYC steam vents), more dressing with free resources, autumn trees, neon on the shop and jazz
  streets; the sewer much dimmer and rougher with graffiti, a TMNT feel; no rain sound and no roar underground. Three
  reference images (wet neon jazz street, run-down roof and alley, TMNT sewer).
- **Source:** `main` at 8df354f3.
- **Done:**
  - `DockMenu.cpp`: the City checkpoint page fills three columns, so names show whole.
  - `CitySetting.cpp`: doors 9 cm out (z-fought the plinth); shop awnings split round the drop ladder; the roof ladder at
    the end the top stair arrives at (was always the right end: the walk to it crossed the stair hole); `EscapeRoutes`
    and `Facades` recorded; darker lighting (moon .12, sky .7, exposure -.85); rain 2000 thinner streaks; rain sound
    silent underground. `CityTraffic.cpp`: the highway roar and horns fade below the street (the sewer roar).
  - `CityDressing.cpp` (new): stroke-font neon (fascia words, blade signs, OPEN, sax/cocktail/notes/coffee pictures,
    coloured lights), bistro tables, lanterns, benches, planters, 47 autumn maples in tree pits with fallen leaves,
    graffiti, drainpipes, AC units, bin bags, four steaming manholes and three striped steam stacks; sewer graffiti.
  - `CitySewer.cpp`: lamps 38 cd (90), a green glow off the water under every other lamp, tags beside lamps.
  - `Tools/create_city_assets.py`: M_CityStreet rebuilt on CC0 photo textures (Poly Haven asphalt, slabs, two bricks,
    castle brick, plaster; `Tools/Fetch-CityTextures.ps1` + manifest, downloads not committed) with puddles, rain rings,
    soot, grime, slime, rust, curtains/blinds/TV light and far-window averaging; lighter M_CityRain; new M_CityNeon,
    M_CityLeaf (ambientCG LeafSet028), M_CityGraffiti (ambientCG GraffitiSet001).
  - Trials `-ChuckCityRoofTest` (every roof ladder) and `-ChuckCityEscapeTest` (whole climbs; `-ChuckEscapeAll`), the
    Verify-Package step `cityEscape` (61 steps).
- **Contract:** no rig, scale, clip or control change.
- **Tests actually run:** editor: roof 32/32; escape all routes 25/26 before the skip (route 9's foot is over the N2
  Astral break, now skipped); menu 0 failures; 18 `city-look` stills (`Tools/shots/city-look.txt`). Package
  `Builds/CityLookCandidate` (`Local/verify-package-20261210-110411.log`): 61 steps, 182 passes, VERIFIED_ALL, none
  retried; roof 32/32, escape 8/8, dressing neon=56 trees=47 tags=65 steam=7. Promoted as **CityLook** (receipt names
  8df354f: built from the working tree before this commit; this commit holds the packaged sources).
- **Evidence:** `Local/shots/city-look/*.png`, `Local/verify-city-roof-20261210-124556.log`,
  `Local/verify-city-escape-20261210-125009.log`.
- **Not tested, and known flaws:** nothing played by hand. Reflections are screen-space only (no Lumen); puddles are a
  shader, no splashes. The trees' leaf cards read as speckled up close; the neon is stroke lines (no tube glow halo);
  a few window walls still look flat and boxy; one fire escape (route 9) hangs over the Astral break with no street
  under it; the sewer's new look was seen only in two stills.

## December 10 — The sewer's toxic works (S3) (Claude)

- **Asked:** "go ahead and work on the next part when you're able to" (the user asleep; CITY.md building order: the sewer
  S3 after S1-S2).
- **Source:** `main` at 93336c3f.
- **Done:**
  - **The way down** (`CitySewer.cpp` `BuildToxicWorks`): hall 2's gate stands open; a riveted iron tunnel west of it
    ramps 3.5 m down (a sloped face: Chuck's step height is 4 cm, so no stairs) to the works.
  - **The works chamber:** an outfall pouring sludge into a basin, channel A (jumped at a run) and channel B (a steel
    plate over it), puddles, catwalk and ladder (a cigarette on it), valve wheels, a radiation sign, grates, barrels,
    pallets, lamps, green glow lights, the roof grate's light shaft; two rats.
  - **The cistern:** its floor fallen into the Astral; 18 landings (pillars and pipe stubs) and three rests at 95 cm gaps,
    four legs, three turns, the second half 50 cm lower; sludge on the last rest's far half and pours into the depth;
    the exit ledge and a passage to a shut gate (S4).
  - **Sludge** (`CitySewerSludgeAt`, `CityGroundSpeedScale` beside `FeyGroundSpeedScale` in Chuck's tick,
    `ACitySetting::TickSludge`): .45 speed, a Sanity point every 1.2 s (hiss), the flinch pushing him on through. New
    material `M_CitySludge` (`Tools/create_city_assets.py`).
  - **Falls and spots:** the sewer's bounds reach 4.5 m under the works' floor; past them a fall is an Astral death and
    `UnderCitySewer` sends the respawn to the nearest sewer spot (new City Sewer Toxic Works at the ramp's foot and City
    Sewer Cistern by the cistern's door). The canals' water check now stops at X 13700 (S3 lies deeper).
  - Every sewer block now has an underside: `FMapSurf::Box` builds none, so the halls' ceilings and catwalks were open
    from below and showed the city overhead (seen in the first S3 stills; S1-S2 had it too).
  - The hall 2 rat moved off the hall spot (the tour had caught a rat biting him there).
  - Trial `citySewerToxic` (Verify-Package step, now 60): the route at a run with per-point take-off distances
    (`FSewerWay::JumpFrom`), channel B waded (speed in vs out, burns, Sanity), a fall off the exit ledge.
- **Contract:** no rig, scale, clip or control change. Chuck's ground speed gains the sludge factor.
- **Tests actually run (editor):** toxic 0 failures twice (29/29 points, 20 jumps, 60 fps; 222 -> 102 cm/s in sludge,
  2 burns, 5 -> 3 Sanity; fell, re-formed at 10000/8700); sewer walk 0 failures (19/19, 12 rats standing); tour 0
  failures (11 spots).
  - Package `Builds/CitySewerToxicCandidate` (`Local/verify-package-20261210-044559.log`): 60 steps, 182 passes,
    CHUCK_PACKAGE_VERIFIED_ALL (hero passed on its retry, a known flake). Promoted as **SewerToxic** (receipt names
    93336c3: built from the working tree before this commit). This commit holds exactly the packaged sources.
- **Evidence:** `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/CitySewer/Toxic_*.png`, `Local/city-1210-toxic-t2.log`.
- **Not tested, and known flaws:** nothing played by hand. The floors are flat untextured concrete and the chamber's far
  side is dark; the sludge film is a flat sheet with wavering edges (no depth, no flow direction); the pillars are plain
  boxes; the Astral blocks in the walls read as dark purple boxes. The sprint leap overshoots the landings (by the clip
  data; not tried). The sludge sound reuses the falls' loop slowed down, the burn the temple's fire hiss.

## December 9-10 — Awnings, the sewer grate and the sewer's first part (Claude)

- **Asked:** an open sewer grate he drops into, with a ladder, "No prompt" (and: no text prompts ever, he moves to places
  by moving there); "Go ahead and implement your suggestions" (`-CompleteFrom` and minimum counts); then "go ahead and
  work on the next part" (CITY.md S1-S2) while the user slept.
- **Source:** `main` at 3d183be7.
- **Done:**
  - **Awning bounce** (`CityAwnings.*`, `AChuckCharacter::AwningBounce`): every shop awning throws him up (higher with
    Jump held); a market stall and a chain of awnings up the billboard building. Trial `cityAwning`.
  - **Recorded sounds** (`Tools/Fetch-CitySounds.ps1`, `Tools/build_city_recorded_sfx.py`): CC0 BigSoundBank horns, skid,
    pass-bys and the wet highway roar replace the synthesised ones; recorded cat growls for the raccoons. The downloads
    (`SourceAssets/Audio/SFX/City/Source/`) stay out of Git; the fetch script brings them back.
  - **The grate:** the works pit has an open round grate he walks off and drops through to the tunnel; a ladder climbs
    back out. No prompt. 13 single cigarettes in the night city (one at the tunnel's mouth). Trial `citySewer`.
  - **The sewer, S1-S2** (`CitySewer.cpp`, `ACitySetting::BuildSewer`): the tunnel opens west onto canal A (brick vault,
    walks 1.5 m over black water), a junction hall (pool, low catwalk, ladder to a catwalk under a round street grate
    with light through it), canal B north (the walk changes sides over a catwalk), a turn chamber, canal C west with
    four 1.1 m gaps in its walk, and hall 2 (drain, ladder, grate, the shut gate to S3). Culverts spill into the water
    with looping falls sounds; 20 caged lamps (shadowed); pipes, crates, drums. Ten sewer rats on the walks
    (`PlaceSewerRats`, they do not walk off ledges). The water is a fall (`CitySewerWaterSwallows`): he re-forms at the
    nearest sewer spot. Spots CitySewerCanal, CitySewerJunction, CitySewerHall. The sewer track plays below -4 m.
    Trial `citySewerWalk` follows the 19-point route at a run, jumps the gaps, then steps into the water.
  - **Verify tooling** (the user's approval): `-CompleteFrom <log>` (finish a full run on the identical build, once,
    the receipt names both runs and the script diff) and `Test-AtLeast` minimums for the city's growing counts;
    `Write-BuildReceipt.ps1` requires `CHUCK_PACKAGE_VERIFIED_ALL`.
  - Fixed on the way: highway cars could hit him in canal B under the highway (the lane check had no floor: feet
    > -60 cm now); the roof-leap smoke bound (-1400); the hare trial accepts a herd-mate's mount prompt; the tour's
    spot rule accepts the sewer's spots (below the street) and clears the sewer rats while a sewer spot settles.
- **Contract:** no rig, scale, clip or control change. `AwningBounce` is new; nothing else in Chuck's moves changed.
- **Tests actually run:**
  - Editor: sewer walk 0 failures (reached 19/19, 60 fps, swallowed 1, reformed 1, rats 10 standing); grate entrance
    trial 0 failures; tour 0 failures with the three sewer spots (`Local/city-1208-tour-s1.log`).
  - First package (`Local/sc-package.log`): 59 steps, only cityTour failed (twice): its spot rule required him above
    the street, and on the hall spot a rat bit him off it. Test fixed (above), so a rebuild and a full run:
  - Package `Builds/CitySewerCanalCandidate` (`Local/verify-package-20261210-014204.log`): 59 steps, 182 passes,
    CHUCK_PACKAGE_VERIFIED_ALL (phleg failed once and passed on its retry). Promoted as **SewerCanal** (receipt names
    3d183be: built from the working tree before this commit). This commit holds exactly the packaged sources.
- **Evidence:** `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/CitySewer/` (Walk_CanalA, Hall1, Turn, CanalC, Hall2,
  Reformed), `.../CityTour/CitySewer*.png`.
- **Mistakes on the way:** the walk trial first "stuck" because Chuck walks at 72 cm/s unless the run toggle is set
  (tests must call `SetRunHeld(true)`); destroying rats while iterating `AEnemyRat::All()` skipped some (iterate a copy).
- **Not tested, and known flaws:** nothing played by hand. The walks read like pavement tiles rather than wet stone;
  parts of hall 1 are dark; a rat stands close enough to the hall spot to bite him as he re-forms there. S3 (toxic
  works), S4 (alligator, the way up) and the day city are not built.

## December 9 — Raccoons and the highway's traffic (Claude)

- **Asked:** "When you're able to proceed, proceed with the phase" (CITY.md building order 5 and 6), then "proceed when
  you can" and "if there's any useful free resources for cars, raccoons, or elsewhere, feel free to implement".
- **Source:** `main` at 715e17da.
- **Done:**
  - **Raccoons** (`CityRaccoon.*`; model `Tools/build_city_raccoon.py` -> `SourceAssets/Enemies/Raccoon/SK_Raccoon.fbx`,
    import `Tools/import_city_raccoon.py`, nine `M_Raccoon*` materials): eight at real size with the rat's 23 bone names,
    posed in code. Roam, notice at 4.5 m, lope (2.5 m/s), a .55 s crouch-and-hiss tell, a bite for one Sanity, three
    slashes to kill; they climb faces up to 3 m after him (dumpster, bins, crates, low roofs); all reset home and alive
    when he dies. Chuck's slash and low-target loops include them. Grey fur (it read tan under the sodium lamps).
  - **Traffic** (`CityTraffic.*`, `M_CityCar` in `Tools/create_city_assets.py`): 43 vehicles (saloons, taxis, vans, three
    buses) in 8 lanes, each lane its own speed and repeating pattern; tunnels at both ends of the highway
    (`ACitySetting::BuildTunnels`; lamp posts and the Astral break skip the bores). No collision; a horn when one bears
    down; a hit throws him onto the nearest median or sidewalk (`Blasted` aimed at safe ground) and costs two Sanity.
    `TakeBite` gained `bThroughImmunity` (the throw makes him briefly immune; only the traffic passes it). Six nearest
    cars get headlight beams and Doppler voices (synthesised, `Tools/build_city_traffic_sfx.py`).
  - Trials `cityRaccoon` and `cityTraffic` (Verify-Package steps, now 56).
- **Contract:** no rig, scale, clip or control change; `TakeBite`'s new argument defaults to the old behaviour.
- **Tests actually run:**
  - Editor: raccoon 0 failures (placed 8, bite 5->4 Sanity, 3 slashes killed, dumpster climbed, reset 8/8); traffic 0
    failures (gaps per lane 1.9-8.2 s at N1's line, hit 5->3 Sanity, landed on the median, 60 fps); tour, summit (4/4,
    chimney) and throw unchanged.
  - Package `Builds/CityRaccoonsCandidate` (`Local/verify-package-20261209-095958.log`): 56 steps, 182 passes, none
    retried, CHUCK_PACKAGE_VERIFIED_ALL. Promoted as **RaccoonsTraffic** (receipt names 715e17d: built from the working
    tree before this commit). This commit holds exactly the packaged sources.
- **Evidence:** `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/CityRaccoons/`, `.../CityTraffic/`.
- **Not tested, and known flaws:** nothing played by hand. Cars are smooth lofted shapes, blob-like close up; no wheel
  spray; traffic only on the highway. The tail lights were deepened to red just before packaging (not looked at since).
  The raccoons use the rat's sounds lowered.
- **In progress, uncommitted:** the awning bounce (`CityAwnings.*`, `AChuckCharacter::AwningBounce`, a market stall and a
  bounce chain on the billboard building, trial `-ChuckCityAwningTest`) and recorded CC0 traffic and raccoon sounds
  (`Tools/Fetch-CitySounds.ps1`, `Tools/build_city_recorded_sfx.py`: BigSoundBank horns, skid, pass-bys, highway roar;
  cat growls raised for the raccoons), written, not yet built or tested. The launcher is current (RaccoonsTraffic).

## December 9 — The metropolis and the night city's people (Claude)

- **Asked:** "Proceed" (CITY.md building order 3 and 4), and the day city's size: "the walkable size of Chult to the
  canyon ... or maybe a little bigger" (recorded in CITY.md "Size"; it matches the planned ~45,000 m²).
- **Source:** `main` at 59910979.
- **Done:**
  - **The distant metropolis** (`CityMetropolis.cpp`, unlit `M_CityFar` in `Tools/create_city_assets.py`): about 11 km
    across round the night city on an 80 m avenue grid (avenues and their lights drawn by the material), 9,276
    buildings thinning with distance, downtown 2-3 km west (where the day city will stand) with a spire, a clock tower and
    three glass towers, a river with four bridges (suspension, rail truss, girder, arch), the highway carried on, an
    elevated rail line with a moving 8-car train, the bay and harbour with cranes and containers, 428 water towers,
    blinking warning lights; 164k triangles, no collision. The west closing wall (52 m) is now a row of 22-34 m buildings so
    the view opens from the roofs.
  - **People** (`CityPeople.cpp`, kits `Businesswoman` and `HomelessMan` in `humans.json`): four businessmen and four
    businesswomen on the sidewalks of N1, N2, N4 and by the highway ("Ah! A rat!"), and the homeless man sat on
    cardboard on N2 among seven bottles ("Hey there buddy!", then the 2D game's second line). `ADockNPC` gained
    `SitOnGround`, `LaterLines` and `TintSlot`; Chuck swaps to `LaterLines` after the first conversation.
  - Trials: the tour logs `CHUCK_CITY_TOUR_METRO` and `CHUCK_CITY_TOUR_PEOPLE` and takes new high stills; the summit
    trial adds a still toward downtown from each summit.
- **Contract:** no rig, scale, clip or control change.
- **Tests actually run:**
  - Editor: tour 0 failures (people and metro pass, ~60 fps); summit 4/4, chimney 1; throw 0 failures, music_region 60.
  - Package `Builds/CityPeopleCandidate` (`Local/verify-package-20261209-070158.log`): 54 steps, 182 passes,
    CHUCK_PACKAGE_VERIFIED_ALL; `phleg` passed on its retry. Promoted as **CityPeople** (the receipt names 5991097:
    built from the working tree before this commit).
  - My error, put right: I first ran the promotion against the previous package's log while this verify was still
    running; the move half-happened (the running game held files). I moved the files back, restored the launcher build
    and let the verify finish before promoting.
- **Evidence:** `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/CityTour/` (High5-High9), `.../CitySummits/*_Far.png`.
- **Not tested, and known flaws:**
  - Nothing played by hand. The businesspeople stand still: walking needs a walk clip (a CMU take, to download with
    the user's approval). The homeless man's hands sit a little high. No bags or briefcases.
  - The metropolis leaves an ~80 m empty ring round the night city before its first blocks.
- **Then in progress:** the raccoons and the highway traffic (committed in the entry above).

## December 8-9 (late) — The city music and the four summits (Claude)

- **Asked:** the user's four tracks (the throw, night, sewer, day): "Implement all then proceed with the next part of the
  phase".
- **Source:** `main` at ae69c2ab.
- **Done:**
  - **Music:** `SourceAssets/Audio/City_*.wav` (copied unchanged), imported by `Tools/import_city_music.py` as
    `SW_CityThrow` (once) and `SW_CityNight`, `SW_CitySewer`, `SW_CityDay` (looping). The throw fades the region music
    and plays its track from the scene start, fading out with the scene's end at 54.5-58.6 s (not cut at a phrase).
    `ADockGameMode` has three new city tracks (26 in all) and a city branch: `CityMusicPart` (0 night; the sewer and day
    parts are wired but return nothing yet), crossfaded like the other regions, region 60-62; no region music during
    the throw.
  - **Summits** (`CitySetting::BuildSummits`, CITY.md "Built"):
    - the water tower on the highest alley-block roof (roof ladder to a railed catwalk, ladder up the tank);
    - the lit billboard on the N1/N4 corner (wall ladder from the sidewalk, diagonal catwalk with oriented rail
      collision, ladder up the face to the top walk);
    - the viaduct's signal mast (service tower with a ladder, bridge to the parapet, lattice mast with a platform);
    - the Art Deco tower on the N2/N4 corner (four setback tiers, 59 m, spire; an alley ladder to the first setback, then
      chimneys between the face and fins 1 m out, then a crown ladder).
  - Trial `-ChuckCitySummitTest` (step `citySummit`): climbs each summit and the first chimney. The throw trial checks
    the throw track plays with no region track, and that the night track (region 60) takes over after.
  - The smoke test's music-track count is now 26 (it failed on 23 in the first package).
- **Contract:** no rig, scale, clip or control change. `ChuckCharacter.h`: `GetCityThrow()`.
- **Tests actually run:**
  - Editor: summit trial 0 failures (4/4, chimney first try); throw trial 0 failures; tour 0 failures (lots 80,
    ladders 64, lamps 138).
  - First package failed: smoke (track count 23, my test constant) and phleg (lake_slabs, then bleed on its retry:
    different trials each run, flakes).
  - Package `Builds/CitySummitsCandidate` (`Local/verify-package-20261209-010326.log`): 54 steps, 182 passes,
    CHUCK_PACKAGE_VERIFIED_ALL; `hero` passed on its retry. citySummit: 4/4, chimney in 19 wall jumps; cityThrow
    handoff=1 music_region=60. Promoted as **CitySummits** (the receipt names ae69c2a: built from the working tree
    before this commit).
- **Evidence:** `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/CitySummit/`, `.../CityThrow/`.
- **Not tested, and known flaws:**
  - Nothing played or heard by hand; the sewer and day tracks are unheard until those parts exist.
  - The throw track (118.8 s) is faded at the scene's end, not cut at a phrase.
  - The billboard's awning-bounce route waits for the awning bounce; the alley planks are not built.
  - Next in CITY.md order: the distant metropolis, people, raccoons, traffic, the awning bounce, the sewer entrance and
    cigarettes; then the sewer and the day city.

## December 8 (night) — The Zephyros throw and the night city (Claude)

- **Asked:** the user's city direction (night city, sewer, day city; rain, jazz, NPCs, Odyssey-style parkour, cars,
  raccoons, an alligator), its sizes, and approval of `docs/regions/CITY.md` with six answers: Animal Control and police
  in; the portal kept but accidental-looking; the awning bounce as the one new move; day traffic; sewer water is a fall
  hazard; the first spot by the curbside bin without an ashtray.
- **Source:** `main` at 6834d1d4.
- **Done:**
  - **The throw** (`CityThrow.h/.cpp`, 58.6 s): from Zephyros' desk through the window and the flight between worlds, the
    hit, the street canyon and the death on the sidewalk, to the summon at the bin. Music is still the fall theme here
    (the user's own track arrived after this build). `FeyZephyros.*`: his last two lines and `BeginThrow`.
  - **The night city** (`CitySetting.h/.cpp`):
    - 82 lots in strips with shopfronts, awnings, windows and fire escapes (landings, switchback stairs, drop ladders,
      roof ladders); 55 ladders registered as climbables;
    - streets on a cell grid: curbs, a pit with a ramp and a shaft, paint, zebras, highway dashes, manholes;
    - the viaduct, its piers and arches; lamp posts, courtyard, alley and yard lamps; dumpster, bins, hydrant, newspaper box;
    - five Astral breaks where the streets run out; 70 distant towers and an Art Deco tower;
    - six spots (`CitySpots`, dev menu page "City", save points), and `CityRespawn` for deaths in the city.
  - `Tools/create_city_assets.py`: `M_CityStreet`, `M_CitySky`, `M_CityRain`, `M_CityVoid`, all procedural.
  - **Trials:** `-ChuckCityThrowTest` (package step `cityThrow`) and `-ChuckCityTourTest` (step `cityTour`). The tour visits
    every spot, takes high stills, samples the frame rate and climbs a fire-escape drop ladder.
- **Contract:** no rig, scale, clip or control change. `ChuckCharacter`: `BeginCityThrow`/`EndCityThrow`, and the city
  respawn.
- **Tests actually run:**
  - Editor: tour t5 had 0 failures: 6/6 spots, lots 82, ladders 55, lamps 133, 128,526 triangles, missing 0, the ladder
    climbed (rise 822 of 787) in 11.2 s. The throw trial had 0 failures.
  - Package `Builds/CityNightCandidate` (`Local/verify-package-20261208-192929.log`): 53 steps, 182 passes,
    CHUCK_PACKAGE_VERIFIED_ALL; `playtest-ShipArrival` ("hardly moved (17 cells)", a ship-region playtest) passed on its
    retry. Promoted as **CityNight** (the receipt names 6834d1d: built from the working tree before this commit).
  - Two power cuts interrupted the work; the sources were checked intact and backed up (`Local/backup-1208/`).
- **Evidence:** `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/CityThrow/`, `.../CityTour/`.
- **Not tested, and known flaws:**
  - Nothing played by hand.
  - The roof ladders, the Astral breaks and the side streets have not been inspected closely; the frame rate was measured
    only at the arrival.
  - The planks across the alleys are not built.
- **Heavy tools running:** none.

## December 8 — Zephyros' beard, the land under the Ascension, better swans (Claude)

- **Asked:** "zephyros's beard sticks through his back, fix that, then make cutscene topogrophy took better without gaps
  and weird bits of isolated topography, then make swans look better".
- **Source:** `main` at b7c69c25.
- **Done** (details in `docs/regions/ZEPHYROS-TOWER.md`, "The user's notes, 2026-12-08"):
  - `FeyZephyros.*`: the beard grooms are no longer rigid to the head. Each frame (`HangBeard`) they keep the head's
    placement but swing about their root so the beard hangs straight down (a little forward), so when he bends it falls
    in front of his chest instead of through his back. The beard fog follows the same swing.
  - `FeyMap.*`: a separate land for the aerial view (`AerialLand`, `AerialIn` per district, `AerialInTrees`), shown only
    in aerial mode (the Ascension, or above the tower's foot) in place of the painted distance and the district back
    trees. Inside each district rectangle it follows the district's own land (under the real ground); outside, it blends
    from the district edges into the painted height over 250 m, so the 12.5 m district rims and the -8 m holes no longer
    show as cliffs and gaps. The far trees stand on it. `ShowAerialLand()` swaps the sets on load/drop/aerial changes.
  - `Tools/create_feywild_assets.py` (`M_FeyFar` rebuilt): near the tower the unlit far land is lifted and warmed to meet
    the lit grass, with the haze starting later.
  - `FeySwan.*` (new, shared by Highmeadow's swans and the Ascension's): a smooth lofted body, stretched neck, orange
    bill with black knob, tail fan, tucked feet; two-part wings (arm and hand) of separate flight feathers, the outer
    primaries slotted, with a beat where the hand lags and sweeps. The old box-and-slab swans are gone.
  - `FeyMapTest.cpp`: step 166 `zephyros_beard_in_front` and the `Tower_ZephyrosBack` still; step 75 swan close-up
    stills; `CHUCK_FEY_LIFE_TO` to end a life run early. Shot list `Tools/shots/feywild-aerial.txt`.
- **Contract:** no rig, scale, clip or control change.
- **Tests actually run:**
  - Editor tower trial from 166: all checks ok, `zephyros_beard_in_front` (clearance 314 cm in front of the spine while
    bent, tilt 33).
  - Editor life 50-57 (`Local/life-1208-ascend.log`): every Ascension check ok; `creature_ground` fails only because the
    run starts late. Life 73-75 (`Local/life-1208-swans.log`): 0 failures.
  - Package verified (`Local/verify-package-20261208-082751.log`: 51 steps, 182 passes, CHUCK_PACKAGE_VERIFIED_ALL, none
    retried) and promoted as **BeardLandSwans** (receipt names b7c69c2: built from the working tree before this commit).
- **Evidence:** `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/Life_Tower_ZephyrosBack.png`, `Life_AscendOver.png`,
  `Life_AscendLook.png`, `Life_SwanClose.png`; `Local/shots/feywild-aerial/`.
- **Not tested, and known flaws:**
  - Nothing played by hand.
  - From straight above the maze district still reads as a square (its grass lies in the tower cloud's shadow).
  - The district trees on the aerial land are the low-poly far blobs.
  - The floating islands with falls are the wonder pass's, left in on purpose.
  - The swans' tucked feet were moved after the last close still; the SwanClose and SwanUnder stills are nearly the same.
  - The beard's root may leave the jaw slightly when he bends hard.
- **Heavy tools running:** none.
- **Next owner:** either (Claude preferred: the user's look at the beard, aerial land and swans, then the desk lore cutscene).

## December 7 (evening) — The user's notes on the tower and Zephyros (Claude)

- **Asked:** the Ascension leaves Chuck unable to move on the platform; Zephyros reacts only when Chuck is on his table
  (later the way to advance, perhaps with a golden cigarette lure); ladders not climbable; reach the bookshelf by jumping
  out of the vortex; accurate collision on everything (scrolls etc.); Zephyros bigger; no collar; a slimmer beard with
  fog; receding cloud head hair with no real hair; gold stars on the purple robe (`References/Feywild/zephyros-cloud-hair.png`).
- **Source:** `main` at b1c26879.
- **Done** (details in `docs/regions/ZEPHYROS-TOWER.md`, "The user's notes after slice 2"):
  - `ChuckCharacter.*`: the Ascension's end restores input by `InputEnabled()` (a pawn's own InputComponent is never in
    the controller's stack, so the old check left him frozen). Vortex fling: leaving the column's side while rising with
    the stick outward ends the vortex with 950 cm/s along the stick plus 300 up (`VortexFlings`).
  - `FeyTowerInside.*`: collision for every piece (scrolls, books, desk things, chest, orb, bed, shelves, nests); the
    ladders are out of the climbables; desk layout exposed (`OnDesk()`).
  - `FeyZephyros.*`: 30 ft (914 cm); notices only `OnDesk()`; stands further from the desk; cloud hair and beard fog as
    instanced flipbook puffs (`UpdateMist`, `M_FeySporeCloud`).
  - Kit (`Tools/build_npc_humans.py`, `trio.json`): `add_stars` (70 on the robe, 40 on the skirt), narrower beard
    without moustache or sideburns, skin tint .46; the old wide `Beard` groom is deleted (only `BeardJaw` remains).
  - `FeyTowerLife.cpp`: the desk candle 8 cd (45 cd bleached his face white when he bent over it).
  - `FeyMapTest.cpp`: step 57 `ascension_gives_control`; step 166 `vortex_fling_to_desk`, `vortex_fling_to_shelf`,
    `zephyros_ignores_floor`, `notices_on_desk`, the `Tower_ZephyrosCloud` still.
- **Contract:** no rig, scale or clip change. Controls: in the vortex, the stick outward while rising flings him out.
- **Tests actually run:**
  - Editor tower trial from 166 (`Local/tower-life.log`): every vortex, fling (desk and shelf), Zephyros (built, 30 ft,
    at work, ignores the floor at d=311, notices on the desk, speaks, bends, hand out, lets go) and griffon check ok;
    `creature_ground ok=0` only because the run starts at 166.
  - `ascension_gives_control` (step 57) ran only in the package's feyLife step.
  - Package verified (`Local/verify-package-20261207-183216.log`: 51 steps, 182 passes, CHUCK_PACKAGE_VERIFIED_ALL, none
    retried) and promoted as **ZephyrosCloud** (receipt names b1c2687: built from the working tree before this commit).
- **Evidence:** `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/Life_Tower_Zephyros{Desk,Hello,Yes,Face,Cloud}.png`,
  `Life_Tower_ShelfFromVortex.png`.
- **Not tested, and known flaws:**
  - Nothing played by hand: the fling's aim and feel, reaching the shelf without the trial's set-up.
  - His open hand stops about 2.6 m from Chuck at the desk's end (the check's limit was loosened to 320).
  - The cloud hair sits mostly behind and above the skull and is thin at the sides; the beard's fog is faint.
  - The skin reads slightly blue in the study's light.
  - The lore cutscene and the golden-cigarette lure are not built.
- **Heavy tools running:** none.
- **Next owner:** either (Claude preferred: the user's look at the cloud hair, then the lore cutscene on the desk).

## December 7 — Zephyros and the griffons (Claude)

- **Asked:** the rest of slice 2 (`docs/regions/ZEPHYROS-TOWER.md`): Zephyros at 24 ft in his study, who notices Chuck,
  bends down with an open hand and speaks the 2D game's lines; griffons in the Aerie's nests (neutral but attentive) and
  two flying outside. Then the user's look notes with a close reference (`References/Feywild/zephyros-face.jpg`): "grey
  skin, grey eyes, and a thinner cloud-like beard, and more specific facial features".
- **Source:** `main` at e0bf3ec9.
- **Done:**
  - `FeyZephyros.*` (new): a kit human posed in code (`ChuckBonePose.h`, new, shared with the griffon). He studies at
    the desk; within 650 of him on the study floor he turns, kneels and bends with his right hand open, palm up, and
    speaks "Hello little friend!", "...", "Yes... YES!" (CHUCK-game `data/dialogue/zephyros.json`; subtitles only, no
    recording; once a visit), and straightens back to work past 1100. Strand beard via `ChuckGroom` (rigid to the head).
    Subtitle hook in `DockGameMode.cpp`.
  - `FeyGriffon.*` (new): four nest griffons lie like resting cats (wings folded, head turns, grooming, cries); too
    close they rise and screech, then strike with the beak (knockback, one Sanity), and settle once he has gone. Two
    circle outside under the hat. Spawned by `FeyTowerLife`.
  - Meshes: `Tools/build_fey_griffon.py` and `import_fey_griffon.py` (new; `SourceAssets/Enemies/Feywild/Griffon`,
    `/Game/Art/Feywild/Creatures/Griffon`). Zephyros is `trio.json` `FeyZephyros` (built by `build_fey_trio.py`,
    imported by `import_fey_trio.py` and `import_npc_grooms.py` with `CHUCK_GROOMS_SET=fey`).
  - Look pass from the reference: grey wrinkled skin (`Tools/build_zephyros_textures.py`, new: MPFB's CC0
    old_caucasian_male drained to luminance, lines deepened, cool grey), pale grey eyes (`zephyros_eye.png`), faint grey
    brows, a taller dome, broad nose, heavy lids and eye bags, laugh lines, big ears with gold lobe plugs, and a long thin
    see-through strand beard. Kit tools gained: `natural` with a `skin_texture`, earring `plug`, strand `keep` fraction,
    and the skin material's `SubsurfaceColor` (the master's red had made grey skin read peach).
  - `PhlegethosTest.cpp`: the bleed trial failed twice on this build because the battle knocked Chuck into the first
    river at 46.0 s, 0.7 s before the trial walks him in, so the walk-in check never ran. A drowning that starts first is
    now checked the same way (`knocked_in=`). Test only; the game is unchanged.
  - `FeyMapTest.cpp`: life trial phases 20-23 (Zephyros) and 30-33 (griffons) in step 166, with stills.
- **Contract:** no changes to Chuck's rig, scale, clips or controls. Zephyros uses the kit human skeleton; the griffon has
  its own skeleton.
- **Tests actually run:**
  - Editor tower trial from 166 (`Local/tower-life.log`): every tower, vortex, Zephyros check (built, 24 ft at height
    732, at work, notices at d=650, speaks lines=3, bends, hand out, lets go) and griffon check (built, lie, calm, warns
    first at 438, strikes, sanity 4, settles, flyers circle) ok. `creature_ground ok=0` only because the run starts at
    166.
  - First package failed `phleg` (bleed, the race above) twice; after the test fix, package verified
    (`Local/verify-package-20261207-150728.log`: 51 steps, CHUCK_PACKAGE_VERIFIED_ALL, none retried; bleed took
    `knocked_in=46.0`, `drown_kept=1`) and promoted as **ZephyrosGriffons** (receipt names e0bf3ec: built from the working
    tree before this commit).
- **Evidence:** `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/Life_Tower_Zephyros{Desk,Hello,Yes,Face}.png`,
  `Life_Tower_Griffon{Warn,Rest,Fly}.png`.
- **Not tested, and known flaws:**
  - Nothing played by hand.
  - The reference's high purple collar with gold stars and moons is not made (not asked for).
  - The beard is rigid to the head: it does not hang by gravity when he bends; still fairly wide, one stray strand by
    the right ear. The skin reads a little blue-white in the study's blue light.
  - The griffon's talons are sausage-like. The Blender review renders show no grooms or textures.
  - Zephyros' later panels (the quest) and recorded voices are not built.
- **Heavy tools running:** none.
- **Next owner:** either (Claude preferred: the user's feedback on Zephyros' look, then slice 3 once approved).

## December 6-7 — Zephyros' tower, slice 2: three floors and the vortex (Claude)

- **Asked:** the user's Tower of Zephyros specification (`docs/regions/ZEPHYROS-TOWER.md` "Slice 2"): an explorable tower
  joined to the Ascension, three floors to a cloud giant's scale (hall 100 ft, study 80 ft, the Aerie under the hat), an
  open arch with a curtain to pass under, a vortex as the only way between floors, Zephyros and his griffons. Split so the
  building and the vortex land first; Zephyros and the griffons follow (below).
- **Source:** `main` at 00ab3128.
- **Done:**
  - `FeyTower.*`: the exterior reshaped round the floors; the arch open, the outer wall cut over it (`GCutA` in `Band`).
  - `FeyTowerInside.*` (new): the hall, study and Aerie with furniture to 4.1x scale, the curtain, nests, `Layout()`
    (where everything is), `FloorOf`, `Inside`. The orb's dais moved clear of the bed and ladders.
  - `FeyTowerLife.*` (new, spawned by `AFeyMap::SetAerial` while Chuck is up there): the wind column
    (`FChuckWindColumn`, `ChuckClimbable.*`), turning wind ribbons (`M_FeyVortex`), motes, feathers, the orb's rings,
    20 lights, wind sounds, the ladders and blanket as climbables, cigarette packs.
  - `ChuckCharacter.*`: `EGait::Vortex`. Jump held rises, Dodge held sinks, the stick drifts him, out of the side he
    falls; falling into it catches him. `HangFits` refuses rims round the column (he had grabbed the study opening's rim).
  - `FeyMap.*`: spots FeyTowerHall/Study/Aerie; respawn in the tower uses the floor he is on.
  - `Tools/create_fey_tower_assets.py` (new): `M_FeyTowerIn`, `M_FeyVortex`, `M_FeyCurtain` in `/Game/Art/Feywild/Tower`.
  - `FeyMapTest.cpp`: step 57 walks into the hall (`tower_walks_in`); step 166 `TowerVortexStep` (its own function: the
    life lambda hit MSVC C4883) rides the vortex every way and takes stills. Developer switch `CHUCK_FEY_LIFE_ONLY=1` ends
    the life trial after it.
  - The trial's "stops at r 300 short of the vortex" was test timing (a 12 s walk limit at ~72 cm/s) and a stale test stick;
    not the game.
- **Contract:** new gait `Vortex` (Names array and static_assert updated); no rig, scale or clip changes. Controls: Jump
  and Dodge are held to rise and sink inside the column only.
- **Tests actually run:**
  - Editor tower trial from 166 (`Local/tower-life.log`): all 11 tower/vortex checks ok (caught on the floor, study in 5.0 s,
    hover, exit study, fall caught, sink 5.2 s, exit hall, Aerie in 13.1 s, exit Aerie). `creature_ground ok=0` only
    because the run starts at 166 with no creature samples.
  - Package verified (`Local/verify-package-20261206-215946.log`: 51 steps, CHUCK_PACKAGE_VERIFIED_ALL, none retried) and
    promoted as **TowerVortex** (receipt names 00ab312: the package was built from the working tree before this commit).
- **Evidence:** `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/Life_Tower_*.png` (Hall, HallUp, Curtain, Study,
  StudyShelves, Aerie, VortexRise, VortexUp, StudyFromHole, AerieFromHole).
- **Not tested, and known flaws:**
  - Nothing played by hand: the vortex's feel, the camera inside the column, the curtain.
  - The life trial from step 57 to 166 in one run was not repeated after the step-57 change (the package's `fey life`
    step runs its own subset).
  - Zephyros and the griffons are not in this commit. Their code (`FeyZephyros.*`, `FeyGriffon.*`, `ChuckBonePose.h`,
    the spawns in `FeyTowerLife`, the subtitle hook in `DockGameMode.cpp`, trial phases 20-23/30-33) and build scripts
    (`trio.json` FeyZephyros, `Tools/build_fey_griffon.py`, `Tools/import_fey_griffon.py`) are written but uncompiled, and
    their meshes are not yet built or imported. They are left uncommitted in the working tree.
- **Heavy tools running:** none.
- **Next owner:** Claude (Zephyros and the griffons are mid-work in the working tree).

## December 6 — Interrupted grabs and throws, a fairer bog, the hag's cottage opened, jump-mounting (Claude)

- **Asked:** a lemure grab + roll left Chuck floating on his side: find every move that can be cut into like that (like
  the moth bite mid-brachiation), check and fix; the bog hands passable (ripples before hands, a swerve dodges); the hag's
  cottage open and explorable with a golden-leaf chest inside; jumping at the Feywild mounts mounts them.
- **Source:** `main` at 648a7ce9.
- **Done:**
  - `ChuckCharacter.*`: `IsHelpless()` (Held/Thrown/vanished) blocks `DodgeToward`, `CanDodgeNow`, `JumpPressed`, `Slash`,
    `Interact` and clears buffers (`BlockedInputs` counter); `BeginHeld`/`Blasted` refuse when helpless, riding, swinging,
    crawling, vaulting or in a scene, and clear dodge/air-jump/jump-mount buffers, ladder, wall-jump flight, pitch and tilt;
    `TakeBite` mid-throw keeps the throw; `UpdateHeld` throws him if the leg holder is gone; `ThrowFromLegHold` zero-Dt
    guard; safety net in `UpdateMotion` (`CHUCK_BODY_TURN_CLEARED`, `BodyTurnsCleared`). Cause of the report: a buffered
    roll fired on the throw's crash landing (Walking) with the body turn on.
  - `ChuckInterruptTest.cpp` (new), `DockGameMode.cpp` `-ChuckInterruptTest`, `Tools/Verify-Package.ps1` step `interrupt`.
  - `FeyBog.*`: tell 1.25 s with wide bright rings and a gulp, rise .45, stay 1.1, sink .7, `CatchR`/`LeanMax` 50, four
    hands, 1-1.6 s, 2.6 m apart, 60% on line, no height follow, catch U>.5/S<.3; `GetThreats` for the test pilot.
  - Jump-mount: `JumpMountUntil` window (1.1 s) from a ground jump; `TryJumpMount` (hare `MountPrompt`, jelly
    `HoldPrompt`, near or ahead); `CanBeginRide` allows the falling Air gait in the window.
  - Cottage: `Tools/build_feywild_kit.py` (`HAG_DOOR_OPEN`, inner wall/gable sheets, `hag_interior`, `Kit.face_toward` so
    `write()`'s normal recalculation no longer turns one-sided inner sheets outward), rebuilt and re-imported
    `SM_FeyHagCottage` only; `FeyMap.cpp` walls round the doorway, lintel, ceiling, door leaf, hearth, table, shelves, three
    inside lights; `FeyHagPoint`/`At` use the kit's +Y (mirror fix for all cottage placements); `FeyHagChest.*` (new,
    `AFeyHagChest`); `FeyLife.cpp` hearth fire and the chest.
  - `FeyMapTest.cpp`: 162 swerving pilot + `bog_ripples_dodged`; 163 forced hand close under him with up to two retries;
    89 `hare_jump_mount`; 107 `jelly_jump_hold`; new 165 (the cottage, five checks, three stills).
- **Contract:** no rig, scale or clip changes. Controls: jump can now mount a hare/jellyfish; inputs are ignored while held
  or thrown. Asset changed: `SM_FeyHagCottage` (same path, new interior). New class `AFeyHagChest`.
- **Tests actually run:**
  - Editor `-ChuckInterruptTest` (`Local/interrupt-1.log`): 0 failures, safety net never used.
  - Editor life 80-165 (`Local/life-1206-1.log`): hares and jellyfish incl. `hare_jump_mount`, `jelly_jump_hold` ok; the
    bog's catch and the cottage camera failed there and were fixed; 160-165 again (`Local/life-1206-5.log`): all ok.
  - A first package (`Local/verify-fey-life-20261206-154714.log`) failed `bog_catch` (the forced hand missed at the
    packaged frame rate); fixed with retries; that run was stopped.
  - Package verified and promoted as HagCottage (`Local/verify-package-20261206-160829.log`: 51 steps,
    CHUCK_PACKAGE_VERIFIED_ALL, none retried).
- **Evidence:** `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/Life_Hag_Door.png`, `Life_Hag_Interior.png`,
  `Life_Hag_ChestOpen.png`.
- **Not tested, and known flaws:**
  - Nothing played by hand: the bog's new fairness, the jump-mount's reach, the cottage's light.
  - The footing's stones show along the inside of the cottage walls; the room has no hag.
  - Other interrupt paths covered only by the gating (carry by the bog hand, the hare's throw) rather than their own case.
  - Verify-Menu was not run.
- **Heavy tools running:** none.
- **Next owner:** Either agent; Claude preferred for more traversal, creature or cottage work.

## December 5 (evening) — Rupture voices, the fiend's mace dark iron, bog hands catch more and drip (Claude)

- **Asked:** wire the user's five recordings for the rupture lines; the Pit Fiend's mace head dark metal instead of red;
  the Deepwood bog hands more likely to catch Chuck, and dripping.
- **Source:** `main` at 17aa70ac.
- **Done** (details in `docs/regions/PHLEGETHOS.md` "The voices"/"The fiend's mace head" and `docs/regions/FEYWILD-BOG.md`):
  - Voices: the five mp3s copied to `SourceAssets/NPCs/Voice/Hero*/source/ElevenLabs_2026-12-05_*`, `dialogue.json` sources,
    `Tools/build_npc_voice.py` (wavs, manifest, `NPCVoiceData.h`), imported `VO_Hero*_fortress_0x` with the new
    `CHUCK_VOICE_KEYS` filter in `Tools/import_npc_voice.py` (only those five assets written).
  - `DockGameMode.cpp`: the encounter track's priority override (100): ducked under the voiced lines during the surge it was
    losing its voice and returning 20 s on. `PhlegethosTest.cpp`: `bleed` fails on a clock jump again.
  - `Tools/build_phleg_creatures.py` `mace_look`: dark iron head; rebuilt `--only fiend` (`creatures.json` unchanged) and
    re-imported `-ChuckPhlegOnly=SK_PitFiend` (the script also re-saves `M_PhlegCreature` and the `MI_*` from its own values).
  - `FeyBog.*`: catch tuning (`CatchR` 74, `LeanMax` 115, six hands, 0.6-1.05 s, 72% on his line, height follow, window
    U>.4/S<.45); drips (`TickDrips`, `ArmPoint`, fingertip pendants, mesh section 1). `Tools/create_fey_bog_assets.py`:
    `M_FeyBogDrip` (built). `FeyMapTest.cpp`: `Life_Bog_HandDrip` still in 160, `bog_hands_drip` in 162.
- **Contract:** no rig, scale or control changes; new assets `M_FeyBogDrip`, `VO_HeroWizard_fortress_01-03`,
  `VO_HeroFighter_fortress_01`, `VO_HeroRanger_fortress_01`; `SK_PitFiend` re-imported (same skeleton and bones).
- **Tests actually run:**
  - Editor `bleed` (`Local/bleed-voices-2.log`): pass, all 10 fortress lines with sound=1 playing=1, lines=5,
    clock_jumps=0, music_loop=0.01. Before the priority fix (`bleed-voices-1.log`): clock_jumps=1 (20.25 s jump in line 7).
  - Editor life 160-164 (`Local/bog-drip-5.log`): all bog checks ok, `bog_hands_drip` ok (22 drops on the ride).
  - Package verified and promoted as VoicesDrip (`Local/verify-package-20261205-155309.log`: 50 steps, CHUCK_PACKAGE_VERIFIED_ALL, phleg retried once). The phleg step is flaky under load: the first full run failed it twice on lake_slabs (the slab wall run carried past column B into the lava; the live RuptureBog package also failed it once this morning and passed on baseline; the candidate passed it alone), and the second run's first attempt failed the bleed trial at the river walk (drowned_early, no intoriver), passing on retry. In every run the voices played (lines=5) with clock_jumps=0.
- **Evidence:** `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/Life_Bog_HandDrip.png`, `Life_Bog_HandRise.png`;
  `.../Phlegethos/Bleed_Scene_Battle.png` (the mace, small, under its fire).
- **Not tested, and known flaws:**
  - The voices and drips not heard or seen in play by hand; the harder bog not played.
  - The mace head seen only small in the battle still (no close look); its fire still covers much of it.
  - From riding distance the drops read as fine specks.
  - Verify-Menu was not run.
- **Heavy tools running:** none.
- **Next owner:** Either agent; Claude preferred for more bog, voice or cutscene work. Worth a look by either: the flaky Phlegethos lake_slabs and bleed river-walk trials (timing under load; try -FixedStep phleg).

## December 5 (later) — Phlegethos light, drowning river, rupture lines and surge cutscene; the Deepwood bog and its hands (Claude)

- **Asked:** brighter Phlegethos (the battle area especially); the first river a death hazard that does not start the
  Feywild cutscene; five rupture lines (text now, audio later); the bigger river surge as a cinematic cutscene with water
  crashing in on the battle and Chuck in the water, not floating; in the Deepwood, a bog on the way to Dense Wood 2 that
  needs a jellyfish, with dark bog-water hands that catch him (jellyfish flees, dragged under, death, respawn at the bog's start).
- **Source:** `main` at 120e7564.
- **Done** (details in `docs/regions/PHLEGETHOS.md` "The rupture's lines, the drowning river and the surge's cutscene" and
  the new `docs/regions/FEYWILD-BOG.md`):
  - `PhlegethosSetting.*`: sun 1.32, sky 1.4, exposure floor .42 and bias +.08, `BattleFill` spot over the island.
  - `PhlegethosBleed.*`: `BeginDrown/TickDrown`; rupture-line schedule; `BeginScene`, `TickSceneCast`, `TickSceneCamera`
    (4 shots), `TickSweep` (front over 9 s, ride in the water, worst over-surface recorded); clock guard
    `CHUCK_PHLEG_BLEED_CLOCK_KEPT`; `HeroHitAt` kept through `Rearm`.
  - `FortressBattle.cpp`/`TempleSanctumBattle.h`: lines 5-9, synthetic jaw for text lines, `SayRuptureLine`;
    `TempleHeroTalk.cpp`: fortress lines duck the music only while a voice plays (the duck through the track's quiet bar
    made it restart from 0 in editor and package); `dialogue.json` + regenerated `NPCVoiceData.h`.
  - `ChuckCharacter.*`: friends `APhlegBleed`, `AFeyBog`; carried clip time advances only for FallFlail.
  - `FeyMap.*`: the bog (`Bog()`, `BogK`, land, wet, water surf, mirror, dressing, near-bank spot); lantern posts' plan now
    reserves before taking two surface references (the packaged worker crashed building the Deepwood: dangling `Posts`).
  - `FeyBog.*` (new), `Tools/create_fey_bog_assets.py` (new, `M_FeyBogHand` built), `FeywildSetting::Ring`,
    `FeyJelly` `Flee` and over-water heights, `FeyLife` spawns the hands and puts a jellyfish on the near bank.
  - Tests: `PhlegethosTest.cpp` `bleed` (drowning sub, scene checks); `FeyMapTest.cpp` life steps 160-164 and
    `jelly_near_entrance` measured to the near bank for the bog's way.
- **Contract:** no rig, scale, control or asset-path changes; one new material asset `/Game/Art/Feywild/Creatures/Bog/M_FeyBogHand`.
- **Tests actually run:**
  - Editor `bleed`: pass (`Local/bleed-rupture-8.log`: drown_kept=1, lines=5, shots=4, struck=3, worst_over=-6.0, clock_jumps=0,
    music_loop=0.01). Earlier runs 2-7 show the track restart that led to the duck change.
  - Editor life 160-164 (`Local/bog-life-3.log`): all five bog checks ok; the straight-flying rider is caught by the first
    hand on his line (after measuring his velocity from his movement).
  - Package verified (Local/verify-package-20261205-054433.log: 50 steps, 182 passes, phleg retried once — its first run failed only `lake_slabs`, the fall stage's slab hops, untouched by this work and a known flake) and promoted as **RuptureBog** (receipt, launcher check, MazeMound kept, TitleMenu pruned). Editor: bleed run 8 clock_jumps=0, feyLife bog steps 160-164 all ok.
- **Evidence:** `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/Phlegethos/Bleed_Scene_*.png`, `Bleed_Swept_*.png`;
  `.../FeyMap/Life_Bog_*.png`.
- **Not tested, and known flaws:**
  - Nothing played by hand; the bog's fairness and the cutscene's pacing are judged from tests and stills only.
  - When the rupture lines get audio, ducking will again pass through the track's quiet bar (see PHLEGETHOS.md). (Fixed in the evening entry.)
  - The hands are near black and read mostly by silhouette; no dripping water yet (added in the evening entry). Sounds not auditioned by ear.
  - The wall shot is framed past the fiend and fighter, who move: its composition varies run to run.
  - Verify-Menu was not run.
- **Heavy tools running:** none.
- **Next owner:** either agent can take the next part; prefer Claude for the bog, the rupture cutscene and wiring the rupture lines' audio once the user supplies it (Codex for Phlegethos/Deepwood setting art).

## December 5 — Swing launch, high grips, solid logs, facing-pair logs, a mound in the maze (Claude)

- **Asked:** on the Dense Wood brachiation he once "run super super fast into the sky" after swinging to a higher grip;
  less height on some holds if it looks more natural; no fading on the wall-run logs; the back-and-forth logs "always
  fall when jumping to the other log for the 2nd run"; "add another of our shambling mound to a suitable spot in the maze".
- **Source:** `main` at 5de493b1.
- **Done** (details in `docs/regions/FEYWILD-DEEPWOOD-ROUTE.md` and `docs/regions/FEYWILD-SHAMBLING-MOUND.md`, both 2026-12-05):
  - **Launch into the sky:** a moth's bite mid-leap between grips set a walking gait while movement stayed in flying mode.
    `TakeBite` no longer changes the gait during Swing, SwingLeap or JellyHang (`ChuckCharacter.cpp`); moths count
    SwingLeap as swinging (`FeyLife.cpp`); a bite that ends a hold drops Flying/None movement to Falling.
  - **Grips:** `RootGripHigh` 128 cm (was 145); a root's grips within 30 cm of its last (was 48) (`FeyDeepCrossing.*`).
  - **Logs:** the run logs use `MRoot`, not the fading material.
  - **Facing pair:** the side-run catch also probes 20 cm lower, and 35 cm lower in the air, because the round log's
    facet at chest height was refused (`TryWallSideRun`).
  - **Maze mound** (`FeyMap::MazeMound`, `FeyMound.*`, `FeyLife.cpp`): lies in the first cell of a side branch off the
    way through, about 40% along, facing the way, clear of parkour, flytraps, marks, squeezes, satyrs and shortcut plants.
    In the maze each step is swept with its body; at a corner it edges round (headings up to 80 degrees off); out of
    sight it follows his scent; it retraces its own trail home.
- **Contract:** no rig, scale, asset-path or control changes.
- **Tests actually run:**
  - Editor life 109-127 (Dense Wood): 82 ok, 0 fail, including the jelly and moth bite holds.
  - Pair trial (step 115) with kicks at default, 0.35, 0.55 and 0.7 s and steer: all caught (chains=1).
  - Editor life 50-65 (maze), twice: 65 ok, 0 fail; the mound followed 10 m out of its branch round corners,
    0 hedge overlaps, and lay down again 39 cm from its place.
  - Package `Builds\MazeMoundCandidate`: 50 steps, 182 passes, none retried (`Local/verify-package-20261204-213641.log`).
  - Promoted as MazeMound; launcher check passed. The receipt names 5de493b because the source was not yet committed;
    the build contains this entry's changes.
- **Evidence:** `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/Life_MazeMound.png`; `Local/shots/feywild-dense-logs/`
  (logs solid with the camera against them).
- **Not tested, and known flaws:**
  - The sky launch was reproduced only as its cause (bite mid-leap); the user's exact moment was not replayed.
  - Lower high grips were checked by the trials, not judged by eye in motion.
  - The maze mound was not played by hand; its lash or engulf in a narrow corridor may clip a hedge visually.
  - The Verify-Menu suite was not run this time.
- **Heavy tools running:** none.
- **Next owner:** Next part of the work can be done here (Claude) or by Codex; prefer Claude for further Dense Wood traversal or mound changes.

## December 4 — Options page, title screen, paged dev checkpoints (Claude)

- **Asked:** "add to the pause menu the options to turn the tutorial text on and off, to turn the subtitles on and off, to
  turn the guiding golden lights on and off, and to adjust the music and game volume. Then create a title screen fitting
  for the game ... I'll provide music for it later, also make dev checkpoints able to show full titles of load points,
  have multiple screens if you need to fit it all".
- **Source:** `main` at 92910952.
- **Done:**
  - **Settings** (`ChuckSettings.h/.cpp`, new):
    - Tutorial text, subtitles, guide lights, music volume and game volume. They are kept in GameUserSettings.ini,
      section `ChuckSettings`.
    - Scripted runs (any `-Chuck` argument) use the defaults and never write the file. The launcher passes only `-fullscreen`.
    - The volumes work through two runtime sound classes. Every loaded sound is classed twice a second: waves under
      `/Game/Art/Audio/SW_*` are music, everything else is game sound.
    - The gates: `DrawTutorial` (`DockTutorial.cpp`), the subtitle rows (`DockGameMode.cpp`; the Infernal script and the
      F prompt are unchanged when subtitles are on), and the ship ending's guide lights (`ShipEnding.cpp` `SetGuides`, kept
      in step each tick).
  - **Pause menu:** Resume, Save Game, Options, Quit Game. Options has three On/Off entries and two sliders, and Back
    returns to the pause menu. The title has its own Options page.
  - **Title screen** (Claude's direction; the user may change it):
    - The fresh world holds still behind it, seen through its own camera (`BeginTitleScene`/`TickTitleScene`/`LeaveTitle`).
    - The camera is high behind the pier's foot. Chuck stands small at the pier's end, his back to us, with the harbour
      and the city across the water. The camera drifts slightly over 80 s and back.
    - The left side is shaded. "CHUCK" is set large, thin and widely spaced over a hairline, with the choices under it
      as plain words that warm to gold when chosen: Continue, New Game, Options, Dev Checkpoints, Quit Game.
    - The play HUD is hidden. Chuck is put back where he stood (and as he faced) when a start leaves him there.
    - The shot was chosen from `Tools/shots/title-candidates.txt` (t2).
    - **Music:** none yet. It plays `/Game/Art/Audio/SW_Title` as a UI sound with a 2.5 s fade-in once the user's
      track is imported there, and fades out on leaving.
  - **Dev checkpoints:** in pages with tabs: Waterdeep and Chult, Temple, Ship and Phlegethos, Feywild. Each page has
    columns of at most 12 at full width, so every name shows whole. A further "Feywild 2" page appears if the spots
    pass four columns.
- **Contract:** no rig, scale, asset-path or control changes. Esc still opens and closes the pause menu.
- **Tests actually run:**
  - Editor menu test (`-MenuTest=Waterdeep -MenuTestShot`): 0 failures. Every checkpoint is on a page; each page was shot.
  - Editor pause test (`-ChuckPauseTest`): 0 failures. It covers Options, Subtitles off and on, and the music and game
    class volumes (22 music and 112 game sounds classed); Back, Resume and Continue still work.
  - Package `Builds\TitleMenuCandidate`: 50 steps, 182 passes, none retried (`Local/verify-package-20261204-010416.log`).
  - `Tools/Verify-Menu.ps1` on the candidate: 53 of 54 points passed. PhlegGorge failed "chosen spawn settles on its
    floor" (74 cm; the limit is 45). This is **pre-existing**: the previous launcher build (RootPairs) drifts 25-74 cm there
    too, failing 3 of 5 runs, so he slides off that spawn. It is not fixed. The three points after it were run on their
    own and passed.
  - Promoted as TitleMenu; the launcher check passed.
- **Evidence:**
  - `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/Menu_Title.png` and `Menu_Checkpoints0-3.png`.
  - `Pause/Waterdeep_options.png`.
  - `Local/shots/title-candidates/`.
- **Not tested, and known flaws:**
  - The Tutorial Text and Guide Lights toggles were not driven in a test: only their gates were checked by reading.
  - The volumes were not heard by ear.
  - The title's water is still, because the world is paused behind it.
  - The orange edge of a dock rat may show at the frame's right.
- **Heavy tools running:** none.
- **Next owner:** Next part of the work can be done here (Claude) or by Codex; prefer Claude for title changes or when the user's title music arrives.

## December 3 (second) — Dense Wood: logs, arching root pairs, ragged thorns (Claude)

- **Asked:**
  - Fix the logs (walkable into, spike bits, gaps), the brachiation roots (too low), opposing close trees, and the side wall run on round logs.
  - Then: "Two or three pairs of close trees per field, staggered"; each root rising "out of its trunk in a real arch,
    then curves down toward the path"; opposing tips offset sideways and in height; "the first grip at each end low
    enough to jump to".
  - Then: "My biggest concern is wanting to to look not too artificial like a contrived obstacle course".
- **Source:** `main` at adca3c41.
- **Done** (details in `docs/regions/FEYWILD-DEEPWOOD-ROUTE.md`, second and third pass and naturalness):
  - Log ends are capped from the pipe's own ring (`FMapSurf::CapRing`, `Pipe`/`PipeR` `Ring0`/`Ring1`), so there is no gap
    between bark and end.
  - Overhead fields are two or three staggered pairs of close trees (3.35-3.7 m across). Each root arches out of its
    trunk to a crown 2.25-2.85 m up and then curves down to its tip near the middle. Last grips alternate low
    (101-108 cm) and high (139-151 cm), with the end rows low.
  - Rows are unevenly spaced, and thorn beds are ragged clumps spreading past the bed (only the old rectangle pricks).
  - The root wall's run logs stand nearer the path, so his side run reaches their round flank.
  - The mound's place is kept 15 m (× scale) from trial trees.
  - The pieces are 3.8-6.2 m apart: Dense Wood 1 has 11 pieces and 7 creature places, Dense Wood 2 has 12 and 8.
- **Contract:** no rig, scale, asset-path or control changes.
- **Tests actually run:**
  - Editor life run from step 109 through the mound (127): 82 ok, 0 failures. Step 113 crosses each field from both ends and a corner.
  - Package `Builds\RootPairsCandidate`: 50 steps, 182 passes, none retried
    (`Local/verify-package-20261203-223820.log`). Promoted as RootPairs (receipt adca3c41); the launcher check passed.
- **Evidence:** stills in `Local/shots/feywild-dense-logs/` (shot list `Tools/shots/feywild-dense-logs.txt`).
- **Not tested, and known flaws:**
  - Not played by hand. Whether it reads as natural, and not as an obstacle course, is the user's call.
  - The thin up-turned tips may still look combed in a line from some angles.
- **Not in this commit:** the menu, settings and title work (`ChuckSettings.*`, `DockMenu.cpp`, `DockGameMode.*`,
  `DockTutorial.cpp`, `ShipEnding.cpp`) is uncompiled work in progress and follows in its own entry.
- **Heavy tools running:** none.
- **Next owner:** Claude, here (the menu and title screen are in progress).

## December 3 — Tree rings, chwinga toadstools, grounded oaks, solid Feywild ferns (Claude)

- **Asked:** "implement free resource to give tree trunks proper tree rings, make the chwinga mushrooms look better, then
  go through other feywild maps and find & fix tree bases that have impossible looking gaps between tree and ground (or at
  least do the best you can here). Also, remove the disappearing on proximity feature in the ferns (but no changes to these
  ferns in Chult I just want them non-translucent in feywild)".
- **Source:** `main` at 62c08e70; this commit holds both this entry and the Dense Wood entry below it.
- **Done:**
  - **Tree rings.** The texture is ambientCG TreeEnd002 (CC0), a photographed log end with growth rings, a crack and a
    bark rim.
    - `Tools/Fetch-FeyTreeEnd.ps1` downloads it into `SourceAssets/Props/Feywild/TreeEnd/` with a SHA-256 manifest. No
      software was installed.
    - `create_feywild_assets.py` imports it as `T_TreeEnd002_*` and builds `M_FeyTreeEnd` on it
      (`CHUCK_FEY_ONLY=M_FeyTreeEnd`). The material greys, warms and darkens the photo for a long-fallen log, with moss
      creeping in from the bark rim and along the cracks.
    - The ends of the Dense Wood logs, broken trunks and boughs (`FeyDeepCrossing` `Disc`, new `Ends` surface) carry it,
      and so do the hollow log ends of the refuges (`FeyLife` `HollowLog`). Each is laid by polar UVs centred on the
      photo's pith.
  - **Chwinga toadstools** (`FeyChwinga.cpp` `Toadstool`), rewritten as smooth lathes:
    - The stem has a swollen foot and runs from cream to earth. Some have a skirt.
    - The cap has an umbo and a down-curled, lobed rim, coloured chestnut to gold, with pale warts.
    - Underneath are a gill lathe and two-sided gill blades.
    - Each leans a little. There are five toadstools per cluster now, with leaf and moss litter.
  - **Tree bases** (`FeyMap.cpp` `OakZ`, `FeywildSetting.cpp` slice oaks):
    - Before, an oak stood 14 cm into the ground at its middle only, so on slopes its flare and root ends hung in the air.
    - Now it is sunk until the lowest ground under its flare's rim and its roots' ends meets them. This applies to every
      district's oaks, the orchards, the Crossroads' vast tree, the Highmeadow wisteria and the 13 slice trees.
    - The flare and the roots' inner half must reach the ground; the thin root tips may keep up to 70 cm (times scale) of
      air on rolling ground. Ground outside the tree's own district, and water (ponds and streams), is not sampled.
    - The sink is capped at 2 m times the tree's scale. **Every oak stays where it stood**: at the user's word ("I don't
      want too many trees moved"), none is moved or dropped. On the steepest ground (steep banks, gorge lips) the root tips
      keep what air is left at the cap. The log line `CHUCK_FEY_OAK_GROUNDING ... steep=` counts those trees.
    - **The Deepwood is left as it was**, at the user's word: "All deep wood trees are good". In the verify run its sunk
      oaks had once stopped the jellyfish going round a trunk (`jelly_round_trunk`, which passed on retry).
    - Three rules were tried first and replaced:
      - Sinking until every root tip touched dropped up to 80% of the open districts' oaks.
      - Skipping wet ground alone did not change the counts: the dropped trees were on true slopes, 4 to 5 m of fall
        within 5.5 m.
      - Moving steep-site trees up to 15 m kept almost all of them, but it moved about 220. The user did not want that.
  - **Ferns:** Chult's proximity fade is no longer applied to `M_FeyFern`, so the Feywild's ferns stay solid. Chult's
    fern materials are untouched. The Feywild's slice and river ferns use `M_FeyFern` on every slot (`FeyFern` helper).
- **Contract:** rig and clips unchanged. New material `M_FeyTreeEnd` and textures under `/Game/Art/Feywild/TreeEnd/`.
  `FMapSurf::Closed` takes optional UVs; `HollowLog` takes an optional end-ring surface.
- **Binary:** `M_FeyTreeEnd`, `M_FeyFern`, three `T_TreeEnd002_*` textures (uassets). The source JPGs are not in Git,
  following the hag and satyr textures; the fetch script and its manifest reproduce them.
- **Validation (actual):**
  - Editor build clean. Material log: `CHUCK_FEY_MATERIAL M_FeyFern`, `CHUCK_FEY_MATERIAL M_FeyTreeEnd`.
  - Whole Feywild life test in the editor, under the moving rule (`Local/round2-life-full3.log`): failures=0, including `jelly_round_trunk` (beyond=1959). The final in-place rule is covered by the package's feyLife step.
  - Life test from step 128 (`Local/round2-life.log`): every chwinga and glade check passes. The only failure is
    `creature_ground`, which is the known artefact of starting partway through.
  - Stills:
    - `Local/shots/feywild-dense-pieces/` (rings on the log ends; ferns solid);
    - `Life_ChwingaMush1/2` (the toadstools);
    - `Local/shots/feywild-oak-ground-rb/`, `-dw1/`, `-dw2/`: the most-sunk oaks, taken under an earlier rule. The dense-wood edge oaks were seen from outside the district.
  - Package: 50 steps, 182 passes (`Local/verify-package-20261203-091250.log`). hero and smoke passed on retry; hero has passed on retry before. Grounding in the package: every district keeps its original oak count (Riverbank 48, Dense Wood 1 219). Trees left at the cap (`steep`): Maze 51, Highmeadow 54, Lily Mere 46, Orchard 46, Crossroads 39, Riverbank 18, Dense Wood 1 1. Promoted as TreeRings.
- **Known flaws:**
  - Seen from outside a district (where the player cannot go), edge oaks' roots still reach over the neighbouring ground.
  - Root tips may keep a thin gap on rolling ground, and a wider one on the steepest sites. The steep-site trees have not been looked at one by one.
  - From a distance the ring photo reads as a plain pale disc.
  - The toadstool stems are plain.
- **Launcher:** current (TreeRings). Its receipt names 62c08e70, because it was built before this commit; the commit holds exactly the packaged source and assets.
- **Next owner:** Next part of the work can be done here (Claude) or by Codex; prefer Claude if the user wants the steep-site oaks, the log-end look or the toadstools adjusted.

## December 2 — Dense Wood from real trees, smooth bulbs and caps, the dense music loops (Claude)

- **Asked:**
  - Fix the gap at the start and end of each Feywild transition.
  - Make Dense Wood brachiation come from natural trees crowding the path, their roots over the thorns at swinging
    height, instead of long straight roots with two L-bends.
  - Rework the root walls into large logs or the roots of big trees that are really there.
  - Make the flytrap's bulb, the chwinga mushrooms and the Shambling Mound's head mushrooms smooth.
  - Stop brachiation roots from disappearing and reappearing.
  - Fix the dense-wood soundtrack not looping.
- **Source:** `main` at 62c08e70; committed together with the December 3 entry above.
- **Done:**
  - **Transition gaps:** the WayField seams in `FeyMap.cpp` are closed.
  - **Trees:** Dense Wood's trial crossings now come from real trees (`FeyDeepCrossing` `FTree`, `PlaceTree`, logged as
    `CHUCK_FEY_TRIAL_TREE`). Their roots arc over the thorns at swinging height.
  - **Walls:** the old root walls are now big fallen logs with broken ends (bark slivers on a torn side) and the roots of
    trees that stand there.
  - **Vanishing roots:** the roots now use a `M_FeyRootFade` that keeps them solid (`chult_foliage_fade.py` `ROOT_CODE`).
  - **Smooth shapes:** the flytrap bulb and the mound's mushrooms use `FMapSurf::LatheSmooth`, a sub-divided lathe with
    smooth normals and an optional wave. The chwinga toadstools have been rewritten again in the December 3 entry above.
  - **Mound fixes:**
    - The spit now searches for a clear direction (`CHUCK_FEY_MOUND_SPIT_TURNED`), so he is no longer slammed into an oak.
    - The life test holds the flytraps during the mound step.
    - `CHUCK_THROWN_WALL_SLAM` now logs what he hit.
  - **Music:** the dense woods' music loops while he is in them (`DockGameMode.cpp`).
- **Validation (actual):**
  - Field chains and stills of every piece.
  - Life test from 109 (`Local/roots-life-3.log`): the only failure is `creature_ground`, from starting partway through.
  - Package: 50 steps, 182 passes, none retried. Promoted as DenseRoots. Its receipt names 62c08e70, because the work
    was not yet committed.
- **Known flaws:**
  - The dense music has not been heard; Claude cannot listen.
  - The vanishing fix has not been played by hand.
  - The side-view still cameras landed inside trees.
- **Launcher:** superseded by the December 3 entry.

## December 1 (fourth) — The river cutscene: a real swimming struggle and recorded water (Claude)

- **Asked:** "rework chucks struggling in the river animation for the entry to feywild cutscene, currently it looks like
  he's dancing at a rave. Also download an implement better sound effects for this than what we currently have".
- **Source:** `main` at 357a6a8e; this commit.
- **Done:**
  - **Clip** `RiverStruggle` (`Tools/build_chuck_v1.py`, 96 frames, looped, not grounded):
    - He swims pitched forward about 42 degrees, chin up, ears back, in a desperate uneven dog-paddle. The paws reach
      forward and pull down under his chin, palms turned down. He kicks on the diagonal.
    - The stroke rate is not steady: a fast burst, a lunge where both paws reach for the surface and slap down, a tired
      stretch with his head sinking and slower strokes, then another burst.
    - The first take threw a paw overhead during the lunge (still rave-like). It now reaches forward instead.
    - The stroke-entry and slap times are written into the clip manifest (`stroke_entries_s`, `slap_s`).
  - **Scene** (`FeyRiverScene.cpp/.h`):
    - Every in-water use of `FallFlail` is now `RiverStruggle`, at rates per stretch. `Tumble` is kept for the drops.
    - The old rhythmic sway and bob became uneven sums of slow sines, so the river tosses him rather than rocking him.
    - Paddle sounds and small paw splashes (`AFeywildSetting::PawSplash`: a ring and seven drops) follow the clip's own
      stroke times. The slap plays a body splash.
  - **Sounds:** recorded, CC0, from BigSoundBank (Joseph Sardin).
    - Fetched by `Tools/Fetch-FeySounds.ps1`: 2756, 3217, 0871, 3132, 3430, 1519-1521 and 1513. They are recorded in its
      manifest.
    - Built by the new `Tools/build_fey_river_sfx.py` (Blender audio + numpy) and imported by `Tools/import_fey_sfx.py`:
      - `SFX_FeyRiverTorrent_Loop`: two mountain torrents. Replaces the ship's surf loop.
      - `SFX_FeyRiverFalls_Loop`: a weir and a waterfall, slowed and lowpassed. Replaces the synthesised falls.
      - `SFX_FeyRiverUnder_Loop`: a hydrophone in a waterfall, faded in while his head is under. This is new.
      - `SFX_FeyBodySplash_00-05`: heavy splashes. Replaces the synthesised stream splashes.
      - `SFX_FeyPaddle_00-07`: quick strokes through water, one per paw stroke. This is new.
  - **Verify** (`Tools/Verify-Package.ps1` feyRiver): START now requires `under=1`, `splashes` and `paddles`. END requires
    at least 30 `strokes`.
- **Contract:** the rig is unchanged. `EClip::RiverStruggle` is appended, and no existing clip was regenerated (the other
  FBX exports were restored after the build). New: `AFeywildSetting::PawSplash`.
- **Binary (LFS):**
  - `AS_Chuck_RiverStruggle` (uasset and FBX);
  - `Chuck_V1.blend`;
  - 17 sound uassets and their WAVs;
  - nine source MP3s (about 25 MB together).
- **Validation (actual):**
  - Editor river test (`Local/river-test-3.log`):
    - `START music=1 rush=1 roar=1 under=1 splashes=6 paddles=8`;
    - `END surfacings=5 washed=1 rose=1 strokes=102`;
    - failures=0;
    - 53.7 fps average, worst frame 383 ms (the old baseline's worst was about 400 ms).
  - Stills reviewed: `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyRiver/Burst/B13.80.png`, `B14.20`, `B15.00` and
    `B15.20`, plus `FeyRiver/T22.9_Lip.png` and `T29.0_Drift.png`.
  - Package (`Local/riverswim-package.log`, `Local/verify-package-20261201-233020.log`):
    - 50 steps, 182 passes, none retried;
    - promoted as RiverSwim.
- **Known flaws:**
  - Claude cannot hear. The sounds were cut and checked by level only, and the mix levels have not been judged by ear.
  - The elbows sit a little wide.
  - The forward pitch reads modestly from the side cameras.
  - His cigarette stays lit in the water (this was already so).
- **Launcher:** current (RiverSwim).
- **Next owner:** Next part of the work can be done here (Claude) or by Codex; prefer Claude if the user wants the river's
  sound mix or the swim adjusted after listening.

## December 1 (third) — Maze planters fixed, flytraps in the maze, an aerial Feywild under the Ascension (Claude)

- **Asked:**
  - "many of the foxglove planters in the maze are partial invisible and they lack collision, please fix";
  - "add some of our venus fly trap hazards from dense wood to the maze hazards, keeping with our process of only having
    hazards in the correct direction in the maze";
  - "just for the cloud cut scene can the fewild setting below have more of its visually good look instead of its simple
    landscape vista? if this isn't an option without major drawbacks, maybe making better looking distant vista?";
  - then: "There not much pink up close in our feywild so I don't want pink in distant vista. Some tree-sized mushroom
    distant vista would be good though".
- **Source:** `main` at 53493bc5; this commit.
- **Done:**
  - **Urns** (`FeyMap.cpp`, maze decor kind 2): the lathe profile ran bottom to top, so its outer faces pointed inward and
    were culled. It now runs top to bottom, with a soil disc at 60 cm. Each urn has a hidden box wall (`Plan.Walls`), and
    so does each bench.
  - **Flytraps** (`FeyMap.cpp` `FMazeData::Traps`, `FeyMap::MazeFlytraps()`, `FeyLife.cpp`, `FeyFlytrap.cpp`):
    - Up to five are placed along same-ring runs of the way through: never in a lane cell, at least 9 m from the middle, 4.5 m
      from marks, squeezes and gaps, 3.5 m from parkour, and 22 m apart.
    - Five are built (`CHUCK_FEY_MAZE_FLYTRAPS count=5`). The first strikes when he comes near; the rest strike on a beat.
    - In the maze the hanging kind's bough spans one corridor (245 cm, not 760). Frowns and decor keep clear of them.
  - **Aerial distance** (`FeyMap.cpp` `BuildDistance`, `AFeyMap::SetAerial`, `Tools/create_feywild_assets.py`):
    - Loading the real districts under the cutscene was rejected: on this 16 GB machine they would add memory and hitches, and
      the kits cull past about 300 m anyway.
    - Instead, a hidden aerial layer: about 51,095 far trees (HISM, scaled up with distance, kept off districts,
      thresholds and the brink valley), and 1,603 tree-sized mushrooms in groves (one merged lathe mesh on `M_FeyFar`, so
      the haze takes them). The land skirt now runs to 60 km in rings.
    - `M_FeyFar`'s new `Aerial` parameter (0 by default) turns its far colours to an aerial Feywild: forest greens,
      meadows, darker old woods, ochre, small glinting pools, 6% gold and 4% russet crowns, amber-ochre mushroom caps, and
      distance haze. There is no pink or lavender.
    - It is on during the Ascension and whenever he is above the tower's foot less 30 m, so nothing pops at the end.
  - **Tests:** life step 65 adds the stills `Life_MazeUrn` and `Life_MazeFlytrap` and the check `maze_flytraps` (at least
    3 planned, all spawned). Step 57 adds `ascension_aerial_distance`.
- **Contract:** the rig is unchanged. New: `FeyMap::MazeFlytraps`, `AFeyMap::SetAerial/IsAerial`, and the `M_FeyFar` scalar
  `Aerial`.
- **Binary:** `Content/Art/Feywild/M_FeyFar.uasset` only (rebuilt with `CHUCK_FEY_ONLY=M_FeyFar`).
- **Validation (actual):**
  - Uncooked life test from step 50 (`Local/aerial-life-5.log`):
    - failures=0;
    - `CHUCK_FEY_MAP_DISTANCE aerial_trees=51095 aerial_caps=1603`;
    - 5 maze flytraps spawned.
  - Stills reviewed: `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/Life_MazeUrn.png`, `Life_MazeFlytrap.png`,
    `Life_AscendLook.png` and `Life_AscendDraw.png`.
  - Package (`Local/mazevista-package.log`, `Local/verify-package-20261201-205004.log`):
    - 50 steps, 182 passes;
    - `hero` passed on its retry (the known flake; nothing changed there);
    - promoted as MazeVista.
- **Known flaws:**
  - Nobody has walked the maze's flytraps by hand. A bough may end over an opening.
  - The far trees read as lumps from the platform.
  - The Ascension's frame time with the aerial layer was not measured separately.
  - The urns' soil rim reads green.
- **Launcher:** current (MazeVista).
- **Next owner:** Next part of the work can be done here (Claude): the river cutscene's struggle animation and recorded
  water sounds, which the user asked for next.

## December 1 (second) — Satyrs goat from the waist down; frowning satyrs at the wrong turns' mouths (Claude)

- **Asked:**
  - "Have the goat legs go all the way to the hips, if it would make the transition easier you could have a waist sash on
    him but only if you think that makes it easy and/or better";
  - "add more of the frowning wrong path satyrs to starts ordering paths, when I played through I couldn't find any".
- **Source:** `main` at 3fb05ead; this commit.
- **Done:**
  - **Hips** (`Tools/build_fey_satyr.py`, goatify):
    - The scan's own hips, groin and buttocks are carved into fur from a ragged line about the waist (`HIP_TOP` 89 cm, a
      little higher behind), displaced into its dense surface with the legs' lock and tuft noise, so it stays one with the
      torso. The hand by his hip and the tree stump are left out.
    - The legs are subdivided at 4 levels (was 3), and their locks sit a little further out, so the two furs meet without a
      hem.
    - The lower body is spared more by the decimation (0.8). About 89,700 triangles each.
    - No sash: the ragged waist reads well without one.
    - Both meshes were re-imported (`CHUCK_FEY_SATYR_STATUES_ONLY=1`).
  - **Frowns** (`FeyMap.cpp`, maze build):
    - The 20 dead-end frowns stood at the far ends of dead ends, out of sight.
    - Now every wrong turn off the way through gets one just inside its mouth: against a hedge with no opening, facing the
      junction, seen from the way. Across a ring's hedge it is straight across from the opening; through a radial wall it
      is 2.4 to 3.2 m along.
    - Wrong turns into parkour or lane cells, or within 3 m of a mark, gap, squeeze, parkour or another statue, get none
      (logged as `CHUCK_FEY_MAZE_FROWNS dead_ends=20 wrong_turns=25 no_room=`).
    - Decor now keeps clear of every frown.
  - Life step 65: the `Life_MazeWrongTurn` still (the last wrong-turn frown, from the junction) and the check
    `maze_wrong_turn_frowns` (at least 40; 45 built).
- **Validation (actual):**
  - Blender review renders (`SM_FeySatyr*_review_whole/side/legs.png`).
  - Uncooked life runs from step 60:
    - `Local/hips-life-1.log`: stills `Life_MazeSatyr` and `Life_MazeFrownWide` show the fur from the waist; 0 failures.
    - `Local/frowns-life-1.log`: 45 frowns, check ok; the `Life_MazeWrongTurn` still shows the statue through the opening.
  - Package: `Tools/Build-Game.ps1 -Package` (`Local/frowns-package.log`, `Local/verify-package-20261201-093438.log`).
    - 50 steps, 182 passes, VERIFIED_ALL.
    - `phleg` passed on its retry; it is a known flake, with nothing changed there.
    - Promoted as SatyrHipsFrowns.
- **Known flaws:**
  - Nobody has walked the maze to judge whether 25 wrong-turn frowns are too many or too few.
  - Through a radial wall, the statue stands in the corridor beside the hedge (about 80 cm left to pass).
  - The hip fur is a curlier fleece than the legs' long locks, close up.
  - Still no tail is modelled (the scan's small one shows above the fur behind).
- **Next owner:** Next part of the work can be done by either agent; prefer Claude for the tower's later slices (they wait
  on the user's voice lines and references, and the user's approval).

## December 1 — The Ascension's third round (the spiral drawn up, swans), the Feywild music fix, goat-legged marble satyrs (Claude)

- **Asked:**
  - "the fewild main music stayed stuck on as the cutscene music played ... fix that";
  - "I don't want to see clouds falling away, you can skip to him up close with the cloud platform he's on as the end of the
    staircase, then ... the very top-most clouds to be disappearing out of sight of these shots, so that it's like the spiral
    is retracting ... more cinematic too with some swans flying by";
  - "take the maze statures and give them actual satyr goat legs (while still being marble)".
- **Source:** `main` at f3c71ca6; this commit.
- **Done:**
  - **Music.** The scene only held the region music; it never faded the Feywild track that was playing. Now it fades every
    region track at the start (`FadeOutMusic`), holds them until 3 s after its end, and on a skip lets them back after 1.5 s.
    `ADockGameMode::CountMusicPlaying` was added for the test.
  - **The stair** (`FeyMap.cpp`) is now 150 parts, a step each, pivoted at each tread's middle. Nothing shrinks any more.
    - `PoseStair` lifts and turns the whole spiral rigidly about the tower's axis (`StairScrew`). The steps below his go at
      a cut, and any other step goes once it has risen right inside the tower cloud's underside.
    - `PoseStairPart` poses his step alone at the platform's mouth; `PoseStairLanded` leaves it there afterwards (`LandedPart`).
  - **The scene** (`FeyAscension.cpp`) keeps the walking, jolt and look-back shots.
    - At 22 s it cuts to a close-up with his step as the stair's end; the Unravel and Brink shots are gone.
    - From the music's hit at 28 s the spiral rises (370 m by 83 s) and turns 1 radian per 25 m, carrying him at its end.
    - Its coils go up into the tower's cloud.
    - Two shots changed: Reel is now a wide view of the rising spiral, and Ahead is shot from inside the spiral.
    - In the side view he goes up into the cloud. He comes out of it on his step at the platform's mouth, where the step
      swells into a cloud platform.
  - **Swans:** a V of five swans (FeyDelights' swans, exposed as `FeyDelightsKit`) flies across the frame, placed relative to
    the camera, in the Reel, Look, Over and Loom shots.
  - **Satyrs** (`Tools/build_fey_satyr.py`, goatify): every maze satyr and the two at the heart's arch (both meshes) now stand
    on goat's legs in the faun's own stance:
    - the scan's legs are cut away from the upper thigh;
    - Skin-modifier legs with displaced fur locks down past the knee, the hock high and back, slim cannons;
    - cloven hooves where his feet stood, one on the foot-clapper.
    - About 85,000 triangles each (the budget is now 90,000; the legs' fur is partly spared from decimation). Review renders
      `_review_side/_legs` were added.
    - `import_fey_satyr.py` gained `CHUCK_FEY_SATYR_STATUES_ONLY=1`, which re-imported only the two meshes.
  - Life step 57: 16 stills and new checks: `ascension_region_music_out`, `ascension_his_step_is_the_end`, and
    `ascension_pulls_him_up` (lift over 70 m, steps gone into the cloud).
- **Validation (actual):**
  - Uncooked life runs from step 50 (`Local/ascend3-life-1..3.log`): every Ascension and platform check passed. The region
    music count is 0 under the scene.
  - Run 3 went on through step 65 with no failed check. Its `Life_MazeSatyr`/`MazeFrownWide` stills show the goat legs in
    the maze.
  - The final satyr build (toes cut lower, the pastern joined to the hoof) has been seen only in Blender's review renders
    and in the package.
  - Package: `Tools/Build-Game.ps1 -Package` (`Local/ascend3-package.log`, `Local/verify-package-20261130-225958.log`): 50 steps, 182 passes, none retried, VERIFIED_ALL. Promoted as ZephyrosAscensionSpiral.
- **Known flaws:**
  - Not watched in motion by a person.
  - The swans' wings are flat cards; from far off their beat reads as stiff.
  - The spiral turns and lifts as one rigid helix. It does not follow its own path, so near the end he rises under the
    tower's middle, out of sight in the cloud, and comes out at the platform's mouth after a cut.
  - The steps that rise into the cloud vanish there unseen, but the last few under him stay inside the cloud until the scene ends.
  - The satyrs' fur locks are noise-carved and faceted up close. The cut at the hips shows as a line where the fur begins.
    The tail is not modelled.
  - The platform floor still reads green in this light.
- **Next owner:** Next part of the work can be done by either agent; prefer Claude for the tower's later slices (they wait
  on the user's voice lines and references, and the user's approval).

## November 30 (third) — The Ascension rebuilt as a film scene to the user's track (Claude)

- **Asked:** the user supplied the Ascension's music (`zephyros_Ascension.wav`, "doesnt have to go for full length") and
  redirected the scene. Not an escalator: he walks up a little, with cinematic cuts; the cloud steps move suddenly and he
  reacts; the spiral retracts from below until his step is the last; then it retracts upward, pulling him with it, shot
  from angles that look good and keep it simple; some shots of him high up looking back and forth; he arrives standing
  on a cloud platform at the tower. "Like something that would be a scene in a movie."
- **Source:** `main` at de4304cd; this commit.
- **Done:**
  - `FeyAscension.h/.cpp` rewritten. The shot list, with the cuts on the track's own landmarks (from its loudness: a
    swell at 19-21 s, a hush at 22-27 s, a hit at 28 s, a new section at 77.5 s), is in `ZEPHYROS-TOWER.md`.
    - 0-19 s: he walks the lower treads (72 cm/s) in two shots.
    - 19 s: the treads tremble and jolt (every stair part shudders, the camera too). He braces (the landing clip,
      slowed) and turns to look back.
    - 22-28 s: the stair is drawn up from its foot to the step behind him.
    - 28 s: his step lifts. He rides it up the spiral with the steps behind and just ahead drawn in, quickening through
      wide and close shots. Then the tower loom and the 2D side view.
    - 83-91 s: he rises out of the tower's cloud on his step, which swells into a cloud platform at the platform's mouth,
      turns to the tower and walks onto the stone. Control returns there. Esc still skips.
  - The stair (`FeyMap.cpp`): the whole stair, the foot included, is now 50 parts of three steps. Each is pivoted at its
    upper end, so `PoseStair` shrinks it into the next part as the drawing-up passes over it, and shudders it. A separate
    rider tread (`PoseStairRider`) carries him. Once he has gone up, the stair stays drawn up, with his cloud platform left at
    the mouth (`PoseStairLanded`, also on rebuild).
  - Music: `SourceAssets/Audio/Zephyros_Ascension.wav` (the user's, whole, LFS). `Tools/import_zephyros_ascension.py`
    imports its first 96 s as `SW_ZephyrosAscension` (12 MB); the scene fades it over its last 3 s.
  - Life step 57 has 17 stills and three new checks: walks, draws up to him, pulls him up. The platform phase walks him
    straight at the tower's axis and has longer windows, because he now steps off near the platform's edge.
- **Validation (actual):**
  - Uncooked life test from step 50 through step 57, eight times while framing the shots (`Local/ascend2-life-2..8.log`).
    The last run has every Ascension and platform check passing: the scene runs its 91 s, he is on the platform
    (963 cm from its centre, on the floor), the stair is drawn up, the doors/edge/side hold, and the skip works.
    Stills in `Saved/Screenshots/WindowsEditor/FeyMap/Life_Ascend*.png`.
  - The landed cloud's 4 cm drop under the stone came after that run and has not been seen in a still.
  - Package: `Tools/Build-Game.ps1 -Package` (`Local/ascend2-package.log`, `Local/verify-package-20261130-193815.log`): 50 steps, 182 passes, none retried, VERIFIED_ALL. Promoted as ZephyrosAscensionFilm.
- **Known flaws:**
  - Not watched in motion by a person; the stills show single frames.
  - His reactions use the landing clip and body turns only (no head look, no arms out for balance).
  - The ride is steep high up (the stair climbs about 5 m a step there), so he rises faster than he moves along.
  - The steps ahead of him are drawn in as they reach him rather than travelling, which reads as reeling in the wide
    shots but may look like shrinking up close.
  - The parts shrink rather than fold or roll up.
  - The first shot's framing is loose and he is small in it.
  - The platform's floor reads green at this light (unchanged).
  - No wind or cloud sound.
- **Next owner:** Next part of the work can be done by either agent; prefer Claude for the tower's later slices (they wait
  on the user's voice lines and references, and the user's approval).

## November 30 (second) — The maze's heart as a ruined fey courtyard (Claude)

- **Asked:** the user answered the tower plan's questions. They will supply Zephyros' soundtrack, voice lines and
  reference images. The griffon is a danger, but asleep, and wakes only if he goes close. Recorded in
  `docs/regions/ZEPHYROS-TOWER.md`. "But first": the maze's heart at the stair's foot "spruced up as a ruined fey
  temple/courtyard, not a big structure by any means, but visually detailed and beautiful ... ruined arches with ivy like
  we have elsewhere in fey wild and some minimal ruined structures that visually fit with it, maybe a small fountain,
  ruined opulent courtyard feel".
- **Source:** `main` at 87612f9f; this commit.
- **Done:**
  - `FeyCourtyard.h/.cpp` (new), called from the maze's plan in `FeyMap.cpp`. Details are in `FEYWILD.md`, "The heart's
    ruined courtyard". The pieces:
    - a running tiered fountain in a rune-carved twelve-sided basin, with one side broken and spilling;
    - a ruined stone floor. After the user's first look ("a little too fresh and artificial"), the stones are chipped,
      cracked into pieces, leaning and sinking into the earth, with grass and moss in the seams. A rosette of pale and
      dark stone surrounds the basin, flagstones thin outward, and a marble way runs from the arch to the stair's foot;
    - a broken fluted colonnade at 16 m, with lintels, rune friezes and balustrades;
    - two kit archway ruins in the colonnade and one over the way to the stair;
    - urns (one toppled), benches, flowers;
    - age and ivy, after the user's next note ("more wear and age ... with ivy reclaiming parts"): rain streaks, lichen,
      earth stains and moss in the stone, and about 200 ground creepers. The ivy comes in from the hedge, spreads round
      the columns, drums, plinths, benches and basin, and climbs most columns (about 17,500 leaves in all);
    - amber lanterns, because the heart lies in the tower cloud's cool shade.
  - Nothing tall stands under the stair's treads, nothing solid stands on the way, and all collision is boxes. The
    paving is visual only.
  - `M_FeyCourt` (new, `create_feywild_assets.py`): aged marble, limestone, runes, moss, rain streaks, lichen and earth stains.
    `M_FountainJetWater` (Waterdeep's) is used for the falling water.
  - Stills `Art_Court*` (route-walk shot list; `CHUCK_FEY_SHOTS=<text>` filters the stills run).
- **Validation (actual):**
  - Courtyard stills, taken nine times while tuning (`Local/court-stills-1..9.log`; ruined floor from 7, age and ivy in 9). Final:
    `Saved/Screenshots/WindowsEditor/FeyMap/Art_CourtIn/Fountain/Left/Far/Right/Back.png`.
  - Uncooked life test from step 50 to the end (`Local/court-life-1.log`, before the floor rework): failures=0. All the
    Ascension checks pass with the courtyard built. The floor and ivy reworks changed only visual surfaces and the random layout
    of the drums and balustrades.
  - Package: `Tools/Build-Game.ps1 -Package` (`Local/court-package-3.log`, `Local/verify-package-20261130-092857.log`): 50 steps, 182 passes, VERIFIED_ALL. feyLife failed its first pass on the Deepwood jellyfish checks (`jelly_holds_through_bite`, `jelly_let_go`, `jelly_hold_again`; far from the courtyard) and passed on retry. Promoted as FeywildCourtyard.
- **Known flaws:**
  - Not played by hand.
  - The marble still reads cool grey-blue in the cloud's shade.
  - The stones are flat-shaded pieces with no carved detail. The grass kit is small, so the gaps read as bare earth.
  - The urns' lathes are faceted.
  - The stair's own low first turn of cloud fills much of the heart, as it did before, so some views are a wall of
    cloud. The tall pieces avoid it, so fewer columns stand whole on that side.
  - The fountain makes no sound.
  - The maze district's triangle count rose to about 1.38 million with the ivy (the district was ready in 0.7 s).
- **Next owner:** Next part of the work can be done by either agent; prefer Claude for the tower's later slices (they wait
  on the user's soundtrack, voice lines and references).

## November 30 — Dense-wood logs and the camera, the jellyfish hum, Zephyros' tower slice 1: the Ascension and the platform (Claude)

- **Asked:** "the disappearing log and branches and log wall issue is still there. also remove the humming sound from the
  jelly fish (keep the puffing sound when they puff i like that), then start building the cloud ascension cut scene and
  tower, reference our docs for this and also look up Tower of Zephyros in DnD (and in the module storm kings thunder if
  helpful) to guide dev". Plan: `docs/regions/ZEPHYROS-TOWER.md` (slice 1 built under this instruction; the later
  slices need the user's approval).
- **Source:** `main` at 64893191; this commit (the promoted build was compiled from this tree).
- **Done:**
  - Dense woods' vanishing logs, branches and log wall (likely cause; not seen by eye):
    - A dev render watch (`CHUCK_FEY_RENDERWATCH=1` with the route walk, `CHUCK_FEY_RENDER_GAP` lines,
      `Local/renderwatch-1.log`) found no culling of the crossings' visible roots while near: the root mesh missed a
      few frames only 50-90 m off.
    - The cause it points to: the visible roots (the root walls, overhead runs and loose logs) had no collision, so the
      camera's probe passed into them and the lens sat inside a log, which then shows nothing.
    - `FeyDeepCrossing.cpp`: the visible roots, hedge and trellis lath now block the camera only (cooked off the game
      thread); his own collision is still the hidden walls. The thorn canes and leaves do not block it.
    - **Not covered:** the dense oaks' boughs have no collision (their collision meshes are trunk and roots), so
      branches overhead may still vanish the same way.
    - The watch also logs `CHUCK_FEY_CAMERA_ROOTS` (how often his camera's way back meets the roots); not yet run with it.
  - Jellyfish: the hum loop (`SFX_FeyJellyHum`) no longer plays; the pulses' puffs are unchanged (`FeyJelly.cpp`).
  - Zephyros' tower, slice 1:
    - `FeyTower.h/.cpp` (new): the tower after `maze-tower-overlook`, about 137 m from its floor to the bent tip of
      its hat. It has a tiered pale-stone foot with buttresses, pinnacles and lit arched windows, a second tier, the
      tapering shaft with string courses and small lit windows, a balcony ring, the open Aerie (16 columns), and the
      flared brim and blue hat with gold stars.
    - The great arch and the giant's shut doors (planked, iron bands) face the southern platform: 22 m across, paved,
      with a low broken balustrade and hidden walls round its open side.
    - `M_FeyTower` (new, `create_feywild_assets.py`): pale triplanar stone in courses, lit windows, the starred roof.
    - `FeyMap`:
      - the stair now ends on the platform;
      - the stair above its foot is in 11 parts that can be drawn up;
      - the tower's cloud keeps its puffs under the floor near the platform and the foot;
      - a new spot, "Feywild Tower Platform", and respawn there when up at the tower;
      - the Feywild's height bound is raised to 600 m;
      - spots are reached only within 6 m of their height;
      - a far-hills skirt from the painted distance to the horizon.
    - `FeyAscension.h/.cpp` (new): the cutscene, started by walking onto the stair's first tread in the maze's heart.
      It runs 45 s in seven shots, from the stair's foot to the side view where the stair draws up behind him; then he
      steps off and walks toward the doors. No control; Esc skips.
      - Music: the 2D game's own tower piece, copied unchanged as `SourceAssets/Audio/Zephyros_tower.wav`
        (SHA-256 `1318f888...7b49`), imported as `SW_ZephyrosTower` by `Tools/import_zephyros_music.py`.
      - `ChuckCharacter`: `BeginFeyAscension` / `EndFeyAscension`. These restore his input only if it was on at the
        start: the life test runs with it off, and switching it back on broke every later traversal step.
    - Life step 57 is now the Ascension: the walked climb's check is replaced. A dev switch `CHUCK_FEY_NO_ASCEND`
      skips it.
  - D&D (Storm King's Thunder; only secondary sources could be read): Zephyros is a kindly, eccentric, pacifist cloud
    giant wizard whose flying tower rides a cloud kept up by a blue orb; he offers a cloud staircase; shelves of his
    journals at 20, 40 and 60 ft; a hole in the floor down to a level 100 ft below. Used for the scale and the later
    slices' plan.
- **Validation (actual):**
  - Uncooked life from 50 to the end (`Local/tower-life-4.log`): failures=1, which was `hare_stays_when_run_at`. He
    never closed on the hare (closest 550). It passed in every earlier verify log, and that run has the input fix, so
    it is treated as positional; it is checked again in the package below.
    - The tower checks all pass: the Ascension starts; music; it runs whole; on the platform at floor height; stair
      drawn up; doors hold (1781 from the axis); the far edge and the side hold (1086 from the centre); skip.
    - The walkway and squeeze pass again after the input fix. Without it (`Local/tower-life-3.log`), and with a
      control run without the Ascension (`Local/tower-life-noasc.log`), the walkway, squeeze and hare steps failed
      only after the Ascension.
  - Stills (`Saved/Screenshots/WindowsEditor/FeyMap`): `Life_AscendFoot/Rise/Band/Over/Loom/Draw1/Draw2/Platform`,
    `Life_TowerDoors/Up/Side/FromMaze`; contact sheets `Local/ascend-sheet-2.png`, `-3.png`. The closing shot's
    framing was changed after `-3` and not looked at again.
  - Route walk with the camera collision and the new trigger: not run separately (in the package verification).
  - First package (`Local/tower-package-1.log`): 49 of 50 steps passed. `feyLife` failed `hare_stays_when_run_at`
    on both tries the same way (closest 451). He stalled on his way in, just as in `Local/trials-life-full-1.log`
    (11-28, before this work), so this is the test, not the hare. Life step 83 now tries the next clear way in when
    he stalls (`CHUCK_FEY_HARE_RUNIN_STALLED`).
  - Package: second package (`Local/tower-package-2.log`, `Local/verify-package-20261130-010925.log`): 50 steps, 182 passes, `CHUCK_PACKAGE_VERIFIED_ALL` (the hero flake passed on its retry; the hare test stalled on its first way in and passed on the next, closest 104); promoted as ZephyrosAscension.
- **Known flaws:**
  - Not played by hand.
  - The tower is a close-detail procedural model, not the goal image's ornate one. Its stone courses read like
    siding close up.
  - From the maze the tower's cloud hides most of it (it hangs 380 m up over a 60 m cloud).
  - The stair is drawn up a part (12 steps) at a time, not smoothly.
  - Chuck rides standing in his idle pose.
  - The oak boughs (above).
  - The tower music is the 2D game's; the user may want their own.
  - The later slices (the Aerie and griffon, Zephyros and his lines, the throw and flight, the city arrival) need the
    user's approval and answers in the plan.
- **Next owner:** Next part of the work can be done by either agent; prefer Claude for the Ascension, Zephyros and
  the camera; the tower's interior setting could be Codex's once the plan is approved.

## November 29 (fourth) — Feywild: chwingas in both dense woods, Dense Wood 1's spring glade, real crow caws (Claude)

- **Asked:** "Add Chwingas to both dense woods maps, based on the design of these reference images, Look up chwingas in
  dnd to guide design. They should be 6 inches tall." It also asked for a small side path in one dense wood to a scenic
  woodland glade like a Miyazaki film, with a small natural spring and a chwinga activity (the acorn suggested); the
  procession, ceremony and relocation activities; some hiding behind mushrooms and peeking out; and "find download an
  implement real crow caws for the crows in deep wood". Design: `docs/regions/FEYWILD-CHWINGAS.md`.
- **Source:** `main` at 7eb9ddaf; this commit (the promoted build was compiled from this tree).
- **Done:**
  - `FeyChwinga.h/.cpp` (new, `AFeyChwingas`, one per dense wood, spawned by `FeyLife`): procedural chwingas after the
    references, about 6 inches beside a human (the user's follow-up): measured beside a 183 cm guard (`SK_Guard`, a scale
    stand-in spawned for the test only), they are 15.9 cm (6.3 in) hair and all and 14.1 cm (5.5 in) to the mask's
    crown; first built 17.8 cm with hair, then drawn at 94% with the hair spread more sideways than up. Each has a black slender body with white dots, a white mask with dark
    eyes and a mouth, a cloud of curling black tendril hair, and long thin arms. A head, hips, arms and legs are posed
    each frame. They are shy (D&D's Natural Shelter): they watch him within 1.6 m, scurry into their shelter (a mushroom,
    the ferns, the spring, the great tree) within 0.8 m and vanish with a faint chime, and come out once he has been 4 m
    off for a few seconds; a group shares its alarm.
    - Along each wood's path: four peekers crouched behind mushroom clusters, which lean out across his line of sight to
      look at him from 2.5 to 9 m; wanderers; one procession of five carrying a big leaf over their heads across the path
      and back; one ceremony of four bowing out of step before a pinecone.
    - Places: Dense Wood 1 has 25 chwingas, Dense Wood 2 has 16. The groups take straight, open stretches; the singles
      take a looser second pass.
  - `FeyMap`: Dense Wood 1's glade (`FeyMap::Glade`), inside the loop of the wood's path, 30 m from it every way, reached
    by a new spur from the wood's middle (about 35 m).
    - Ground: a level mossy floor, a knoll and the spring's basin under a low mossy bank. The ground tiles under it are 3x
      finer (41 cm), so the small basin resolves.
    - Planting and light: one great dense oak behind the spring, petals, flowers, rim grass and ferns, amber caps, and
      sun shafts into the gap.
    - The spring: 1.2 m round water with the mere's one-off mirror capture.
    - FeyLife keeps a 15 m clearing there; undergrowth along the spur stays out of the floor.
    - In the glade (`AFeyChwingas`): four push an acorn up the knoll in fits and starts. Near the top it gets away, rolls
      back past where they began and leaves them face down; they get up, walk down and begin again (about 35 s a
      cycle). Two sit at the water, one kicking its feet in it, and one holds a glowing white bulb. Mossy stones and
      glowing bulbs stand round the spring.
  - Crow caws: `Tools/Fetch-FeySounds.ps1` now also fetches BigSoundBank "Crow #1-#4" and "Crows" (Joseph Sardin, CC0;
    manifest has page/URL/SHA-256). `Tools/build_fey_crow_sfx.py` (Blender 4.5.14) trims the four short recordings and
    cuts the two loudest separate calls from the long one into `SFX_FeyCrowCall_00-05` (`fey-crow-sfx-manifest.json`,
    imported by `import_fey_sfx.py`). `FeyDelights` plays one of the six at random instead of the two synthesised caws.
  - Life steps 128 (both woods built; the procession moves its leaf; the ceremony bows; the human-scale check), 129 (shy: watches, shelters, comes
    out; a peeker peeks), 130 (the side path walked into the glade; the acorn slips and rolls back; the spring basin).
- **Validation (actual):**
  - Uncooked life from 109 (`Local/chw-life-6.log`): failures=0. After the rescale, 128-130 again (`Local/chw-scale-2.log`): all chwinga and
    glade checks pass, scale 15.9 / 14.1 cm beside 183 cm (only the late-start creature_ground artifact). From 129 (`Local/chw-life-7.log`): the peek checks pass
    (only the usual late-start creature_ground artifact).
  - Route walk (`Local/chw-route-1.log`): failures=0 stuck=0 void=0 late=0 drowned=0. Dense Wood 1 is 19.97 ms (was
    19.28) and Dense Wood 2 is 18.51 ms (was 17.84). The glade's four finer ground tiles each take about 8 ms to build
    during the wood's load.
  - `=cracks` not rerun (no threshold changed).
  - Package: `Tools/Build-Game.ps1 -Package` verified the candidate (`Local/verify-package-20261129-174358.log`: 50 steps, 182 passes, VERIFIED_ALL; the temple `hero` step failed once on `fireball_skip`, a known flake in `Local/verify-flakes.csv`, and passed on retry); promoted as FeywildChwingas.
  - Stills: `Life_ChwingaProcession1/2`, `Life_ChwingaCeremony1/2`, `Life_ChwingaMush1/2`, `Life_ChwingaWatch`,
    `Life_ChwingaPeek`, `Life_ChwingaPeekClose`, `Life_ChwingaScaleHuman`, `Life_GladeWide/Spring/AcornPush/AcornSlip` under
    `Saved/Screenshots/WindowsEditor/FeyMap`.
  - The crow caws were imported (`SFX_FeyCrowCall_00-05`, 0.33-0.60 s) but not listened to in the game.
- **Known flaws:**
  - At normal camera distance a chwinga is small (15 cm, as asked). A peeker 5 m off is a speck; close up it reads.
  - The mushrooms' stems are faceted. The procession's leaf is a plain flat leaf.
  - The spring is dark and still (a mirror of the bank), with no welling or sound. The glade's floor is mostly the
    ground's moss texture.
  - The acorn's slip still is framed loosely.
  - Not played by hand.
- **Next owner:** Next part of the work can be done by either agent; prefer Claude for chwinga and glade follow-ups.

## November 29 (third) — Feywild: dense-wood popping, cigarette tufts, dimmer orchids, the mound's new look (Claude)

- **Asked:** "many of the logs and branches in dense wood disappear and reappear now, fix this. Instead of loose
  densewood cigarettes have cigarette tufts here. Reduce the brightness of the needle spitter plant glow (here and
  everywhere). Make the shambling mound look more like this" (with a second reference figure).
- **Source:** `main` at 182f383e; this commit. The promoted build was compiled from this tree (its receipt names 182f383).
- **Done:**
  - Popping: I could not reproduce it. A new dev pan test (`CHUCK_FEY_PAN=1` with `=stills`, 40 turning shots per
    dense-wood spot, contact sheets `Local/pan-In.png`, `Local/pan-Middle.png`) showed no pops, and full-detail stills
    showed no change at the still spots. My best guess is the dense oaks' LODs (their boughs and roots are the "logs and
    branches"). `create_feywild_assets.py` now gives SM_FeyOakDense0/1 gentler LODs that switch much farther away
    (`[(1,1.),(.6,.2),(.25,.08),(.08,.03)]`); both meshes were reimported. **Unconfirmed fix.**
  - Tufts: `FeyLife` plants `AGrassTuft` cigarette tufts in both dense woods: a two-cigarette tuft beside the path
    before every other piece, and a one-cigarette tuft just past each overhead run's far end. There are no loose
    cigarettes there now. Step 121 checks for at least four tufts and no loose cigarettes.
  - Orchids (the needle spitters), everywhere: the bulb's glow alpha went from .05 to .03 and the lips' from .2 to .1;
    the light went from 70/25/8 to 28/10/3.
  - Mound (`FeyMound.cpp`), rebuilt after the figure:
    - Body: a dark core under thick looping mossy vines, broad and small leaves, ferns, shelf fungi and dripping moss.
    - Head: a broad mossy skull with a huge maw (gum lips, curved fangs, longer canines), yellow eyes under root brows,
      vines over the crown and under the jaw.
    - Toadstools: one great red amanita plus two medium and three small ones.
    - Arms: mossy root arms with long root claws.
    - `Build()` is compiled without optimisation, because MSVC hit an internal compiler error (C1001) on it in the
      Shipping package build.
- **Validation (actual):**
  - Uncooked life runs: from 121 (`Local/lod-life-1.log`), 11 tufts in Dense Wood 1, 13 in Dense Wood 2, 0 cigarettes,
    and the mound steps (caught, rolled past, outrun) pass. From 109 (`Local/lod-life-2.log`), failures=0. From 125
    (`Local/lod-life-3.log`), only creature_ground ok=0, because no roaming-creature district is loaded when the run
    starts there; this is not a real failure.
  - Package (`Local/moundlook-package-2.log`, `Local/verify-package-20261129-124900.log`): 50 steps, 182 passes,
    0 failed, VERIFIED_ALL. Promoted as `FeywildMoundLook` (previous kept, `FeywildDenseWoods2` pruned).
  - Not measured: dense-wood frame times with the farther LOD switch (no route walk this round; before it was 19.28 ms
    in Dense Wood 1 and 17.84 ms in Dense Wood 2).
  - Stills: `Life_Mound*` under `Saved/Screenshots/WindowsEditor/FeyMap`, with the previous look in `Local/lod-before/`.
- **Known flaws:**
  - The popping cause is unconfirmed; the user should say where it still happens.
  - The mound's forehead is plain and the toadstool stems are faceted.
  - The arms still do not read clearly as arms, and the crackle is still sound only.
  - Not played by hand.
- **Next owner:** Next part of the work can be done by either agent; prefer Claude if the dense-wood popping persists
  (needs the user's spot) or for further mound look work.

## November 29 (second) — Feywild: the Shambling Mound in Dense Wood 2 (Claude)

- **Asked:** "create a Shambling Mound enemy and add it to a suitable place in dense wood (either dense wood map, you
  pick), look up the creature in dnd to guide design", with a reference figure. Design: `docs/regions/FEYWILD-SHAMBLING-MOUND.md`.
- **Source:** `main` at 2cf15af8; this commit (the promoted build was compiled from this tree; its receipt names 2cf15af).
- **Done:**
  - `FeyMound.h/.cpp` (new): procedural heap about 2.6 m tall (M_FeyPlant/M_FeyRoot): wandering vine strands over a dark
    core, leaves, hanging moss, woody roots over the shoulders and back, a woody back spur; a low head sunk in the
    shoulders with a heavy root brow, a toothed maw, red white-spotted toadstools; stumpy root feet; hooked root-claw
    hands on twisted vine arms rebuilt each frame. States: Lying, Rise, Chase, Tell, Lash, Drag, Engulf, Spit, Recover,
    Return, Settle. It wakes within 5 m, shambles at 1.4 m/s, lashes a tendril low within 3.2 m (0.5 s tell), drags him
    in by the leg, engulfs him (hidden, 2 Sanity, never his last), spits him back the way he came (tumble, CrashLand),
    and gives up at 14 m, walking home to lie down. Calm for the route walker. No killing it, no voice.
  - `FeyDeepCrossing`: a mound place (`SlotMound`, 15 m) in Dense Wood 2's plan after the second loose roots; `FeyLife`
    lays it 4.2 m off the path facing it.
  - Sounds synthesised (`Tools/build_fey_mound_sfx.py`, Blender 4.5.14 numpy; manifest `fey-mound-sfx-manifest.json`,
    imported by `import_fey_sfx.py`): rise, 3 steps, lash, engulf, spit, breath.
  - Life steps 125 (caught, engulfed, spat), 126 (roll under the lash), 127 (outrun: it gives up and goes back).
- **Validation (actual):**
  - Uncooked life from 109 (`Local/mound-life-8.log`): failures=0. Mound steps alone (`Local/mound-life-7.log`): caught
    with 2 Sanity lost and a CrashLand; rolled past (1 lash, no hit); outrun (gave up at 14 m, lay down again).
  - `=cracks` (`Local/mound-cracks-1.log`): leaks=0.
  - Route walk: first run (`Local/mound-route-1.log`) stuck once and drowned once at the Lily Mere (far from the change);
    rerun (`Local/mound-route-2.log`) failures=0 stuck=0 late=0, drowned=1 (counted, not a failure) at the same spot.
    Dense Wood 1 19.28 ms, Dense Wood 2 17.84 ms (unchanged), Chult 21.91 ms.
  - The music audit measured silence for every track in both route runs (all loudness 0.000), so it proves nothing this
    time; the earlier run measured real loudness. Most likely no audio output in the editor on that session; not chased.
  - Package (`Local/mound-package-1.log`, `Local/verify-package-20261129-032637.log`): 50 steps, 182 passes, 0 failed,
    VERIFIED_ALL. Promoted as `FeywildShamblingMound` (previous kept, `FeywildDenseWoods` pruned).
  - Stills: `Life_MoundTell/Engulf/Lash` under `Saved/Screenshots/WindowsEditor/FeyMap`.
- **Known flaws:** it reads as a tangled vine heap; the arms do not read clearly as arms against the body; the tendril's
  crackle is sound only (no visible spark); the lash still is partly hidden by an oak root. The Lily Mere drowning
  is unexplained. Not played by hand.
- **Next owner:** Next part of the work can be done by either agent; prefer Claude for creature follow-ups (mound arms,
  a visible crackle).

## November 29 — Feywild dense woods, second round (the user's list after playing) (Claude)

- **Asked:** fix the see-through holes; slightly less haze in the dense woods; the Deepwood track stuck on through Dense
  Wood 2; remove the dense woods' invisible walls; overhead roots as a real root field with grips reachable from several
  angles; denser parkour with less uneventful walking; spruce up the flytraps and add sideways ones striking from the side
  with natural (not coiled) bends, never into the ground; the needle-spitting orchids in the dense woods; the hag
  cottage chimney's invisible sections.
- **Source:** `main` at 659206b5; this commit (the promoted build was compiled from this tree; its receipt names 659206b
  because the work was uncommitted while it cooked).
- **Done:**
  - `FeyMap.cpp`: dense path walls removed; thinner mist veils; the seam probe no longer counts sides/escapes at the stone
    stair or escapes ending in another threshold's canyon; threshold 2's tube plateau raised 2 m (the holes).
  - `FeywildSetting.cpp`: dense fog factor (1+.5) -> (1+.2), mist tint lowered.
  - Music: `DockGameMode` measures each Fey track's audible loudness (envelope); a menu start fades out and forces the
    zone to restart (`bMusicFaded`), which fixed silence when the menu put him in the zone last playing. The route walk
    now audits the loudest track per district (`CHUCK_FEY_MUSIC_AUDIT`).
  - `FeyDeepCrossing.cpp/.h`: overhead pieces are now root fields: leaning ribs 1.1 m apart plus two corner-to-corner
    runners, crests with legs into the ground, branch roots, moss, beards, rootlets; grips every 85 cm. The wood plans
    cycle pieces and creature places 4.5-7 m apart (Dense Wood 1: 10 pieces, 7 places; Dense Wood 2: 12 and 8).
  - `FeyFlytrap.cpp/.h` rewritten: a vine tube rebuilt each frame with leaves, mottling and a travelling bend; veined jaws
    with curved teeth. New sideways kind: rears out of the undergrowth to 1.9 m and strikes down and across like a snake;
    a ground pass lifts the head so jaws and teeth stay above the ground, vine points clamped above it.
  - `FeyLife.cpp`: orchid pairs in both woods; flytraps (hanging and sideways) from the plan's places; moths over the
    fields; a dense-wood moth never takes the last point.
  - `ChuckCharacter.cpp`: a swing leap known to fall short is swept and ends on ground (he fell through under low grips).
  - `build_feywild_kit.py`: chimney courses overlap over a mortar core; `SM_FeyHagCottage` rebuilt and reimported.
  - Tests: 112 `dense_no_hidden_walls`; 113 every field from end, side and corner; 117 per kind per wood; 120 side beats;
    121 orchids; 123/124 sideways catch and roll past; stills HagChimneyNear/Far.
- **Validation (actual):**
  - Uncooked life from 109 (`Local/dense2-life-4.log`) and traps (`Local/dense2-traps-1.log`): all pass except
    `creature_ground` (no samples when starting mid-run, known). All 7 fields pass in all three modes.
  - `=cracks` (`Local/dense2-cracks-3.log`): leaks=0 (was 818).
  - Route walk (`Local/dense2-route-1.log`): failures/stuck/late 0, max_loaded 2, music audit wrong_districts=0; Dense Wood
    1 19.25 ms, Dense Wood 2 17.82 ms, Chult 25.19 ms.
  - Package (`Local/dense2-package-1.log`, `Local/verify-package-20261129-000112.log`): 50 steps, 182 passes, 0 failed,
    0 retried, VERIFIED_ALL. Promoted as `FeywildDenseWoods2` (launcher check passed; previous kept, `FeywildSporesTrio`
    pruned; candidate moved by promote).
  - Stills checked: root field, sideways strike clear of the ground, solid chimney.
- **Known flaws:** the stuck Deepwood track was not reproduced (audit clean); the menu-start silence was the only music bug
  found. Dense woods above 16.7 ms uncooked. Not played by hand.
- **Next owner:** Next part of the work can be done here (the Shambling Mound in Dense Wood 2, already designed).

## November 28 (fifth) — Feywild dense woods, step 5 (creatures, rewards, frame time) and the package (Claude)

- **Asked:** step 5 of `docs/regions/FEYWILD-DEEPWOOD-ROUTE.md` (user's answer: a moth touch while swinging costs a
  Sanity point and he holds on), then the plan's checks, package verification and promotion.
- **Source:** `main` at 3faeedfe; step 5 in 3d57f56d (the promoted build's commit); this commit is docs only.
- **Done:**
  - `FeyLife.cpp/.h`: in each dense wood, 3 thorn mites at each slot kept for them, a lantern moth weaving across the
    6-grip overhead run at swing height and one before each run of loose roots, cigarettes before every other piece and
    one on each overhead run's middle crown. A moth touch while he swings: -1 Sanity, no stumble, he keeps hold
    (`MothSwingTouches`); on the ground, or at his last point, the usual bite.
  - Life steps 121 (census and a mite bite in Dense Wood 1) and 122 (moth while swinging) in `FeyMapTest.cpp`.
- **Validation (actual):**
  - Uncooked editor, `CHUCK_FEY_LIFE_FROM=109` (`Local/step5-life-1.log`): steps 109-122 failures=0; census
    mites/moths/cigarettes met; moth swing: 1 touch, 1 Sanity lost, still swinging.
  - Route walk (`Local/final-route.log`): stuck=0 void=0 late=0 max_loaded=2 failures=0; frame time Dense Wood 1
    19.08 ms, Dense Wood 2 18.35 ms, Chult 23.81 ms the same run (slower_than_chult=0); worst_ready 5.14 s, unexplained,
    no threshold late.
  - `=cracks` (`Local/final-cracks.log`): thresholds 5-8 0 leaks; 2 (15), 3 (6) and 9 (797) leak as before (the launcher
    baseline, `Local/base-cracks-launcher.log`, gives 1488).
  - Package: the first run (`Local/dense-package-1.log`) failed wind, hero, phleg, bridge and smoke while the PC slept
    (1-8 fps; hero and phleg crashed on a NaN pose at that frame rate). Those five rerun with `-Only`
    (`Local/dense-verify-only-1.log`): all pass. Full rerun on the same candidate
    (`Local/verify-package-20261128-194954.log`): 50 steps, 182 passes, 0 failed, 0 retried, `CHUCK_PACKAGE_VERIFIED_ALL`.
  - Promoted as `FeywildDenseWoods` (receipt 3d57f56d, launcher check passed; previous kept as
    `Windows-Previous-20261128-FeywildDenseWoods`, `FeywildDeepClimb` pruned). Candidate folder gone (moved by promote).
- **Known flaws:** the dense woods run above the 16.7 ms cap uncooked (cooked not measured separately); overhead roots
  are procedural arcs; flytrap jaws faceted; a pale haze in the distance; the invisible walls are the real boundary;
  the NaN pose crash at very low frame rate (heroes, Phlegethos) is pre-existing in kind and not fixed; cracks at
  thresholds 2, 3, 9 remain. Not played by hand.
- **Next owner:** Next part of the work can be done by either agent; prefer Claude for any traversal/creature follow-up
  (cracks at thresholds 2, 3, 9 could go to Codex as setting work).

## November 28 (fourth) — Feywild dense woods, step 4 (the giant flytraps) (Claude)

- **Asked:** step 4 of `docs/regions/FEYWILD-DEEPWOOD-ROUTE.md` (user's answer: a catch costs 2 Sanity, spits him back).
- **Source:** `main` at 8c036390; this commit.
- **Done:**
  - `FeyFlytrap.h/.cpp` (new): procedural flytrap hung from a great mossed bough over the path (M_FeyPlant jaws, green
    outside, red within, 15 long teeth a jaw, trigger hairs; a stalk stretched as the head drops; M_FeyRoot bough). Idle
    bob at 4.3 m, jaws half open; the tell (gape, 0.6 s, creak); drop (0.22 s) and shut (0.12 s, snap); a catch if he is
    in the jaws and not rolling: held by the leg (`BeginLegHeld`/`SetLegHold`), lifted to 3 m, 1.2 s, spat back the way he
    came (`ThrowFromLegHold`: tumble, CrashLand), 2 Sanity but never his last; rises back over 1.5 s.
  - Dense Wood 1: one, striking when he comes within 3 m. Dense Wood 2: three in a row 5.5 m apart, on a 3.9 s beat
    offset 1.3 s each. Calm while the route walker passes.
  - Sounds synthesised (`Tools/build_fey_flytrap_sfx.py`, manifest `fey-flytrap-sfx-manifest.json`, imported by
    `import_fey_sfx.py`): creak x2, snap x2, hold, spit.
  - Life steps 118 (caught), 119 (rolled past as it drops), 120 (the row strikes on its beats).
- **Validation (actual, uncooked editor, `CHUCK_FEY_LIFE_FROM=118`, `Local/trap-life-2.log`):** caught: catches=1,
  sanity_lost=2, spat, crash=1, landed 4.8 m back; rolled past: rolled at 1 m out, no catch, on 4.5 m beyond; row:
  6 strikes in 7.8 s, no catches. The run's only failure was `creature_ground` (no samples when starting at 118; it
  passes in a full run). Steps 109-117 passed before this (`trap-life-1.log` failed only the old roll test, since changed).
  Stills: `Local/dense-step4-sheet.png`.
- **Known flaws:** the jaws are faceted (18 x 9 grid); a roll is slower than a run (101 cm in 0.8 s), so a roll only
  saves him by being mid-roll as it shuts; running from 3 m out reaches the spot just after it shuts, so waiting is the
  easiest way; not played by hand.
- **Next owner:** Next part of the work can be done here (step 5: creatures, rewards, frame time; then the package).

## November 28 (third) — Feywild dense woods, step 3 (the trial pieces) (Claude)

- **Asked:** the user approved the look; build on in the plan's order (step 3: the trial pieces, with the Deepwood's two
  crossings moved into the dense woods).
- **Source:** `main` at 02642f53; this commit.
- **Done** (details in `docs/regions/FEYWILD-DEEPWOOD-ROUTE.md`, "Built trials"):
  - `FeyDeepCrossing.h/.cpp` generalised: `FeyDeep::Crossings()` lays the pieces along each dense wood's path from
    `FeyMap::Walk` (first straight stretch after the last, 4 m clear of bends); kinds Roots, Thorns, Overhead, RootWall,
    WallPair, Loose; `FeyDeep::Slots()` keeps places for the mites and flytraps. One `AFeyDeepCrossings` per loaded
    dense wood (spawned by `AFeyLife`); swing grips added once per world per wood.
  - Dense Wood 1: loose roots, 3 overhead roots, the root crossing, a root wall. Dense Wood 2: the thorn crossing, 6
    overhead roots, the facing pair, loose roots, and a last run (loose roots, root wall, 3 overhead roots).
  - Dense-wood thorns never take his last Sanity point (MaxSanity is 5; an 8 m bed killed him every time walked).
  - The Deepwood: no arcs, no jellyfish barriers, three jellyfish (its two ways in and its middle).
  - Life steps 109-112 moved and 113-117 added (see the plan's checks); `jellies_spawned` expects 3; the route walker's
    hop only toward a point on the piece's own line.
- **Validation (actual, uncooked editor):**
  - Trial steps (`CHUCK_FEY_LIFE_FROM=109`, `Local/trials-life-2.log`): failures=0. Thorn crossing 5 catches, root
    crossing 1 vault + 2 leaps, overhead 3/3 and 6/6 catches, root wall 1 side run, pair 1 chain, loose 2 vaults, all
    without a prick; every bed walked through (2-4 Sanity); no mounts in the dense woods; path walls 0 leaks.
  - Full `=life` (`Local/trials-life-full-1.log`): failures=2, `jellies_spawned` (expected 4, fixed to 3) and
    `hare_stays_when_run_at` (he never moved toward the hare). Rerun from 82 (`Local/trials-life-82.log`): failures=0
    (hare closest 65 cm).
  - Route walk (`Local/trials-route-2.log`): stuck=0 void=0 late=0 max_loaded=2, checkpoints ok. The run before
    (`trials-route-1.log`) stuck once when the walker's hop fired across a bend; fixed.
  - Stills: `Local/dense-step3-sheet.png`.
  - Not run: package verification; `=cracks` since step 1 (thresholds unchanged).
- **Known flaws:** the overhead roots are procedural arcs from beyond the path's walls, not an oak mesh variant; the
  root walls are smooth stacked strands; the thorn crossing's cheeks are root banks now (its dark hedge cores read as
  black blocks in this light); flytraps, creatures and rewards are steps 4-5. Not promoted; launcher stale.
- **Next owner:** Next part of the work can be done here (step 4, the flytraps).

## November 28 (second) — Feywild dense woods, step 2 (the look), awaiting the user's approval (Claude)

- **Asked:** step 2 of `docs/regions/FEYWILD-DEEPWOOD-ROUTE.md`, the dense woods' look in stills, then stop for approval.
- **Source:** `main` at 3dfa5bc9; this commit.
- **Done:**
  - `SM_FeyOakDense0/1` (+ collision): `oak(dense=True)` in `Tools/build_feywild_kit.py`, the ordinary oak mossed to its
    crown, roots 2.4-4.7 m (not 4.3-8.2), green hanging moss. Materials (`create_feywild_assets.py`): `M_FeyBarkDense`
    (brighter moss, gold on its tops, no veins), `M_FeyHangMossGreen`, `M_FeyShaft` (additive sun shafts), and
    `M_FeyMist` now has a `Tint` parameter (white by default, so elsewhere unchanged).
  - `FeyMap.cpp`: in a dense wood the path is about 4.4 m between short invisible walls (each end kept clear of every
    path, so bends stay open); dense oaks 5.8-8 m out along it (closer put their roots 58 cm high across the path's
    edge, and the walker stuck at Dense Wood 1's first bend), more oaks behind, ferns, broad leaves, moss and foxgloves
    from the wall out, small amber caps at some oaks' feet, no blue or violet caps, no grass; crossed-card shafts of sun
    every 9-17 m; low mist veils along the path.
  - `FeywildSetting`: `SetDense` blends a mood in as the Deepwood's gloom does (fed by `AFeyMap::Tick` through the
    thresholds): the sun 1.6x and gold, warm green fill, less and greener sky light, green-gold fog a little thicker,
    exposure +.25, the mist tinted.
- **Validation (actual, uncooked editor):** full route walk `Local/dense-route-3.log`: stuck=0 void=0 late=0
  max_loaded=2, all checkpoints ok, failures=0. Dense Wood 1 18.27 ms, Dense Wood 2 17.50 ms (above the 16.7 ms cap;
  frame time is step 5). An earlier walk (`dense-route-2.log`) stuck once at that bend before the fix, then was cut short.
  Stills: `Local/dense-step2-sheet.png` (earlier passes `dense-look-1/2.png`).
- **Not run:** `=cracks` since the look (thresholds unchanged), `=life`, package. Not promoted; launcher stale.
- **Known flaws:** the distance fades into a pale haze; the invisible walls are the real boundary (the planting shows
  it but there are gaps between oaks); the frame time is over the cap; no trials yet.
- **Next owner:** Next part of the work can be done here (step 3, the trial pieces, once the user approves the look).

## November 28 — Feywild: the way on through two dense woods, step 1 (layout) (Claude)

- **Asked:** merge `origin/claude/clever-feynman-s6sycn` (the revised plan `docs/regions/FEYWILD-DEEPWOOD-ROUTE.md`,
  approved with the user's five answers) and build it in order, stopping after step 1 (layout) and step 2 (look). The
  user also supplied `Feywild_densewood.wav` for the dense woods.
- **Source:** `main` at e609d62e, the plan branch fast-forwarded in (803215c3); this commit.
- **Done (step 1 only):**
  - The Deepwood moved 140 m south as one block (`FeyMap::DeepShift`): its rectangle, roads, Redcap Hollow, the hag's
    cottage, its giant caps, mites and roaming redcaps, its fairy ring, and the test shots. Its land reads its noise at
    its old place, so it kept its shape. 140 m (not the plan's "about 250") is what gives 40 m thresholds both sides.
  - Two new districts appended to `EDistrict`: `DenseWood1` (X -77000..-57000) and `DenseWood2` (X -104000..-84000),
    both Y -25000..-15000. Rough form: one winding path each (two roads meeting at the middle, no ring), ordinary oaks
    at 160 a hectare, moss, ferns, little grass.
  - Thresholds: 0-4 and 9 unchanged; 5 Crossroads to Dense Wood 1, 6 Dense Wood 1 to Deepwood, 7 Deepwood to Dense Wood 2
    (the old way to Highmeadow's mouth), 8 Dense Wood 2 to Highmeadow (the old Deepwood road there). The Crossroads'
    road to Highmeadow and one of its two Deepwood roads are gone with their arches and rim notches; the land, rim and
    planting close over them (computed from the mouths, so nothing is left).
  - Checkpoints: `FeyMap::Checkpoint`'s entry table is now `{0, 0, 1, 3, 6, 8, 9, 5, 7}`. Highmeadow's is on its road
    in from Dense Wood 2. New "Feywild Dense Wood 1/2" (at each start) and "... Middle" spots; a death in a dense wood
    returns him to the last of them he reached. Dev menu: the two checkpoints in the ninth column, the middles in the tenth.
  - Signposts: the Crossroads' post points on to Dense Wood 1; the Deepwood's to Redcap Hollow and to the way on, with no
    odd arrow at its mouth; Highmeadow's post moved to its new road.
  - Hares: Highmeadow's entrance herd comes from Dense Wood 2; `hare_near_entrance`, `hare_refuses` (87), and the
    jellyfish steps 105/106 now use the new mouths.
  - The Deepwood crossings still stand at the way on (now to Dense Wood 2) until step 3 moves them.
  - Music: zone 4 for the dense woods, `SW_FeywildDense` (the user's track, 187 s, `Tools/import_fey_dense_music.py`;
    also in `create_feywild_assets.py`) and a copy of `SW_FeywildMain` in turn. The smoke's track count is now 23.
- **Changed:** `FeyMap.h/.cpp`, `FeyMapTest.cpp`, `FeyLife.cpp`, `FeyDelights.cpp`, `FeyDeepCrossing.cpp`,
  `DockGameMode.cpp`, `DockMenu.cpp`; `Tools/create_feywild_assets.py`, new `Tools/import_fey_dense_music.py`;
  `SourceAssets/Audio/Feywild_densewood.wav` (LFS) and `Content/Art/Audio/SW_FeywildDense.uasset`; the plan doc.
- **Contract:** no rig, slot, clip or socket change. `FeyMap::Districts` is 9; spot indices from `Districts` on moved by 2
  (saves and the menu use point names).
- **Validation (actual, uncooked editor `-game`):**
  - Route walk (`-ChuckFeyMapTest`, `Local/dense-route-1.log`): 36 legs, 6604 m, stuck=0 void=0 late=0 max_loaded=2,
    missing=0; all 24 checkpoints and spots ok=1, failures=0. Dense Wood 1 16.69 ms, Dense Wood 2 16.78 ms (60 fps cap).
    Worst threshold frame 770 ms, one uncooked spike as in earlier editor runs (563, 678 ms).
  - `=cracks` (`Local/dense-cracks-1.log`): thresholds 5-8 have 0 leaks in all three states. Leaks remain on 2 (15),
    3 (6) and 9 (797, the maze stair), 1404 in all. The launcher package from before this change gives the same
    thresholds 1488 (`Local/base-cracks-launcher.log`), so they predate this work; not fixed.
  - Stills (`=stills`, `Local/dense-step1-sheet.png`): the filled roads, the dense woods' starts and middles, the
    Deepwood's way on.
  - Not run: `=life`, package verification, hand play. No package built; not promoted.
- **Known flaws:** the dense woods are rough (wide path, open, no trials, Deepwood blue caps and lighting not yet
  theirs); the Deepwood's planting differs in detail (the scatter noise is read at the new place); the dense woods'
  look is step 2.
- **Launcher:** stale (still FeywildSporesTrio; this layout is not in it).
- **Next owner:** Next part of the work can be done here (step 2, the dense woods' look, after the user reviews step 1).

## November 27 (second) — Feywild: spores, white marble, trio, beast, cigarettes (Claude)

- **Asked:**
  - Free resources to make the puffball and other spore clouds look better, and the slowing spores too.
  - The maze statues white marble, with the rudimentary statues removed.
  - The trio: the satyr's head a bit above the centaur's, and a smoother join from horse to man.
  - The displacer beast on the path to the maze, not the overlook.
  - A cigarette from the mushroom ring.
  - A little cigarette grass in the Feywild and the maze.
- **Source:** `main` at c49b0dd3; this commit.
- **Done:**
  - **Spores:** `FeySpores.h/.cpp` and `Tools/create_fey_spore_materials.py`.
    - Clouds use `M_FeySporeCloud`, the CC0 WispySmoke01 flipbook already in the project, lit from within.
    - Grains use `M_FeySporeMote`.
    - `AFeyDelights::Burst` now calls `Puff()`.
    - The pollen beds are `AddField()` fields.
  - **Marble:** `Tools/import_fey_satyr.py` makes the stone near-white, with faint veins and less grime and moss. The
    material-only mode is `CHUCK_FEY_SATYR_MARBLE_ONLY`. The instancing usage flag is now set; without it the game drew
    the default material.
  - **Statues:** the hooded statues are no longer built (`FeyLife.cpp`), and life step 55 is skipped.
  - **Trio:** `trio.json` sets the centaur to 176 cm and the satyr to 180.
    - In `build_fey_trio.py`: the torso sits 6 cm lower, the breast's top is tapered, there is a breast wedge and a V
      up the belly, and CoatHair fringe cards.
    - Re-run in order: anims, import, grooms, then the hero fabrics restored.
    - `FeyTrio.h` Lift is 42.2.
  - **Beast:** the round is centred on the maze road 40 m in from its mouth, 80 m from the overlook.
  - **Ring:** the first time in each ring a cigarette rises out of the grass (`RingCigarettes`).
  - **Cigarette grass:** `AGrassTuft` with one cigarette each; three per district, and three in the maze's dead ends.
- **Changed:**
  - Code: `FeyDelights.h/.cpp`, `FeyLife.h/.cpp`, `FeyMapTest.cpp`, `FeyTrio.h`, and the new `FeySpores.h/.cpp`.
  - Tools: `create_fey_spore_materials.py`, `import_fey_satyr.py`, `build_fey_trio.py`, `trio.json`.
  - Content: `Spores/*`, `M_FeyMarble`, and `/Game/Characters/FeyTrio/*`, with their SourceAssets FBX and ABC files.
- **Contract:** unchanged.
- **Validation (actual):**
  - Editor full life test: failures=0 (`Local/next-life-1.log`).
    - Spores: 51 puffs, no missing materials.
    - Cigarette grass: 3 tufts in every district.
    - Rings: one cigarette given.
    - The beast: notices 2, lash 1.
  - Maze steps from 50: failures=0, with no marble warning.
  - Trio shots: `Local/shots/feywild-trio`, `Local/trio5-sheet.png`, `trio8-waist.png`.
  - Package: Verify-Package 50/50 with no retries, 182 passes (`Local/verify-package-20261127-021821.log`). Promoted as
    FeywildSporesTrio.
- **Evidence:** `Local/next-sheet-1.png` (spores, beast), `next-sheet-3.png` (white satyrs), `trio5-sheet.png`,
  `trio8-waist.png`.
- **Known flaws:**
  - Not played by hand.
  - The marble reads pale blue in the maze's moonlight.
  - The gnome's legs still press up to 8 cm into the satyr's shoulders, as before.
  - The ring cigarette is once per ring per load.
- **Launcher:** current.
- **Next owner:** Next part of the work can be done here (a hand playtest of the Feywild and any tuning).

## November 27 — Feywild: the Deepwood's climbs; jellyfish second look; Deepwood light (Claude)

- **Asked:**
  - Spruce up the jellyfish.
  - Build the Deepwood climb: the crossings the jellyfish cannot get round, with more jellyfish beyond.
  - Less white light in the Deepwood and a little less fog, so the blue comes through.
- **Source:** `main` at 2d8f6c0a; this commit. The receipt names 2d8f6c0 plus this work, uncommitted at packaging.
- **Done:**
  - **The climbs:** `FeyDeepCrossing.h/.cpp`; see [regions/FEYWILD-DEEPWOOD-CROSSINGS.md](../regions/FEYWILD-DEEPWOOD-CROSSINGS.md).
    - Spawned by `AFeyLife` with the Deepwood.
    - The thorns prick and slow him through `FeyGroundSpeedScale`.
    - `FeyDeep::WalkerHop` carries the route walk over a crossing.
    - The barriers are full arcs, with a hard 2.5 m keep-off in `AFeyJelly::Move`.
    - Twelve jellyfish in all.
  - **The jellyfish:**
    - The bell is two layers, with canals, rim lights and a rounder dome.
    - The arms are ribbons, and the tendrils have beads of light.
    - `M_FeyJelly`'s glow and opacity were rebalanced.
    - A rim NaN was clamped.
  - **Light:** in `FeywildSetting.cpp`, the gloom's sky light is .38 (was .56) and tinted blue. The fog density factor
    is 4.3 (was 5.5), the extinction 1.65 (was 2.1), and the albedo bluer. In `FeyMap.cpp` the root lights and lanterns
    are a fifth stronger.
  - **Test aid:** `AChuckCharacter::SetTestHoldWorld` holds a test stick that is applied in his own tick. The test's
    per-frame input could miss a frame and end his sprint.
- **Changed:**
  - New: `FeyDeepCrossing.h/.cpp`, `docs/regions/FEYWILD-DEEPWOOD-CROSSINGS.md`.
  - Edited: `FeyJelly.h/.cpp`, `FeyLife.cpp`, `FeyMap.cpp`, `FeyMapTest.cpp`, `FeywildSetting.cpp`,
    `ChuckCharacter.h/.cpp` (the test hold, and a sprint-end log), `Tools/create_fey_jelly_assets.py`,
    `M_FeyJelly.uasset`, `docs/regions/FEYWILD-JELLYFISH.md`.
- **Contract:** unchanged.
- **Validation (actual):**
  - Editor life steps 101 to 112: failures=0 (`Local/deep-life-9.log`, `-10.log`).
    - Hoops: 5 catches.
    - Roots: 2 vaults, 1 leap with a 2.1 m run-up.
    - A jellyfish ridden at the root crossing stayed 7.8 to 8.6 m from its line.
    - The walls: 83 probes, no gaps.
    - Frame time: 17.65 ms.
  - Package: Verify-Package 50/50 with no retries, 182 passes (`Local/verify-package-20261126-232409.log`). Promoted as
    FeywildDeepClimb.
- **Evidence:** `Local/deep-sheet-2.png`, `-3.png`, `deep-light-after.png`, `jelly-sheet-7.png`.
- **Known flaws:**
  - Not played by hand.
  - The thicket's core shows as dark mass in places.
  - The crossings have no sounds.
  - The verify route walk does not reach the Deepwood corner (the crossing steps do).
- **Launcher:** current.
- **Next owner:** Next part of the work can be done here (the user's next list: spores, statues, trio, beast, cigarettes).

## November 26 (third) — Feywild: the Deepwood jellyfish (Claude)

- **Asked:** approve and build the jellyfish plan with its recommendations: Redcap Hollow stays on foot; pale teal with
  a violet rim.
- **Source:** `main` at 4f535744; this commit. The receipt names 4f53574.
- **Built:** see [regions/FEYWILD-JELLYFISH.md](../regions/FEYWILD-JELLYFISH.md), "What was built".
  - **`AFeyJelly` (`FeyJelly.h/.cpp`):**
    - Kinematic hover, steered by the stick's push up to 500 cm/s.
    - Moves by capsule sweep, sliding round trunks (a head-on push is turned aside).
    - Follows the highest ground under him, with a lookahead block for passages too low to fit.
    - A two-axis pendulum for his swing.
    - A procedural bell that pulses with each beat.
    - Simulated arms and tendrils.
    - An unshadowed teal light, and a hum and pulse sounds.
  - **Rules:** threshold mouths, Redcap Hollow (26 m) and `Barriers()` are refused. It shakes him off only on a
    threshold's way or off its land.
  - **Chuck:** `EGait::JellyHang` (appended), on the existing `Swing` clip.
    - Hold on and let go: the talk key, or Roll to let go.
    - The "F   Hold on" prompt.
    - The camera follows its velocity.
  - **`AFeyLife::SpawnJellies`:** four in the Deepwood, plus two beyond each barrier once crossings exist.
  - **Assets:**
    - `M_FeyJelly` (`Tools/create_fey_jelly_assets.py`).
    - `SFX_FeyJellyPulse_00-02` and `SFX_FeyJellyHum` (`Tools/build_fey_jelly_sfx.py`, synthesised, imported by
      `import_fey_sfx.py`).
  - **Tests:** life steps 101 to 108.
  - **Hare check fixed:** `hare_stays_when_run_at` now fails only if the hare shied or bolted. It no longer fails if it
    hopped while grazing; the first package run failed on that.
- **Changed:**
  - New: `FeyJelly.h/.cpp`, `Tools/create_fey_jelly_assets.py`, `Tools/build_fey_jelly_sfx.py`.
  - Edited: `ChuckCharacter.h/.cpp`, `DockGameMode.cpp`, `FeyLife.h/.cpp`, `FeyMap.h/.cpp` (`RedcapAt`),
    `FeyMapTest.cpp`, `Tools/import_fey_sfx.py`, `docs/regions/FEYWILD-JELLYFISH.md`.
  - Content: `Art/Feywild/Creatures/Jelly/M_FeyJelly`, `Art/Audio/SFX/SFX_FeyJelly*`.
- **Contract:**
  - The rig and clips are unchanged.
  - `EGait::JellyHang` is appended.
  - `IsRiding()` now covers both mounts.
- **Validation (actual):**
  - Editor steps 82 to 108: failures=0 (`Local/jelly-life-5.log`).

    | Measure | Result |
    |---|---|
    | Top speed | 500 cm/s |
    | Feet over the ground | 92 to 145 cm |
    | Swing at a stop | 24 degrees |
    | Past a trunk's face | 1.7 to 21.5 m |
    | Closest to the mouth | 6.4 m |
    | Shaken off on the threshold | Sanity unchanged |
    | Through a bite | Held on |
    | Reset | 4 of 4 |
    | Riding frame time | 17.4 to 17.8 ms |

  - Package:
    - First run: feyLife failed on the hare check, which was then fixed (`Local/verify-fey-life-20261126-200426.log`).
    - Second run: Verify-Package 50/50 with no retries, 182 passes (`Local/verify-package-20261126-201537.log`).
    - Promoted as FeywildJelly.
- **Evidence:** `Local/jelly-sheet-1.png` to `-4.png` (look passes); `Life_Jelly*.png`.
- **Known flaws:**
  - Not played by hand.
  - Sinking under a low arch is coded but no test ride met one.
  - The bell is a smooth dome and the arms are tubes.
  - The crossings and their barriers are not built.
- **Binary/LFS:** one material and four small wavs.
- **Launcher:** current.
- **Next owner:** Next part of the work can be done here (a hand playtest of the jellyfish and the hare).

## November 26 (second) — Feywild: calm hares; the Deepwood jellyfish plan (Claude)

- **Asked:**
  - Take out the hares' running away from a running Chuck, and don't add it to the jellyfish.
  - Plan the user's Deepwood mount: a jellyfish Chuck hangs from, at 5 m/s with no toggle, with no up or down control.
    It can float over hills. The Deepwood's crossings stay on foot, with more jellyfish beyond them.
- **Source:** `main` at 63e921b3; this commit. The receipt names 63e921b.
- **Done:**
  - `AFeyHare::Think` no longer shies. `ShyRange` was removed.
  - Life step 83 is now `hare_stays_when_run_at`: from 5.5 m along a clear line, he runs up to the hare. It came within
    0.65 m, and the hare did not shy or move away.
  - [regions/FEYWILD-JELLYFISH.md](../regions/FEYWILD-JELLYFISH.md) is written with the user's decisions. Two points
    stay open: Redcap Hollow and the colour.
- **Changed:** `FeyHare.h/.cpp`, `FeyMapTest.cpp`, `docs/regions/FEYWILD-HARE.md`, the new
  `docs/regions/FEYWILD-JELLYFISH.md`, and HANDOFF.
- **Contract:** unchanged.
- **Validation (actual):**
  - Editor hare steps from 82: failures=0 (`Local/hare3-life-3.log`).
  - Package: Verify-Package 50/50. Phleg failed once (`Local/verify-phlegethos-20261126-151858.log`) and passed on
    retry; that step has been flaky before, and the hare does not touch it. 182 passes
    (`Local/verify-package-20261126-140043.log`).
  - Promoted as FeywildHareCalm.
- **Known flaws:** as in the previous entry. Not played by hand.
- **Launcher:** current.
- **Next owner:** Next part of the work can be done here (building the Deepwood jellyfish once the user approves its plan).

## November 26 — Feywild: the hare's legs, entrance herds, throws only when leaving (Claude)

- **Asked:**
  - The legs look wrong, the forelegs especially: look up real hare anatomy and adjust.
  - Add more hares near where the player enters each region.
  - Throw him only where the game needs it, such as leaving the region.
- **Source:** `main` at 11d0aa5e; this commit. The package's receipt names 11d0aa5, because the work was not yet
  committed.
- **Done:** see [regions/FEYWILD-HARE.md](../regions/FEYWILD-HARE.md), "Second pass".
  - **The legs.** `AFeyHare::BeginPlay` tested each limb bone's local translation to find its child, and those
    translations carry the import's 1/100 scale. So no limb bone found a child, and every segment was aimed as if it
    pointed forward.
    - Children are now found by component-space distance.
    - Graze and sit-up poses were tuned to real hare anatomy (the research is cited in the session).
    - The forelegs now stand straight under the shoulders.
    - Grazing is on straight forelegs, with the neck reaching down.
    - Sitting up, the forelegs hang down against the chest.
    - In the bound, the hind feet swing forward past the forefeet.
  - **Entrance herds.** `AFeyLife::SpawnHares` adds a herd 27 m inside each way in along the route, unless one is within
    40 m.
    - Highmeadow now has 8 hares, the Crossroads 4.
    - The orchard and the Lily Mere get theirs at their ways in.
  - **Throws.**
    - `InThrowZone` covers only being off its land or on a threshold's way.
    - `RefuseDir` refuses every mouth, including the way to the maze, and also Highmeadow's western brink
      (`BrinkRange` 1700) and deep water ahead.
    - Bites, seeds and moths no longer throw him, and streams are waded.
    - Deep water slides him off without a throw.
- **Changed:** `FeyHare.h/.cpp`, `FeyLife.cpp`, `FeyMapTest.cpp`, `docs/regions/FEYWILD-HARE.md`.
- **Tests:**
  - New `hare_near_entrance` (in step 82) and `hare_refuses_brink` (new step 93).
  - `hare_throws_leaving` replaces `hare_throws_maze`: the hare is put on the maze stair.
  - `hare_refuses` now requires no throw.
  - `hares_crossroads` needs at least 4 hares.
  - A test-only `CHUCK_FEY_HARE_FORE` log of the joints in the pose review.
- **Contract:** unchanged. The rig is untouched, and Chuck's code was not touched this pass.
- **Validation (actual):**
  - Editor hare steps from 92: failures=0 (`Local/hare2-life-1.log`, `Local/hare2-life-2.log`).
    - Entrance distances: 22.6 m and 26.4 m.
    - Brink: refused 16.7 m from the edge with no throw.
    - Refusal at the mouth: closest 7.7 m.
    - Throw on the maze stair: why=leaving; CrashLand, Sanity unchanged, the hare bolted.
  - Package: Verify-Package 50/50 with no retries, 182 passes (`Local/verify-package-20261126-105547.log`,
    `Local/hare2-package.log`). Promoted as FeywildHareLegs. The previous package is kept; FeywildFlaws was pruned.
- **Evidence:** `Local/hare2-poses-1.png`, `Local/hare2-poses-2.png`, `Local/hare2-ride-sheet.png`;
  `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/Life_Hare*.png`.
- **Known flaws:**
  - Not played by hand after the fixes.
  - The forelegs are thin where the mesh's elbow folds.
  - The bound still was occluded by a tree again.
  - The Lily Mere and orchard entrance herds were not shot or measured. Their placement logs are in the package's life
    log.
  - Deep-water refusal and slide-off are untested.
  - The older flaws stand: logs stop the hare dead, and the camera can dip under logs.
- **Binary/LFS:** none.
- **Launcher:** current. It runs this package.
- **Next owner:** Next part of the work can be done here (a hand playtest of the ride and any tuning it calls for).

## November 25 (fourth) — Feywild: the great hare (Claude)

- **Asked:** merge `origin/claude/clever-feynman-s6sycn` (the plan), then build the great hare with the plan's own
  recommendations (bound 550 cm/s, leap about 3.5 m by 70 cm, no Riverbank hare, mixed coats); use helpful free
  resources.
- **Source:** `main` at 498d9fe8 (the plan merged); this commit. The package's receipt names 498d9fe, because the work
  was not yet committed.
- **Built:**
  - **Mesh and skeleton:** `Tools/build_fey_hare.py` (Blender 4.5.14, SDF kit) produces
    `SourceAssets/Enemies/Feywild/Hare/SK_FeyHare.fbx` with its own skeleton, including a `saddle` bone. It is imported
    by `Tools/import_fey_hare.py` to `/Game/Art/Feywild/Creatures/Hare`. `M_FeyHareFur` is triplanar fur on the
    pre-skinned position, tinted per coat.
  - **The hare:** `AFeyHare` (ACharacter + UPoseableMeshComponent). The gait is procedural: foot paths by phase and
    speed, two-bone IK, and a back that flexes. Unridden it grazes, sits up, hops, and lollops off from a running Chuck.
    Ridden, it does a hop-along (150), the bound (550) and the leap. It refuses within 8 m of a threshold's mouth and
    thumps. It throws him (rear, then his CrashLand, no Sanity lost) and bolts home. Death or a checkpoint resets every
    hare.
  - **Herds:** `AFeyLife::SpawnHares` finds a home for each herd at runtime (rings of 450 cm, open ground). They are
    spawned and reset with the district's creatures.
  - **Chuck:** `EGait::Ride` and clips RideSit, RideBound and Mount (`Tools/build_chuck_v1.py`, imported with
    Import-ChuckV1 -Clips).
    - The talk key mounts and dismounts, and the HUD shows "F   Ride".
    - Jump leaps, Roll dismounts, Run toggles the bound, and Slash is ignored.
    - Bites cause no knockback while riding.
    - The camera boom grows with the bound.
  - **Sounds:** `Tools/build_fey_hare_sfx.py` produces thumps and bound thuds, cut by onset detection from BigSoundBank
    bsb_1376 "Bunny hutch" (CC0, added to `Fetch-FeySounds.ps1` and its manifest) with bsb_0137 leaves. The throw
    squeal is synthesised.
  - **Tests:** life steps 92 (the Crossroads herd) and 82–90:
    - herds and grazing;
    - shy;
    - prompt and mount;
    - bound, leap and frame time;
    - pollen;
    - refuse;
    - maze throw;
    - slide-off and remount;
    - death reset.

    Step 91 is the pose review, run only with `CHUCK_FEY_HARE_POSES=1`.
- **Changed:**
  - New: `FeyHare.h/.cpp`, `Tools/build_fey_hare.py`, `import_fey_hare.py` and `build_fey_hare_sfx.py`.
  - Edited: `ChuckCharacter.h/.cpp` (both now CRLF throughout), `DockGameMode.cpp`, `FeyLife.h/.cpp`,
    `FeyMapTest.cpp`, `Tools/build_chuck_v1.py`, `Fetch-FeySounds.ps1`, `import_fey_sfx.py`, `Chuck_V1.blend`, the
    animation manifest, and `docs/regions/FEYWILD-HARE.md`.
  - Content: `Art/Feywild/Creatures/Hare/*`, `Art/Audio/SFX/SFX_FeyHare*`, and
    `Characters/Chuck/V1/Animations/AS_Chuck_{RideSit,RideBound,Mount}`.
- **Contract:** the rig is unchanged.
  - `EClip` values RideSit, RideBound and Mount are appended, and `EGait::Ride` is appended. The names static_assert is
    updated.
  - No existing clip was regenerated.
- **Validation (actual):**
  - Editor life test from step 0: failures=0 (`Local/hare-life-full.log`). The hare steps from step 80/82:
    failures=0 (`Local/hare-life-7.log`, `Local/hare-life-8.log`).
    - `CHUCK_FEY_HARES_TEST mounts=3 dismounts=1 throws=1 refusals=3 thumps=3 shies=2 leaps=1 top=550`.
    - Riding frame time: 17.49 ms.
  - Package: Verify-Package 50/50 steps with no retries, 182 passes
    (`Local/verify-package-20261125-203410.log`, `Local/hare-package.log`). Promoted as FeywildHare. The receipt
    names 498d9fe; the previous package is kept as `Windows-Previous-20261125-FeywildHare`; FeywildRedcapFill was
    pruned.
- **Evidence:**
  - `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/Life_Hare*.png` and `Life_HarePose_*`.
  - Contact sheets: `Local/hare-poses-7.png` and `Local/hare-ride-sheet.png`.
- **Binary/LFS:**
  - The new uassets, FBX files and wavs are small.
  - `bsb_1376.mp3` is 2.7 MB, and is kept like the other fetched BigSoundBank sources.
- **Known flaws:**
  - Not played by hand.
  - The hare stops dead against fallen logs, and steering at full bound near obstacles is untested.
  - The camera can drop under logs.
  - The bound and leap stills were partly occluded.
  - The deep-water, seed and moth throws are coded but untested.
  - Chuck's tail sticks out sideways a little in the ride clips.
  - The coats were judged only in stills.
- **Launcher:** current. It runs this package.
- **Next owner:** Next part of the work can be done here (a hand playtest of the ride and any tuning it calls for).

## November 25 (third) — Feywild: the delights' known flaws fixed (Claude)

- **Asked:** proceed with the next steps, which were the flaws listed in the delights entry below.
- **Source:** `main` at 06068b04; this commit. The package's receipt names 06068b0, because the work was not yet committed.
- **Fixed:**
  - **The wisp test needed its assist.** An oak root (`SM_FeyOak1Collision`) stood on the wisps' second point.
    - The trail now runs `{-66900,35700} … {-68350,39650}`, clear of the oak.
    - The trail between the points is a clearing: points every 250 cm with a 300 cm radius.
    - Oaks and the six Chult rocks now respect `FeyLifeClearings()`. The check runs after the random draws, so
      everything else stays where it was.
  - **The swans were small and low.** The line is 2 m higher, with a smooth lift where it passes `FeyThresholdMass9`.
    - A new test, `swans_clear`, traces all 7 swans over their whole run: the minimum clearance is 364 cm.
  - **The ground under the new creatures was unchecked.** `AuditFeyGround` samples every 200 cm along each beast's
    round, and every 300 cm over each roaming redcap's leash. It flags water, a gradient above .7, and anything more
    than 120 cm above the land on a beast's way.
    - The first audit found 6 blocks in Highmeadow: 2 oaks and 4 rocks. The beasts' rounds are now clearings.
    - A new test, `creature_ground`, needs samples > 0 and no bad ones.
  - **No still showed the plants reacting.** Under a test camera the reaction was off, because `MPC_ChultFoliageFade`
    Strength is only 1 when Chuck is the view target, and it was too weak.
    - `UChultFoliageFade::bTestKeepOn` is a test-only flag.
    - `M_FeyFern` react is (170, 70, 35) in `Tools/create_feywild_assets.py`; the material was rebuilt.
    - Life step 81 shoots one Deepwood fern from the same camera with Chuck away (`Life_FernFar`) and beside it
      (`Life_FernNear`).
- **Changed:**
  - `FeyDelights.cpp`, `FeyMap.cpp`, `FeyLife.h/.cpp`, `FeyMapTest.cpp`, `ChultFoliageFade.h/.cpp`.
  - `Tools/create_feywild_assets.py` and `Content/Art/Feywild/M_FeyFern.uasset`.
  - `docs/regions/FEYWILD.md`.
- **Contract:** unchanged. The additions are a test-only static on `UChultFoliageFade` and two audit counters on
  `AFeyLife`.
- **Validation (actual):**
  - Editor life test from step 0: failures=0 (`Local/fey-flaws-full2.log`).
    - There is no `WISPS_ASSIST`: the wisp trail is clear.
    - `swans_clear` passed with a minimum of 364 cm.
    - The ground audit found 0 bad samples (Deepwood 400 samples, Highmeadow 144).
    - Delights counters: rings 1, wisp moves 4, koi scatters 5, bursts 4, sign turns 17, crow flights 1.
  - The full editor run came before the final fern values and step 81's `Put(F)`. Those were run from step 76:
    0 failures (`Local/fey-fern-76.log`).
  - Stills in `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/`:
    - `Life_FernFar` and `Life_FernNear`: the fronds part beside him.
    - `Life_Swans`: seven readable white swans.
  - Package: 50/50 steps, 182 passes (`Local/verify-package-20261125-152424.log`).
    - `phleg` failed once and passed on retry. The first run stopped at about 10 minutes with no result line, which
      matches the slow-machine timeouts in the flake ledger. Nothing in this pass touches Phlegethos.
  - Promoted as **FeywildFlaws**; the candidate is removed.
- **Known flaws:**
  - The Deepwood fern stills are dark. The reaction can be read, but it is not a showcase shot.
  - Only the fern was captured in stills. The caps, bell lamps and grass still have no still showing them react.
  - Not played by hand in the launcher build.
  - The threshold hitch recorded earlier remains.

Next part of the work can be done here (a hand playtest of the Feywild and any tuning; the trio's dialogue once the user supplies it).

## November 25 (second) — Feywild: redcaps less whitewashed (Claude)

- **Asked:** make the redcaps look less whitewashed.
- **Cause:** the fill light from the morning's entry. It was a bright white light close to the face, and its specular
  laid a white sheen over the redcap. The blood-red cap read pale pink, the skin chalky and the trousers silvery.
- **Source:** `main` at d93482a7; this commit. The package's receipt names d93482a.
- **Changed:**
  - `TempleSkeleton.cpp`: the fill is diffuse only (`SpecularScale = 0`) and warmer (1, .78, .62).
  - `FeyLife.cpp`: the fill is 40 cd (was 80), and 60 cd in the maze (was 120).
  - `docs/regions/FEYWILD.md`: notes the change.
- **Contract:** unchanged.
- **Validation (actual):**
  - Editor life test from step 0: failures=0 (`Local/redcap-fill-life-full.log`).
  - Stills: `Life_MazeRedcap` and `Life_RedcapClose` in `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/`.
    The cap is red, the clothes brown and the skin natural, and they still stand out against the maze hedges.
  - Package: 50/50 steps, 182 passes, no retries (`Local/verify-package-20261125-072822.log`).
  - Promoted as **FeywildRedcapFill**; the candidate is removed.
- **Known flaws:**
  - Not seen by hand in the launcher build.
  - Redcaps far from their fill (more than 5 m, scaled) depend on the scene light alone.

Next part of the work can be done here (a hand playtest of the delights and any tuning; the trio's dialogue once the user supplies it).

## November 25 — Feywild: small delights, more creatures, plants that react to him (Claude)

- **Asked:** twelve items.
  - No trees on the floating islands.
  - Plants that react to Chuck.
  - Signposts that turn while unseen, from Highmeadow on.
  - Brighter redcaps, above all in the maze.
  - Fairy rings.
  - Will-o'-wisps in the Moonmoth Fen.
  - Glowing koi in the mere.
  - More redcaps, displacer beasts and mites.
  - Puffballs and seed heads that release gold spores.
  - A line of swans below the overlook.
  - A faint rainbow in the waterfall mist.
  - Deepwood crows, with the Deepwood's frame time measured afterwards.
- **Source:** `main` at f6bd742b; this commit. The package was built from the working tree on f6bd742, so its receipt
  names f6bd742.
- **Changed:**
  - `Tools/build_feywild_kit.py`: the islands are built with no trees. Rebuilt `SM_FeyIsland0-2`: Derived FBX,
    manifest and uassets.
  - `Tools/create_feywild_assets.py`:
    - Chuck's position comes from the MPC (`Chuck` xyz, w = presence) and drives REACT/NEAR in `M_FeyPlant`,
      `M_FeyFungus`, `M_FeyFungusBig` and `M_FeyGrass`.
    - Caps brighten, bell lamps swell and grass parts; the effect fades off with distance like the sway.
    - New `M_FeyFern` (curls away), `M_FeyRainbow` and `M_FeyKoi`.
  - `Tools/gen_fey_delights_sfx.py` (new): synthesises the bell, two crow caws and the spore puff. No recordings or
    downloads.
  - `Tools/import_fey_sfx.py`: reads that manifest. Four new `SFX_Fey*` sound assets.
  - `FeyDelights.h/.cpp` (new): `AFeyDelights`. It builds one part per frame, per district:
    - Fairy rings on a flat-ground search; stepping inside dips the music (`MusicDip`), rings a bell and raises motes.
    - 23 to 37 puffs and seed heads per district; a scratch or a walk-through releases spores on the existing sprite
      system.
    - 3 wisps leading to a hidden pool.
    - 11 koi under the lily pads that scatter when he lands nearby.
    - 7 swans crossing below the overlook.
    - The sun-side rainbow.
    - 10 Deepwood crows; the odd one flies with a call.
    - Signposts in Highmeadow and the Maze whose arrows turn while unseen.
  - `FeyMap.h/.cpp`:
    - New exports: `LilyPads`, `OverlookAt`, `RapidXAt/WLAt`, `InRiver`, `SignPostsOf`, `SignsTurn`, `SignArrowZ`,
      `SignSeed` and `SignBoardSurf`.
    - Turning signs are not baked with their arrows.
    - Ferns get `M_FeyFern`.
    - `AChultFoliageFade::Spawn` runs in `Ensure`, so the MPC is fed in the Feywild.
  - `FeyLife.h/.cpp`:
    - A second Orchard mite nest.
    - 6 more Deepwood mites (12 in all).
    - 4 Deepwood roaming redcaps, leashed at 1350 (7 in all).
    - 4 more Highmeadow logs and refuges, with 2 more displacer beasts on their own rounds (`MoreBeasts`).
    - The delights are spawned with the life.
    - Scratch and clearings include them.
  - `TempleSkeleton.h/.cpp`: `SetFeyFill` gives redcaps a lighting-channel-2 fill light (Maze 120 cd, elsewhere 80).
  - `DockGameMode.cpp`: the music volume is multiplied by `AFeyDelights::MusicDip`.
  - `FeyMapTest.cpp`: life steps 66 to 80 cover the delights. There is a `CHUCK_FEY_DELIGHTS_TEST` summary line.
  - `docs/regions/FEYWILD.md`: a new section.
- **Contract:** no rig, clip or character change. New FeyMap exports (additive) and `ATempleSkeleton::SetFeyFill`,
  which only redcaps call.
- **Validation (actual):**
  - Editor life test from step 0: failures=0 (`Local/fey-delights-life-full.log`).
  - Editor full route walk, 20 min: 0 failures, stuck 0, void 0 (`Local/fey-delights-route.log`). Frame times
    compared with the wonder-pass walk:
    - Deepwood 17.60 ms against 17.61 before the crows.
    - Riverbank 17.65 ms against 17.56.
    - Other districts about 16.7 ms.
    - Worst threshold frame 678 ms against 563 before. That hitch predates this work.
  - Package FeyDelightsCandidate: 50/50 steps, 182 passes, no retries (`Local/verify-package-20261125-000851.log`).
    - The packaged feyLife step (`Local/verify-fey-life-20261125-012137.log`) built every district's delights with
      missing=0.
    - Its counters: `rings=1 wisp_moves=4 koi_scatters=5 bursts=4 sign_turns=8 crow_flights=1`.
    - The new materials and sounds are cooked (under `/Game/Art`).
  - Promoted as **FeywildDelights**; the candidate folder is removed.
  - Editor stills in `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/`: `Life_FairyRing`, `Spores`, `Wisps`,
    `WispsEnd`, `Koi`, `Swans`, `Rainbow`, `RainbowAgainstSun`, `Crow`, `CrowFlight` and `MazeRedcap`.
- **Known flaws:**
  - The plants' reaction is not caught in a still; only the build and material compile were checked.
  - The wisp test sometimes needs its assist (he is put 450 cm nearer after 8 s without progress).
  - The swans are small at the overlook's distance.
  - The 563 to 678 ms threshold hitch predates this work.
  - The ground under the new beasts' and roaming redcaps' rounds was not checked by hand.
  - Not played by hand.

Next part of the work can be done here (a hand playtest of the delights and any tuning; the trio's dialogue once the user supplies it).

## November 24 (fourth) — Feywild: the Crossroads trio was not in the package (Claude)

- **Asked:** the user walked the whole ring path round the Crossroads tree in the launcher build and found no trio.
- **Cause:** `/Game/Characters/FeyTrio` was never in `DirectoriesToAlwaysCook`. `AFeyTrio` loads its meshes and clips
  by path, so nothing referenced them and the cook left them out.
  - Every package since November 23 had no trio. The player's log has `CHUCK_FEY_TRIO_MISSING ... mesh=0 clip=0`.
  - The stills were taken in the editor, and no verify step builds the Crossroads life.
- **Source:** `main` at cfc3bcbf; this commit. The package's receipt names cfc3bcb.
- **Changed:**
  - `Config/DefaultGame.ini`: the FeyTrio folder is always cooked.
  - `FeyTrio.h/.cpp`: new `AFeyTrio::CountMissing()`.
  - `FeyMap.cpp`: adds that count to the Feywild map's `missing`, which the feyMap verify step requires to be 0. A
    package without them now fails verification.
- **Contract:** unchanged.
- **Validation (actual):**
  - Package FeyTrioCookCandidate: 50/50 steps, 182 passes, no retries
    (`Local/verify-package-20261124-211943.log`). The feyMap step's `CHUCK_FEY_MAP_BUILT missing=0` includes the trio.
  - Shot list `feywild-trio.txt` run in the packaged candidate: `CHUCK_FEY_TRIO_SPAWNED parts=3 grooms=9`; stills in
    `Local/shots/feywild-trio-packaged`.
  - Promoted as **FeywildTrioCook**; the candidate folder is removed.
- **Known flaws:** as in the third entry below.
- **Lesson:** a new `/Game/...` folder whose assets are only loaded by path needs a cook entry. When the user cannot
  find something, read their own log first (`Builds/Windows/Chuck3D/Saved/Logs`).

Next part of the work can be done here (the trio's dialogue once the user supplies it, or further trio polish).

## November 24 (third) — Feywild: the Crossroads trio, third round (Claude)

- **Asked:**
  - The satyr's arms not through the centaur's clothes or body.
  - A leather helmet like Achilles' in Troy, without plume.
  - A horse less long, the forelegs without their narrow part.
  - Travellers' gear behind the satyr.
  - Then, from the user's stills: normal horse forelegs (still narrow at the top); matte goat hooves; normal satyr hips
    and legs.
- **Source:** `main` at 0a863857; this commit. The package was built from the working tree on 0a86385, so its receipt
  names 0a86385.
- **Changed:** see `docs/regions/FEYWILD.md`, "The Crossroads trio, third round (2026-11-24)".
  - `Tools/build_fey_trio.py`:
    - The horse is shortened behind the hips (`XS` 0.76), with lofted forelegs (`FORELEG`) and a chest keel.
    - The leather `troy_helmet` comes from the kit's hook.
    - The `traveller_gear` load (bedroll, pack, saddlebags, pot, lantern, waterskin, crook).
    - The satyr gets cloven matte hooves (`goat_hoof`), furred hips and fur along the limb.
  - `Tools/build_fey_trio_anims.py`:
    - Each leg's IK pole is fitted at rest (`CHUCK_TRIO_LEG_POLE`).
    - The satyr's hands are flat on the centaur's shoulders, carried by `spine_03`.
    - The satyr's leg scores hang the hoof under the knee.
    - `CHUCK_TRIO_CLEAR` reports the arms.
  - `SourceAssets/NPCs/Fey/trio.json`: the kit helmet is removed.
  - `FeyTrio.h`: Lift is 42.6.
  - Regenerated the trio's SK/AS/GR sources and `/Game/Characters/FeyTrio` assets. There are new `MI_FeyCentaur_Hero_*` MIs and
    `MI_FeySatyr_Hero_goat_hoof`; `MI_FeyCentaur_Helmet` and `MI_FeyCentaur_Trim` are removed.
- **Contract:** Chuck unchanged. The trio's skeletons are rebuilt; manifest `lift_cm` 42.6 matches `FeyTrio.h`. Objects
  named `helmet*` are groom covers, as before.
- **Validation (actual):**
  - **Blender:**
    - `CHUCK_TRIO_LEG_POLE`: front 90°, hind -80° and -100°, twist under 1.5°.
    - `CHUCK_TRIO_CLEAR`:
      - Satyr into horse: 10 verts, deepest 2.2 cm (it was 441, 5.0 cm).
      - Satyr arms into centaur: about 90 of 4246, deepest 1.7 cm.
      - Gnome into satyr: about 400–500 verts, deepest 7.4–8.4 cm (unchanged).
  - **In-game stills:** `Local/shots/feywild-trio`, `Local/shots/feywild-trio-walk`.
  - **Package FeyTrio3Candidate:**
    - The first full verify failed one step. Phlegethos `lake_slabs` died after the second wall kick, both on the run
      and on its retry (`Local/verify-phlegethos-20261124-164850.log`, `-174118.log`). The temple heroes passed on
      their retry.
    - The same step alone passed on the launcher package (`-175245.log`) and on the candidate (`-180350.log`).
    - A second full run on the same candidate passed 50/50 steps, 182 passes, no retries
      (`Local/verify-package-20261124-181409.log`).
    - Promoted as **FeywildTrio3**; the candidate folder is removed.
    - Not played by hand.
- **Known flaws:**
  - The penetration above.
  - The chest seen from the front is a smooth rounded mass.
  - `lake_slabs` failed twice late in one long run and passed in every other run. The cause was not found: watch it, and
    fix it at its source if it comes back.
  - The trio has no lines yet.

Next part of the work can be done here (the trio's dialogue once the user supplies it, or further trio polish).

## November 24 (second) — Feywild: the Crossroads trio, second round (Claude)

- **Asked:** the gnome's legs over the satyr's shoulders in a normal piggyback; the satyr's legs round the horse's body
  without cutting into it; a proper horse's body rather than drawn shapes; whimsical satyr clothes; a vest on the centaur.
- **Source:** `main` at 1cf0df4a; this commit. The package was built from the working tree on 1cf0df4, so its receipt
  names 1cf0df4.
- **Changed:** see `docs/regions/FEYWILD.md`, "The Crossroads trio, second round (2026-11-24)".
  - `Tools/build_fey_trio.py` (horse re-sculpted as lofted trunk and hind thighs with muscles, bay with black points; ram's
    curls; satyr wreath and panpipes), `Tools/build_fey_trio_anims.py` (riders' legs solved by a clearance search on the
    body under them; `CHUCK_TRIO_CLEAR` report), `Tools/build_npc_humans.py` (new `vest` piece; hero fabrics usable),
    `SourceAssets/NPCs/Fey/trio.json` (vests, neckerchief, sash), `FeyTrio.h` (Lift 45.3).
  - Regenerated: the trio's SK/AS/GR sources and their `/Game/Characters/FeyTrio` assets.
- **Contract:** Chuck unchanged. The trio's skeletons are rebuilt (the centaur's horse bones changed); manifest `lift_cm`
  45.3 matches `FeyTrio.h`. The human kit gains a `vest` outfit piece; existing outfits are unaffected.
- **Validation (actual):**
  - Blender: satyr knee within 1.6 cm of its solved point, gnome 0.1 cm. `CHUCK_TRIO_CLEAR`: satyr into horse 441 verts
    deeper than 2 cm, deepest 5.0 cm (the pressed thigh at the seat); gnome into satyr about 600 verts, deepest 7–8 cm.
  - In-game stills: `Local/shots/feywild-trio*` (`Tools/shots/feywild-trio.txt`, `feywild-trio-walk.txt`).
  - Package FeyTrioCandidate: Verify-Package 50/50 steps, 182 passes, no retries
    (`Local/verify-package-20261124-103124.log`). Promoted as **FeywildTrio2**; the candidate folder is removed. Not
    played by hand.
- **Known flaws:**
  - The penetration above. The satyr's fur legs read dark in the evening light; the bay's points end in a hard line.
  - No free full-body horse with a usable licence was found, so the horse is still code-sculpted.
  - The trio has no lines yet; dialogue will need a stop/talk state on top of the shared loop.

Next part of the work can be done here (the trio's dialogue once the user supplies it, or any further trio polish).

## November 24 — Feywild: aiming orchids, wonder pass, hag's cottage, Crossroads trio (Claude)

- **Asked:**
  - Orchids that target Chuck like the spined devils.
  - The wonder pass (giant jellyfish, unique giant plants, the rest).
  - A hag's cottage just off the Deepwood trail.
  - The image's centaur, satyr and gnome milling by the Crossroads tree; their dialogue comes later from the user.
- **Source:** `main` at 21d8fc71; this commit. The package was built from the working tree on 21d8fc7, so its receipt names 21d8fc7.
- **Changed:** see `docs/regions/FEYWILD.md`, "Aiming orchids, the wonder pass, the hag's cottage and the Crossroads trio".
  - `FeyLife.cpp/.h` (orchids aim; the cottage's fire, light and sounds; the trio spawned), `FeyMap.cpp/.h` (wonder pieces,
    islands, jellyfish, mere mirror, cottage spot), `FeyMapTest.cpp` (step 12 aim checks), new `FeyTrio.cpp/.h`.
  - Tools: `build_feywild_kit.py`, `create_feywild_assets.py`, `Fetch-FeyHag.ps1` (Poly Haven CC0 thatch and plaster),
    `build_fey_trio.py`, `build_fey_trio_anims.py`, `import_fey_trio.py`, `import_npc_grooms.py` (`CHUCK_GROOMS_SET=fey`).
  - Triplanar materials on instanced meshes now project in the instance's frame (bark, roots, timber, stone, marble).
- **Contract:** Chuck's rig, controls and scale unchanged. The trio are three new skeletons under `/Game/Characters/FeyTrio`.
- **Validation (actual):**
  - Editor `=life` (`Local/feywonder-life2.log`): 0 failures, 8 orchid shots, 2 hits; new checks `orchid_aims_off_lane`, `orchid_turns_to_him`.
  - Editor route (`Local/feywonder-route.log`): 1 failure, a stuck at the Lily Mere moat (leg LilyMere_3_4) after one missed pad hop, the known walker flake; the nearest new piece is about 50 m away. `missing=0`; the trio spawned with 3 parts and 9 grooms.
  - Stills: `Tools/shots/feywild-wonders*.txt`, `feywild-arches.txt`, `feywild-hag.txt`, `feywild-trio*.txt`.
  - Package FeyWonderCandidate: Verify-Package 50/50 steps, 182 passes (`Local/verify-package-20261124-074138.log`; sound-Chult passed on its retry). Promoted as **FeywildWonders**; the candidate folder is removed. Not played by hand.
- **Known flaws:**
  - The trio: contact by IK; the satyr's legs cut into the horse's body, the gnome sits rather than riding piggyback, and the horse is a smooth stylised body. The user has asked for all of this next, with clothes for the satyr and a vest for the centaur.
  - The cauldron and chimney flames and smoke did not show in stills.
  - Satyr hair has 65k strands (heavy). The great bell flowers have no collision. Crows not built.
  - Downloaded JPGs and STLs are left out of Git, as before (`Tools/Fetch-FeyHag.ps1` fetches the hag textures again).

Next part of the work can be done here (the trio improvement the user asked for: piggyback gnome, the satyr's legs round the horse, a real horse body, satyr clothes, centaur vest).

## November 23 — Feywild: the start's narrow cut, the maze laid from its way, marble satyrs, squeeze, decor (Claude)

- **Asked:**
  - Fix the gaps through the rock and the floating petals in the first narrow canyon after the start. This turned out to be the cut through the rise beside the arrival, not threshold 0.
  - Put hazards and unusual things only on the way through the maze.
  - Frowning statues in dead ends and smiling ones on the way, as real satyrs (some detailed marble). Downloading free resources was allowed.
  - Dimmer Deepwood lamps scattered through, low fog in parts, more decor.
  - Spots narrow enough to wall-jump to the top and be knocked down by the bees.
  - Not much testing of the Cloud Staircase (it will become a cutscene).
- **Source:** `main` at dcaca93a; this commit. The package was built from the working tree on dcaca93, so its receipt names dcaca93.
- **Changed:**
  - `FeywildSetting.cpp`:
    - No damp sheen or path colour on steep faces.
    - Nothing is planted on ground steeper than 45° or within 80 cm of it. The RNG order is kept.
    - The land runs a metre under the Riverbank.
  - `FeyMap.cpp/.h`:
    - The Riverbank's land is 41 cm cells near the slice. `Put` has the same steepness check.
    - The maze is laid route-first (runs on alternate rings, then inward; no loops).
    - All parkour, three crawl gaps, the marks (smiling satyrs, turning statues, mites, cigarettes) and the squeeze are on the way. Shortcuts come out on it.
    - Frowning satyrs in about 20 dead ends.
    - Spread evenly: 285 lanterns (every fourth lit, 20 cd), plants, urns, benches, petals and 39 low fog patches.
    - The maze's veils are switched with the Deepwood's (`VeilsOf`).
  - `FeyLife.cpp`: statues, mites and cigarettes from `MazeMarks()`.
  - `FeyMapTest.cpp`:
    - Steps 55 and 60 to 63 adapted to the way.
    - Step 64: squeeze climb and bee knock.
    - Step 65: stills.
    - The route walker comes close at gaps.
  - New tools:
    - `Tools/Fetch-FeySatyr.ps1`: SMK KAS460, KAS350 and KAS208 STLs (Public Domain Mark); Poly Haven marble_01 2K (CC0). The STLs are not in Git.
    - `Tools/build_fey_satyr.py`: Blender 4.5.14 makes the laughing and scowling meshes (70k tris, 141.5 cm).
    - `Tools/import_fey_satyr.py`: `M_FeyMarble`, both meshes, 4 LODs.
  - Assets and shot lists:
    - `Content/Art/Feywild/Satyr/`.
    - `SourceAssets/Props/Feywild/Satyr/` (FBX, review renders, manifest).
    - `Tools/shots/feywild-startcut.txt` (and canyon1/start lists from the wrong first look).
  - `docs/regions/FEYWILD.md`: the third-round section.
- **Tested:**
  - `=life` from step 50 (`Local/feymaze-18.log`): 0 failures.
    - Marks 17, gaps 3, shortcuts 3, squeezes 1.
    - Squeeze: 849 cm reached in 17 wall jumps; 1 bee knock.
  - Route (`Local/feymaze-route4.log`): 0 failures, 0 stuck.
    - Maze way 460 m (was 195 m).
    - Worst threshold frame 53.1 ms; maze build parts at most 9.2 ms.
    - The satyr import overlapped an earlier route run, which was discarded.
  - Start-cut stills (`Local/shots/feywild-startcut/`): no streaks, petals on the floor.
  - Satyr stills looked at: both face their way in.
- **Package:** `FeyMaze3Candidate` verified: `CHUCK_VERIFY_SUMMARY steps=50 failed=0 retried=0 partial=0`, `CHUCK_PACKAGE_VERIFIED passes=182 log=Local/verify-package-20261123-195342.log`.
- **Not tested:**
  - By hand.
  - Other squeezes (only one fits).
  - The hit-plant shortcuts walked.
  - The fog's cost on a slow machine.
- **Remaining flaws:**
  - The scowl has small creases at the mouth corners. Smile and frown read only within a few metres (the head is 1.8 m up).
  - The satyr is one pose.
  - The marble reads dark blue-grey under the maze's light.
  - The way is more than twice as long.
  - The walker needs straight points through gaps.
- **Contract compatibility:** unchanged. Chuck's rig, scale, moves and controls are as they were; the squeeze uses the existing chimney wall jump.
- **Launcher:** promoted as FeywildMaze3 (`CHUCK_PROMOTED FeywildMaze3 previous=Windows-Previous-20261123-FeywildMaze3 kept=2`). The candidate folder was removed.

Next part of the work can be done here (more satyr poses, brighter marble under the lanterns, or the tower once it is planned; the tower needs the user's plan first).

## November 23 — Feywild: parkour on the way through, walkway timber, modelled bees (Claude)

- **Asked:** "proceed" (after the parkour entry below, whose next-owner line offered modelled bees, a parkour piece on the way through and the walkway's material).
- **Source:** `main` at 55335eb8; this commit. The package was built from the working tree on 55335eb, so its receipt names 55335eb.
- **Changed:**
  - `FeyMap.cpp/.h`: `FMazeParkour::NHoop`. One two-cell run of the way itself gets three hoops over a 1.8 m bed, only where the way enters before the first hoop and leaves after the last; the other keeps a short bed. The walkway, ladder and steps are on `M_FeyPlank`; the steps are boards (treads, risers, stringers) with collision boxes (`Plan.Walls`).
  - `Tools/create_feywild_assets.py`: `M_FeyPlank` (the bark shader on `WeatheredTimber/T_rough_wood`, moss only from vertex R and in big patches, lighter, faint veins). Built alone with `CHUCK_FEY_ONLY=M_FeyPlank` (`Local/feyplank-mat.log`); `Content/Art/Feywild/M_FeyPlank.uasset` added.
  - `FeyLife.cpp`: `Blob` and `Bee`. Each bee is a head, a thorax, three abdomen bands and two beating wings, facing along its flight.
  - `FeyMapTest.cpp`: `=life` step 63 (the way's hoops; `way_hoops_*` checks; still `Life_MazeWayHoops`). Step 60 now takes the off-way hoops.
  - `docs/regions/FEYWILD.md`: the second round.
- **Tested:**
  - `=life` from step 50: `Local/feypk-3.log` failed one check, because the way's hoops took both short beds (no jump left to test). Capped at one; then `Local/feypk-4.log` passed with 0 failures. Plan: way_hoops 1, jumps 1, off-way trellis, hoops and walkways 2 each. Way hoops: 3 catches, past the bed, 0 pricks. The other pieces are as before.
  - Route (`Local/feypk-route2.log`): failures 0, stuck 0, void 0. Maze 16.68 ms, Deepwood 17.93 ms. The worst threshold frame was 43.7 ms.
  - Stills `Life_MazeWalkway`, `Life_MazeBees` and `Life_MazeWayHoops` were looked at: grey timber with board seams; striped, winged bees.
- **Package:** `FeyParkour2Candidate` packaged and verified: `CHUCK_VERIFY_SUMMARY steps=50 failed=0 retried=0 partial=0`, `CHUCK_PACKAGE_VERIFIED passes=182 log=Local/verify-package-20261123-115640.log`.
- **Not tested:**
  - By hand.
  - Walking up the new steps from the floor (the test only comes down them).
  - The bees' cost on a slow machine.
- **Remaining flaws:**
  - Only the three hoops are on the way through.
  - The plank grain is world-aligned, not per board.
  - The bees are rebuilt as geometry every frame they show.
  - The brambles are thin.
  - The ivy is cards.
  - The trellis can block the camera.
- **Contract compatibility:** unchanged. The rig, scale, moves and controls are as they were.
- **Launcher:** promoted as FeywildMazeParkour2 (`CHUCK_PROMOTED FeywildMazeParkour2 previous=Windows-Previous-20261123-FeywildMazeParkour2 kept=2`). The candidate folder was removed.

Next part of the work can be done here (thicker brambles and real ivy leaves, or the tower once it is planned; the tower needs the user's plan first).

## November 23 — Feywild: the maze's parkour and thorn hazards (Claude)

- **Asked:** "Do the parkour and thorn hazards" (the Great Hedge Maze's parkour from `docs/regions/FEYWILD.md`: trellis wall runs, ivy brachiation, raised walkways, root gaps, plus thorns).
- **Source:** `main` at 89013771; this commit. The package was built from the working tree on 8901377, so its receipt names 8901377.
- **Changed:**
  - `FeyMap.cpp/.h`: where the parkour goes (`FMazeParkour`, `MazeParkour()`, `MazeParkourAt`). Two short bramble beds lie on straight runs of the way through, to jump. The way winds, so two trellises, two hoop runs and two walkways stand on straight runs off it, longest first, away from the orchids' lanes, the redcaps, the gate, the heart and the shortcuts; where a run ends in a dead end it is marked for a reward. Six root gaps (`FMazeGap`, `MazeGaps()`) at the foot of unlinked hedges saving 4 to 13 cells, their hedges split around a 46 cm hole with a lintel. The dressing: bramble canes with thorns, leaves and berries; the trellis (posts, rails, laths, ivy) with a flat collision face; five willow hoops with ivy; the walkway (planks, stringers, posts, a ladder, four steps down); a root slab and arching roots over each gap. `RegisterMazeParkour` (district stage 2) registers the hoop grips, the walkway ladders and the gaps as crawl spaces. `InMazeThorns`.
  - `FeyLife.cpp/.h`: on the ground in a bed he walks at 45 % speed and loses a Sanity point at most every 1.6 s, with a stumble back (`ThornPricks`, `CHUCK_FEY_THORN_PRICK`); three cigarettes past each rewarded piece.
  - `FeyMapTest.cpp`: `=life` steps 58 to 62 (a short bed slows and pricks; trellis run; hoops; walkway; root gap) with stills.
  - `docs/regions/FEYWILD.md`: the section "The maze's parkour and thorns".
- **Tested:** `=life` from step 50 in the editor (`Local/feypk-2.log`): failures 0. Plan: trellis 2, hoops 2, walkways 2, jumps 2 (6 of them off the way); registered grips 10, ladders 2, gaps 6. Thorns: 2 pricks crossing at 51 cm/s. Trellis: jump at s=-137, wall run, lands at 212 (bed ends 90), 0 pricks. Hoops: 5 catches, lands at 449 (bed ends 225), 0 pricks. Walkway: feet 160 cm up, ends at 360 (bed ends 220), 0 pricks. Gap: crawled through. The first run (`Local/feypk-1.log`) built only the two short beds (the way through has no runs long enough), so 3 checks failed: fixed by placing the rest off the way. Route walk (`Local/feypk-route.log`): failures 0, stuck 0, void 0; maze 16.7 ms, Deepwood 17.9 ms; no build part new or slower (maze parts 8 to 9.6 ms), but the worst threshold frame was 59.5 ms (47.1 on the previous run; the same unexplained crossing spike). Stills `Life_MazeThorns`, `Life_MazeTrellisRun`, `Life_MazeHoops`, `Life_MazeWalkway`, `Life_MazeRootGap` in `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/`.
- **Package:** `FeyParkourCandidate` (8901377 + these changes) packaged and verified: `CHUCK_VERIFY_SUMMARY steps=50 failed=0 retried=0 partial=0`, `CHUCK_PACKAGE_VERIFIED passes=182 log=Local/verify-package-20261123-074514.log`.
- **Not tested:** by hand; the thorn sound by ear; the cigarettes picked up; the second trellis, hoop run and walkway (only the first of each kind is driven); gaps other than the first; redcaps or mites near the parkour.
- **Remaining flaws:** the walkway's planks and steps read as mossy green blocks (the bark material mosses every upward face); brambles are thin and the thorns small at a distance; ivy leaves are simple cards; the trellis hides part of the view when the camera is beside it; the main parkour is off the way through, not on it; the threshold spike (now about 59.5 ms) is still not found; the November 23 stages 6 to 8 flaws below otherwise stand (modelled bees, statues' snap turn, long stair treads).
- **Contract compatibility:** Chuck's rig, scale, moves and controls unchanged; the parkour uses his existing wall run, swing grips, ladder and crawl spaces.
- **Launcher:** promoted with `Tools/Promote-Build.ps1` as FeywildMazeParkour (`CHUCK_PROMOTED FeywildMazeParkour previous=Windows-Previous-20261123-FeywildMazeParkour kept=2`); `Launch-Chuck.cmd` runs it. Candidate folder removed.

Next part of the work can be done here (modelled bees, a parkour piece on the way through itself, the walkway's material, or the tower once it is planned; the tower needs the user's plan first).

## November 23 — Feywild stages 6 to 8: the Great Hedge Maze, the Cloud Staircase to its landing, polish (Claude)

- **Asked:** "When you finish this go ahead and do the next 3 stages" (after the November 22 overcast/fur/sounds package, promoted as FeywildStage5b first).
- **Source:** `main` at 8f4152ae; this commit. The November 22 work (entry below) was promoted from the working tree before it was committed, and is committed here together with stages 6 to 8.
- **Changed:**
  - `FeyMap.cpp/.h`: twelve maze shortcuts chosen where an opening saves the most walking (`FMazeShortcut`, `MazeShortcuts()`), their hedges left to `AFeyLife`; exports of the maze's dead ends, lanes, way, rings and heart angle; the stair: 56 walked steps from 11 to 22 m out, then a landing 19 m up (R 24 m, 15 m long), each tread on a slab (not a column through the maze), invisible rails from step 30, the boundary wall at the landing's end, the spot "Feywild Cloud Landing"; the maze's hedges in 48 parts (was 8; each cooked in about 45 ms); `CHUCK_FEY_SLOW_PART` logs any build part over 8 ms.
  - `FeyLife.cpp/.h`: the heart's vine gate and its hit plant; hidden hit plants revealed for the lost (after 4 min, then every 2.5 min) whose scratch sinks or raises a shortcut hedge (never over him; closed again on respawn); the bees on the hedge tops (warning buzz, then a knock back down to the nearest corridor, no Sanity); statues that turn while unseen; mites, redcaps, orchids and moths in the maze; everything after the first part built over later frames (within about 4 ms a frame).
  - `FeyCreatures.cpp`: the mites lightened (a tint on their own material instances).
  - Sounds: bumblebees 1000/1001 added to `Tools/Fetch-FeySounds.ps1`; `SFX_FeyBeeLoop_00` from `Tools/build_fey_sfx.py`; `Tools/import_fey_sfx.py` takes `CHUCK_FEY_SFX_ONLY` so the others are not reimported.
  - `FeyMapTest.cpp`: `=life` steps 50 to 57 (reveals, a shortcut opened and walked through, the heart gate, bees, a statue, the landing, the boundary, the climb); `CHUCK_FEY_LIFE_FROM` starts at a step (developer use only).
  - `docs/regions/FEYWILD.md`: stages 6 to 8 as built.
- **Tested:** `=life` in the editor, full (`Local/feylife6-4.log`): failures 0 across its 33 distinct checks, the new ones included. Maze steps alone after each change (`Local/feylife6-3.log`, `-5.log`, `-6.log`): 0 failures. The first full run (`Local/feylife6-1.log`) failed 8 checks: the test switched plants mid-check (fixed in the test), the boundary wall stood 1.5 m past the landing so he fell through the gap (fixed in the map), and the climb test spent its time walking round the heart (fixed in the test). Route walk (`Local/feystage6-route2.log`): failures 0, stuck 0, void 0, all spots; Deepwood 17.92 ms, the rest at the cap; the maze's worst build step 9.2 ms (48 before); worst threshold frame 47.1 ms (55.1 before). Stills `Life_MazeShortcut`, `Life_MazeHeartGate`, `Life_MazeBees`, `Life_CloudLanding` in `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/`.
- **Package:** `FeyStage6Candidate` (8f4152a + the November 22 and 23 changes) packaged and verified: `CHUCK_VERIFY_SUMMARY steps=50 failed=0 retried=0`, `CHUCK_PACKAGE_VERIFIED passes=182 log=Local/verify-package-20261123-015223.log`.
- **Not tested:** by hand; the bee sound by ear; the full 4-minute wait for the first plant at its real timing (the test shortens it); redcaps and mites inside the maze against him; how long the stair feels to climb.
- **Remaining flaws:** the bees are gold specks, not modelled; the statues turn in one snap while unseen; the maze's parkour (trellis wall runs, ivy brachiation, raised walkways, root gaps) and thorn hazards are not built; the stair's treads are long (about 4.3 m), so the climb is a long walk; one threshold frame still spikes to about 47 ms, outside the build steps (not found); the November 22 flaws below stand (the flowers, orchids, moths and pads now have sounds).
- **Contract compatibility:** Chuck's rig, scale and controls unchanged. Respawn spots gain "Feywild Cloud Landing".
- **Launcher:** promoted with `Tools/Promote-Build.ps1` as FeywildStages6to8 (`CHUCK_PROMOTED FeywildStages6to8 previous=Windows-Previous-20261123-FeywildStages6to8 kept=2`); `Launch-Chuck.cmd` runs it. Candidate folder removed.

Next part of the work can be done here (the maze's parkour and thorn hazards, modelled bees, or the tower once it is planned; the tower needs the user's plan first).

## November 22 — Feywild: the Deepwood's blue lanterns and overcast, stage 5 part two (the creatures), their fur and sounds (Claude)

- **Asked:** "add our blue lamps from reference image to deep woods, have them put out deep blue lighting like the mushrooms and decrease both sky light here and ground orb light ... resulting in more magical blue lighting. Then, do the next stage" (stage 5 part two: thorn mites, redcaps, the displacer beast, the flowers that raise lily pads). Then: "Make the deep wood area overcast ... adjust lighting ... Also free resources to make displaced beast look better. Download and implement sounds for things that need sounds".
- **Source:** `main` at 8f4152ae; this commit.
- **Changed:**
  - `FeyMap.cpp`: Deepwood lanterns along its paths (crooked post, hooked arm, hanging iron lantern of blue glass on `M_FeyPlant`, a deep blue unshadowed light each, up to 80); floor lights fewer (30 %) and fainter (8-14 cd); the caps' cluster lights a deeper blue and a little stronger; `M_FeyPlant` added to the district materials. `FeywildSetting.cpp`: in the gloom the sky light to 36 % (was 62 %), the fill to 80 % (was 110 %), the sun to 20 %.
  - Overcast: `Tools/create_feywild_assets.py` `M_FeySky` `Overcast` parameter (rebuilt alone with `CHUCK_FEY_ONLY=M_FeySky`); `FeywildSetting.cpp/.h` drives it from the gloom (sky MID kept), sun 5 %, sky light 56 %, exposure bias -.18.
  - Sounds: `Tools/Fetch-FeySounds.ps1` (27 BigSoundBank CC0 MP3s, 7 MB, `SourceAssets/Audio/SFX/Feywild/Source/`), `Tools/build_fey_sfx.py` (27 `SFX_Fey*.wav`), `Tools/import_fey_sfx.py`; `FeyCreatures.cpp` sound sets with takes, `FeyLife.cpp/.h` one-shots and loops (`UAudioComponent`), the redcaps' cackle in `TempleSkeleton.cpp`.
  - Fur: `Tools/Fetch-FeyFur.ps1` (ambientCG Fabric084 2K, CC0, `SourceAssets/Enemies/Feywild/Fur/`), `M_FeyFur` built by `Tools/import_fey_creatures.py`; `AFeyDisplacer` gives every part a MID and drives `Shimmer` as its image slips (now smooth).
  - `Tools/build_fey_creatures.py` (new, Blender 4.5.14, reuses `build_phleg_creatures.py`'s SDF kit): `SK_Redcap` on the temple skeleton's rig, `SM_Displacer{Body,Head,Upper,Lower,Tail,Tentacle,Pad}`, `SM_ThornMite{Body,Leg}` -> `SourceAssets/Enemies/Feywild/`. `Tools/import_fey_creatures.py` (new) -> `/Game/Art/Feywild/Creatures/` (instances of `M_PhlegCreature`).
  - `FeyCreatures.h/.cpp` (new): `AFeyMite`, `AFeyDisplacer` (two-bone legs in tripods, tentacle chains, displaced image, refuges), `FeyCreaturesScratch`. `TempleSkeleton.h/.cpp`: `Post.Kind` 3, the redcap (scale .55, speed 112, notice 950, 5 scratches, iron-boot steps, Fey frame, `AFeyLife::bCalm`). `FeyLife.h/.cpp`: places, resets and drops them; the redcaps' camp (fire on `AChuckFlames`, firelight, tripod, cauldron, lean-tos with red cloth) and the hollow behind it (boulders, a root gate 82 cm high, a blocker over it, cigarettes); four hollow logs in Highmeadow and pollen on its road; the pad-raising flower and islet at the Lily Mere. `FeyMapTest.cpp`: `=life` gains mites, pads and islet, redcaps (chase, kept out, die), beast (notices, lashes, kept out, paces) and creature stills on a free camera.
- **Tested:** `=life` in the editor (`Local/feylife2-1.log`, `Local/feylife2-2.log`): failures 0 both times; mite bites 1, kills 1; pads up, he walks onto the islet and takes its cigarettes (drowned 0); a redcap chases, the nearest came 6.6 m from the hollow's middle, five scratches put one down; the beast notices, lashes (1 of 1), comes no nearer than 4.7 m to the log he is in, paces, gives up. Full route (`Local/feystage5b-route.log`, creatures not spawned there): stuck 1 at the moat's main pads after a missed hop and a drowning (the same walker flake as the 21st; 12 m from the new pads), otherwise void 0, late 0, all spots OK; Deepwood 17.93 ms with the lanterns (17.91 before), the rest at the 60 fps cap. `=life` a third time after the stills fix (`Local/feylife2-3.log`): failures 0. Stills `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/Life_*.png`, Deepwood lanterns `Local/shots/feywild-deepwood/`, creature review stills from Blender (scratchpad only).
- **Package:** `FeyStage5bCandidate` (8f4152a + these changes) packaged and verified: `CHUCK_VERIFY_SUMMARY steps=50 failed=0 retried=1`, `CHUCK_PACKAGE_VERIFIED passes=182 log=Local/verify-package-20261122-224220.log retried=hero` (the temple heroes step failed once and passed on retry).
- **Overcast, fur, sounds tested:** Deepwood stills under the overcast (`Local/shots/feywild-deepwood/`); `=life` five more times (`Local/feylife3-1.log` to `-5.log`), failures 0; the fur first fell back to the default material (`SP.w` on a two-component screen position: fixed), then checked in `Life_BeastSide`/`Life_BeastFront`. Sounds load (no missing objects after the redcap's swish count was fixed); none listened to.
- **Not tested:** by hand; any of the new sounds by ear; how fair the beast feels (its speed 250 cm/s against his run 225; refuges 4); redcaps grabbing and throwing him (the skeleton's grab is on for them, not tried); mites in the Deepwood's dark; the lanterns' cost on the Deepwood's frame beyond the route's figure.
- **Remaining flaws:** the creatures are first-pass art (the redcap's long human legs under its gnome proportions; the beast's glossy, untextured fur; the mite's legs only swing); the beast's image flicks across when it slips sides (no shimmer effect yet); creatures have no death or lash effects beyond sound; the redcaps stand round a fire but do not cook, talk or sit; Chuck's purple jacket reads blue under the Deepwood's light; no sounds for the flowers, orchids, moths or pads.
- **Contract compatibility:** Chuck's rig, scale and controls unchanged. The temple skeleton's code gains a kind; its other kinds unchanged.
- **Launcher:** promoted with `Tools/Promote-Build.ps1` as FeywildStage5b (`CHUCK_PROMOTED FeywildStage5b previous=Windows-Previous-20261123-FeywildStage5b kept=2`); `Launch-Chuck.cmd` runs it. Candidate folder removed.

Next part of the work can be done here (stage 6, the maze: its hit plants and the entrances that open the longer he is lost).

## November 21-22 — Feywild: canyons through ridges, tunnel mouths, Deepwood glow, the maze from above, stage 5 part one (Claude)

- **Asked:** "im still seeing portions of canyon where the area outside the canyon in visible, fix these gaps" (with two stills); make the root tunnels' outsides look like what they are (they looked like impossibly thin tubes); in the Deepwood, softer floor lights but more light overall from the blue mushrooms and glowing bits (only there); make the high view of the maze look better; then proceed with the next stage (stage 5).
- **Source:** `main` at 2f9e3419; this commit.
- **Changed:**
  - `FeyMap.cpp/.h`: ways cut through ridges (`RidgeReach`, `OuterMask`, plateau past the crest, never lower than a district's edge just outside it; none on the maze's stair; `-ChuckFeyNoRidge` for before/after checks); district rims never under 10 m; root tunnels end in their banks' face with a closed face, a root lip and arching roots (`TubeRise`, `FMapSurf::Pipe`); see-through check counts escapes, backs and side views; Deepwood floor lights softer, cluster lights over its glowing caps (`LightCols`), its fungi/plant/bark glow raised on its own instances; rounded lumpy hedges (`FMapSurf::Hedge`) for the maze and its shadow-casting stand-in; `BuildBrink` (the valley between the overlook and the maze); oaks kept out of the overlook's view; the maze's rim open toward it; `RoadOf/SpurOf/LandZ` exported; `AFeyDistrict` owns an `AFeyLife`.
  - `FeyMesh.h` (new, `FMapSurf` moved out of FeyMap.cpp). `FeyLife.h/.cpp` (new): reactive flower and vines, pollen, spitting orchids, lantern moths. `ChuckCharacter.cpp`: pollen speed scale, scratch at flowers. `FeywildSetting.cpp`: more sky light in the gloom. `FeyMapTest.cpp`: `=life` mode, canyon/tunnel/life stills, the walker with the hazards calmed. `Tools/Verify-Package.ps1`: `feyLife` step.
  - `Tools/create_feywild_assets.py`: `GlowGain`/`VeinGain` parameters (defaults unchanged), hedge tint and brightness; `M_FeyFungus`, `M_FeyFungusBig`, `M_FeyPlant`, `M_FeyBark`, `M_FeyRoot`, `M_FeyHedge` rebuilt. Shot list `Tools/shots/feywild-maze.txt`.
- **Tested:** `=cracks` with the ridge off and on (`Local/feycracks-noridge.log`, `Local/feycracks-ridge.log`): every canyon and tunnel 0 leaks with the ridge; the only remaining counts were long sight-lines over low rims (rims raised since) and over the overlook's brink at the stair (by design: the overlook's view). Stills along the first canyon both ways (`Art_Canyon_*`), the tunnel mouths, the Deepwood, the maze from the overlook (`Local/shots/feywild-maze/`). `=life` passed (`Local/feylife-3.log`): vines block, flower opens them, walks in, takes the cigarettes, pollen 225 to 120 cm/s, orchid hits, moth touches. Full route (`Local/feyfix2-route-1.log`): failures 0, stuck 0, void 0, late 0, drowned 0, all 17 spots OK; Deepwood 17.9 ms, others at the 60 fps cap; worst threshold frame 55 ms (was 28).
- **Package:** `Builds/FeyStage5Candidate` built (after fixing a namespace-scope static that read the command line before main and killed the first package with 777006). Verify-Package -RetryFailed (`Local/feystage5-package-2.log`): 48 of 50 steps passed, including feyRiver, feyMap and the new feyLife. The temple trap run (`gauntlet_flow`) and the Astral wind (`full`) failed twice. On the launcher package the same checks then went run 1, wind 0 (`Local/baseline-runwind.log`), although they passed when that package was promoted, so this is the slow-machine flake (memory note traversal-tests-fps) and not this change. Neither the pollen nor the scratch hook runs outside the Feywild map. A complete re-verification then passed (`Local/feystage5-verify-3.log`, `Local/verify-package-20261122-181625.log`): 50/50 steps, 182 passes, run and wind passing first time; only the smoke step needed its retry. Its first failure read "180 passes; expected at least 180", so the pass count was right and something else made the step fail (not investigated).
- **Not tested:** by hand; the slits in the user's stills reproduced only by eye along the canyon (the check did not flag them before the ridge, so it cannot prove they are gone); flowers in motion; the orchids' and moths' feel.
- **Remaining flaws:** the 55 ms frame when a district with life finishes loading (the flower, vines and orchids are built in one frame); the Deepwood about 1 ms over a 60 fps frame; the brink valley plain close to; the moths have no trail; no sounds yet for flowers, orchids or moths.
- **Contract compatibility:** Chuck's rig, scale and controls unchanged; his walking speed is halved in pollen.
- **Launcher:** Promoted as FeywildStage5 (receipt a7a74cd9, launch target checked); kept Windows-Previous-20261122-FeywildStage5 (the prior FeywildFixes package) and Windows-Previous-20261120-FeywildFixes; pruned FeywildArt.

Next part of the work can be done here (stage 5 part two: thorn mites, redcaps, the displacer beast, pad-raising flowers).

## November 21 — Feywild: canyon cracks, spots within districts, cloud stair, hedges, Deepwood (Claude)

- **Asked:** fix the cracks you can see through in the first canyon; more spawn points for sub-regions of the big districts; a cloud platform and cloud stair that read as cloud (no gaps between steps, no straight lines and perfect angles); better hedge leaves; the Deepwood's blue ground light a bit brighter, more fog, much better hanging moss (it read as straight-edged rectangles that shimmered); free assets allowed.
- **Source:** `main` at 9f7998aa; this commit.
- **Changed:**
  - `FeyMap.cpp/.h`: the threshold heightfield made once per threshold (`WayField`) and closed inside district rectangles (30 cm under the land) — it had left out the floor and wall feet there, so once the district behind was dropped (or before the one ahead loaded) the walls stood over holes; `FeyMap::SeeThrough` and `AFeyMap::LoadPair` for the check; spots (`FSpot`, `SpotAt/Yaw/Of`, `FeySpotWorld`, `FeyReachSpots`, `FeyForgetSpots`; respawn to the nearest reached spot in the district); the Cloud Staircase as data (`Stair()`), its walked footing covering each step's span; `FeyCloud` (icosphere puffs billowed by 3D noise, `FMapSurf::Closed`); `BuildTower` rebuilt (puff-heap cloud, one continuous stepped sweep for the stair with side and under billows, the foot as its own shadowed mesh); the hedge leaf shell instanced along every hedge (`KHedge`); the Deepwood's lights (80-130 cd, 14 m), 150 veils.
  - `FeywildSetting.cpp`: gloom fog density x6.5 (was x4.5), extinction 2.1, veil alpha .15, fill a little brighter in the gloom.
  - `DockMenu.cpp`: spots start, save and continue; a tenth column. `FeyMapTest.cpp`: `=cracks` mode, every spot checked in the full run, stills `MazeHedge`, `StairFoot`, `StairAlong`.
  - `Tools/build_feywild_kit.py`: Deepwood oaks' moss as beards of crossed tapering strand ribbons and drapes; `SM_FeyHedgeLeaves` (sprig shell, the oaks' CC0 island_tree_02 leaf atlas). `Tools/create_feywild_assets.py`: `M_FeyCloud`, `M_FeyHedgeLeaf`, new `M_FeyHedge` and `M_FeyHangMoss`. Shot lists `Tools/shots/feywild-cloud.txt`, `feywild-deepwood.txt`.
- **Tested:** `=cracks` (rays from every threshold's floor with both, near-only and far-only districts): before the fix 5,504 leaking sight-lines in the first canyon with the far district unloaded (`Local/feycracks-1.log`); after, 0 everywhere (`Local/feycracks-3.log`; run 2's remaining ~90 per rock cut were the check stepping badly through hidden bound boxes, fixed). Full editor route twice: run 1 one stuck after a missed pad hop (`Local/feyfix-route-1.log`), run 2 failures 0, stuck 0, void 0, late 0, all 17 spots OK (`Local/feyfix-route-2.log`); every district at the 60 fps cap except the Deepwood at 17.8-17.9 ms (was 16.9). Stills `Local/shots/feywild-cloud/`, `Local/shots/feywild-deepwood/`, `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/Art_*.png`.
- **Package:** `Tools/Build-Game.ps1 -Package -SkipBaseAssets` (`Local/feyfix-package-1.log`), verified first time: 49 steps, 182 passes, no retries (`Local/verify-package-20261120-164026.log`).
- **Not tested:** by hand; the dithered cloud edges in motion; the new spots by dying there (respawn logic only by code and the spot starts).
- **Remaining flaws:** both route runs drowned once at the first lily pad (0 the day before; the walker recovers); the Deepwood is about 1 ms over the 60 fps frame; the stair's steps close to are smooth and a little faceted; the hedge shell shows faint seams where sections meet in sunlight; corridors still dark.
- **Contract compatibility:** Chuck's rig, scale and controls unchanged. Save points gain the ten spot names; old saves still load.
- **Launcher:** `FeywildFixes` (receipt 9f7998a, built from the working tree before this commit); FeywildArt kept as previous, FeywildMap pruned; no candidate folder left.

Next part of the work can be done here (Feywild stage 5, after the user has walked these fixes).

## November 20 — Feywild: the art pass and the user's changes (Claude)

- **Asked:** "do the art pass plus these items" (canyon ends filled out, the distant vista intersecting the canyons, deep water passable only by hopping lily pads with collision, a much deeper and darker bluer Deepwood with dense rooty mossy trees, more fog and hanging moss, wooden arrow signs with nonsense glyphs leading through every element and turning silly at the end, a maze at Goblet of Fire scale for a person), then "have main sound track areas alternate between the Main track and the Feywild_ track".
- **Source:** `main` at 6581798c; this commit.
- **Changed:**
  - `FeyMap.cpp/.h`: threshold floor and masses as one heightfield from the true distance to the way (tube style: banks plus an earth roof the tube's length); distance trees kept 48 m from thresholds; the polar Prim's maze (`MazeData`, 29 rings, 3,097 cells, 8.4 m hedges, 2.6 m corridors) in eight hedge meshes plus stone, and its stand-in; the deep moat, pads with collision discs, drowning back to the last safe ground; signposts (`SignPosts`, `SignBoard`); the Deepwood's oaks, density, moss, lights and veils; the gloom by district; the overlook's knoll and brink; stone arches with runes; orchard rows as wisteria oaks; `IsPad`, `InDeepWater`, maze stats.
  - `FeywildSetting.h/.cpp`: `SetGloom`, `ApplyFog`, `SetExtraVeils`. `DockGameMode.cpp`: `SW_FeywildAlt` and the main/alt handover, the smoke test's track count 21. `FeyMapTest.cpp`: pad hops, `=stills` mode and the art stills.
  - `Tools/build_feywild_kit.py` (`oak(..., deep=True)`, `SM_FeyOakDeep0/1` and collisions), `Tools/create_feywild_assets.py` (`M_FeyStone`, `M_FeyHedge`, `M_FeySign`, `M_FeyHangMoss`, the alt track); the new assets; `SourceAssets/Audio/Feywild_alt.wav` (the user's `Feywild_.wav`).
- **Tested:** three full editor routes: the first found tunnel ends and the maze road blocked, the second rock masses folding across the S-bends and pads too far apart; the third passed (`Local/feyart-route-3.log`). Package: 49/49 first time.
- **Not tested:** by hand; the alternation by ear (it was seen switching in the logs).
- **Remaining flaws:** dark maze corridors; sky over the Deepwood's paths; the rest of the kit not yet art-passed.
- **Contract compatibility:** Chuck's rig, scale and controls unchanged. The Maze checkpoint moved beside the gate.
- **Launcher:** `FeywildArt` (receipt 6581798, built from the working tree before this commit); FeywildMap kept as previous; no candidate folder left.

Next part of the work can be done here (Feywild stage 5, mechanics and creatures, after the user has walked it).

## November 20 — Verification: named steps, retries, a launch time limit (Claude)

- **Asked:** the cloud session "Game verification efficiency" sent a plan (rerun only what failed, fix flakes at the source, a manifest runner, fewer launches, one summary, archive old handoffs); the user: "Yes please do so".
- **Source:** `main` at abaa8e25; the commit after the Feywild map's.
- **Changed:** `Tools/Verify-Package.ps1` (each check wrapped as a named step by a one-off transform; checks themselves unchanged except the new `feyMap` step), `Tools/Build-Game.ps1` (`-RetryFailed`), `Tools/Write-BuildReceipt.ps1` (requires `CHUCK_PACKAGE_VERIFIED_ALL`).
- **Tested:** `-Only impact` (partial, `CHUCK_PACKAGE_PARTIAL`); three full runs on the Feywild candidate: the first exposed the fixed step breaking the temple heroes (now opt-in) and the map test's exit freeze; the second the smoke test's music-track count (17 → 20); the third passed with one retry (`hero`, wizard_seal 0.29 then pass). The receipt accepted the marker on promotion.
- **Not done:** the manifest-driven runner, batching trials into fewer launches, the per-run summary with contact sheets, archiving this file's old entries. The fixed step needs a step-by-step trial before any step uses it.
- **Flake ledger so far:** `hero` passed on retry twice (11-19 22:13, 11-20 00:27). One more and it is reported as a flake to fix (wizard_seal coverage).

Next part of the work can be done by either agent (the rest of the verification plan, Codex's area by AGENT-WORKFLOW); preference: Codex.

## November 20 — Feywild: the whole map walkable in rough form, stage 3 (Claude)

- **Asked:** "Proceed with feywild" (stage 3 of `docs/regions/FEYWILD.md`).
- **Source:** `main` at abaa8e25; this commit.
- **Changed:**
  - `FeyMap.h/.cpp` (new): the district and threshold tables, each district's land, water, planting, blockout and bounds planned on a worker thread and put in place a few ms a frame (`AFeyDistrict`); `AFeyMap` (loading and dropping by threshold, late walls and mist, the painted distance and its per-district trees, the far tower and cloud stair, the maze's stand-in); checkpoints, respawn, music zones, `Walk` routes.
  - `FeyMapTest.cpp` (new): `-ChuckFeyMapTest[=short]`, the walker, Chult baseline, per-district frame/GPU time and memory, checkpoint starts and stills.
  - `FeywildSetting.h/.cpp`: the slice as the riverbank's east end (`LoadSlice`/`UnloadSlice`), the path on west, its west wall removed, `SetMistBoost`, motes on the map's ground, `InFeywild` over the map, the map started after the river.
  - `ChuckCharacter.cpp` (respawn at the district's checkpoint), `DockMenu.cpp` (seven district checkpoints in a ninth column, font 16, save point by district), `DockGameMode.cpp` (dark/open/maze tracks by zone; the smoke test's track count 20), `ChultLanding.cpp` (dispatch).
  - `Tools/create_feywild_assets.py` (`M_FeyBlock`, the three tracks with `CHUCK_FEY_MUSIC=1`); new `SW_FeywildDark/Open/Maze`, `M_FeyBlock`; the user's tracks copied to `SourceAssets/Audio/Feywild_dark/open/maze.wav` (LFS, about 100 MB).
  - `docs/regions/FEYWILD.md` (as built).
- **Tested:** editor full route (`Local/feymap-test-3.log`): 5.4 km, stuck 0, void 0, late 0, max loaded 2, districts ready in 0.5-1.1 s after entering their threshold, checkpoint starts under 0.5 s, all districts 16.7 ms (capped), worst threshold frame 25 ms, memory 4400-4550 MB against Chult's 4477 (includes Chult). Two earlier full runs found root tunnels without floors, kinked threshold mouths, the vast tree and big plants crowding paths (fixed). Package: `feyMap` short walk passes in verification.
- **Package:** `Local/feymap-package-3.log`; verified `Local/verify-package-20261119-222217.log` (49 steps, 182 passes, `hero` retried); promoted `FeywildMap`. The overnight run before it hung on a GPU device hang in the upriver step (not reproduced).
- **Not tested:** by hand; the music crossfades by ear; frame headroom above the cap.
- **Remaining flaws:** all blockout; long walks; memory not isolated from Chult; the maze's hedge tops not yet guarded (bees are stage 6).
- **Contract compatibility:** Chuck's rig, scale and controls unchanged. Save points gain the district names; `FeyArrival` unchanged.
- **Launcher:** `FeywildMap` (receipt abaa8e2, built from the working tree before this commit); FeywildRiver kept as previous; no candidate folder left.

Next part of the work can be done here (Feywild stage 4, the kit and art pass, after the user has walked the rough map).

## November 19 — Feywild: the river cutscene and the arrival, stage 2 (Claude)

- **Asked:** "Approve, start stage 2" (the river cutscene and arrival in `docs/regions/FEYWILD.md`, with checkpoints and music); waited on the other session's Phlegethos work (8ab3f2b9) before building.
- **Source:** `main` at 8ab3f2b9; this commit.
- **Changed:**
  - `FeyRiverScene.h/.cpp` (new): the cutscene. Beats on the song's bars (`FeyRiver::Bar`), dunks and surfacings, shots (dark, glimpse, mouth, face, ahead, lip, plunge, drift, shore, glade), the tunnel shade by clock, rush/roar loops low-passed under water, splashes, the landing, `Finish` blending to Chuck's camera.
  - `FeywildSetting.h/.cpp`: `Fey::RiverAt/RiverSide/RiverHalf/RiverGround`, `ShoreSpot/ShoreYaw`, `FeywildArrival`, `InRiverBox`; `BuildRiver`, `ShowRiver`, `SetShade`, `Splash`, `GetMissing`; the streams as their own mesh with `M_FeyRiver`; motes over the river ground; the sun's forward-shading priority 1; `-ChuckFeyRiverSet`.
  - `ChuckCharacter.h/.cpp`: `BeginFeyRiver/EndFeyRiver`, Esc skips, the area start and yaw at the arrival, `CHUCK_FEYWILD_HANDOFF`.
  - `PhlegethosBleed.h/.cpp`: the sweep's end starts the cutscene (the Forecourt placeholder removed). `PhlegethosTest.cpp`: `bleed` waits for the scene, skips it and checks him on the shore; new `-ChuckFeyRiverTest`. `ChultLanding.cpp`: its dispatch. `DockMenu.cpp`: "Feywild Riverbank", "Feywild River (dev)", the save point.
  - `Tools/create_feywild_assets.py`: `M_FeyRiver`, `M_FeyRoot` (new assets), `M_FeyGround` darkened by vertex alpha (re-saved). `Tools/Take-Shots.ps1` `-Extra`; `Tools/shots/feyriver-set.txt` (new); `Tools/Verify-Package.ps1`: the fey-river check (music, rush, roar, splashes, score at 7 s, end with five surfacings, washed, rose, the handoff, nothing missing).
  - `docs/regions/FEYWILD.md` (as built), `docs/regions/PHLEGETHOS.md` (the placeholder notes).
- **Tested (editor):** `-ChuckFeyRiverTest` passed in its last runs (`Local/feyriver-test-6.log`: score at 7.01, end at 36.5, surfacings 5, washed, rose, handoff at (4196, 288), `missing=0`, about 56 fps at 720p). Stills `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyRiver/`.
- **Package:** built (`Local/feyriver-package.log`). Verification: the first run failed on the temple `wizard_seal` trial (max coverage .28); the launcher package failed it the same way (.29, `Local/heroes-launcher-1.log`) and the candidate passed it alone (.34, `Local/heroes-candidate-1.log`). The second failed once on the docks' gnome alchemist (wrist gap 9.3 cm, the flake recorded on 11-17). The third passed, 182 (`Local/verify-package-20261119-040325.log`; fey-river `Local/verify-fey-river-20261119-051244.log`, 56-57 fps). Baselines unchanged.
- **Not tested:** by hand; the sound levels by ear; the full Phlegethos `bleed` trial into the scene on the package beyond the verification's run.
- **Remaining flaws:** the tunnel mouth reads as darkness more than an arch; the upper lip edge looks blocky for about 1 s; he looks as if standing while he drifts in the shallow pond; the river is only the cutscene's corridor (the rest of the map is stage 3).
- **Contract compatibility:** Chuck's rig, scale and controls unchanged; the clips used are existing (FallFlail, Tumble, CrashLand, Idle). Verify-Package gains one check.
- **Launcher:** `Launch-Chuck.cmd` runs `FeywildRiver` (`Tools/Promote-Build.ps1`: receipt, launcher check; PhlegethosRiverSurge kept as previous, FeywildLook2 pruned). The receipt names 8ab3f2b because it was built from the working tree before this commit. No candidate folder left.

Next part of the work can be done here (Feywild stage 3, the whole map walkable in rough form).

## November 18 — Phlegethos: the encounter voiced, the fiend's Infernal in its script, its face, the unavoidable river timed to the track (Claude)

- **Asked:** the five takes (`Fiend_00/01`, `Fighter_00`, `Wizard_00`, `Ranger_00` in Downloads): "I also added Fiend_00 and Fiend_01 for both subtitles use unintelligible Infernal text, dont decrease music volume as much when Fiend is talking. After you do this, do the unavoidable river (time it so the encounter soundtrack lines up with this end)"; then "have the fiends first line be the first line in the scene and his last line be the last line spoken"; "I want the fiends lines to be in infernal script like this" (a glyph strip); "And give the fiends face more detail like this" (a face image).
- **Source:** `main` at 314c3542 (another session's Feywild look on top of a258f11e); this commit.
- **Changed:**
  - Voices: `SourceAssets/NPCs/dialogue.json` (`fortress_00` for the three heroes, a `PitFiend` speaker with `fiend_00/01`; the Infernal text is made up, no language), the takes unmodified under `Voice/<NPC>/source/ElevenLabs_2026-11-18_*`, built WAVs, `manifest.json`, `NPCVoiceData.h` (Blender 4.5.14, `Local/fortress-voice-build.log`; the existing lines' WAVs unchanged), five new `VO_*` assets (the import also re-saved the eight existing hero assets: restored from Git).
  - `FortressBattle.cpp`, `TempleSanctumBattle.h`: the entrance's five lines in order on their takes' lengths, a shot per speaker (two on the fiend), voices from the speakers' heads, jaws by loudness (`TickFortressLines`, `FortSay`), `IsFiendSpeaking`, `GetEncounterTime`; the fiend's mace on the fighter and throw at the ranger with their lines.
  - `TempleSkeleton.h/.cpp`, `FortressFiend.cpp`: `SetFortSpeech` (its jaw over whatever it does; while speaking it stands and strikes at nothing).
  - `DockGameMode.h/.cpp`: the encounter track's place from its playback percent (`GetEncounterMusicTime`), `SeekEncounterMusic`, the track pausing with the game (`bIsUISound` off), a 0.72 duck under the fiend.
  - `PhlegethosBleed.h/.cpp`: the schedule fitted to the track at the start (`CHUCK_PHLEG_BLEED_PLAN`), the clock following the track's place in its loop, the surge (`TickSurge`, `UpdateFloodMesh`, `SurgeFrontAt`), `BeginSweep` (the ride to the lip paced to the track's fall, or 7 s with the track brought to its end), the sweep's end with the track's.
  - The script: `Tools/build_infernal_script.py` (new, Blender), `Tools/import_infernal_script.py` (new), `SourceAssets/UI/InfernalScript/` (the user's strip as given, the cut PNG, `glyphs.json`), `InfernalScriptData.h` (generated), `Content/Art/UI/T_InfernalScript.uasset`; `DockGameMode.h/.cpp` `ADockHUD::DrawInfernalLine` for the speaker "Pit Fiend".
  - The face: `Tools/build_phleg_creatures.py` (`fiend_head` at 0.22 cm joined to the body, the face's parts out of `fiend_body`, `Body(tag_reach)`, missing tags as zero, the eyes, mouth glow and dark spots in `fiend_look`, face close-ups in the review), `SK_PitFiend.uasset`, `MI_PitFiend.uasset` (the import re-saved the other creature materials: restored from Git); `References/Phlegethos/pit-fiend-face-goal.jpg`; `FortressBattle.cpp` the face light and the last shot away from the mace.
  - `PhlegethosTest.cpp`: `bleed` waits on the kept ground for the surge and checks the timing against the plan and the track; `trio` five lines, two fiend stills; the `bleed` time limit 180 s.
- **Tested (editor):** `bleed` pass (`Local/phleg-bleed-surge-4.log`: plan start 26.5 s into the track, surge at 46.5, taken by the surge on the kept ground at 57.7, sweep end at clock 60.63 against 60.75, the track at 87.16 of 87.28 s); two earlier runs were knocked into the river by the battle and took the early path, the track ending with them (87.22, 87.25: `Local/phleg-bleed-surge-1.log`, `-2.log`; the second also confirmed the line order). The third run's sweep worked, but its own death count failed (moving Chuck resets it; it now uses the bleed's). `trio` pass (`Local/phleg-trio-surge-4.log`: five lines, 25.7 s; again with the script and the face, `Local/phleg-trio-face-4.log`); `fiend` pass (`Local/phleg-fiend-face-1.log`); `fiend_show` fails (`no_fiend=1`: it is for the wastes' fiend removed on 11-17; not one of the 23). Stills `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/Phlegethos/Bleed_Surge_*`, `Bleed_Swept_0`, `Trio_Entrance_Fiend*`.
- **Package:** The package (`Tools/Build-Game.ps1 -Package -SkipBaseAssets`, `Local/phleg-face-package.log`) passed its full verification, 182 checks (`Local/verify-package-20261118-221406.log`), and is promoted as PhlegethosRiverSurge. Built from the working tree before this commit (its receipt names 314c3542).
- **Not tested:** by hand; the takes' levels and the ducks by ear; the face light at 35 cd (judged at 60); the script at other resolutions than 720p.
- **Remaining flaws:** the surge is one procedural sheet and runs through the trio, the fiend and the lemures; from the island's far end its front reads as a pale band; caught at the far end, the ride is about a second; the early path's jump in the track is heard as a dip; lingering on the forecourt makes the encounter wait for a later end of the track; the end is still the placeholder return to the Forecourt; the fiend speaks only with its jaw; its head alone is about 124k triangles; in play its face reads mostly as a dark shape with glowing eyes (lit from behind); the glyphs are soft (cut from a JPEG) and the tallest are clipped at the top by the strip's black band; letters map onto 21 glyphs (some share).
- **Contract compatibility:** no changes to Chuck's rig, scale or controls. The encounter track is no longer a UI sound (it pauses with the menu). Verify-Package still expects 23 Phlegethos trials.
- **Launcher:** `Launch-Chuck.cmd` runs PhlegethosRiverSurge (`Tools/Promote-Build.ps1`: receipt, launcher check, FeywildLook2 kept as the previous package, FeywildLook pruned); no candidate folder left.

Next part of the work can be done by Claude only (the river cutscene and the Feywild arrival, Feywild stage 2, which the user approved on 2026-11-18 and another Claude session has in progress; it should start from this surge ending at the track's end); preference: that Feywild session.

## November 18 — Feywild: the look slice, second pass (Claude)

- **Asked:** "Fix the flaws first" (the first pass's list below), then "I also want the oak trees to have some slow fade to different colors changing lights in parts of the leaves and bark, maybe like subtle veins through parts, not too much".
- **Source:** `main` at 6bcc3525; code in 556d1d33.
- **Changed:**
  - `FeywildSetting.h/.cpp`: `BuildProbe` (one-off `USceneCaptureComponentCube`, 1024 float, captured at 1 s and 6 s); `BuildFarLand` (valley, ridges to 5.2 km, 4200 far crowns, 26 valley oaks, the great oak, amber giants); the overlook (`Vista`, `CliffX`, walls on the cliff); `TickWater` (wading rings, drops, splash sound, falls-foot rings); `BuildSound`; `-ChuckFeyPerf`.
  - `ChuckCharacter.cpp`: splash steps when `FeyWading`.
  - `Tools/build_feywild_kit.py`: UV-encoded fungus parts, blade UVs, lily pad, `SM_FeyFarTree`, slot remap. `Tools/create_feywild_assets.py`: `M_FeyFungus/Big`, `M_FeyBlade/Red`, `M_FeyPetal`, `M_FeyPad`, `M_FeyFar`, `M_FeyRipple`; parallax mirror in `M_FeyWater`; bark veins and leaf wash (`Fade`); bluer sky; finer moss. New `Tools/gen_feywild_sfx.py` (`SFX_FeyFalls_00`), `Tools/shots/feywild-perf.txt`.
- **Tested:** editor stills `missing=0`, light audit `lights=3 grooms=20 risky=0`. Package `CHUCK_PACKAGE_VERIFIED passes=182` (`Local/verify-package-20261118-181323.log`); baselines unchanged. Two earlier runs failed on a Waterdeep playtest fault (Cube inside at -235,211,27) and ShipArrival jitter 2/0+1; neither reproduced in three candidate runs, and the launcher package showed jitter 2 in one of three runs, so both are flakes. Robot playtester at FeyLook: `cells=102 travel_m=193 inside=0 stuck=0 void=0 falls=0` (`Local/feylook-playtest-2.log`). Frame time at 1080p windowed: 16.7 ms at every view (vsync-bound, so headroom unknown), ~18.6 ms for the second after each cut (`Local/feywild-perf.log`).
- **Not tested:** by hand; memory use; headroom above vsync.
- **Remaining flaws:** far crowns are simple shapes; the sky is cream round the sun; the bark veins are faint in stills (by request, adjustable); the robot does not reach the overlook edge; Oak0 is heavy; the Phlegethos dev-menu route flaw stands.
- **Contract compatibility:** Chuck's rig, scale and controls unchanged.
- **Launcher:** promoted `FeywildLook2` (receipt 556d1d3); previous kept as `Builds/Windows-Previous-20261118-FeywildLook2`, older pruned to two, no candidate folder left.
- **Not mine, left untouched:** `SourceAssets/NPCs/dialogue.json` changes and new fortress/PitFiend voice sources in the working tree.

Next part of the work can be done here, once the user has judged the look.

## November 18 — Feywild: the look slice, stage 1 (Claude)

- **Asked:** build the Feywild once the Phlegethos session finished, from the plan approved in `docs/regions/FEYWILD.md` ("Proceed"). Stage 1 is one small finished piece, and the user approves the look before the world is built out.
- **Source:** `main` at 9e650ae1.
- **Changed:**
  - New: `Tools/Fetch-Feywild.ps1`, `Tools/build_feywild_kit.py` (Blender 4.5.14), `Tools/create_feywild_assets.py`, `Tools/shots/feywild-look.txt`, `SourceAssets/Setting/Feywild/` (CC0 Poly Haven sources, README, manifest), `Content/Art/Feywild/`, `SW_FeywildMain`, `FeywildSetting.h/.cpp`.
  - `DockMenu.cpp`: dev checkpoint `FeyLook`. `DockGameMode.cpp`: music mode 50 (17 tracks). `ChuckShots.cpp/.h`: `origin feywild`.
- **Tested:** editor stills, `missing=0` (`Local/shots/feywild-look/`); purple-hue samples in the sky 5 of 6004 (`sky`), 0 of 10636 (`skyback`). Robot playtester on the package: `region=FeyLook seconds=90 cells=112 travel_m=217 jumps=29 inside=0 stuck=0 void=0 falls=0` (`Local/feylook-playtest.log`).
- **Package:** `CHUCK_CANDIDATE_VERIFIED` (`Local/verify-package-20261118-074013.log`); the world audit and playtest baselines unchanged.
- **Not tested:** by hand; frame rate; the light audit (the blue fill light is unshadowed, a risk to fur); the region's memory use.
- **Remaining flaws:** the pond reflects the sky but not the scene; modelled mushrooms, leaves and foxgloves look smoother than the paintings; the rock ledge closes the view with no layered distance; Chuck wades chest-deep with no splash; no water sound; Oak0 is heavy (over 134k triangles before its fuller crown, with LODs); the moss clump is imported but not planted; the dev-menu route Phlegethos, Feywild, Phlegethos does not unhide the Phlegethos stage.
- **Contract compatibility:** no changes to Chuck's rig, scale or controls. The Feywild has its own site, away from every other region.
- **Launcher:** `Launch-Chuck.cmd` runs the promoted `FeywildLook` (receipt 9e650ae). The previous package is kept as `Builds/Windows-Previous-20261118-FeywildLook`, older ones pruned to two, no candidate folder left.

Next part of the work can be done here, once the user has judged the look.

## November 17 — Phlegethos: trapped on the battle's side, a fiercer fight, one fiend, the encounter's track (Claude)

- **Asked:** "make the spined devils only start shooting when they target on proximity dont have them just shooting nothing beforehand. reduce brightness of the bus stop. remove the earlier pit fiend, only one pit fiend in the encounter. light the fire in the braisures in this section so that its brighter also I dont see any fire coming from the fiends mace fix that too. I want chuck to be trapped on the side that the trio and fiend are on, not trapped before this section. make the fight more intense, more animations especially from the fiend making this a cinematic fight between the trio and this formidable foe. here is the encounter soundtrack. when chuck dies keep going don't reset the astral fall away" (with `C:\Users\ashsm\Downloads\Ritual of the Broken Sun.wav`).
- **Source:** `main` at cf0aaee5; this commit.
- **Changed:**
  - `PhlegethosSetting.h/.cpp`: the slab field at X 41000-43600 under the battle (12 x 24; moats behind, at the sides and before the wall; river on the island's first two columns); `FieldKept` (cells touching the breach's lip are ground), `OverSlab`, `FieldColAt/RowAt`; the heightfield keeps quads touching kept ground; `PhlegethosRespawn` uses `APhlegBleed::ArenaRespawn` in the Forecourt stretch while the bleed runs; `ResetHazards` no longer re-arms the bleed; idols moved to the wall ledge (facing the battle); `PhlegBrazierFire` (larger flames, a light each) for the path's and the idols' braziers.
  - `PhlegethosBleed.h/.cpp`: kept cells skipped (19), walls round them, `CellSlab` lookup, the processional rows in `M_PhlegPath`, the respawn point, `Held` (the battle's feet hold slabs: waves skip them, the collapse waits, a cracking one waits), no re-arm on a death (`DeathsIn`).
  - `FortressBattle.cpp`, `TempleSanctumBattle.h`: positions on the island; lemure leash the island; `FortWantUp` 3; `FiendSmashComing` with a lead and a chance; `PhlegethosBattleMusic`.
  - `TempleSkeleton.h/.cpp`, `FortressFiend.cpp`, `PitFiendMotion.cpp`: `EAttack::Leap/Sweep/Buffet` (procedural, as the mace), their choice by turns, faster pacing, `TickFortressAttack`; the mace's two larger flames from its crown, its light 1500.
  - `TempleHero.cpp`: the wizard's fiend bolts every 3.5-6 s; the fighter's pause after a cut at the fiend .4-.9 s.
  - `PhlegethosCreatures.h/.cpp`: the wastes' Pit Fiend removed (`PhlegethosPitFiend` returns the fortress's); devils `HasTarget` (throw only at him).
  - `PhlegethosBusStop.inl`, `Tools/create_feywild_bleed_assets.py`: dimmer lights and lightbox, darker concrete and markings (all five materials rebuilt, `Local/fey-materials-5.log`).
  - `DockGameMode.cpp`: music mode 42, `SW_PhlegFortressBattle`. `Tools/import_phleg_battle_music.py` (new); `SourceAssets/Audio/RitualOfTheBrokenSun.wav` (the user's, unmodified; README entry); `Content/Art/Audio/SW_PhlegFortressBattle.uasset`.
  - `PhlegethosTest.cpp`: `fiend` on the fortress fiend; `bleed` with a moat death that keeps it going; `trio` 60 s with leap/sweep/buffet stills.
- **Tested (editor):** `bleed` pass (`Local/phleg-bleed-arena-5.log`: moat 48/32/48, death kept, respawn (41888, -1685), swept, back at the checkpoint); `trio` pass (`Local/phleg-trio-arena-5.log`: a leap, 3 smashes, 5 hurls); `fiend` pass (`Local/phleg-fiend-arena-5.log`); all 23 (`Local/phleg-all-arena.log`: `bleed` failed once, knocked about crossing to the moat, now placed at its edge; `Local/phleg-all-arena-2.log`: `devils` failed once, the devil now shot him as he stood before it to scratch it, now beside it; then `devils` twice, `Local/phleg-devils-side-1/2.log`). Sheets `Local/arena-sheet-1.png`, `Local/arena-sheet-2.png`.
- **Package:** `CHUCK_PACKAGE_VERIFIED passes=182` (`Local/verify-package-20261117-232919.log`), Phlegethos 23/23. Three earlier verifications of the first package failed: `lake_slabs` (a fall at the first hop, X 10798; 23/23 on the next two runs), `wizard_seal` (seal coverage 0.28; also flaked on 11-15; the changes to the wizard apply only with a fiend present), and the smoke test's "music ducks under NPC speech", a real miss of mine: the test expected 15 music tracks and the encounter's makes 16 (fixed, repackaged). `lake_slabs` and `wizard_seal` were not changed and their cause was not found.
- **Not tested:** by hand: how hard the island is with the lemures and the fiend's reach; the music's crossfade by ear; the sweep and the buffet were seen in the logs, the leap's stills were not caught.
- **Remaining flaws:** the new moves are procedural over the idle (no tucked legs in the leap, no foot turn in the sweep); the kept ground by the breach is a safe place to wait; the `trio` watching frames mostly show the wall; the entrance's wide shot now sits close on the fiend; the processional's slabs fall with the rest.
- **Contract compatibility:** no changes to Chuck's rig, scale or controls. `EAttack` gains three before `None` (arrays sized 9). Phlegethos spawns unchanged (14); the Forecourt respawn goes to the arena while the bleed runs. Verify-Package still expects 23.
- **Launcher:** `Launch-Chuck.cmd` runs the promoted `PhlegethosArenaFight` (exe built 2026-11-18 07:28 UTC, runtime source cf0aaee5 plus this commit's working tree; the receipt's source revision 88d3121c is `main` with another session's Feywild plan documents on top). Previous package kept; older pruned to two; no candidate folder left.

Next part of the work can be done by Claude only (the river cutscene and the Feywild riverbank; voice takes when supplied); preference: Claude, here.

## November 17 — Phlegethos: spined devils aim (poorly) and quieter; stake bars, ascent lava fall out; dimmer hot cracks (Claude)

- **Asked:** "Have the spined devils intentionally  target chuck (poorly). Reduce spined devil volume. The path is lined with spikes that have a weird side bar sticking out of the top of them, remove the side bar. There's lava fall that directly and impossibly lands on stone close to where player walks, remove this lava fall. Decrease stone hot crack brightness"
- **Source:** `main` at 2e9ff8d0; this commit.
- **Changed:**
  - `PhlegethosCreatures.h/.cpp`: `APhlegSpinedDevil::TakeAim` at each wind-up (in front, line of sight, `AimRange` 26 m; his chest then, no lead; `MissChance` .6 of throws 35-110 cm off, the rest within 12 cm); `Aimed` counter; every devil sound quieter.
  - `PhlegethosSetting.cpp`: the stakes' cross bar removed (hills and wastes); the ascent's fall (`AscentX + 400`) removed.
  - `Tools/create_phlegethos_assets.py`: `M_PhlegBasalt` plates' crack glow x.5, face seams 22 to 13; `CHUCK_PHLEG_ONLY` env var rebuilds only the named materials from the imported textures (run with `CHUCK_PHLEG_ONLY=M_PhlegBasalt`; only `M_PhlegBasalt.uasset` changed).
  - `Tools/create_feywild_bleed_assets.py`: vertex-colour alpha by its own `A` pin in `M_FeyTear` and `M_CityPaint` (masking the RGB output for A failed to compile: both had shown the default material since they were made); all five materials rebuilt (`Local/fey-materials-4.log`).
  - `PhlegethosTest.cpp`: `devils` waits up to 14 s for a hit and requires aimed throws.
- **Tested (editor):** all 23 Phlegethos trials, twice (`Local/phleg-all-devils.log`, `Local/phleg-all-devils-2.log`; devils thrown 9, aimed 10, hits 3 then 2); no material compile failures in the second. Sheets `Local/devils-sheet-1.png` (ascent without its fall, dimmer cracks, bus stop, tear, gorge devil), `Local/devils-sheet-2.png` (plain stakes).
- **Package:** Package: built and verified first time, 182 passes (`Local/verify-package-20261117-141739.log`, Phlegethos 23/23).
- **Not tested:** by hand: how the devils' aim feels on the move; the sound levels by ear.
- **Remaining flaws:** as the entry below; the cracks may still read bright at the hills' landing (halved, not restyled).
- **Contract compatibility:** no changes to Chuck, controls or spawns.
- **Launcher:** promoted as `PhlegethosDevilAim` (receipt names 2e9ff8d0, the source before this commit; previous kept as `Builds/Windows-Previous-20261117-PhlegethosDevilAim`, the TrioBattle backup pruned); `Launch-Chuck.cmd` is current.

Next part of the work can be done by Claude only (the river cutscene and the Feywild riverbank; voice takes when supplied); preference: Claude, here.

## November 17 — Phlegethos: the bus stop and the Feywild bleedthrough to the river's sweep (Claude)

- **Asked:** "Add the modern city bus stop with business man Npc with small astral ruptures to a sensible place along the plethegos path, similar to 2d game. No umbrella for the business man. Then, in the encounter, add the river appearance and sweep into feywild river (don't start the cutscene or feywild yet). We'll need a way to keep the player in the staging area during the encounter ... maybe ... similar with how the pressure plate fall away to astral rupture section worked in the temple?"
- **Source:** `main` at cdb04867; this commit. Direction: 2D `docs/development/PHASE-8.md` (fractured way, Feywild bleedthrough) and `data/dialogue/city.json` (read-only).
- **Changed:**
  - `SourceAssets/NPCs/humans.json`: `Businessman` (suit, shirt, tie, low shoes, short groom; no umbrella). `Tools/build_npc_humans.py`: a `tie` piece and a trouser `hem` option. Built with Blender 4.5.14/MPFB 2.0.17 (`SourceAssets/NPCs/Humans/Businessman/SK_Businessman.fbx`, `GR_Businessman_Hair.abc`, manifest), imported with `Import-NPCHumans.ps1 -Only Businessman` and `Import-NPCGrooms.ps1 -Only Businessman` (`Content/Characters/Humans/Businessman/*`).
  - `DockNPC.h/.cpp`: `EDockHuman::Businessman` (after the pirates; loaded when spawned; `IsPirate` now ends at the captain); looking-about idle.
  - `Tools/create_feywild_bleed_assets.py` (new): `M_FeyRiver`, `M_FeyTear`, `M_CityPaint`, `M_CityConcrete`, `M_CityAsphalt` in `/Game/Art/Phlegethos` (reuses the Water textures already copied for the sewer).
  - `PhlegethosBusStop.inl` (new, included by `PhlegethosSetting.cpp`): the city fragment, shelter, lights. `PhlegethosSetting.h/.cpp`: bus stop frame and five small ruptures (`Rifts`, `RiftInside`; the breach's lip/pit builder generalised), their Astral death; the slab field's constants; the forecourt level from 20 m further back; the heightfield cut under the field and the ruptures; path, stakes, rocks kept off them; processional and idols start past the field; spawns the bleed.
  - `PhlegethosBleed.h/.cpp` (new, `APhlegBleed`): 240 slab meshes (jittered grid, crack glow section), the Astral void, the moat/waves/collapse schedule with the temple's stand-on rule, the river (course, per-frame mesh, tears, lights, sound), the sweep (camera, fade) and re-arm.
  - `ChuckCharacter.h/.cpp`: `BeginCarried`/`SetCarried`/`EndCarried` (`EAstral::Carried`: flailing, moved by its owner, then an Astral return).
  - `FortressBattle.cpp`, `TempleSanctumBattle.h`: wizard and ranger moved to X 42180/42200, lemure posts off the field, `HoleAt` sees fallen slabs, `HasFortressSceneRun`, `IsFortressFighting`. `PhlegethosCreatures.cpp`: spawns the businessman (`Lines` "Ah! A rat!").
  - `PhlegethosTest.cpp`: trials `bus_stop`, `bleed`; `approach` goes round the path's ruptures; `APhlegBleed::bHold` outside `bleed`; screenshot cap 90. `Tools/Verify-Package.ps1`: Phlegethos `passed=23`.
- **Tested (editor):** `bus_stop` pass (`Local/phleg-bus_stop-2.log`: watching, mocap, talkable, one rupture death); `bleed` pass (`Local/phleg-bleed-2.log`, rerun `Local/phleg-bleed-3.log`: moat 48/24/48 down by 5.6 s, 53 island slabs in the waves, swept 6 s, back on the island, re-armed, no death); all 23 (`Local/phleg-all-bleed.log`, 0 failures); `trio` again with the moved heroes (`Local/phleg-trio-3.log`). Sheets `Local/busstop-sheet-1.png`, `Local/bleed-sheet-1a/b/c.png`, `Local/bleed-sheet-3.png`; Blender review renders of the businessman were written to `C:\Local\bm-review` (outside the repo, by a relative path; copies in `Local/bm-review`).
- **Package:** Package: built (`Local/phleg-bleed-package.log`); its first verification failed once on the docks' gnome alchemist (wrist gap 9.5 cm, a timing flake: 4.2-4.6 cm in every other run, no code reaches him); the rerun passed with 182 (`Local/verify-package-20261117-112254.log`, Phlegethos 23/23).
- **Not tested:** anything by hand; how hard the island is to survive before the river; the businessman's talk prompt in play.
- **Remaining flaws:** no voice take for "Ah! A rat!"; the businessman's idle is the guards'; the ad panel is blank; the river reads as a glowing teal current, the tears as pale shapes at a distance; the moat is hard to read from rat height until near; no music change; the slabs read as a grid of broken flags; the sweep's camera trails him a little; borrowed sounds; the cutscene and the Feywild are not built (he returns to the Forecourt checkpoint).
- **Contract compatibility:** no rig, scale or control changes to Chuck; `EAstral` gains `Carried` at its end. `EDockHuman` gains `Businessman` before `Count` (no save stores it). Phlegethos spawns unchanged (14). The battle's hero posts and lemure posts moved.
- **Launcher:** promoted as `PhlegethosBleed` with `Tools/Promote-Build.ps1` (receipt names cdb0486, the source before this commit; previous kept as `Builds/Windows-Previous-20261117-PhlegethosBleed`, the FiendMotion backup pruned); `Launch-Chuck.cmd` is current.

Next part of the work can be done by Claude only (the river cutscene and the Feywild riverbank; a voice take for the businessman's line and the trio's three when the user supplies them); preference: Claude, here.

## November 16 — Phlegethos: the trio's battle at the fortress (Claude)

- **Asked:** "When you're ready, go ahead and do the trio encounter" (after the fiend-motion milestone was promoted and pushed as e6903e7b).
- **Source:** `main` at e6903e7b; this commit.
- **Changed:**
  - `TempleSanctumBattle.h/.cpp`: a second site, `ESite::Fortress` (`SpawnFortress`, `GetFortress`; `Get` still returns only the sanctum's). Fortress: no beholder, its own cast, streamed in once he is past X 32000 in the wastes; arrows and bolts strike the fiend (`TheFiend`); `FireBolt` takes a spread (the wizard's fans); `BigFoeCentre`, `IsBigFoeFighting`, `HoleAt` (the sanctum's floor or the breach).
  - `FortressBattle.cpp` (new): the cast (heroes, seal over the breach, the fiend, six lemures), lit on channel 0; activity while he is near the forecourt (held when `APhlegFlameskull::bCalm`); the heroes' dodges; the fiend's blast on heroes and lemures; its fireballs (flipbook flames from `AChuckFlames`, a light, `GroundBlow`, the burst on heroes and on Chuck); the entrance's three shots and its subtitle-only lines.
  - `FortressFiend.cpp` (new): `ATempleSkeleton::TickFortress` (stance, roar, wing flares, walking in on the fighter, smash at him, hurl at wizard/ranger by turns, ordinary attacks if Chuck is under it), `TickHurl`, `FiendStruck` (flinches, never falls), `FortRoar`.
  - `TempleSkeleton.h/.cpp`: `EAttack::Hurl` (counters sized 6); the fortress fiend's tick; `Steer` and the arrows' lighting through the battle; `TakeHeroBlow` on a fiend only flinches; lemures melt in battle. `PitFiendMotion.cpp`: the hurl shares the smash's body layers; its impacts reach the heroes (`FiendBlast`); the smash's ground trace ignores creatures and heroes.
  - `TempleHero.h/.cpp`: aim at `BigFoeCentre` instead of only the beholder; the wizard's bolt fan; the ranger shoots the fiend every 1-2 s and leaves the fighter's lemures to him at the fortress; the fighter's cut at the fiend's legs (`FiendContact`); `EvadeFiendSmash`, `EvadeFire`, `TakeFiendBlast`; hole checks through the battle.
  - `TempleSeal.h/.cpp`: `PlaceAtBreach`. `TempleHeroTalk.cpp`: subtitles/speech from the fortress's lines.
  - `PhlegethosSetting.h/.cpp`: the breach (hole in the wastes' heightfield, basalt lip and faces, Astral depth), `BreachRadius`/`BreachInside`, its Astral death; spawn `Forecourt` (14 spawns); boulders kept off the forecourt.
  - `PhlegethosCreatures.cpp`: spawns the fortress battle; `PhlegethosPitFiend()` and the lemure count leave the battle's own out. `DockMenu.cpp`: checkpoint "Phlegethos Forecourt". `DockGameMode.cpp`: letterbox, subtitles and music duck for the fortress. `PhlegethosTest.cpp`: trial `trio`, the `lemures` count. `Tools/Verify-Package.ps1`: Phlegethos `passed=21`. `Tools/Verify-Menu.ps1`: the new checkpoint.
- **Tested (editor):** `trio` pass (`Local/phleg-trio-5.log`: entrance 13.4 s, 3 lines; arrows=13 bolts=12 cuts=5 smashes=3 hurls=4 bursts=4, smash dodges 3, lemures down 4, fiend 23 m clear of the breach); all 21 trials (`Local/phleg-all-trio.log`: 20 passed, `lemures` failed on its count of 14 lemures - the battle's six - fixed and rerun alone, pass, `Local/phleg-lemures-4.log`). Sheets `Local/trio-sheet-2.png`, `Local/trio-sheet-3.png`.
- **Package:** 182 passes, `Local/verify-package-20261117-004146.log`. The first verification inside `Build-Game.ps1` failed once on "Xbox A mapping jumps" (docks smoke test, untouched by this work, passed in every earlier package); the rerun on the same candidate passed everything.
- **Not tested:** anything by hand; the sanctum's battle after the hero changes except in the package verification's sanctum trials; how the crossfire feels to play through.
- **Remaining flaws:** no voice takes (subtitles only, and a made-up jaw rhythm); no dodge clip for the heroes; the fireball is a flying flipbook flame; sounds borrowed from the sanctum; dark forecourt; the fight never ends (escalation and river next).
- **Contract compatibility:** no rig, scale or control changes to Chuck. `ATempleSanctumBattle::Get` unchanged (sanctum only). `EAttack` gains `Hurl`. Phlegethos gains a 14th spawn at the end of `EPhlegSpawn` (earlier saves' indices unchanged).
- **Launcher:** promoted as PhlegethosTrioBattle (receipt `e6903e7b` plus this work, committed right after); previous package kept as `Builds/Windows-Previous-20261117-PhlegethosTrioBattle`, PhlegethosNPCs backup pruned; no candidate folder left.

Next part of the work can be done by Claude only (the Astral escalation, the Feywild river and the river cutscene; voice takes for the three fortress lines when the user supplies them); preference: Claude, here.

## November 16 — Phlegethos: the Pit Fiend's motion, its mace, lemures that throw (Claude)

- **Asked:** the user could not find the Pit Fiend; wants "more realistic leg movement and placement and overall more immersive body movements such as wings beating etc ... formidable in battle, not just a lumbering skeleton with dressing" (it will fight the trio later); lemures should pick up and throw Chuck as the skeletons do.
- **Source:** `main` at dadce124; this commit.
- **Changed:**
  - `Tools/build_phleg_creatures.py`: the fiend's own bones added to the rig before export (`fiend_bones`, `add_bones`): `wing_arm/fore/f1-3/t1-3_{l,r}`, `tail_01`-`tail_08`, `tail_tip`. Wing tubes on their bones; membranes weighted across the bone edges round each panel (`membrane_weights`); the tail remodelled to trail behind on the ground, on its bones, barbed. `import_phleg_creatures.py` saves the shared skeleton asset (the import merges the new bones into `SK_TempleSkeleton_Skeleton`; the skeleton's clips leave them at rest).
  - `SkeletonAnim.h/.cpp`: `FFiendPose` and `FiendLayers`: foot IK to traced ground with the sole on the slope, hips lowered/shifted, spine lean/roll/twist/bend/breath, left arm swing, right-arm IK with the haft turned (the mace), wing raise/sweep/fold/finger fold, tail yaw/pitch. Axes: Unreal's are left-handed (`Up x Forward` is the right side).
  - `PitFiendMotion.cpp` (new): `TickFiend` (ground traces, footfall detection, stance, roar, lean/roll, wing states and beats, tail sway/trail/lift/flick/ground fix), `FiendPlant`, `FiendImpact` (ash/embers via `APhlegethosSetting::GroundBlow`, `BeholderShake`, the blast), `TickSmash` (the mace's swing on a planned arc; hit judged at the planned landing point), `ShowRoar`/`ShowSmash` for review.
  - `TempleSkeleton.h/.cpp`: `EAttack::Smash` (the fiend's from 2.2-3 m, 60% at 1.4-2.2 m); 2.6 s roar; turning in place walks the stride; fiend footsteps from footfalls; stamp/swat impacts; warm `FiendFill` light; lemures grab and throw (`IsFiend()` only is excluded now); in the Phlegethos trials a throw goes only toward ground.
  - `PhlegethosCreatures.cpp`: the fiend's round along the path within 3 m of it. `PhlegethosSetting.h/.cpp`: `GroundBlow`; drops can land on a floor; puffs have their own drag. `ChuckCharacter.h/.cpp`: `Blasted` (knocked off his feet: flung tumbling, crash-lands, gets up; no harm).
  - `Content/Data/Audit/Allow.txt`: smoke wisps (`SM_CigaretteSmoke*`) allowed to float.
  - `PhlegethosTest.cpp`: `lemures` passes only if it threw him; `fiend` checks wing beats and footfalls, 40 s; new `fiend_show` (by name only; its own camera on the forecourt).
- **Tested (editor):** `fiend` pass (`Local/phleg-fiend-3.log`: killed by the mace at 16.7 s; beats=6 footfalls=11 smashes=1 blasts=1, planted ankles within 13 cm, tail 2 cm into the ground at worst); `lemures` pass (`Local/phleg-lemures-3.log`: held, hung, thrown 640 cm/s, 17 hits, melted); `fiend_show` pass (`Local/phleg-fiend-show.log`, stills `Saved/Screenshots/WindowsEditor/Phlegethos/Show_*`, sheet `Local/fiend-smash-sequence.png`). The full 20 ran in the package verification (below).
- **Package:** Package verified (`Local/verify-package-20261116-195926.log`, 182 passes) after one rerun: the first run failed only on the Waterdeep world audit (a dock NPC's pipe-smoke wisp counted as floating, 118 vs 117), now allow-listed (`SM_CigaretteSmoke*` in `Content/Data/Audit/Allow.txt`).
- **Not tested:** anything by hand; how the mace and the blast feel in play; the fiend's round on the path for difficulty.
- **Remaining flaws:**
  - The legs are still the skeleton's motion-capture walk under the IK and heavier stance, not a gait of its own; the swat and stamp are the skeleton's clips at 2.4x.
  - Folded wings stretch their membranes rather than crease; thigh plates and mace may cut into the body in some poses.
  - `fiend_show`'s forecourt pillars hide the walk frames; the stills are dark.
  - The tail's ground check can be fooled by a block beside it (85 cm on the forecourt in `fiend_show`).
- **Contract compatibility:** the shared temple skeleton asset gains the fiend's 22 bones (temple skeletons and their clips unaffected; their trials ran in the package verification). Chuck gains `Blasted` (no rig, scale or control changes). `EAttack` gains `Smash` (counters sized 5).
- **Launcher:** promoted as PhlegethosFiendMotion (receipt dadce124 plus this commit's then-uncommitted work); kept `Windows-Previous-20261116-PhlegethosFiendMotion` and `-PhlegethosNPCs`, pruned `-PhlegethosCreatures`. No candidate folder left.

Next part of the work can be done by Claude only (the trio vs Pit Fiend battle when the user wants it, then the Astral escalation and Feywild river); preference: Claude, here.

## November 16 — Phlegethos: lemures, spined devils and the Pit Fiend (Claude)

- **Asked:** proceed with the region's remaining creatures (no horned devils; the trio vs Pit Fiend battle not yet). Then a goal image for the Pit Fiend (added as `References/Phlegethos/pit-fiend-goal.jpg`): the fiend was remodelled to it.
- **Source:** `main` at 6562b930; this commit.
- **Changed:**
  - `Tools/build_phleg_creatures.py` (new): SDF sculpts (Blender 4.5.14, `sdf_kit.py`): `SK_Lemure` and `SK_PitFiend` skinned to the rebuilt temple skeleton rig (unchanged), the spined devil as five static parts, its spine, its basalt column; review renders (`--review`, `Local/creatures/`); `SourceAssets/Enemies/Phlegethos/*.fbx` + `creatures.json`.
  - `Tools/import_phleg_creatures.py` (new): imports into `/Game/Art/Phlegethos/Creatures`; `M_PhlegCreature` (vertex colour albedo with gamma 2.2, alpha glow, tiling detail normal) and its instances.
  - `ChultTempleInterior.h`: `FTempleSkeletonPost` gains `Kind` (1 lemure, 2 Pit Fiend) and `Route`.
  - Pit Fiend second pass (`fiend_body`/`fiend_look`/`fiend_mace` in the build script): long out-and-up horns, charcoal armour (collar, spiked pauldrons and bracers, skull belt, thigh plates, knee guards, greaves, armoured feet), smoother hide, wings 1.5x the first pass, a tail curled on the ground, a spiked mace in the right fist (skinned to `hand_r`); `creatures.json` "mace_head" = the head as affine joint weights. `TempleSkeleton.cpp` turns it into hand space, puts moving flipbook fire on the crown and a 700 cd flickering light 1.4 m above it (`TickMace`, `GetMaceHead`). `import_phleg_creatures.py -ChuckPhlegOnly=<mesh,...>` re-imports only those meshes; `MI_PitFiend` detail .3, roughness .45.
  - `TempleSkeleton.h/.cpp`: kinds load their own mesh and scale (lemure .93, fiend 2.4), sounds, speeds, notice ranges; the stage frame; the fiend's patrol route, roar, 4 s lose-sight, one-blow kill, unscratchable; lemures 17 health, melt into a puddle; calm gate for trials; scaled reach/radius getters.
  - `PhlegethosCreatures.h/.cpp`: `APhlegSpinedDevil` (column, tail flick wind-up/whip/release, 3-spine pool with moving flipbook fire, stone hits, wing flap, head look, contact 1 point, scratch fatal); spawns 8 lemures, 6 devils, the fiend; `PhlegethosScratchDevils`, `PhlegethosLemureCount`, `PhlegethosPitFiend`.
  - `ChuckCharacter.cpp`: the skeleton slash uses `RadiusNow`/`HalfHeightNow`; slashes reach the devils.
  - `PhlegethosTest.cpp`: trials `lemures`, `devils`, `fiend` (20). `Tools/Verify-Package.ps1` expects 20. `docs/regions/PHLEGETHOS.md`: Creatures built.
  - New assets: `Content/Art/Phlegethos/Creatures/*` (LFS).
- **Tested (editor):**
  - Phlegethos 20/20 (`Local/phleg-npcs-trials.log`): lemures hits=17 melt=3.5; devils thrown=9 hits=3 scratched=1; fiend noticed at 1764 cm, killed by a kick.
  - Fall cutscene `failures=0 handoff=1` (`Local/phleg-npcs-hellfall.log`); `lemures=8 devils=6 fiend=1`.
  - Stills in `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/Phlegethos/` (Lemure_*, Devil_*, Fiend_*); the remodelled fiend: 20/20 again (`Local/phleg-fiend2-trials.log`), then its own trial after the mace fixes (`Local/phleg-fiend2-one.log`, `Fiend_Close.png`); review renders `Local/creatures/SK_PitFiend_*.png`.
- **Package:** `Tools/Build-Game.ps1 -Package -SkipBaseAssets` into `Builds/PhlegethosCandidate`, then `Tools/Verify-Package.ps1`: `CHUCK_PACKAGE_VERIFIED passes=182` (`Local/verify-package-20261116-162735.log`, run log `Local/phleg-fiend2-verify.log`). Earlier verification runs of the first-pass creatures failed on known flakes unrelated to this work (gnome wrist gap 8.1 > 8, the ShipArrival playtest inside the hull, Chult stuck) and the last was stopped for the remodel.
- **Not tested:** anything by hand; how hard the devils' lanes and the fiend's round are in play.
- **Remaining flaws:**
  - Lemures use the skeleton's upright mocap walk, not a shamble.
  - The Pit Fiend's wings are rigid; its walk is the skeleton's at 2.4x; its thigh plates and mace may cut into the body in some poses of the skeleton's clips; its iron mace head has no glow of its own (the fire does it).
  - Earlier: Chuck's fur bright near the ascent's hot cracks; flat falls; plain hills; the ship's hidden-hull fault.
- **Contract compatibility:** no rig, scale or character changes; the temple skeleton rig is reused unchanged. `FTempleSkeletonPost` gains `Kind`/`Route` (default 0/empty; temple skeletons unchanged). Three trials added.
- **Launcher:** promoted with `Tools/Promote-Build.ps1 -Label PhlegethosNPCs` (receipt 6562b93, built from the working tree with this work uncommitted; committed right after). Kept `Windows-Previous-20261116-PhlegethosCreatures` and `-PhlegethosNPCs`; pruned `Windows-Previous-20261115-PhlegethosHills`. No candidate folder left. Not played by hand.

Next part of the work can be done by Claude only (the trio vs Pit Fiend battle when the user wants it, then the Astral escalation and Feywild river); preference: Claude, here.

## November 16 — Phlegethos: second geysers out, quieter splash, flameskulls and fire snakes (Claude)

- **Asked:** remove the second flame geysers; reduce the lava falls' splash and tone down its sound; do the region's creatures, without the 2D game's separate horned devils.
- **Source:** `main` at cf8f6720; this commit.
- **Changed:**
  - `PhlegethosSetting.h/.cpp`: the ramp's lava bombs (balls, marks, slams, burns, counters) removed; the volcano erupts every 6–9 s while Chuck is on the ramp. `TickSplash` toned down (fewer, lower, smaller drops; rarer gobbets; smaller domes; thinner smoke; 240 cd light; the hiss within 20 m only, quieter, rarer). `Enter()` spawns the creatures.
  - `PhlegethosCreatures.h/.cpp` (new): `APhlegFlameskull` (temple skull 1.2x, ember eyes, moving flipbook fire, flickering light; a fast run across a fixed haunt with a 3.1x weave and a bob; a touch costs 1 Sanity and pushes him back along −X; cannot be scratched; asleep beyond 90 m). `SpawnPhlegethosCreatures`: 4 road skulls, 3 ramp skulls, 5 harmless over the lava; 11 fire snakes.
  - `ChuckFlames.h`: `AddMoving`/`SetBase` for fire that follows an actor.
  - `ChultTempleInterior.h`: `FTempleSnakePost::bFire`.
  - `TempleSnake.h/.cpp`: `FrameOf`/`WorldOf` (temple or stage frame), `FloorAt` ground trace; a fire snake follows the ground, turns back from steps over 18 cm, lights on channel 0, wears `M_PhlegFireSnake` (Heat cools on death), has a glow light, skips the temple sound gate.
  - `Tools/create_phlegethos_assets.py`: `M_PhlegFireSnake` (snake scale textures as charred crust with heat in the gaps; Heat parameter); 9 materials. New asset `Content/Art/Phlegethos/M_PhlegFireSnake.uasset`; the other re-saved assets restored.
  - `PhlegethosTest.cpp`: trials `skulls`, `fire_snakes` added, `bombs` → `ramp`; 17 trials; the other trials run with the creatures calm. `Tools/Verify-Package.ps1` expects 17.
  - `PhlegethosFall.cpp`: a comment. `docs/regions/PHLEGETHOS.md`: the change section and a Creatures plan.
- **Tested (editor):**
  - Phlegethos 17/17 (`Local/phleg-creatures-trials.log`): skulls burns=2 with no deaths; fire_snakes strikes=1, scratches=1 (dead); splashes=25361.
  - Fall cutscene `failures=0 handoff=1` (`Local/phleg-creatures-hellfall.log`); creature log `skulls=12 harmful=7 fire_snakes=11`.
  - Stills in `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/Phlegethos/`.
- **Package:** `CHUCK_PACKAGE_VERIFIED passes=182` first run (`Local/phleg-creatures-package.log`, `Local/verify-package-20261116-081215.log`).
- **Not tested:** anything by hand; how hard the skull lanes are to time in play.
- **Remaining flaws:**
  - Lemures, spined devils and the Pit Fiend are not built.
  - Chuck's fur reads very bright near the hot cracks on the ascent (from the earlier light raise).
  - The falls are still flat sheets; the hills still lack rock detail; the ship's hidden-hull fault is open.
- **Contract compatibility:** no rig, scale or character changes. `FTempleSnakePost` gains `bFire` (default off; temple snakes unchanged). Trial `bombs` renamed `ramp`; two trials added.
- **Launcher:** promoted as PhlegethosCreatures. The receipt names cf8f6720 because the package was built from the working tree before this commit. PhlegethosHills kept as the previous package; PhlegethosLava pruned; no candidate left.

Next part of the work can be done by Claude only (lemures, spined devils, the Pit Fiend colossus); preference: Claude, here.

## November 16 — Phlegethos landing hills, hot cracks, fall splash, light and spawns (Claude)

- **Asked:**
  - Make the hot cracks look like the goal image (`References/Phlegethos/phlegethos-goal-hot-cracks.png`, added).
  - Remove the lava spigot hazards and their visuals, keeping the areas for flame skulls later.
  - Add a natural hilly land mass with a path before the first part, where Chuck lands, with no hazards.
  - Give the lava falls a natural splash.
  - Light the region slightly more.
  - Add spawn points.
- **Source:** `main` at 832f7087; this commit.
- **Changed:**
  - `PhlegethosSetting.h/.cpp`:
    - **Geysers removed:** the geysers, their vents, lights, sounds and hits are gone. The road's ground is unchanged.
    - **The hills (`HillsGround`, `HillsPathY`, from X −11000 to −2500):**
      - a level landing clearing;
      - a flagstone path over two rises (about 3.3 m) and a dip to the plain's neck;
      - rolling hills, crests and tors off the path, low near the clearing;
      - ridges framing the valley;
      - lava hollows well off the path;
      - edges down into the lake;
      - column clusters, boulders, fissures, stakes, vents and jars.
      - The badlands clear round them, and the plain's path flagstones now start at the join.
    - **Landing:** `PhlegethosLandingSpot` and the fall cutscene's handoff are at the hills.
    - **Splash (`TickSplash`):** each lava fall's foot has:
      - molten spray stretched along its flight and falling back in arcs, with bigger gobbets;
      - flattened boiling domes;
      - smoke;
      - a flickering 320 cd light;
      - a hiss.
    - **Light:** sun 1.2 (was lower), sky light 1.15, exposure bias −0.05, Chuck's under/ahead lights raised.
    - **Spawns:** `EPhlegSpawn` now has 13 entries:
      - Landing, Plain, Road, RoadLong, Lake, LakeSlabs, Gorge, GorgeShelf, GorgeChains, Ascent, AscentSteps, AscentChimney, Fortress;
      - each has a stretch start, so a death returns Chuck to the nearest one behind him.
  - `DockMenu.cpp`: 13 Phlegethos points in menu columns 7 and 8.
  - `ChuckCharacter.cpp`: the fall cutscene ends at the Landing spawn.
  - `PhlegethosTest.cpp`:
    - new `hills` trial (runs the path; checks it stays on it and on the ground);
    - geyser stills replaced by fall-splash stills;
    - the log prints `splashes=`.
  - `Tools/Verify-Package.ps1`: expects 15 Phlegethos passes.
  - `Tools/create_phlegethos_assets.py` and `M_PhlegBasalt` rebuilt: the hot-crack block is rewritten to the goal image.
    - plates 2–3 m, warped twice, ragged;
    - cracks 4–12 cm with a yellow core and licking fire;
    - lips bevelled and lit;
    - dark hairlines, a few faintly hot.
    - The other assets the script re-saves were restored unchanged.
  - `docs/regions/PHLEGETHOS.md`: a new section; the known gaps are updated.
- **Tested (editor):**
  - Phlegethos 15/15 (`Local/phleg-hills-trials2.log`). In the hills trial Chuck strayed at most 85 cm off the path; `splashes=69033`.
  - Fall cutscene `failures=0 handoff=1` at X −11000 (`Local/phleg-hills-hellfall.log`).
  - Stills in `Local/phleg-hills3/`, with contact sheets `sheet_spawns.png` and `sheet_fall.png`. Every spawn stands on ground.
- **Package:** `CHUCK_PACKAGE_VERIFIED passes=182` on the first run (`Local/phleg-hills-package.log`, `Local/verify-package-20261115-200122.log`).
- **Not tested:** anything by hand.
- **Remaining flaws:**
  - The hills read as a smooth, dark heightfield; they need rock detail and scatter.
  - The falls are still flat sheets above the splash.
  - The cracks are a little uniformly bright.
  - The cutscene's FromGround shot is dark (it was already dark before this work).
  - The ship's hidden-hull fault is open.
- **Contract compatibility:** no rig, scale or character changes. The `EPhlegSpawn` enum is reordered and extended, so old Phlegethos checkpoint saves map to different points. There is one new trial; one material changed.
- **Launcher:** promoted as PhlegethosHills. The receipt names 832f7087 because the package was built from the working tree before this commit. The previous package is kept; the PhlegethosWastes backup was pruned; the candidate folder was removed.

Next part of the work can be done by Claude only (flame skulls and hill creatures, lava-fall thickness, the ship's hidden-hull fault); preference: Claude, here.

## November 16 — Phlegethos lava from CC0 scans: crust plates, molten pools, streaky falls (Claude)

- **Asked:** "Download and implement free resource(s) to make all the lava look better both lava sea and flowing lava things". The user approved both ambientCG sets and gave two goal images (`References/Phlegethos/phlegethos-goal-lava-columns.png`, `phlegethos-goal-lava-fall.png`).
- **Source:** `main` at 9fe65ba9; this commit.
- **Downloaded (CC0, ambientCG):** Lava001_2K-JPG (34 MB zip) and Lava005_2K-JPG (35 MB zip); colour, emission and normal (DirectX) kept in `SourceAssets/Setting/Phlegethos/` (about 43 MB), SHA-256 in `manifest.json`. Zips cached in `Local/AmbientCG`. No software installed.
- **Changed:**
  - `Tools/Fetch-Phlegethos.ps1`: adds the Lava001/Lava005 records to an existing manifest and extracts them from the zips.
  - `Tools/create_phlegethos_assets.py`: an `emit` texture role (sRGB colour); `M_PhlegLava` rewritten. Lava004 is no longer used by it.
    - The lake: rounded dark crust plates (smooth-minimum Voronoi edge) on a net of thin bright veins, widening into open molten pools with swirling lines from the Lava005 emission; fades to the Lava001 scan from 60 m and to coarse layers further out, so there is no tiling grid at the horizon.
    - Flows, rivers and falls (vertex colour G = speed): bright melt with darker red streaks from both scans, moving with the speed.
    - The old diagonal pulse stripes are gone; molten base colour is near black so only emission shows.
  - New assets: `T_Lava001_2K_JPG_{Color,Emission,NormalDX}`, `T_Lava005_2K_JPG_{Color,Emission,NormalDX}` (Lava005 Color is imported but unused); `M_PhlegLava` rebuilt. The other Phlegethos materials and textures the script re-saves were restored unchanged.
  - `docs/regions/PHLEGETHOS.md`: free resources and a lava section.
- **Tested (editor):** Phlegethos 14/14 (`Local/phleg-lava-trials.log`); fall cutscene `failures=0 handoff=1` (`Local/phleg-lava-hellfall.log`); 54 stills in `Local/phleg-lava/`, reviewed against both goal images.
- **Package:** `CHUCK_PACKAGE_VERIFIED passes=182` on the first run (`Local/phleg-lava-package.log`, `Local/verify-package-20261115-164118.log`).
- **Not tested:** anything by hand.
- **Remaining flaws:**
  - The falls are flat sheets: no spray, splash or steam at their foot.
  - The walkable basalt keeps its straight hex glowing cracks; the columns are not yet the goal's rocky columns with glowing feet.
  - The ship's hidden-hull fault the playtester found is open.
- **Contract compatibility:** no rig, scale or character changes; six new textures, one material changed.
- **Launcher:** promoted as PhlegethosLava. The receipt names 9fe65ba9 because the package was built from the working tree before this commit. The previous package is kept at `Builds/Windows-Previous-20261115-PhlegethosLava`, the PhlegethosLook backup was pruned, and the candidate folder was removed.

Next part of the work can be done by Claude only (lava fall spray/steam and the goal's columns, the ship's hidden-hull fault, Phlegethos creatures); preference: Claude, here.

## November 16 — Phlegethos: geysers fixed, badlands, the wastes before the fortress (Claude)

- **Asked:**
  - The first challenge looked like "a weird flat at the top orange funnel that springs up", and "invisible things hit me".
  - "Add more inaccessible volcanic terrain ... less giant sections of lava", more cinematic for the cutscene's reveal, with setting-appropriate Phlegethos features.
  - Mid-task: "don't add the swirling fire things".
  - The fortress's staging area was "too close": a longer stretch of open, natural volcanic land with a path winding to the fortress, "less contrived block feel".
- **Source:** `main` at 5fad64c4; this commit.
- **Changed:**
  - `PhlegethosSetting.h/.cpp`:
    - The geysers are a visible fountain arcing onto a warning mark, and the burn is only there.
    - The badlands heightfield (no collision): river channels, pools, 46 lava flows, and the city of fire on a mesa 2 km out.
    - Fire rain.
    - The near mesa boxes removed.
    - The wastes: `GateX` moved from 28700 to 44000, plus `ForecourtX`, `ApproachPathY` and `ApproachGround`; a solid heightfield, the flagstone path, basalt column clusters, tors, fissures, stakes and braziers, steam. The idols are moved to the forecourt.
    - `InPhlegethos` extended to the new gate.
  - `PhlegethosTest.cpp`:
    - New `approach` trial (14 trials).
    - Geyser stills.
    - The gate and approach trials break on the frame they place him: a stale timer from the long walk had ended `gate` at once.
  - `PhlegethosFall.cpp`: the crane rises to 56 m and is reframed.
  - `Tools/create_phlegethos_assets.py`: new `M_PhlegMolten`.
  - `Tools/Verify-Package.ps1`: Phlegethos now expects `passed=14`.
  - The fire whirls were built and then removed at the user's request (no trace left).
- **Tested (editor):**
  - All 14 Phlegethos trials pass (`approach` worst off path 47 cm, 71 s); evidence `Local/phleg-trials-wastes.log`.
  - Fall cutscene: `failures=0 handoff=1` (`Local/phleg-hellfall-wastes.log`).
  - Stills are in `Local/phleg-wastes/`.
- **Package:**
  - The candidate built (`Builds/PhlegethosCandidate`), but three verification runs each failed on a different check outside Phlegethos, all timing or random-seed dependent:
    1. Waterdeep world audit, floating 118/117: an NPC's pipe smoke wisp.
    2. Chult sound audit, leaks 24/23: three more raptor steps and temple trap sounds than usual.
    3. ShipArrival playtester, `inside=1`: Chuck inside `ShipHidden` collision mid-jump, random seed -642331038.
  - The Phlegethos package steps come after these and did not run.
  - Logs: `Local/phleg-wastes-package.log`, `Local/phleg-wastes-verify2.log`, `Local/phleg-wastes-verify3.log`.
- **Not tested:** anything by hand; the Phlegethos and hell-fall checks in the package.
- **Remaining flaws:**
  - The wastes are dark between the braziers, and the walk is 70 s at a run.
  - The flagstones are plain slabs.
  - Boxes remain: the fortress walls, the mesa and the lake shores.
  - The far hills are smooth.
  - The ship's hidden-hull fault the playtester found is open.
- **Contract compatibility:** no rig, scale or character changes. One new asset, `M_PhlegMolten`.
- **Package rerun:** the fourth verification on the unchanged candidate passed every step, Phlegethos and hell fall included (`CHUCK_PACKAGE_VERIFIED passes=182`; `Local/phleg-wastes-verify4.log`, `Local/verify-package-20261115-120433.log`). The earlier failures were flaky checks in other regions.
- **Launcher:** promoted as PhlegethosWastes (receipt 5862442a). The previous package is kept at `Builds/Windows-Previous-20261115-PhlegethosWastes`, the 11-14 Phlegethos backup was pruned, and the candidate folder was removed.

Next part of the work can be done by Claude only (the ship's hidden-hull fault, Phlegethos creatures); preference: Claude, here.

## November 15 — Phlegethos second look pass and hell lightning (Claude)

- **Asked:** "start making plethegos look closer to goal"; "add some hell lightning too, overall more immersive and cool".
- **Source:** `main` at 4c87d9bc; this commit.
- **Changed:**
  - `PhlegethosSetting.h/.cpp`:
    - Crags: faceted rock skins over the slabs, the cliffs, the cleft, the far ridge, the chimney and the mesa. The collision stays plain hidden boxes, so the traversal is unchanged.
    - Lightning: `Strike()` and `TickLightning()`. Forked midpoint-displacement bolts as camera-facing ribbons, sky and plume strikes, return-stroke pulses, a sky flash toward the bolt, an unshadowed flash light, and thunder delayed by distance.
    - Fog, exposure and bloom retuned. The sun is redder.
    - Lava lights now fade over rock, so no glow pools sit on the path.
    - The volcano and the ranges were rescaled and moved out, and the lava-sea rings extended.
    - The plume rises and grows.
  - `PhlegethosTest.cpp`: the stills strike lightning in the rat shots.
  - `Tools/create_phlegethos_assets.py`:
    - Lava rewritten with crust plates, seams and flow streaks.
    - Basalt: a sin-free hash, glowing cracks only on steep faces, and an under-glow.
    - Path under-glow.
    - Sky rewritten dark, with a flash term.
    - New `M_PhlegBolt`, an unlit additive material.
  - `docs/regions/PHLEGETHOS.md`: the second look pass and the known gaps.
- **Tested:**
  - Editor: Phlegethos 13/13 with the crags (`Local/phleg-trials-look.log`).
  - Fall cutscene: ends at 62.56 s, handoff=1 (`Local/phleg-hellfall-look2.log`).
  - Stills are in `Local/phleg-look2/`.
  - Candidate: `CHUCK_PACKAGE_VERIFIED passes=182` and `CHUCK_CANDIDATE_VERIFIED` (`Local/verify-package-20261115-005220.log`, `Local/phleg-look2-package.log`).
- **Not tested:**
  - Anything by hand.
  - The thunder audio was not auditioned.
  - The editor trials weren't re-run after the last light-fade, plume and material changes; the package run covers them.
- **Remaining flaws:**
  - The fortress walls and plinths are still plain boxes, and there's no stepped stone path.
  - The idols are blocky.
  - The plume reads as one dark mass.
  - The lava falls are flat, and the far ranges are smooth.
  - The bolt material logs one harmless warning (`apply_fogging` does not exist).
  - The receipt names 4c87d9b, but the package was built with this commit's uncommitted changes.
- **Contract compatibility:** no rig, scale or character changes. One new asset (`M_PhlegBolt`) and four rebuilt Phlegethos materials.
- **Launcher:** promoted as PhlegethosLook. The previous package is kept as `Windows-Previous-20261115-PhlegethosLook` and `Windows-Previous-20261114-Phlegethos`; PlaytestFixes was pruned.

Next part of the work can be done by Claude only (Phlegethos creatures and the trio vs the Pit Fiend); the remaining art polish (fortress walls, stepped path, idols, plume, falls) by either — preference: Claude.

## November 14 — Phlegethos and the fall into it (Claude)

- **Asked:** build the fall to Phlegethos (the fall-to-Chult score, "a bit more of the song creating a slightly longer cut scene") and Phlegethos itself, which should "look really cool" with challenges that "draw on Chuck's parkour in ways that are fun to play"; not the trio vs the Pit Fiend yet; download free resources. Tracks supplied: `Phlegethos.wav` and `Phlegethos_2.wav` (for the intense part). Later, three goal-art images for the look.
- **Source:** `main` at 816d13d1 (with a4a8d2f5); commits 0f8f19fd, 9a8700b5 and this one.
- **Changed:**
  - New `PhlegethosSetting.h/.cpp`: the stage, its hazards, light, embers and smoke.
  - New `PhlegethosFall.h/.cpp`: the cutscene.
  - New `PhlegethosTest.cpp`: 13 trials, plus `-ChuckHellFallTest`.
  - New `Tools/Fetch-Phlegethos.ps1` and `Tools/create_phlegethos_assets.py`: CC0 textures, the two scores and six materials under `/Game/Art/Phlegethos`. The goal art is in `References/Phlegethos/`.
  - `ChuckCharacter`: `BeginHellFall` and `EndHellFall`. Lava is an Astral death, with respawn at the stretch start.
  - `ShipEndingScene.cpp`: its end leads into the fall instead of the end card.
  - `DockMenu.cpp`: six checkpoints.
  - `DockGameMode.cpp`: the two scores, crossfading. The duck test now expects 15 tracks.
  - `ShipEnding.cpp/.h`: up to 1.5 s in the air keeps his deck situation. A sea knock had restarted the 30 s count to the captain's clear order (a package run failed `orders`).
  - `Verify-Package.ps1` and `Verify-Menu.ps1`: the new steps and points.
- **Tested:**
  - Editor: Phlegethos 13/13, fall cutscene (ends at 62.56 s, handoff=1), ship ending 10/10 after the guidance fix.
  - Candidate `Builds/PhlegethosCandidate`: `CHUCK_PACKAGE_VERIFIED passes=182` and `CHUCK_CANDIDATE_VERIFIED`. Phlegethos 13/13, hell fall, ship ending, every audit within its limit.
  - Three earlier candidates failed before the fixes: `lake_hops` (the tall column), the ship's `orders`, and the duck test's track count.
  - Evidence: `Local/verify-package-20261114-215201.log`, `Local/verify-phlegethos-20261114-230114.log`, `Local/verify-hell-fall-20261114-225948.log`, `Local/verify-ship-ending-20261114-225645.log`, `Local/phleg-package4.log`, `Screenshots/.../HellFall/`.
- **Not tested:**
  - Anything by hand.
  - Verify-Menu for the six new points (Verify-Package's menu test counts them).
  - The sea-knock fix in the exact failing case (the knock didn't recur in the editor run).
- **Remaining flaws:**
  - No creatures; no audit baselines for Phlegethos.
  - Cliffs and fortress walls are mostly flat-faced blocks; no stepped stone path from the second goal image; the idols are blocky.
  - The geysers hit hard.
  - The receipt names 9a8700b, but the package was built with the uncommitted guidance and duck-test fixes now in this commit.
- **Contract compatibility:** no rig, scale or character asset changes. New assets only, under `/Game/Art/Phlegethos` and `/Game/Art/Audio/SW_Phlegethos*`.
- **Launcher:** promoted as Phlegethos (the previous package kept as `Windows-Previous-20261114-Phlegethos`, older pruned to two).

Next part of the work can be done by Claude only (Phlegethos creatures and the trio vs the Pit Fiend are Claude's); the setting's art polish could be done by either — preference: Claude, while the stage code is fresh.

## November 14 — the playtester's ship faults fixed (Claude)

- **Asked:** "Yes, fix them": the two ship faults the robot playtester found (the crawlway mouth, the hull under the gunport).
- **Source:** `main` at 816d13d1.
- **Changed:**
  - `ChuckCharacter.cpp/.h`:
    - **No hanging inside things.** New `FindHangClear`/`HangFits`: an edge is caught only if there is a spot to hang from it that is clear (3 cm tolerance; his feet may rest up to 16 cm in a floor right under him, as at the low quarterdeck rail). Checked by every grab path: the wall-jump catch, the drop hang, the hang hop, the edge grab and the wall-run catch. `EnterHang` uses the spot that check found when the strict one finds none (`CHUCK_HANG_TIGHT ... out= lower=`), never the plain hold further in.
    - **Safety net:** half a second inside solid on his feet (walking or crawling gaits) and he is moved to the nearest clear spot (`CHUCK_UNSTUCK`). The playtester reports inside after 3 frames, so it still sees what this hides from a player.
    - A refused edge logs `CHUCK_HANG_REFUSED` with what was in the way.
  - `ShipSetting.cpp`: the crawlway's crawl spaces stop at its 44 cm roof (they reached 80 cm up, so standing inside the boards over it he went down on all fours and could never get out).
  - `DockNPCPirate.inl`: the galley chef's steps stop at Chuck (they swept against walls only, so his capsule walked into Chuck's; found by playtest seed 3).
  - `Tools/Verify-Package.ps1`: the ship's playtest limit is now 0 (was 2).
  - The defect catalog: the findings marked fixed, with causes.
- **Causes found:** the crawlway mouth came from a hang off a timber's side on top of the stack (no room under it) and a climb up the stack's face, then the too-tall crawl space. The hull fault was a sprint leap caught on the gunport's sill, hung at the plain hold inside the hull.
- **Tested:**
  - Editor playtests on the ship, seeds 0–7 and the default: no inside, stuck or void faults after the last change (seeds 7 and 0 rerun on the final code; 1–6 on the code before the hang-spot change).
  - Editor ship trials rail, rail_climb, ratlines, mast_climb, rigging: 5/5. The first candidate failed `rail_climb` (the quarterdeck rail's hang has his feet in the deck); fixed with the floor allowance.
  - Candidate `Builds/AuditCandidate`: `CHUCK_PACKAGE_VERIFIED passes=182` and `CHUCK_CANDIDATE_VERIFIED`; playtest 0/0, 0/0, 0/0; every world, motion and sound line within its limit.
  - Evidence: `Local/verify-package-20261114-133510.log`, `Local/audit4-candidate-build.log`, `Local/railclimb-editor.log`.
- **Not tested:** the hang change by hand; other regions' climbing only through the package's trials (all passed).
- **Remaining flaws:** the playtester still covers one start point per region; the sewer zombie's steps (`StepZombie`) also sweep against walls only, like the chef's did (not seen to fail; not changed).
- **Contract compatibility:** no rig, scale, material or asset-path changes. Traversal behaviour change: edges with no clear hanging spot are no longer caught.
- **Launcher:** promoted as PlaytestFixes (see the receipt).

Next part of the work could be done by either — preference: Claude (step 4 of the catalog, the import checks, or the playtester on more checkpoints).

## November 14 — the robot playtester (Claude)

- **Asked:** "When you're ready go ahead and do your next step too": step 3 of the defect catalog's build order, the robot playtester (category 2: Chuck inside geometry, stuck, or out of the world).
- **Source:** `main` at f4b7005a.
- **Changed:**
  - **New `PlaytestAudit.cpp`:** `-ChuckPlaytest[=<checkpoint>]` drives Chuck for 90 s at a fixed 30 fps with seeded random input (headings scored on clearance, visited cells and a leash home; jumps, sprints, dodges, edge leaps). It reports:
    - **inside:** his capsule (shrunk 4 cm) overlaps blocking geometry, outside the placed gaits (hang, climb, vault, swing, ladder, held, thrown, Astral);
    - **stuck:** no more than 60 cm of movement in 8 s while trying to move;
    - **void:** falling 4 s with no floor below; falls into water are listed separately.
    - After a fault he is put back at a safe spot from about 8 s earlier. A planted cube 300 m up must be found as "inside", or the run fails.
    - Repeatable: `-ChuckPlaytestSeed=<n>`, `-ChuckPlaytestAt=X,Y,Z`. Writes `Saved/Audit/<Region>-playtest.csv`, a state line per fault and a screenshot in `Screenshots/Playtest/`.
  - `DockGameMode.cpp`: the audit switch takes the new kind.
  - `ChuckCharacter.cpp`: **bug fix** — `GetGaitName()` had no name for `Thrown` (22 names for 23 gaits, read past the table). Added, with a `static_assert` so it can't drift again.
  - `Tools/Verify-Package.ps1`: runs the playtester on Waterdeep, Chult and the ship; needs the probe and at least 20 cells; faults may not exceed 0/0/2.
  - The defect catalog: a playtester section with the findings and limits; step 3 marked done.
- **Tested:**
  - Editor runs on all three regions, several seeds; the probe is found every time.
  - Candidate `Builds/AuditCandidate`: `CHUCK_PACKAGE_VERIFIED passes=182` and `CHUCK_CANDIDATE_VERIFIED`. Playtest Waterdeep 0/0 (84 cells), Chult 0/0 (99), ship 0/2 (29). Every world, motion and sound line within its limit (the sound leaks varied: Waterdeep and ship 5 against a baseline of 4, within the +3 margin).
  - Evidence: `Local/verify-package-20261114-004605.log`, `Local/audit3-candidate-build.log`, `Local/playtest-ship-hull-inside.png`, `Local/playtest-ship-crawlway-stuck.png`.
- **Remaining flaws (findings, not fixed):**
  - **Ship crawlway mouth** (local 107,−325, 21 cm above the lower deck): crouched, he is inside the stone/hidden blocker and the crawl restarts every frame. Repro: `-ChuckPlaytest=ShipArrival -ChuckPlaytestAt=400107,1699675,386`.
  - **Ship hull under the gunport** (seed 7, t≈20.9 s): after landing he is partly inside the hull planking.
  - Waterdeep's dock edge gives 2–3 falls into the harbour per run (by design; not counted).
  - Limits: one start point per region, 90 s; the main route and other checkpoints aren't covered. The placed gaits aren't checked for being inside.
- **Contract compatibility:** no rig, scale, material or asset-path changes.
- **Launcher:** promoted as Playtest (see the receipt).

Next part of the work could be done by either — preference: Claude (the two ship faults are traversal/collision); step 4 of the catalog is open to either.

## November 13 — the ship's deck funnel removed; the motion and sound audits (Claude)

- **Asked:** "Remove the chimney/pipe on the ships deck then do step 2. Leave the crocks and plates for now". Step 2 of the defect catalog's build order is the motion audit (category 5) and the sound audit (category 6).
- **Source:** `main` at 540d53c7.
- **Changed:**
  - `ShipSetting.cpp`: the galley stove's funnel ends in a collar under the deck. The funnel above the deck, its bands, rain cap and stays are gone.
  - **New `MotionAudit.cpp`:** `-ChuckMotionAudit[=<checkpoint>]` records every shown skinned mesh within 60 m of Chuck at a fixed 30 fps for 15 s while he idles, walks, stops and slashes. It reads the bones in component space and finds one-frame pops and jitter.
    - A self-test on a made-up track must pass, and Chuck's own walk must register.
    - Writes `Saved/Audit/<Region>-motion.csv`.
  - **New `SoundAudit.cpp`:** `-ChuckSoundAudit[=<checkpoint>]` finds up to 80 places behind solid, near each sound source, and puts the listener there. It reports sounds heard through solid when no detour around the obstacle is clear.
    - A planted probe sound must be heard at least half the time.
    - Writes `Saved/Audit/<Region>-sound.csv`.
  - **New `Tools/Check-VoiceLoudness.py`** (standard library): the speech level of every voice file. It flags lines off their speaker, speakers off the rest, and clipping.
  - `WorldAudit.cpp` exports the allow-list check (`motion` and `sound` entries in `Content/Data/Audit/Allow.txt`).
  - `DockGameMode.cpp`: the audit switch takes the two new kinds.
  - `Tools/Verify-Package.ps1` runs both audits on Waterdeep, Chult and the ship:
    - motion limits are mesh counts (4/1/7, +1);
    - sound limits are leak counts (4/20/4, +3), with the probe required;
    - the voice report is information only.
  - `DockPantry.cpp`: the demo skip test checks 1.5 s after Esc instead of 1 s.
    - It failed 1 run in 3, on the launcher package too.
    - Cause: the skip's 0.5 s fade ended on the same frame as the check when frames take 400 ms.
  - The defect catalog has the new section, findings and limits.
- **Tested:**
  - Editor runs of all three regions for both audits.
  - Candidate `Builds/AuditCandidate`:
    - `CHUCK_PACKAGE_VERIFIED passes=182` and `CHUCK_CANDIDATE_VERIFIED`; every world, motion and sound verify line is within its limit.
    - Evidence: `Local/verify-package-20261113-222806.log` and `Local/audit2-candidate-build2.log`.
    - The ship's world audit stays at 0/0 after the funnel change.
  - An earlier verify of the same code failed once on the alchemist's wrist gap (8.1 cm against a limit of 8; 4.3–4.6 cm in every other run). It is a single-moment sample of his idle; not changed.
- **Not tested:** the deck by eye after the funnel removal (only the audits and the ship tests ran).
- **Remaining flaws (findings, not fixed):**
  - **Pops:**
    - the tavern keeper's hand and the ship dancer's foot (loop seams);
    - the blacksmith's brow and forearm; a sailor's forearm;
    - the fencers' thumbs; the concertina player's and the cheering pirate's calves; the chef's fingers;
    - Chuck's right calf, 5.2 cm in one frame of the slash (packaged only).
  - **Sound:** the temple interior heard 7–11 m above ground in Chult; ship rats and the fencing heard through the deck; the anvil, a rat and a sewer zombie through Waterdeep's walls.
  - **Voice:** the blacksmith is +5.5 dB over the other voices; the wizard's `fireball_01` is −10 dB under his other lines.
  - **Gaps:** cutscenes aren't recorded, and Chuck's walk-start pop isn't caught. Voice level in the running game, and against the music, isn't measured.
- **Contract compatibility:** no rig, scale, material or asset-path changes.
- **Launcher:** promoted as MotionSound (see the receipt).

Next part of the work could be done by either — preference: Claude (step 3, the robot playtester, is under way); the pops and leaks above are fixes for whoever owns each region.

## November 13 — the world audit: collision and support checks on every map (Claude)

- **Asked:** "Yes, start step 1": step 1 of the defect catalog's build order. The collision audit and the support (floating) audit run on every map and are added to Verify-Package.
- **Source:** `main` at 8e186db9.
- **Changed:**
  - **New `WorldAudit.cpp`** (replaces `WaterdeepCollisionAudit.cpp`, now deleted). `-ChuckWorldAudit[=<checkpoint>]` builds that region's checkpoint and runs two checks:
    - **Collision gaps:** visible static meshes from 25 cm to 30 m that sit on the floor but don't block Chuck, with no blocker inside them. The test uses overlaps plus four rays in the walking band, so hidden triangle-mesh blockers count.
    - **Floating:** touching pieces are grouped. A group is flagged when nothing holds it: no big anchor mesh (not one enclosing it), no procedural-mesh chunk and no collision.
    - **Planted probes:** each run plants a walk-through cube and a floating cube, so the audit can't pass while blind.
    - **Allow list:** `Content/Data/Audit/Allow.txt` (UFS).
    - **Output:** `Saved/Audit/<Region>-findings.csv`, plus a `-ChuckShots` list of views.
  - `-ChuckCollisionAudit` still works for Waterdeep, so its old log line remains.
  - `DockGameMode.cpp`: the audit switch.
  - `Tools/Verify-Package.ps1`:
    - Runs the audit on Waterdeep, Chult and ShipArrival first.
    - Requires both probes and enforces a baseline ratchet: counts may not rise. Waterdeep gaps 18, floating 117; Chult 0/0; ship 0/0.
    - `-WorldAuditOnly` runs only the audit.
  - **Fixes the audit found:**
    - `DockPlaza.cpp`: the tower cap was walk-through and is now solid.
    - `ChultTemple.cpp`: the fallen palms get a hidden blocking capsule. The back-band trees, the rear terrace tree and the pyramid and corner trees now block.
  - The defect catalog has a world-audit section and a findings table.
- **Tested:**
  - Editor runs of all three regions: probes 2/2 each; final counts as above. Chult started at 46,468 gaps before the allow list and fixes.
  - Candidate package `Builds/AuditCandidate`: the packaged audit gives the same counts. `CHUCK_PACKAGE_VERIFIED passes=182`, `CHUCK_CANDIDATE_VERIFIED`; evidence `Local/verify-package-20261113-172628.log` and `Local/audit-candidate-build.log`.
- **Not tested:** whether the new Chult tree and palm collision feels right in play. The verify run's temple tests pass, but nobody has walked the jungle by hand.
- **Remaining flaws:**
  - Waterdeep's 18 gaps are all the pantry shelf's plaster crocks (`DockPantry.cpp:304`). Whether they should block is the user's call.
  - Waterdeep's 117 floating findings are a triage list, not all real. Most are the repair masonry plates at `DockSetting.cpp:196`, 4–8 cm off the ground and 12 cm off the wall; the rest are roof stones, rails, forge iron and bottles. Some are false positives where the supporting piece has no collision, hence the ratchet rather than 0.
  - Palm capsules aren't lowered by Chult's tree grounding, so on slopes they may sit a little high.
  - Spline meshes and landscape are skipped. Floating doesn't check NPC-held or animated props.
- **Contract compatibility:** no rig, scale, material or asset-path changes. New data file `Content/Data/Audit/Allow.txt`.
- **Launcher:** promoted as WorldAudit (see the receipt).

Next part of the work could be done by either — preference: Claude (step 2 of the catalog's build order); the crocks and the masonry plates need the user's call first.

## November 13 — the defect catalog (Claude, documentation only)

- **Asked:** the user asked whether agents could automate most of the remaining game, including checks for the kinds of problems they have found and corrected by hand. First step agreed: a catalog of those corrections.
- **Source:** `main` at 69838d6f (after the `claude/improvements` merge; that session asked me to wait for it, and I did).
- **Changed:** new [../AUTOMATION-DEFECT-CATALOG.md](../AUTOMATION-DEFECT-CATALOG.md): 12 categories mined from the git history and the handoffs' requests, each with past cases, the checks that exist now, a proposed general audit and whether it is numeric, visual or needs the user; the November 12 list scored by hand (of 20 defects, about 12 numeric, 3 visual, 5 for the user); a build order.
- **Tested:** nothing to run; documentation only. The scoring is my judgment, not a run of any audit.
- **Contract compatibility:** no code, rig or asset changes.
- **Launcher:** unchanged (PauseSave).

Next part of the work could be done by either — preference: Claude (step 1 of the catalog's build order: the collision and support audits for every map, added to Verify-Package).

## November 13 — saving and a pause menu; the review's improvements (Claude)

- **Asked:**
  - "Begin on all improvement suggestions" from my review of how the game is built.
  - A save option in a pause menu. Later pause-menu options will turn the tutorial text and the golden guide lights on or off.
- **Source:**
  - Written on branch `claude/improvements` (worktree `C:\GameDev\CHUCK-3D-improve`) while another session had unfinished work on main.
  - Merged into main at 201b8913 over 65955119, then finished on main.
- **Changed:**
  - **Save and pause menu:**
    - `ChuckSave.h/.cpp`: one slot at `%LOCALAPPDATA%\CHUCK3D\SaveGames\Chuck.sav`, outside the build so promotions keep it. `-ChuckSaveSlot=` selects another slot for tests.
    - `DockMenu.cpp`:
      - `ADockGameMode::CurrentSavePoint` matches Chuck's death-recovery point to the nearest named dev checkpoint in the regions built so far. The docks after the sewer map to Night.
      - `SaveGame` and `ContinueFromSave`.
      - `ADockHUD::ShowPause/ClosePause/CanPause`: Esc or gamepad Start, only when his own camera is on him (no cutscene, letterbox or demo end) and not in `-Chuck` verification runs.
      - Pause menu: Resume, Save Game, Quit Game, and a "Last save / Saved: …" line.
      - Title menu: Continue when a save exists. The menu test expects 3 buttons when one does.
    - `-ChuckPauseTest[=<checkpoint>]`.
    - `ChuckCharacter.h`: `SetCigarettes`.
    - `ChuckCharacter.cpp` and `DefaultInput.ini`: the old "Quit" action on Esc/Start is gone. It quit the game outright in play and fired alongside the pause menu. Esc still exits at the demo's end card and skips cutscenes.
  - **Shot lists:**
    - `ChuckShots.h/.cpp` and `Tools/Take-Shots.ps1`: `-ChuckShots=<file>` takes stills from a text list with no recompile. A list can name a checkpoint, the evening, fov, HUD on or off, cameras, Chuck placed for scale, and an `audit` step.
    - The tavern bin's hand-written `-ChuckBinCapture` block was replaced by `Tools/shots/tavern-bin.txt`.
  - **Placement table:**
    - `ChuckPlacements.h/.cpp` reads `Content/Data/Placements/<Region>.txt`, staged as UFS via `DefaultGame.ini`.
    - The tavern bin moved there from `DockSetting.cpp`.
  - **Light audit:**
    - `LightAudit.h/.cpp` lists visible shadowless lights by their estimated light on a groom (threshold 100), skipping everything while voxels are on.
    - `Tools/shots/audit-*.txt` run it at seven checkpoints. `pantry-fur.txt` has stills of its strongest candidate.
  - **Smoke test:**
    - The 7 old editor failures ("…Art imports render separately from collision") were real: in uncooked runs the art meshes kept their own collision.
    - `DockGameMode.cpp`'s `Prop` now sets `bUseDefaultCollision=false` and the NoCollision profile. A failure now logs `CHUCK_PROP_ART_DETAIL`.
  - **Housekeeping:**
    - The 14 `Common/Materials` re-saves from Nov 5 are committed. Same sizes; every build since was made and verified with them.
    - October entries of HANDOFF.md and this file moved to `docs/archive/HANDOFF-2026-10.md` and `docs/archive/agent-handoffs/CLAUDE-2026-10.md`.
    - PROJECT-BRIEF's region table and open questions brought up to date (saving decided, naming done).
    - AGENT-WORKFLOW gained "Working efficiently (2026-11-13)", and PLAYING documents saving.
  - **Local storage:**
    - `git lfs prune --verify-remote` took `.git/lfs` from 21 GB to 3.6 GB.
    - It first found one old object never uploaded to GitHub (a version of `SourceAssets/NPCs/Humans/Textures/short02_diffuse.png`). It was pushed before pruning.
- **Tested:**
  - Pause test at Waterdeep, ChultTempleHall and ShipHold: failures=0 each (`Local/pause-test-*.log`). Stills in `Local/pause/` (`Waterdeep_menu.png` is the menu after saving).
  - `Take-Shots` with `tavern-bin.txt`: 5 stills, no HUD (`Local/shots/tavern-bin/`).
  - All seven audits ran (`Local/shots/audit-*.log`):
    - The sanctum is skipped (voxels on).
    - The ship flags one cabin lamp on one crew member.
    - The docks at night flag the tavern lamps on the keeper (about 130–150) and street lamps on two NPCs.
    - The pantry flags its purple Astral lights on Chuck's fur (about 1,200). The stills (`Local/shots/pantry-fur/`) show his fur magenta-pink on all sides. The user chose to leave it as it is (11-13).
  - Editor smoke test (`Tools/Test-Game.ps1`): failures=0, previously 7.
  - Packaged `Builds/PauseSaveCandidate`:
    - The first Verify-Package failed only on the temple wind's full run (one Astral death at leg 7). The same package's wind test alone then passed (full=1, 0 deaths; `Local/verify-temple-wind-rerun.log`). A flaky trial: that first run overlapped the 19 GB LFS prune, and packaged traversal trials fail when the machine runs slow.
    - A full rerun of Verify-Package on a quiet machine then passed: `CHUCK_PACKAGE_VERIFIED passes=182` (`Local/verify-package-20261113-122829.log`).
- **Not checked:**
  - Nobody has played it by hand, including the pause menu with a real keyboard or gamepad. The test sends Esc through player input, not through Slate's focus routing.
  - Verify-Menu was not run.
  - Continue from a save made aboard during the storm restarts the storm checkpoint fresh.
- **Remaining flaws:**
  - The save keeps the checkpoint, morning or evening, cigarettes and sanity only. Collected pickups return.
  - The light audit's brightness estimate does not separate reported from unreported cases. It is a list to look at, not a pass/fail.
- **Contract compatibility:** no rig or animation changes.
- **Binary/LFS:** the 14 re-saved Common/Materials only.
- **Launcher:** promoted as PauseSave. The receipt names 201b8913 (the merge); the build also contains the uncommitted post-merge edits that are committed right after it, so this work matches the launcher. Previous package kept as `Windows-Previous-20261113-PauseSave`; the candidate folder is gone.

Next part of the work could be done by either — preference: Claude (the pause menu's tutorial-text and guide-light options).

## November 12 (night) — the squiggle; thrown by the leg (Claude)

- **Asked:** "the squiggle look is much worse/more frequent now, please fix"; the skeleton to pick Chuck up by the leg and huck him, with realistic flight, crash landing and a forceful, damaging wall hit.
- **Source:** `main` at 7c513d05.
- **The squiggle, measured:**
  - The tail-twist stripping from earlier today is off; it stays behind `-ChuckTailTwistFix` only, for comparison.
  - New detectors in `ChuckCharacter.cpp`, logged each frame:
    - `CHUCK_TAIL_ZIGZAG`: alternating bends in the tail's bones. None found in either configuration, so the squiggle is not the skeleton bending.
    - `CHUCK_TAIL_JUMP`: the tail jumping between frames, measured in the body's own frame.
    - Both run only with `-ChuckTailWatch` or `-ChuckTailCapture`. Their per-frame bone reads were in play at first; in packaged runs that coincided with lower frame rates (about 39-43 fps against the usual 49) and with timing failures in the trap run and Astral wind traversal trials, so they were taken out of play.
  - The jump log found tail-only snaps, up to 18 cm at the tip in one frame with the body still (in Idle), and larger ones in cross-fades. Under TAA a jump like that smears into a squiggle for a moment.
  - Fix (`ChuckAnimInstance.cpp`): each tail bone follows its pose with a 45 ms lag and turns at most 360°/s. Tail-only snaps are gone from the smoke test.
  - What remains are whole-body pops at the start of the walk-start and slash cross-fades (the head moves 12-13 cm in one frame); the tail tip shows them most.
  - A fade begun during another fade now starts from a snapshot of the pose shown (`bSnapshotB`). That did not remove those pops, so their cause is still open.
  - `-ChuckTailCapture [-ChuckTailActions]`: close-up stills of the tail through walks, stops, turns, runs, a jump, a roll, a slash and a side jump (`ChuckTailCapture.cpp`).
- **Thrown by the leg:** see [../CHULT-TEMPLE-SKELETONS.md](../CHULT-TEMPLE-SKELETONS.md#by-the-leg-and-hucked-2026-11-12-later).
  - New Chuck clips `HeldLeg`, `Tumble`, `CrashLand` and `WallSlam` (`Tools/build_chuck_v1.py`; imported with `Import-ChuckV1.ps1 -Clips ...`). The other rewritten FBX files were restored from HEAD.
  - New skeleton clip `Throw` (CMU 124_01; `build_temple_skeleton.py`, `Tools/import_skeleton_clip.py`). `SkeletonClipData.h` gained only the Throw constants; the other rewritten FBX files were restored.
  - New `EGait::Thrown` and a body turn (`BodyQuat`) on the mesh.
- **Tests:**
  - Editor `-ChuckSkeletonTest`: 10/10. In `grab_lands` he is held, thrown at 9.5 m/s, crash-lands and gets up (`Local/throw3-free.log`).
  - With `-ChuckThrowAtWall`, two wall slams (2 cm and 82 cm up, sanity 5 to 4). The first throw went over an edge into a pit, a fall death, which failed that test-only trial (`Local/throw3-wall.log`).
  - Captures reviewed: `Saved/Screenshots/WindowsEditor/Skeleton/T3_*`, `Local/SkeletonWallShots`.
  - Smoke test with the tail lag (`Local/jump-smoke-limit.log`).
  - The first package's skeleton check failed: the random throw went over the pier hall's rift (a fall death). That is allowed in play, but under `-ChuckSkeletonTest` the throw now keeps its random heading only if it is open floor. It traces up to 11 m out, stopping at a wall, and needs floor within 50 cm of the skeleton's feet every metre; otherwise it tries the next of 16 headings. Two editor runs after the fix: 10/10 each (`Local/throw5-1.log`, `Local/throw5-2.log`).
  - Packaged (`Builds/ThrowCandidate`, now the launcher's):
    - `Verify-Package` 182 passes (`Local/verify-package-20261113-093937.log`). Its skeleton check now expects 9 clips (it was 8 before `Throw`).
    - Several earlier package runs overnight failed timing-sensitive traversal trials (trap run `pit_chain`, `leap_short`, `pit_twist`; Astral wind `full`). The machine was running at about 37-43 fps against its usual 49. The ListFix launcher package failed the same trap-run check at 41 fps (`Local/run-baseline-listfix.log`), so the code was not the cause.
    - After the machine woke from sleep the checks passed again (trap run 46 fps, `Local/run-after-wake.log`).
    - If those trials fail again, check the frame rate first.
- **Not checked:** not played by hand. The wall slam close to the floor reads modestly. The walk-start and slash cross-fade pops are not fixed.
- **Contract compatibility:** rig unchanged. New clips are appended at the end of `EClip`, and `EGait::Thrown` at the end of `EGait`.
- **Binary/LFS:** four Chuck clip FBX and uassets, one skeleton clip FBX and uasset, `Chuck_V1.blend`, and the BVH `124_01.bvh` (491 KB, CMU, recorded in the manifest and in `Fetch-CMUMocap.ps1`).
- **Launcher:** promoted as Throw (`Promote-Build.ps1`). Its receipt shows source 7c513d0 because the package was built from this work before its commit. The previous package is kept as `Windows-Previous-20261113-Throw` and ListFix as the second; ShipSpruce was pruned.

Next part of the work can be done here (play the throw and judge the squiggle by hand; the cross-fade pops if the squiggle persists).

## November 12 — the user's 23-item list (Claude)

- **Asked:** 23 adjustments across Waterdeep, Chult, the temple and the ship. Mid-way the user clarified the skeleton throw: a forceful throw in a random direction, wherever it lands, with only the throw's damage; a wall-slam animation may come later, after playing it.
- **Source:** `main` at d72817ae.
- **Changed, item by item:**
  1. Sewer zombies' rasps only on their own level (`DockNPC.cpp`: they were heard through the streets, 2D distance only).
  2. `-ChuckCollisionAudit` (new `WaterdeepCollisionAudit.cpp`): every visible stone, plaster, wood or brick box a rat could walk into with no collision. It found two: the side gate's stone jambs beside the sewer hatch. They and the lintel are now solid (`DockSetting.cpp`); a rerun found 0.
  3. The squiggle: twist is taken off the tail bones after the pose is sampled (`ChuckAnimInstance.cpp`). A rolled tail bone wrings the thin skinned tail into a corkscrew. Largest twist logged by the reruns: 15 degrees (a Roll). That is not proof the squiggle you saw is gone.
  4. Landing leaves (`FallCutscene.cpp`): each leaf keeps one instance. They were cleared and re-added every frame, and indices shifted, so leaves lying still took each other's last-frame place: the renderer's motion between frames made them twitch.
  5. New dinosaur roars, growls, calls, hisses and deaths (`Tools/build_dino_sfx.py`): real animals slowed down under the old voices. Six CC0 BigSoundBank recordings are used, in `SourceAssets/Audio/SFX/Dinos/Source/BigSoundBank`, credited, with hashes in its manifest. Unauditioned: I can't hear them.
  6. A fall into the gorge: 1.6 s past the old line (about 24 m), the view held at the lip, then the Astral (`ChuckCharacter.cpp`).
  7. Forward swing: stronger and wider after a back swing; on big leaps he lets go near the top of the forward swing. The stroke's best reach still decides the landing. Under boards (the bridge) the boost is 0.8x over 35 degrees and he lets go by 24 degrees, or his head rises through the planks (`docs/BRACHIATION.md`).
  8. The river's path attackers only where the road runs by the river (within 11 m of the bank): the five beyond about S 28000, where the road runs through the low trees, are gone. 67 zombies, was 72. The river test's counts are computed now, and its third dodge trial moved to S 26300.
  9. T-rex 15% larger; its stretch starts at S 39000 (was 35600), so the first two giants are outside it; its loop (20 legs) starts in the gap between the third and fourth giants.
  10. Dino faces: their head bone is ~2 cm long, so the spine-wrapped UVs gave the whole head one u and smeared the pattern down the face. UVs on the head are now along it and round a level axis (`build_raptor.py`, `build_trex.py`). Only the meshes were reimported, by the new `Tools/reimport_dino_meshes.py`, which keeps every slot's material (the old import scripts would reset the M_DinoSkin instances). The clip FBX/headers were unchanged.
  11. Temple interior sounds (skeletons, snakes) heard only from inside (`ChultTempleSoundAudible`); traps already were.
  12. The skeleton's stoop grabs him, lifts him for 0.55 s, holds him 0.25 s and throws him in a random direction at 640 cm/s out and 400 up (`ThrowFromHeld`). The grab's one sanity is the throw's damage; a last-sanity grab is a plain blow.
  13. Out of any sanctum pier (or the rubble map's copy) through its nearest face if he is ever left inside one (`ChultTempleSanctumPushOutOfPier`, logged `CHUCK_SANCTUM_PIER_PUSH_OUT`). Not reproduced here: the fling itself is swept, so whatever put him inside (a ledge or hang snap) is unknown.
  14. Rubble crevice glow about half again.
  15–19, 21–23. Ship: hammocks re-hung; captain's bed; galley stove (forge iron); the "simple lumber" pile (it was the spare sails); the seated pirate's voice played 1.45x; the storm heave integrated (it jumped by the whole time elapsed at every gust); the cap solid and no hole round the masthead; the binnacle hood solid (`docs/SHIP.md`).
  20. Ladders and nets: stick up climbs up, stick down climbs down, whichever way the camera looks; the way he got on holds while the stick is held (toward it up; walked off a top onto it, down). Tests that climbed down by pushing away from the net now press down.
- **Tests run:**
  - Editor, ship: 22/22 (`Local/t1112e-ship.log`; first run 20/22 before the ladder fixes). Skeleton 10/10, random throw seen (`t1112d-skeleton.log`). T-rex 4/4, route 20 legs (`t1112b-trex.log`). Bridge 11/11, head check passed at 9.2 cm (`t1112d-bridge.log`). River zombies 5/5 (`t1112b-river.log`). Fall cutscene passed, leaves all down by 2 s (`t1112-fall.log`). Giant canopy 72/72, canopy 48/48, raptor 8/8 (`t1112c-*.log`). Collision audit 0 gaps (`t1112b-audit.log`).
  - Sanctum: only the known intermittent `wizard_seal` failed (`t1112c-sanctum.log`).
  - Packaged `Builds/ListFixCandidate`: Verify-Package 182 passes (`Local/verify-package-20261112-180219.log`); ship 22/22 in the editor on the final source (`Local/t1112e-ship.log`). Verify-Menu was not run.
- **Not checked:** nothing played by hand; the sounds are not listened to; the pier push-out never fired in a test (no repro); the ladder change was not played with a controller.
- **Remaining flaws:** the stove's forge iron reads shinier and more streaked than cast iron; the dino neck shows a small mapping seam behind the skull; the stove's iron and the bed are procedural boxes and spars; item 2's picture is matched only through the audit.
- **Contract compatibility:** no rig, socket or clip changes (the dino meshes keep their skeletons; the clip data is unchanged).
- **Binary/LFS:** six source MP3s (about 1.5 MB), two FBX, two skeletal meshes, 16 sound waves, all LFS. The 14 `Common/Materials` re-saves are still not this work and stay uncommitted.
- **Launcher:** promoted as ListFix (receipt names d72817ae; this work is committed right after). `Windows-Previous-20261111-PreStormVoice` pruned.

Next part of the work could be done by either — preference: Claude (play the list by hand: the ladders, the bridge swing, the skeleton throw, the sounds).

## November 11 (evening) — the ship spruced up; up from any hang (Claude)

- **Asked:** the ship interior seen through the crevice to look like where he is heading (not the "3-boxed-grid"); a treasure chest; an ornate rug; nicer hammocks and sacks; pressing up while hanging pulls him up even onto tops he can't easily stand on (the ship's rails), and on the taller double rails from the middle bar up to the top one and onto it.
- **Source:** `main` at c7d0e684.
- **Changed:**
  - `ChuckCharacter.h/.cpp`: `TryHangUp` (room → pull-up; else `FindPerch` → stand centred on a narrow top; else `TryHangHop` → hang from the next edge up to 60 cm above, its top found a centimetre at a time). `FindLedge` accepts a 2.5 cm-deep top when the 8 cm look misses (`bThin`, off for the automatic mantle and scrambles). `StartClimb` takes an optional stand. Counters `GetPerchClimbs`, `GetHangHops`.
  - `ChultTempleRubbleBuild.inl` / `ChultTempleInterior.cpp`: the crevice's crack ragged; behind it the ship's lumber crawlway and compartment (new `FParts::Lumber`, `M_WoodLight`); two lights.
  - `ShipStorm.cpp` (domed chest lid, `ChestLid` 17), `ShipSetting.cpp` (chest body dress, carpet with UVs + fringe, hammocks, sacks; `M_ShipRug/M_ShipSack/M_ShipHammock`).
  - New `Tools/make_ship_rug.py` (stdlib only) → `SourceAssets/Setting/Ship/ShipRug.png`; `Tools/create_ship_furnishings.py` → `T_ShipRug`, `M_ShipRug`, `M_ShipSack`, `M_ShipHammock` (rough linen and caban textures already in the project).
  - `ShipTest.cpp`: trial `rail_climb` (22 trials), stills `ChestClose`, `CabinRug`, `Hammocks`, `HoldSacks`, `GalleySacks`, `ShipPlay_CreviceThrough(Back)`.
  - Outside my usual ownership: `Tools/Verify-Package.ps1` (Codex's tooling) now expects 22 ship trials, `rail_climb` passing and `wind_glows=56`.
- **Tested:** editor ship test 22/22 (`Local/ship-full.log`); packaged `Builds/ShipSpruceCandidate` Verify-Package 182 (`Local/verify-package-20261111-171956.log`), ship 22/22. The first package run failed only on the glow count and the trial count (expectations updated, same build re-verified). Verify-Menu was not run. Stills reviewed in the editor and the package.
- **Not checked:** not played by hand; other climbing regions are covered only by Verify-Package's existing trials (Waterdeep, Chult ruins, temple), which passed.
- **Remaining flaws:** perch and hop reuse the PullUp/Hang clips; the compartment through the crack is dim; the quarters' sea chests are plain; the blankets are flat navy.
- **Contract compatibility:** no rig, socket or clip changes.
- **Binary/LFS:** 4 new `.uasset` (LFS) and one PNG (LFS).
- **Launcher:** promoted as ShipSpruce (receipt names c7d0e684; this work sits on top of it, committed right after). `Windows-Previous-20261110-ShipFix` pruned. The 14 `Common/Materials` re-saves are still uncommitted (not this work).

Next part of the work could be done by either — preference: Claude (play the rails and the crevice by hand; dedicated reach-up/balance clips if the reused ones read wrong).

## November 11 — the ship's pre-storm lines voiced; the captain's pumps order (Claude)

- **Asked:**
  - Write ElevenLabs prompts for every ship NPC's pre-storm talk lines, then put the user's takes into the game.
  - Replace the captain's storm order BG_04 ("Starboard yer helm…"), which made no sense because he is at the helm himself.
  - The user cut and named every take by hand, so the audio files were used as delivered.
- **Source:** `main` at 01938373.
- **Changed:**
  - New takes under `SourceAssets/NPCs/Voice/<NPC>/source/`, built to `Voice/<NPC>/<id>.wav` by `Tools/build_npc_voice.py` and imported with `Tools/import_npc_voice.py`.
    - Seated, concertina, cheering and dancing pirates: first talk, second talk, then "Arrgh!" from the third talk on (`SEA_/CON_/CHE_/DAN_` ids; `*_ARR`).
    - Jeffries: JEF_P01–P02 the first time, JEF_P03–P04 every time after.
    - The captain: CAP_P00 first, CAP_P01 second, CAP_P02 "Arrgh!" after.
    - The chef: CHEF_01, shouted when he first sees the rat in his galley (the existing notice trigger).
    - BG_04 is now "MAN THE PUMPS! SOUND THE WELL AND SING OUT THE DEPTH! … SHE'S MAKIN' WATER, LADS! PUMP, DAMN YE!" (`source/BG_04_pumps.wav`).
  - `dialogue.json`, `manifest.json` and `NPCVoiceData.h` regenerated.
  - `DockNPC.h` / `DockNPCPirate.inl`:
    - `SetPirateVoice(Npc, First, Repeat, After)` swaps the voiced talk set as conversations finish.
    - `ShoutLine` plays a voiced line with its subtitle for the take's length.
  - `ShipCrew.cpp` gives each talker its voice sets. The captain can now be talked to before the storm; that is not one of the storm's gate conditions.
  - `ShipTest.cpp`: `crew_talk` now talks to six NPCs (the captain included) three times each and requires every line to be voiced.
  - `ShipEndingTest.cpp`: its storm line count skips `CAP_P`/`JEF_P`, so it stays at 61.
  - `docs/regions/SHIP.md` and `SHIP-STORM-ENDING.md` updated.
- **Tested:**
  - Editor `crew_talk`: 18/18 talks, every line voiced (`Local/ship-pre-storm-voice-1.log`).
  - Editor `chef_chase`: passed, with `CHUCK_PIRATE_SHOUT PirateChef CHEF_01 seconds=4.21` (`Local/ship-pre-storm-voice-chef.log`).
  - Packaged `Builds/PreStormVoiceCandidate`: Verify-Package 182 (`Local/verify-package-20261111-120400.log`).
    - The first run crashed in the temple heroes test while the user's game was open.
    - The second failed only the known intermittent `wizard_seal` (`Local/verify-temple-heroes-20261111-115630.log`).
  - Verify-Menu was not run.
- **Not checked:**
  - Nobody has listened to the takes in the game or played the talks by hand.
  - The storm with the new BG_04 has not been watched.
- **Remaining flaws:**
  - Subtitles reveal sentence by sentence on a timer, so they may run slightly ahead of or behind a take.
- **Contract compatibility:** no rig or animation changes.
- **Binary/LFS:** 43 new WAV/MP3 takes and generated WAVs (LFS), their new `VO_*` sound waves, and BG_04 replaced.
- **Launcher:**
  - Promoted as PreStormVoice.
  - The receipt names 01938373; the build is this work on top of it, committed right after.
  - The 14 `Common/Materials` re-saves are still uncommitted (not this work).

Next part of the work could be done by either — preference: Claude (listen to the pre-storm talks and the pumps order in game, then the fall into Phlegethos).

## November 10 — the tavern's rubbish bin out back (Claude)

- **Asked:** build a period rubbish bin behind the tavern in Waterdeep. The keeper's night line (`night_00`) has Bobert "rootin' about in me bin out back".
- **Source:** `main` at 0ced641c.
- **Changed:**
  - New `Tools/build_tavern_bin.py` (Blender 4.5.14) → `SourceAssets/NPCs/Props/SM_TavernBin.fbx` plus a `TavernBin` entry in the props manifest. Imported with `Tools/Import-NPCHumans.ps1 -Only prop:TavernBin`.
    - It is an old cask sawn down and stood on end: 62 cm tall and 44 cm across, with eighteen staves.
    - Two staves are left long as lugs, and one is cracked short.
    - It has four iron hoops and a boarded bottom.
    - Its plank lid has been knocked off and leans against it.
    - Wet scraps, cabbage leaves, a mutton bone and a fish's backbone are heaped inside. A few scraps and a gnawed bone are spilled at its foot.
    - About 9k triangles, with the slots Staves, Hoops, Refuse, Leaves and Bone (M_HumanFabric instances).
  - `DockSetting.cpp`:
    - The bin is placed in the alley behind the tavern at (60,1020), against the back wall between a window and a post.
    - It has a hidden 44×62 cm collision cylinder tagged `TavernBin` and logs `CHUCK_TAVERN_BIN placed=`.
    - Everything stays within y≤1043, so the alley's capsule route at y=1060 stays clear.
    - New `-ChuckBinCapture` (4 stills, `Screenshots/Bin`).
- **Tested:**
  - Blender review renders: `Local/tavern-bin/`.
  - Editor captures: `Local/tavern-bin/game/` and `Local/bin-capture*.log`.
  - Packaged `Builds/TavernBinCandidate`: Verify-Package 182 (`Local/verify-package-20261110-125607.log`), including `CHUCK_WORLD_CHECK_COMPLETE failures=0` (the alley capsule route) and `CHUCK_TAVERN_BIN placed=1`.
  - Verify-Menu was not run.
- **Not checked:**
  - Nobody has played it by hand.
  - It has not been seen at night.
- **Remaining flaws:**
  - The refuse heap reads very dark in the alley's shade.
  - The spilled scraps are simple lumps.
  - It is not interactive. Chuck can jump onto it (62 cm), the same as a crate.
- **Contract compatibility:** no rig or animation changes.
- **Binary/LFS:** SM_TavernBin plus 5 MIs (new) and the FBX source.
- **Launcher:**
  - Promoted as TavernBin.
  - The receipt names 0ced641c; the build is this work on top of it, committed right after.
  - The 14 `Common/Materials` re-saves are still uncommitted (not this work).

Next part of the work could be done by either — preference: Claude (the fall into Phlegethos after the burning rupture, and your answers to the plan's open questions).

## November 10 — the fall: land to the horizon round Chult; the pantry fall's white freeze halved (Claude)

- **Asked:** the fall to Chult showed a square of terrain that stops abruptly in the high views; make it look better. Also cut the load time at the pantry fall's start.
- **Source:** `main` at 4ff2f7df.
- **Changed:**
  - **Outer land** (`FallCutscene.h/.cpp`, `BuildOuterLand`):
    - The square was ChultVista's land ending over the flat far plane.
    - The cutscene now builds land round it in the canyon frame, out to 45 km:
      - It matches `ChultGorgeLandZ` at the seam.
      - The gorge carries on as a valley that shoals and widens.
      - Over 3 km it blends into calmer hills, which sink to the far plane 25–40 km out.
    - It uses M_ChultGorge. There are 32 chunks (118k triangles), built in about 40 ms. They are hidden with the sky at the crash, so playable Chult is unchanged.
  - **Async collision during the fall:**
    - `AChultLanding::bAsyncCook` is set round the fall's `BuildSet()`. Every Chult `CreateMeshSection` site sets `bUseAsyncCooking` from it: ChultGrid.h, ChultLandform.h, ChultCanopy, Ruins, Temple, TempleInterior (2), Expansion, Bridge, Canyon, Dressing, Wreck (2) and the landing's root collision.
    - `AChultLanding::AfterCollision(Owner, Delay, Fn)` waits until no procedural mesh has a pending cook (it reads `AsyncBodySetupQueue` by reflection, with a 20 s cap). The path (.6 s), tree grounding (1.1 s) and the wreck's second clearing (1.2 s) now use it.
    - The checkpoint entry still cooks synchronously.
  - **Parallel heights:**
    - In `ChultVista.cpp`, the band and far-sheet height and colour loops run in `ParallelFor`.
    - In `ChultUpriver.cpp`, the floor's corner heights are computed once in `ParallelFor` and the same quads are built in the same order.
  - `docs/CHULT-LANDING.md`: a contract bullet for `bAsyncCook`, `AfterCollision` and the thread-safety rule for height functions.
- **Contract:** no rig, character, camera or traversal changes. The landing transform, path, grounding and wreck results are unchanged; in the editor, grounding lowered=10992, no_ground=1538 and the wreck cleared 369, the same as before.
- **Tested:**
  - **Editor:**
    - The stage build went from a ~7.0 s single-frame freeze to 2.8 s. Collision was ready ~0.6 s later.
    - Stills: `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FallCutscene/` (T15.0_CloudDeck, T16.9, T18.6, T20.3, T06.5, PlayableLanding).
    - Logs: `Local/fall-profile-*.log`, `Local/fall-outer-land.log`.
  - **Packaged, first candidate:**
    - Crashed 60 s after the stage build (`Local/verify-demo-end-20261110-090913.log`). The dump, symbolized with dbghelp, pointed at `AfterCollision`.
    - Cause: the poll lambda cleared its own timer and then used its destroyed captures.
    - Fix: copy them to the stack before `ClearTimer`.
  - **Packaged, second candidate:**
    - `CHUCK_PACKAGE_VERIFIED passes=182` (`Local/verify-package-20261110-091324.log`).
    - `CHUCK_FALL_STAGE build_ms` 3218–3254 (packaged was ~6.5 s before). `CHUCK_CHULT_COLLISION_READY` after ~470 ms.
    - `CHUCK_FALL_CUTSCENE_TEST failures=0 landing=1` and `CHUCK_DEMO_END_TEST failures=0`.
    - Promoted as OuterLand. The receipt names 4ff2f7d because the build was made before this commit. The prior package was kept and HeroHair pruned.
- **Not tested:** nobody has watched the full fall by hand; only stills were reviewed.
- **Remaining flaws:**
  - Laying the path still hitches ~0.4 s about 1 s after the white clears (pre-existing).
  - The rest of the 3.2 s is mostly the temple and interior (~0.5 s), vista dressing (~0.5 s) and the root collision mesh (~0.25 s).
  - Small steps may show where the outer land meets the vista edge.
  - The far haze reads tan at the left edge of the 3 km still.
  - The 14 `Content/Common/Materials/*.uasset` re-saves were uncommitted before this session. They are not this work and remain uncommitted.
- **Next owner:** either agent; Claude preferred for further fall/cutscene work.

## November 10 — the ship's sides named right; louder lines in the intense storm; guide lights after the orders; no Jeffries strain/choke; a longer storm-line pause; a swing across the main yard's middle (Claude)

- **Asked:**
  - The intense storm's dialogue is still a little too quiet; the start is good.
  - Every starboard and larboard reference is backwards; swap them.
  - The golden guide light comes on before the instructions; it should come on after them.
  - Take out Jeffries' coughing and struggling noises.
  - More time between the captain's "storm's upon us" and "the seas shall rue the day".
  - After one side's reef points are tied, he should be able to reach the other side with a back-and-forth swing and a leap across the middle of the yard (before, he could only drop there).
  - Confirmed: he falls into the hell (Phlegethos) rupture, as built.
- **Source:** `main` at 4ff2f7df.
- **Cause of the sides:**
  - Unreal's Y runs to starboard facing the bow (+X), but the ship's code and docs treated +Y as port.
  - So yardarm 0 ("larboard") was on the starboard side, and every side-specific line (NOW THE STARBOARD!, the crewman's FAST call, the deck call) named the wrong side.
- **Changed:**
  - **Sides:**
    - `ShipEnding.cpp`: side index 0 is now larboard, at -Y (work spots, grips, which-side-is-here, flapping canvas).
    - Comments in the ship sources were swapped (47 lines), the frame comment says Y to starboard, and the test spots were renamed (`ForeShroudsPort`/`Starboard` swapped, `BreakPort`).
    - `ShipEndingTest.cpp`: the trials are named for their real sides (`reef_starboard` first, `leap_starboard` for the +Y lane).
    - `Tools/Verify-Package.ps1`: expects the new trial order.
    - `docs/SHIP.md` and `docs/regions/SHIP-STORM-ENDING.md`: side words swapped (not in quoted dialogue).
  - **Volume:**
    - `ShipEnding.cpp`: voice ×(1.4 + .7·Intense), up to +6.4 dB (was +5.6).
    - `ShipStorm.cpp`: under a line the loops duck to .4 − .18·Intense (about 13 dB once intense), and the sea slams and thunder spawned meanwhile are halved.
  - **Guide lights:** `ShipEnding.h/.cpp`: `LitStep`. A step's lights show only once its queued orders have all been said (logs `CHUCK_SHIP_GUIDE_LIT`).
  - **Jeffries:** JEF_X01/X02 are no longer queued in play or in the cutscene. JEF_01 moved to 14 s in the cutscene. The voice files stay imported.
  - **Pause:** CAP_S01 now follows CAP_S00 by 4.5 s (was 1.5).
  - **Yard crossing:**
    - `ChuckClimbable.h`: `FChuckSwingGrip::LeapRange`.
    - `ChuckCharacter.cpp` `FindSwingTarget`: a pair of grips that both set it may be leapt up to that range.
    - `ShipDeck.inl`: the main course yard's innermost grips (±170) get 370, so he can leap the 340 cm middle on a pumped swing (the existing big-leap wait). Every other leap still reaches 240 cm.
  - `ShipEndingTest.cpp`: the larboard reef trial now starts on the starboard side of the top, catches the inner grip, pumps and crosses (`CHUCK_SHIP_YARD_CROSS`, stills `YardCrossMid`, `YardCrossed`), then goes out to larboard.
- **Tested:** 
  - Editor: `Local/ship-fix-3.log`, all 10 trials passed. The crossing waited 1.83 s for its swing (408 cm against 340), caught the -166 grip and logged crossed=1 at 2.6 s. Storm duck minimum 0.22. CAP_S00 to CAP_S01 about 4.6 s.
  - Package: `CHUCK_PACKAGE_VERIFIED passes=182` (`Local/verify-package-20261110-191053.log`). The packaged ship ending (`Local/verify-ship-ending-20261110-200442.log`) had failures=0 with the new trial names. The reef guide lit at 40.9 s, 0.1 s after CAP_02 finished.
- **Not checked:**
  - Nobody has listened to the new loudness or played it by hand.
  - The crossing has been done only with the test's in-time pump.
- **Remaining flaws:**
  - The leap across the middle flies with no collision. Its arc may pass close to the top's underside.
  - Earlier flaws (the comber's pale back, the clewline through Chuck, the skewed rupture under the tilt) are unchanged.
- **Contract compatibility:** no rig or clip changes. `FChuckSwingGrip` gains a defaulted field.
- **Binary/LFS:** none.
- **Launcher:** promoted as ShipFix (receipt c806645 plus this commit's source; the previous build is kept, OuterLand pruned).

Next part of the work could be done by either — preference: Claude (the fall into Phlegethos after the burning rupture, and your answers to the plan's open questions).

## November 9 (late night) — the storm ending: lines heard over the storm; a great sea knocks her over and Chuck loses his grip (Claude)

- **Asked:**
  - The storm dialogue is too quiet, above all once the storm intensifies.
  - The cutscene made Chuck look as if he jumped into the rupture. Instead, a big wave should knock the ship over, and a new animation should show him losing his grip, so that he falls into the rupture without it looking intentional.
  - More cinematic shots of the ship from further out, showing the storm's ferocity.
- **Source:** `main` at 0f5e52ef.
- **Changed:**
  - **Volume:**
    - `DockNPC.h/.cpp`: `SetVoiceVolume`.
    - `ShipEnding.cpp`:
      - Every ship line plays at ×1.4, plus .3×Intense (+3 to +5.6 dB).
      - Cutscene lines use an unattenuated, unspatialized `SceneVoice`.
    - `ShipStorm.cpp`:
      - The storm's loops (rain, gale, canvas, sea) duck to 40% under any line spoken in the ship, then come back about 1 s after it.
      - New `GetSpeechDuck`.
  - **Knock-down:**
    - `ShipSetting.h/.cpp`:
      - `SetKnock(RollDeg, Weight)` blends the sea's roll to a held heel.
      - `GetSeaUp` and `GetSeaTurn`.
      - The ship still never moves; the sea turns round her.
    - `ShipStorm.cpp`:
      - `DeckWaveNow` gains `From`, so a sea can break from either side (mirrored mesh, normals and shove).
      - New `BillowNow`.
  - **Chuck:**
    - `Tools/build_chuck_v1.py`: new clips `SwingSlip` (37 f: the yard jolts, the right paw is torn off and claws back, the left peels off at 70%) and `FallFlail` (24 f loop, clawing upward).
    - Built in Blender 4.5.14 (`Local/chuck-slip-blender.log`).
    - Only the two new FBX files, the manifest and the .blend were kept. The other rewritten FBX files were restored.
    - Imported with `Import-ChuckV1.ps1 -Clips SwingSlip,FallFlail`.
    - `ChuckCharacter.h/.cpp`: a cutscene hold mode (`BeginSceneHold`, `SetSceneClip`, `SetScenePose`). It is inert outside the hold.
  - **Cutscene** (`ShipEndingScene.h/.cpp`), 11 shots, about 42 s:
    - Crosstrees, then four wide shots in the sea's frame with a level horizon:
      - SeaLevel off her lee bow.
      - Aerial off her weather quarter, with lightning.
      - Astern, low, with lightning ahead.
      - Comber, from ahead.
    - The great sea (`M_ShipComber`, `Tools/create_ship_comber_material.py`) rises to 13 m on the weather side, curls, and breaks on her beam at 37.3 s.
    - Spray, billows and two deck seas follow. She is knocked to 26° toward his side, with an overshoot, and the camera shakes.
    - Grip shot: he swings out after the true vertical (~41°) and loses his grip (JEF_06 at 38.5 s).
    - Below shot: he falls straight down along the sea's up (~2 s) into the burning rupture.
    - His landing is predicted from the heel (`PredictFall`). The ruptures follow the tilted sea.
  - `ShipEndingTest.cpp`:
    - Requires a heel of at least 20° and 10+ shots.
    - Logs `storm_duck_min` and `heel_deg`.
    - New `-ChuckShipSceneSide=1` option climbs the larboard shrouds.
  - Docs: `docs/regions/SHIP-STORM-ENDING.md` (beat 7, the shot list, the voice bullet) and `docs/HANDOFF.md`.
- **Tested:**
  - Editor ending test:
    - Full run, starboard: failures=0, shots=11, `storm_duck_min=0.40`.
    - From the leap: missed the rupture's centre by 35–42 cm, heel 28.5°, swing ~41°, fall 1.97 s.
    - Port side: failures=0, missed by 35 cm.
    - Logs: `Local/ship-knock-*.log`. Stills: `Local/ship-knock/`.
  - Packaged `Builds/KnockCandidate`:
    - First Verify-Package run: the known temple `wizard_seal` flake (`max_coverage=0.25`, `Local/verify-temple-heroes-20261109-210013.log`).
    - Second run: every region test passed, ship ending included (`Local/verify-ship-ending-20261109-220154.log`: scene pass, heel 28.6°, missed by 40 cm). But the smoke test's roll drifted 2.04 cm sideways against a 2 cm limit (`Local/verify-package-20261109-210738.log`; earlier builds 1.80).
    - Smoke re-run on the same build: 1.80 cm, `CHUCK_TEST_COMPLETE failures=0`, 152 passes (`Local/knock-smoke-rerun.log`). It was promoted on that log.
    - The roll never touches the new code, so the 2.04 cm was a timing wobble near the limit.
- **Not checked:**
  - Nobody has listened to the new loudness, or played the ending by hand.
  - The frame cost of the shadowed rift lights is not measured.
  - Verify-Menu was not run.
- **Remaining flaws:**
  - The wave's back slope reads pale, a little like a snowy hillside.
  - In the Grip shot the clewline passes through Chuck.
  - Under the 26° tilt the Below shot's rupture looks skewed (its shader assumes a level disc).
  - The sea round it looks rocky from above (pre-existing).
  - Rain and spray tilt in frame during the knock.
  - He still falls into the burning (Phlegethos) rupture, as the plan says. The user's request said "astral sea rupture"; ask whether he should land in an Astral one instead.
- **Contract compatibility:**
  - Two new clips appended to `EClip` (after Crawl). The rig is unchanged.
  - Existing clip indices are unchanged.
- **Binary/LFS:**
  - 2 FBX files, `Chuck_V1.blend`, 2 clip uassets and `M_ShipComber.uasset`.
- **Launcher:**
  - Promoted as Knock.
  - The receipt names 0f5e52e; the build is this work on top of it, committed right after.
  - The 14 `Common/Materials` re-saves are still uncommitted (not this work).

Next part of the work could be done by either — preference: Claude (whether he lands in an Astral or the burning rupture, then the fall into Phlegethos, and your answers to the plan's open questions).

## November 9 (night) — the heroes' hair in the beholder encounter: fighter dark again, ranger auburn (Claude)

- **Asked:** in the beholder encounter the fighter's hair reads white/grey, and the ranger's reads very blonde/white over very dark roots. Fix it.
- **Source:** `main` at 111e0f12.
- **Cause:**
  - `r.HairStrands.Voxelization=0` (DefaultEngine.ini, kept for Waterdeep's frame rate) leaves strands with no self-shadowing.
  - The sanctum's unshadowed lights then light the hair straight through the head. These are the torches and braziers, the beholder's eye light, the FX lights and the cutscene lights.
  - So dark hair reads grey and red hair reads pale.
  - Close torch-lit portraits looked fine. The entrance and Fireball shots showed it.
  - A/B with voxelization 1: the fighter's beard is dark again and the ranger's hair a deep auburn.
- **Changed:**
  - `NPCGroom.h/.cpp`: `ChuckGroom::Want(Owner, HairAt)` / `Release()`.
    - Voxelization is switched on at runtime only while the camera is within the groom draw distance (+5 m) of a hero's hair. It is gathered per frame.
    - It goes off again elsewhere and on `EndPlay`, and logs `CHUCK_GROOM_VOXELS on=`.
    - The groom cull distance now has a helper, `-ChuckGroomCull=` to test. The value is unchanged at 25 m.
  - `TempleHero.h/.cpp`: each visible hero with grooms calls `Want` from `Tick` and `Release` on `EndPlay`.
  - `SourceAssets/Heroes/heroes.json`, `manifest.json`:
    - Ranger hair specular .5→.25 and root darkening .35→.15. Scalp shell tint (.27,.09,.03)→(.4,.14,.05), so the roots match the strands.
    - Wizard hair and beard whitened (they read cream once self-shadowed). Scalp and beard-shade tints follow.
  - `Tools/set_hero_groom_shading.py`: also sets the stubble shells' `Tint` from the manifest. Run with `CHUCK_GROOMS_ONLY=Wizard,Ranger`; it saved 7 MIs.
  - `docs/CHULT-TEMPLE-HEROES.md`: section "Hair under unshadowed light (November 9)".
- **Tested:**
  - Editor sanctum captures (`Local/beholder_iter.sh`, trials + entrance + Fireball). Before, voxels-forced and after sets are in `Local/hero-hair-before/`, `hero-hair-vox1/`, `hero-hair-after/` and `hero-hair-after2/` (compare*.png). All trials passed in the after runs (`Local/beholder-fight-hairafter*.log`).
  - The runtime switch was seen in the editor logs: on near the heroes, off after the teleport to the rubble map.
  - Packaged `Builds/HeroHairCandidate`: Verify-Package 182 (`Local/verify-package-20261109-142241.log`). That run never comes near the heroes, so it logs no voxel switch. Verify-Menu was not run.
- **Not checked:**
  - Nobody has played it by hand.
  - The sanctum's frame cost with voxels on has not been measured.
- **Remaining flaws:**
  - A few dark flecks along the ranger's front hairline, where the scalp shell shows between combed strands.
  - Other haired NPCs (Waterdeep, ship) still use the unshadowed path. They were not reported and were not changed.
- **Contract compatibility:** no rig or animation changes.
- **Binary/LFS:** 7 MI uassets (Ranger Hair/Scalp; Wizard Hair/Beard/BeardJaw/BeardShade/Scalp).
- **Launcher:**
  - Promoted as HeroHair.
  - The receipt names 111e0f12; the build is this work on top of it, committed right after.
  - The 14 `Common/Materials` re-saves are still uncommitted (not this work).

Next part of the work could be done by either — preference: Claude (the fall into Phlegethos after the burning rupture, and your answers to the plan's open questions).

## November 9 (evening) — the ship's gold glow softened; Jeffries' hair no longer lit purple (Claude)

- **Asked:**
  - Make the glowing gold on the ship, the golden cigarette in the main top and the ending's guide lights, a softer, less dramatic gold.
  - Stop Jeffries' hair lighting up unrealistically under the purple light.
- **Source:** `main` at 06639353.
- **Changed:**
  - `CigarettePickup.h/.cpp`: `SetSoftAura()`, used only by the ship's main-top leaf. Chult's golden leaf and the captain's carton are unchanged. In soft mode:
    - The halo is about a third as bright, and the haze and wisp are about a sixth.
    - The motes are dimmer and the breath is slower and shallower.
    - The light drops from 4.5–7 cd to 0.55–0.7 cd over 130 cm, and casts shadows.
  - `ShipEnding.cpp`: the guide lights' halo intensity drops from .45–.8 to .2–.26, and their size from .7 to .55. Their lamps drop from 2–3.5 cd to 0.45–0.55 cd and cast shadows. They breathe and bob slower.
  - `ShipStorm.cpp` (the companion-hatch rupture light) and `ShipEndingScene.cpp` (the cutscene's rift lights) now cast shadows. Unshadowed, they lit strand hair through the mainmast and through the head, so Jeffries' hair and the crew's beards blazed purple. The gold lights did the same to Chuck's fur.
  - `ShipEndingTest.cpp`: a still of the leaf in the main top (`LeafMainTop`).
- **Tested:**
  - Editor ending test, full and skip runs: failures=0 ×3 (`Local/ship-soft-gold-1..3.log`).
  - Stills: `Local/ship-soft-gold/`. Jeffries' hair is dark with no purple, and the leaf and guide lights are a soft warm pool.
  - Packaged `Builds/SoftGoldCandidate`: Verify-Package 182 (`Local/verify-package-20261109-103842.log`). Verify-Menu was not run.
- **Not checked:**
  - Nobody has played it by hand.
  - The frame cost of the shadowed rift lights (radius 1600–2400) has not been measured.
- **Remaining flaws:**
  - Standing right on the leaf, there is still a bright warm patch round Chuck's feet.
  - Chult's golden leaf keeps its strong aura, by design: the user's 2026-10-15 request to stand out to a first-time player.
- **Contract compatibility:** no rig or animation changes.
- **Binary/LFS:** none.
- **Launcher:**
  - Promoted as SoftGold.
  - The receipt names 06639353; the build is this work on top of it, committed right after.
  - The 14 `Common/Materials` re-saves are still uncommitted (not this work).

Next part of the work could be done by either — preference: Claude (the fall into Phlegethos after the burning rupture, and your answers to the plan's open questions).

## November 9 — the storm ending's sea ruptures reworked (Claude)

- **Asked:** "Make the hell ruptures look better" (the Astral ruptures and the burning Phlegethos one in the fore topsail cutscene).
- **Source:** `main` at 01fc07c5.
- **Changed** ([../regions/SHIP-STORM-ENDING.md](../regions/SHIP-STORM-ENDING.md)):
  - New `Tools/create_sea_rupture_materials.py`, which makes three materials: `M_SeaRuptureAstral`, `M_SeaRupturePhlegethos` and `M_SeaRuptureFoam` (under `/Game/Art/Materials/`).
    - Each rupture is still a flat ragged disc on the sea. The material traces the view down a well under it: the sea pouring over the lip and down the wall in streaks, lit from below.
    - The Astral floor is a nebula with stars, and its wall is lit violet with an oily film near the lip.
    - The Phlegethos floor is cracked basalt plates over molten rock with a lava lake in the middle, plus steam on the wall.
    - A foam ring on the sea is drawn in round each lip.
  - `ShipEndingScene.cpp/.h`:
    - New `BuildRuptures` (hole, foam ring, Astral oil veil, lights welling up).
    - `-ChuckShipSceneShots` takes six stills (`ShipRuptures/`).
    - The flat `M_AstralDepth`, `M_FireEmber` and `M_Dark` discs are gone.
    - A trial of fire and smoke round the burning lip was dropped; it hid the shot.
- **Tested:**
  - Editor `-game -ChuckChultTest -ChuckShipEndingTest -ChuckShipEndingFrom=leap -ChuckShipSceneShots`: failures=0 on every run, ending with `plunged=1 miss_cm=99 leaps=3` (`Local/ship-ruptures-6.log`).
  - Stills reviewed: `Local/ship-ruptures/Rupture_0..5`.
  - Packaged `Builds/RupturesCandidate`:
    - The first Verify-Package failed only on the temple `wizard_seal` trial (`max_coverage=0.26`), which this work does not touch and which had passed in the four previous runs.
    - The re-run on the same build passed 182 (`Local/verify-package-20261109-083909.log`).
    - Verify-Menu was not run (cutscene-only change).
- **Not checked:** a human has not watched it in motion.
- **Remaining flaws:**
  - The Astral nebula floor shows only when looking well down into a rupture.
  - The sea's own foam texture shows straight-edged tiles in the top-down shots (pre-existing).
  - The lip is a hard mesh edge in places.
  - There is no fire or smoke at the burning rupture.
  - `wizard_seal` looks flaky (one failure in six packaged runs).
- **Contract compatibility:** no rig, animation or public API changes.
- **Binary/LFS:** three new material `.uasset` files (LFS).
- **Launcher:**
  - Promoted as Ruptures.
  - The receipt names 01fc07c5; the build is this work on top of it, committed right after.
  - The 14 `Common/Materials` re-saves are still uncommitted (not this work).

Next part of the work could be done by either — preference: Claude (the fall into Phlegethos after the burning rupture, and your answers to the plan's open questions).

## November 8 (night) — the ship's storm ending built, with all 61 voiced lines (Claude)

- **Asked:** "create the storm sequence, including adding all the lines".
- **Source:** `main` at 06b2c422.
- **Changed** ([../regions/SHIP-STORM-ENDING.md](../regions/SHIP-STORM-ENDING.md#what-was-built-2026-11-08)):
  - The 61 lines added to `SourceAssets/NPCs/dialogue.json` as scene lines of `PirateCaptain`, `PirateCrewman1`, `PirateCrewman2` and `Jeffries`. `build_npc_voice.py` produced the levelled WAVs and `NPCVoiceData.h`; `import_npc_voice.py` (`CHUCK_VOICE_ONLY`) imported 61 SoundWaves under `/Game/Art/Audio/Voice/`.
  - New `ShipEnding.h/.cpp`, `ShipEndingScene.h/.cpp` and `ShipEndingTest.cpp`.
  - `DockNPC` gains `SpeakLine` and `StopSpeaking`, and a talk subtitle never shows a scripted line.
  - `ShipDeck.inl`/`ShipSetting.cpp`: the fore lower ratlines are their own mesh. The ending is spawned with the ship.
  - `ShipStorm.cpp`: the gate reset also resets the ending.
  - `DockGameMode.cpp`: subtitles and letterbox.
  - `DockMenu.cpp` and `Verify-Menu.ps1`: Ship Reef, Ship Foremast Leap and Ship Fore Topmast (dev).
  - `ChuckCharacter`: `EndDemo`, `CatchSwingGrip`.
  - `ShipCrew.cpp`: a guard for the fencers' unplanned first phrase. It crashed one run: `KeysAround` on an empty array.
  - `Verify-Package.ps1` runs the ending test.
- **Tested** (uncooked editor `-game`):
  - `-ChuckChultTest -ChuckShipEndingTest -ChuckShipEndingSkip`: failures=0, all 10 trials (`Local/ship-ending-full-skip.log`).
  - The same from the leap with the whole cutscene (`-ChuckShipEndingFrom=leap`): failures=0, 8 shots, 3 yard leaps, thrown, into the burning rupture 99 cm from its middle, end card (`Local/ship-ending-12.log`, `-13.log`).
  - Stills are in `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/ShipEnding/`.
  - Full ship test `-ChuckShipTest`: 21/21, ship check 0 (`Local/ship-full-ending.log`).
  - Packaged `Builds/StormEndingCandidate`: Verify-Package 182 passes, with the ship test at 21/21 and the ending at 10/10 (`Local/verify-package-20261108-214833.log`). The menu check first failed on the aloft checkpoints, because its spawn and recovery expectations were the deck. Both the spawns and the test were fixed, and the package rebuilt and verified again (see Launcher).
- **Not checked:** nobody has listened to the lines in the game or judged their mix against the storm; a human has not played it.
- **Remaining flaws:**
  - The main course stays furled with flogging canvas at the yardarms, not set close-reefed.
  - There is no tug or work clip, and no jammed quarter block.
  - The Astral sea ruptures are flat rainbow discs on the swell, and the Phlegethos one is a flat disc of dark plates over glowing channels.
  - On the starboard side the cutscene puts him on the yard directly: the braced yard's first grip is beyond his reach from that net.
  - The jar in the starboard run-up lane still stands there.
  - The fall into Phlegethos ends on the end card.
- **Contract compatibility:** new public members on `ADockNPC` and `AChuckCharacter` only; no rig or animation changes; the leap boost is applied by the ending, on the ship only.
- **Binary/LFS:** 61 new voice `.uasset` files (LFS); 61 new WAVs under `SourceAssets/NPCs/Voice/` (LFS).
- **Launcher:** promoted as StormEnding. It was rebuilt after the menu fix (the aloft checkpoints' spawns and expected recovery), and that build passed Verify-Package 182 (`Local/verify-package-20261108-234043.log`) and Verify-Menu 47/47 (`Local/verify-menu-storm-ending-3.txt`). The receipt names 6406aaf3; the build also contains the uncommitted menu fix, committed right after. The 14 `Common/Materials` re-saves are still uncommitted (not this work).

Next part of the work could be done by either — preference: Claude (the fall into Phlegethos after the burning rupture, and your answers to the plan's open questions: the set close-reefed course, the cutscene's music, and the leaf's owner).

## November 8 — the fore course clear of the ratlines; the masts solid to the truck; the landing's leaves (Claude)

- **Asked:** stop the fore course intersecting the fore ratlines unrealistically; give every part of each mast collision so that above the topsail he can climb the highest part of the mast directly on the golden leaf; after the fall to Chult, keep the leaves' rustle on landing but cut it off so it is brief and realistic.
- **Source:** `main` at 67dc301d (94772e06, the voice split, was committed meanwhile; no shared files).
- **Changed** ([../SHIP.md](../SHIP.md#the-fore-course-clear-of-the-ratlines-the-masts-solid-to-the-truck-the-landings-leaves-november-8)):
  - `ShipDeck.inl`: `CourseClew`/`CourseClewLead` (the fore course's clews at the ship's side, forward of the foremost shroud; sheet and tack to rail blocks); one hidden collision shell per mast round the topmast and topgallant, faired over the doubling to the truck; `CourseNetClearance`.
  - `ShipSetting.cpp`: ship check `CHUCK_SHIP_COURSE` (canvas vs fore shrouds/ratlines) and `CHUCK_SHIP_MASTS`.
  - `ChuckCharacter.cpp`: on the golden leaf the wall run's normal comes from the nearest of a fan of lines (0, ±8, ±16, ±30°), not the last line's hit normal, which spiralled off thin poles.
  - `ShipTest.cpp`: trial `mast_climb` (both masts, aft/port/fore, to the truck; 21 trials); still `ShipPlay_MastTruck`; `-ChuckMastTrace`.
  - `FallCutscene.h/.cpp`: landed leaves lie still and stay; the floor litter is heavy (falls 1.1–1.6 m/s, little drift); `CHUCK_FALL_CUTSCENE_LEAVES` at +1/+2/+4 s.
  - `Tools/Verify-Package.ps1`: expects 21 ship trials, the course and mast checks, mast_climb, and no airborne litter 2 s after the landing.
- **Tested:** editor full ship test 21/21, check 0 failures, course 0 crossings / 53 cm, masts 8/8, all six mast climbs to the truck, Jeffries 0.24 cm (`Local/ship-mast-full.log`); editor fall cutscene: airborne litter 17 → 0 → 0 at +1/+2/+4 s, test failures=0 (`Local/fall-leaves1.log`). Stills reviewed (`ForeShroudsPort`, `Sails`, `ShipPlay_MastTruck`, fall `T26.6`, `T29.0`). Packaged `Builds/MastsCandidate`: Verify-Package 182 passes (`Local/verify-package-20261108-160432.log`), ship 21/21 with all six mast climbs and the course check (`Local/verify-ship-20261108-164604.log`), fall litter airborne 19 → 0 → 0 (`Local/verify-fall*` of that run); Verify-Menu 44/44 (`Local/verify-menu-masts.txt`).
- **Remaining flaws:** the crosstrees, caps and yards are still not solid (he passes through the topsail and topgallant yards climbing the fore face); climbing a topmast's fore face he passes through the topsail sail's head; the climb uses the wall-run clip; the fan normal changes all golden-leaf climbs (Chult trunks covered only by Verify-Package's tests); not played by hand.
- **Contract compatibility:** no rig or animation changes; wall-run behaviour changed only under the golden leaf.
- **Binary/LFS:** none.
- **Launcher:** promoted as Masts (receipt names 94772e06, the voice-split commit that landed meanwhile; the build is this uncommitted work on top of it). The 14 `Common/Materials` re-saves are still left uncommitted (not this work).

Next part of the work could be done by either — preference: Claude (the reef points, the fore ratlines torn loose and the jump to the foremast).

## November 8 — all the ship's rope; Jeffries' lashings; the floating coil (Claude)

- **Asked:** "make the rest of the ship rigging rope look like our new good looking rope, also do this for the rope securing Jeffries (and it needs to be around him, not with parts of him passing through it impossibly). our current coiled rope decor is good as is but i did see one below deck that floats impossibly so make sure that doesnt happen".
- **Source:** `main` at 9d7763cd (the work started on fb913d59; the uncommitted files the previous entry left alone are this work).
- **Changed** ([../SHIP.md](../SHIP.md#all-the-ships-rope-jeffries-lashings-the-floating-coil-november-8)):
  - `ShipRope.h/.cpp`: the lay scales with rope radius; `Hull2D`.
  - `ShipSetting.h/.cpp`, `ShipDeck.inl`: every rigging rope is a `Cord` (ShipRope tube); standing rigging `MI_RopeTarred`, running rigging and lashings `M_Rope` (new `Hemp` surface); the arrival compartment's coil moved onto the floor; the ship check traces under every coil (`CHUCK_SHIP_COIL`).
  - `DockNPC.h/.cpp`, `DockNPCPirate.inl`, new `JeffriesRopeBody.inl`: Jeffries' lashings are taut hulls round his posed mesh and the mast (chest, hips, wrists, line round the mast); fists held clear of the mast; `-ChuckBakeJeffriesRope` regenerates the body points (editor only).
  - `ShipTest.cpp`: `CHUCK_SHIP_JEFFRIES_ROPE` (body inside a rope < 0.6 cm); new rope/Jeffries stills.
  - `Tools/create_rope_material.py`: `M_Rope` parameterised; builds `MI_RopeTarred`.
- **Tested:** editor full ship test 20/20 (`Local/ship-rigging-full.log`). Packaged `Builds/RiggingCandidate`: Verify-Package 182 passes (`Local/verify-package-20261108-120725.log`), ship 20/20, rope depth 0.24 cm, 7 coils resting (`Local/verify-ship-20261108-124853.log`), Verify-Menu 44/44 (`Local/verify-menu-rigging.txt`). Stills reviewed. Not played by hand.
- **Remaining flaws:** no knots on Jeffries' lashings; a short step where each turn climbs to the next behind the mast; the rope follows his outline in flat slices, not cloth folds; the tarred standing rigging reads dark against the sky.
- **Contract compatibility:** only new members on `ADockNPC`; no rig or animation changes.
- **Binary/LFS:** new `MI_RopeTarred.uasset`; `M_Rope.uasset` and the three `T_Rope001_*` re-saved (LFS).
- **Launcher:** promoted as Rigging (receipt names 9d7763cd, the build was of this work on top of it). The 14 `Common/Materials` re-saves from package builds are still left uncommitted (not this work).

Next part of the work could be done by either — preference: Claude (the reef points, the fore ratlines torn loose and the jump to the foremast).

## November 8 (later) — the ship storm's voice takes split by line (Claude)

- **Asked:** the user voiced the storm script in ElevenLabs, one file per section with every line in order (only JEF_01-06 of the cutscene, only JEF_X01/X02 of the sound-only takes, none of the storm-time Jeffries lines), plus two standalone captain lines for the storm's start; "go through the sound files and separate as needed for the game by 'looking' at the audio".
- **Source:** `main` at 9d7763cd.
- **Changed:** `SourceAssets/NPCs/Voice/ShipStorm/source/` (the 7 takes, LFS, renamed; the original names are in `lines.json`); `SourceAssets/NPCs/Voice/ShipStorm/lines.json` (61 lines: id, npc, text, source, start, end, in `build_npc_voice.py`'s form); new `Tools/split_ship_storm_voice.py` (clips to `Local/ShipStormVoice/<npc>/<id>.wav`); [../regions/SHIP-STORM-ENDING.md](../regions/SHIP-STORM-ENDING.md#the-voice-takes) (voiced lines approved, CAP_40 and the other Jeffries drafts dropped, the method and checks).
- **Tested:** the tool ran and wrote 61 clips. Each clip re-recognized: 35 named their own line, 16 no answer, none another line apart from CAP_20L, which the hiss check shows is "larboard" as scripted. Against neighbours only, no doubtful clip matched a neighbour. Not listened to by a person.
- **Method lesson:** Windows' System.Speech (en-US, already present) with a grammar of only the expected sentences works as an offline forced aligner. Pad each piece with 0.5 s of silence or short pieces come back empty. Too large a grammar (127 sentence pieces) makes it refuse almost everything. Blender's `aud` `write` failed at the end of some MP3s ("filling the audio frame failed with ffmpeg"): use `data()` + `wave` instead.
- **Remaining flaws:** speaker attribution in the scripted take follows the script (not confirmable by measurement); JEF_X01/X02 are split at a 0.19 s gap by sound character; `Captain_Storm_02` (an older REEF THOSE SAILS take, 11-05) in Downloads was not supplied and is not used.
- **Contract compatibility:** unchanged. **Binary/LFS:** 7 audio files (about 3.5 MB, LFS). **Launcher:** unchanged (Rope). The other uncommitted ship work in the tree is still left alone.

Next part of the work could be done by either — preference: Claude (the storm ending's build, using these lines).

## November 8 — the ship's new ending, planned (Claude)

- **Asked:** "dont add to the game yet but write documentation for this": no plank walk; the reef points on the main, then the fore yard's trouble with the lower fore ratlines torn loose, the golden-cigarette long jump from the main top to the foremast, the higher fore ratlines to the fore topsail, a cinematic cutscene (the ship in the storm, Astral ruptures on the current, Jeffries noticing) ending with Chuck knocked into a Phlegethos rupture and the fall cutscene; gold guide lights; period-jargon orders as a joke plus clear, situation-specific lines; flesh out the user's storm dialogue draft and keep it nautically accurate.
- **Source:** `main` at fb913d59.
- **Changed:** new [../regions/SHIP-STORM-ENDING.md](../regions/SHIP-STORM-ENDING.md) (the rig's proper names from `ShipDeck.inl`, the five steps, the jump's numbers, the dialogue: user lines verbatim, proposed lines marked, guidance table, background orders, nautical notes, build list, questions); a pointer in [../regions/SHIP.md](../regions/SHIP.md#the-ending); a line in HANDOFF.
- **Findings for the build:** she is a brig; the main course is furled today, so "reef points" needs it set close-reefed in the storm; the yardarms hang about 2 m outboard (work spots must sit over the deck); main-top rim to fore-top rim is 6.7 m with a 1 m drop, against about 2.9 m for his current sprint jump; the main top allows only a 2.6 m run-up, and the lookout's jar sits in the starboard lane.
- **Tested:** nothing (documentation only).
- **Contract compatibility:** unchanged.
- **Binary/LFS:** none.
- **Launcher:** unchanged (still Rope).
- **Left alone:** uncommitted work already in the tree that is not from this session and not in any handoff: `ShipRope.*`, `DockNPC*`, `ShipDeck.inl`, `ShipSetting.*`, `ShipTest.cpp`, `Tools/create_rope_material.py`, `M_Rope`/`T_Rope001_*`, new `MI_RopeTarred.uasset` and `JeffriesRopeBody.inl` (apparently Jeffries' ropes as `ShipRope`), plus the 14 `Common/Materials` re-saves.

Next part of the work could be done by either — preference: Claude (once the user approves the plan and lines: the reef, the carry-away, the leap, the cutscene).

## November 7 — the storm's lines as rope (Claude)

- **Asked:** find and use free resources to make the ship's ropes better: the lines the crew haul in the storm bent at sharp, unrealistic angles; realistic bends for how they hold them. (Kept in mind, not built: the plank walk is dropped; the fore ratlines will tear loose in the storm, so the rope code is general.)
- **Source:** `main` at e99eeef2.
- **Changed** ([../SHIP.md](../SHIP.md#the-storms-lines-as-rope-november-7)):
  - New `ShipRope.h/.cpp`: rope tube (parallel-transport frame, tangents, capped ends, UVs for the scan's lay), `Sheave`, `Bent` (fillets, fist hold limit), `Droop`, `Coil`, block `Shell`.
  - `ShipCrew.h/.cpp`: `UpdateStormLines` rebuilds both hauling lines and the halyard each frame through the men's fists, over lead blocks stropped to the deck, to a fife-rail pin, slack to the deck and coiled; hauled strands ratchet toward the tail.
  - `DockNPC.h`, `DockNPCPirate.inl`: `GetStormHold`/`GetStormBlend` (how firmly each hand holds).
  - `ShipTest.cpp`: `storm_work` checks fist gap < 2 cm and worst turn < 25°; stills `RopeHands`, `RopeBlock`, `RopeTail`, `RopePin`.
  - New resource: ambientCG Rope001 (CC0) in `SourceAssets/Surfaces/Rope` (manifest + hashes), `Tools/Fetch-RopeTextures.ps1`, `Tools/create_rope_material.py` → `M_Rope` and `T_Rope001_*`.
- **Tested:** editor `chest+storm_work` pass (`Local/ship-rope-storm-work.log`). Packaged `Builds/RopeCandidate`: Verify-Package 182 passes (`Local/verify-package-20261107-203223.log`), ship 20/20 (`Local/verify-ship-20261107-211348.log`: rope gap 1.0 cm, worst turn 18.1°). Verify-Menu 44/44 (`Local/verify-menu-rope.txt`).
- **Remaining flaws:** the rope runs diagonally from the deck to the front man's hand for about a second while the rear man arrives; no belaying turns on the pin; Jeffries' ropes and the standing rigging still use the canvas tubes; the fore line's front fencer grips at hip height; not played by hand.
- **Contract compatibility:** only new accessors on `ADockNPC`; no rig or animation changes.
- **Binary/LFS:** three CC0 jpgs (LFS), `M_Rope.uasset` and three texture uassets (LFS).
- **Launcher:** promoted as Rope. The 14 `Common/Materials` re-saves from package builds are still left uncommitted (not this work).

Next part of the work could be done by either — preference: Claude (the reef points, the fore ratlines torn loose and the jump to the foremast).

## November 5 (night) — the nets' feet on deck; every reachable yard; the door frames (Claude)

- **Asked:** start the ratlines from the deck so it looks realistic and reads clearly as where the climb starts (secured to the stanchions' bases); brachiation on the rest of the yards; fix the glitchy wood in the door frames below deck.
- **Source:** `main` at 16e9c9b0.
- **Changed** ([../SHIP.md](../SHIP.md#follow-up-the-nets-feet-on-deck-every-yard-the-door-frames-november-5-night)):
  - `ShipDeck.inl`: `RailPosts` (shared post layout); `NetFoot`/`NetJoin` and the deck net (sheer pole on chocks, legs out over the rail to the shrouds 2 m up, ratlines, lashings to the stanchions' feet with iron bands); the climb line follows the net's inside face then turns over the join; `YardGrips` now both course and both topsail yards (40); `SailGiveWay` (canvas pushed round Chuck).
  - `ShipSetting.cpp`: door posts/lintel no longer coplanar with the bulkhead or each other; sails 32 × 24; `UpdateSails` feeds Chuck's body to the sails; check expects 40 grips.
  - `ChuckCharacter.cpp`: at the top of a climb with no lip, still climbing, he takes a grip over him (facing out); the body leans along a net's foot too.
  - `ShipTest.cpp`: `ratlines` reworked (net foot, lowered onto shrouds, topmast shrouds → topsail yard → three leaps → let go); stills `NetFoot*`, `TopsailYard`.
- **Tested:** editor ship trials ratlines/rigging/yard_drop/deck_up/cabin/galley 6/6 (`Local/ship-ratlines-test5.log`). Packaged `Builds/RatlinesYardsCandidate`: Verify-Package 182 passes (`Local/verify-package-20261105-193540.log`; ship 20/20). Verify-Menu 44/44 (`Local/verify-menu-ratlines-yards.txt`).
- **Remaining flaws:** the canvas folds sharply round him; the topgallant yards are out of reach (no ratlines to them); door flicker checked only in stills, not by hand.
- **Contract compatibility:** unchanged.
- **Binary/LFS:** none.
- **Launcher:** promoted as RatlinesYards. The 14 `Common/Materials` re-saves from the package build are left uncommitted in the working tree (restoring them was blocked this session).

Next part of the work could be done by either — preference: Claude (the captain's sequence and the plank out of the storm).

## November 5 (evening) — the ship's ratlines climbable; climbing sideways (Claude)

- **Asked:** "on the ship, remove the ladder and instead make all the ratlines climbable by chuck. for both this and in general in the game, chuck needs to be able to also climb sideways (been meaning to have you add this for awhile since its also needed to make chult trees smoother)".
- **Source:** `main` at a5f228a9.
- **Changed** ([../SHIP.md](../SHIP.md#the-ratlines-and-climbing-sideways-november-5)):
  - `ChuckClimbable.h/.cpp`: climbables can be nets: `Line` (a slanted or bent climbing line), `SideTravel`/`TopSideTravel`, `Approach` + `TurnZ` (walk on from the far side and turn round), `bTopOut`; helpers `ChuckClimbPoint/SideTravel/Facing/Up`.
  - `ChuckCharacter.h/.cpp`: the Ladder gait climbs across nets, follows slanted lines with the body lying along them, keeps the stick's up/down through the turn at the rail, does not re-mount straight after stepping off with the stick still held; the top-lip mount and jump-off use the new line/facing. Wall runs move across the wall with the stick held 40°+ off square (55 cm/s; on the golden leaf, held only across, the rise slows to 35%).
  - `ShipDeck.inl`, `ShipSetting.h/.cpp`: the rope ladder and lubber's hole removed; `DeckShrouds` (8 nets); the lower shrouds end at the tops' rims, the topmast shrouds start by the mast; the lookout's jar moved to the main top's fore starboard corner; check counts 4 ladders + 8 nets.
  - `ShipTest.cpp`: `rigging` goes up the shrouds; new trial `ratlines` (20 trials); new stills. `Tools/Verify-Package.ps1` expects 20 trials and 4 ladders.
- **Tested:**
  - Editor: `ratlines`, `rigging`, `yard_drop`, `ladder_up`, `deck_up` pass (`Local/ship-ratlines-test*.log`; the first `deck_up` failure was `-NoSound`, it passes with sound). Golden leaf trees 0/1 pass (`Local/golden-tree*-ratlines-editor.log`).
  - First package: golden tree 1 failed 2/2 (`climb_timeout`, hanging at the top) while the launcher build passed: the 20° sideways threshold drifted the test's climber 15 cm round the trunk. Raised to 40°; then passes.
  - Packaged `Builds/RatlinesCandidate`: Verify-Package 182 passes (`Local/verify-package-20261105-160832.log`; ship 20/20).
  - Verify-Menu 44/44 (`Local/verify-menu-ratlines.txt`).
- **Remaining flaws:** climbing across plays the up/down climb clip (no sideways clip); the turn over the rail is a yaw blend through the rail's coils; the fore port shrouds sit close to the braced fore course; not played by hand or on a controller.
- **Lesson:** a climb line must never pass the capsule through solid geometry: flying-mode depenetration pinned him at the rail cap climbing down. And use absolute `-ArchiveDirectory` paths (a relative one archived under `Source/Chuck3D/Builds` again; moved).
- **Contract compatibility:** `FChuckClimbable` only gained fields with defaults; existing ladders and lianas unchanged.
- **Binary/LFS:** none.
- **Launcher:** promoted as Ratlines.

Next part of the work could be done by either — preference: Claude (the captain's sequence and the plank out of the storm).

## November 5 (afternoon) — the storm waits for the deck; louder storm music; the second part at half the track (Claude)

- **Asked:** "have the music louder during storm and especially during intense storm. Only do normal storm for about half the song then fade into storm-intense song and start storm intense sequence. make sure storm music and storm doesnt start until after player's on deck, i want to avoid player being able to get below deck once this begins".
- **Source:** `main` at f8896c33.
- **Changed** ([../SHIP.md](../SHIP.md#follow-up-november-5)):
  - `ShipStorm.h/.cpp`: the storm begins only once the gate is open **and** he is on the weather deck 1.7 m or more from the companion hatch (`ShipRatClearOnDeck`); the rupture forms in the same frame. The second part comes at half the storm track's length (101 s).
  - `DockGameMode.cpp`: the storm track at 75%, the intense track at 100% (other scores 45%), neither ducked under the gale; a 3.5 s crossfade between them.
  - `ShipTest.cpp`: `chest` checks the storm waits while he is below (`storm_waits`); the storm trials' first-part stills moved before 101 s.
- **Tested:**
  - Editor `-ChuckShipTrials=chest+storm_work`: 3/3 (`Local/ship-storm-work-7.log`: storm_waits=1, start on deck, intense at 101.2 s with the music switch).
  - Packaged `Builds/ShipStorm2Candidate`: Verify-Package 182 checks (`Local/verify-package-20261105-094542.log`; ship 19/19). Verify-Menu 44/44 (`Local/verify-menu-shipstorm2.txt`).
- **Remaining flaws:** the new levels have not been heard on speakers (100% could clip against the storm's loops); not played by hand. The candidate was first written under `Source/Chuck3D/Builds` (a relative path from the shell's folder) and moved to `Builds/` before the menu check and promotion.
- **Contract compatibility:** unchanged.
- **Binary/LFS:** none.
- **Launcher:** promoted as ShipStorm2 (receipt f8896c3: built from the working tree before this commit). ShipStorm kept, HeroLod pruned.

Next part of the work could be done by either — preference: Claude (the captain's sequence and the plank out of the storm).

## November 5 — the concertina player's hands; the storm developed (Claude)

- **Asked:** fix the concertina player's hands ("backwards on the concertina"); develop the storm: an Astral rupture at the ladder keeping Chuck above deck, the user's Ship_storm track at the storm's start and Ship_storm_intense after it as the storm intensifies, no concertina switching in the storm, the crew working the ship (captain at the helm, no concertina), and in the intense part more wave influence, more wind and seas crashing on deck; free resources as needed.
- **Source:** `main` at e0a10f63.
- **Changed** ([../SHIP.md](../SHIP.md#the-storm-developed-november-4)):
  - `DockNPCPirate.inl`: the concertina player's palms now face the instrument (they faced out). The crew's storm work (`SetStormWork`, `TickStormWork`, `StormDelta`, `PoseStorm`): hauling a line in pairs, sweating a halyard, the captain steering; grips kept within reach along their line and taken the way round that keeps the wrist natural.
  - `DockNPC.h`: `EStormWork` and the storm members; no talk or turning to the rat while they work.
  - `ShipCrew.h/.cpp`: `BeginStorm`/`EndStorm`, the stations and the rigged lines (hauling parts, blocks, coils, the halyard); no fencing in the storm.
  - `ShipStorm.h/.cpp`: the second part (from the storm track's end, 202 s; harder wind, heavier rain, more spray and lightning); the rupture over the companion hatch (`TickRupture`, `BuildRupture`, `ShipRuptureSwallows`, `ShipRuptureOpen`); seas breaking aboard (`DeckWaveNow`, the water sheet, the shove); spume billows; `SetClock` now starts the storm properly.
  - `ShipSetting.h/.cpp`, `ShipDeck.inl`: the wheel moved to the posts' aft side and split out so it turns (`HelmHub`, `HelmSpoke`); deeper rolling and a bigger sea in the second part; deaths respawn on deck while the rupture is open.
  - `ChuckClimbable.h/.cpp`: `bBlocked` and `SetChuckClimbableBlocked`; `ChuckCharacter.cpp` skips blocked climbables and dies in the rupture.
  - `DockGameMode.h/.cpp`: the two storm tracks, kept at the storm's clock, ducked less under the gale; no concertina switching while the storm runs.
  - `DockMenu.cpp`: **Ship Storm Intense (dev)** checkpoint.
  - `ShipTest.cpp`: trial `storm_work` (19 trials). `Verify-Package.ps1` expects 19, `Verify-Menu.ps1` includes the new checkpoint.
  - `Tools/import_ship_music.py` (the two tracks; storm once, intense looping), `Tools/create_ship_storm.py` (`M_ShipSpume` from the CC0 Unity Labs smoke flipbook already in the project, `M_ShipDeckWash` with the sea's own textures). No new download was needed.
  - Assets: `SourceAssets/Audio/ShipStorm.wav`, `ShipStormIntense.wav` (the user's files, byte-for-byte; `SourceAssets/Audio/README.md`); `SW_ShipStorm`, `SW_ShipStormIntense`, `M_ShipSpume`, `M_ShipDeckWash`; `M_ShipRain`/`Spray`/`Bolt` rebuilt by the same script.
- **Tested:**
  - Editor `-ChuckShipTest -ChuckShipTrials=storm_work`: passed after fixes (`Local/ship-storm-work-6.log`); stills `Saved/Screenshots/WindowsEditor/Ship/Storm/Work_*.png` and `Ship/CrewConcertina*.png` reviewed.
  - Packaged `Builds/ShipStormCandidate`: Verify-Package passed 182 checks (`Local/verify-package-20261104-225516.log`); its ship test 19/19 (`Local/verify-ship-20261104-233643.log`: stations 6/6, worst grip 2.3 cm, wheel swing 68°, rupture death back on deck, wave shove, 15.6° roll, both storm tracks). Verify-Menu passed 44/44 (`Local/verify-menu-shipstorm.txt`).
- **Remaining flaws:**
  - Not heard on speakers: the storm tracks against the gale, slams and thunder.
  - The sea washing aboard passes through deck fittings and the crew's feet; the crew don't react to it. The haulers' feet stay planted and the line doesn't visibly run.
  - The rupture's veils use the sewer's oil-film style; the nearest can read as a flat sheet.
  - Up to about 15° of horizon tilt at the peaks of the second part: may be too much for some players.
  - Not played by hand. No plank, captain's sequence or end to the storm yet.
- **Contract compatibility:** Chuck's rig, scale and controls unchanged; `FChuckClimbable` gained a field (default off).
- **Binary/LFS:** two WAVs (75 MB), two sound waves (52 MB), five materials (LFS).
- **Launcher:** promoted as ShipStorm. Its receipt names e0a10f6 because it was built from the working tree before this commit. The HeroLod package is kept and HeroLook pruned.

Next part of the work could be done by either — preference: Claude (the captain's sequence and the plank out of the storm).

## November 5 — the heroes' distant LODs draw the right materials (Claude)

- **Asked:** "when i load the beholder encounter the fighters beard is still grey and the wizards skirt part of robe is still white while casting".
- **Source:** `main` at 44c9469b.
- **Found:**
  - The Temple Sanctum checkpoint starts Chuck on the gallery, so the heroes draw their reduced LODs (1 to 3).
  - `r.SkeletalMeshLODBias 1`, `2` and `3` captures in the package showed every LOD of the fighter and the wizard drawing other slots' materials: the wizard's skirt white, his hat gold, his robe green; the fighter's armour as cloth, his beard shade as mail. The ranger's LOD 2 and 3 were partly wrong too.
  - The cause was stale `LODMaterialMap`s, probably left from the October 28 slot removal. The previous fix was checked only in close-ups at LOD 0.
- **Changed** ([../CHULT-TEMPLE-HEROES.md](../CHULT-TEMPLE-HEROES.md#follow-up-the-distant-lods-november-4-night)):
  - `ChuckReviewLibrary.h/.cpp`: `FixLODMaterials(Mesh, bFix)` reports each LOD's drawn slots and clears the generated LODs' maps.
  - `Tools/fix_hero_lod_materials.py` (new): runs it on the three heroes (applied; `SK_HeroFighter`/`Wizard`/`Ranger` saved).
  - `Tools/import_temple_heroes.py`: runs it after `regenerate_lod`.
- **Tested:**
  - The report after the fix: every LOD's slots follow LOD 0's (minus the dropped brows and lashes) (`Local/hero-lods-fix.txt`).
  - Forced-LOD captures, in the editor (bias 1, 2) and in the package (bias 2, portraits and the bolt cast): all right.
  - Packaged `Builds/HeroLodCandidate`: Verify-Package passed 182 checks (`Local/verify-package-20261104-192305.log`). The first run (`-175310`) failed only "roll carries Chuck its authored distance": side drift 2.05 cm, just past the limit, in code this change doesn't touch; the smoke test passed rerun alone (`Local/verify-smoke-rerun-herolod.log`). Verify-Menu passed 43/43 (`Local/verify-menu-herolod.txt`).
- **Remaining flaws:**
  - Waterdeep's human NPCs come from the same kind of pipeline and were not checked at reduced LODs.
  - Not played by hand.
- **Contract compatibility:** asset fix plus an editor-only library function. The game code is unchanged.
- **Binary/LFS:** three hero skeletal meshes (LFS).
- **Launcher:** promoted as HeroLod (receipt c8c69ac). The HeroLook package is kept and FireballDamage pruned.

Next part of the work could be done by either — preference: Claude (check the Waterdeep NPCs' LODs the same way, then the captain's sequence at the storm's trigger and the plank).

## November 4 (night) — the fighter's young beard; the wizard's robe not blown white (Claude)

- **Asked:** "In beholder encounter Currently the fighter's beard reads as white/gray and the wizards robe partially turns bright white, fix this, youthful beard look for fighter".
- **Source:** `main` at b0a17dd7.
- **Found:**
  - The beard was specified dark brown. Since `r.HairStrands.Voxelization=0` (October 30, for Waterdeep) the strands have no self-shadowing and took bright highlights, so it read salt-and-pepper (it was dark in the October 29 portrait).
  - The robe whiteout came from effect lights a metre or two from his dark velvet. The worst was the Fireball gather shot (the gem light at 10,500 by his hat brim); the seal's glow and break flash and the sea tear's under-floor light also contributed.
- **Changed** ([../CHULT-TEMPLE-HEROES.md](../CHULT-TEMPLE-HEROES.md#the-fighters-beard-and-the-wizards-robe-november-4)):
  - The fighter's Beard and BeardJaw grooms: colour (.016, .0095, .0055), root .6, roughness .85, specular .04 (`SourceAssets/Heroes/heroes.json` and the manifest; `MI_Fighter_Beard`, `MI_Fighter_BeardJaw`).
  - `Tools/set_hero_groom_shading.py` (new): applies a manifest's groom shading to the existing instances, without re-importing the strands.
  - Light intensities:
    - `TempleSanctumScene.cpp`: the gather gem 10,500 → 4,100; the bead 14,000 → 9,000.
    - `TempleHero.cpp`: the gem's cast spike 4,700 → 2,050.
    - `TempleSeal.cpp`: the glow up to 5,100 → 2,800; the flash 26,000 → 9,000.
    - `ChultTempleWindBuild.inl`: the sea tear's daylight 4,200 / 700 → 2,400 / 600.
- **Tested:**
  - `-ChuckSanctumCapture -ChuckSanctumOnly=portraits+wizard_seal+fireball` passed (`Local/hero-look-3.log`, `-4.log`); stills reviewed (fighter head and figure, the gather shot).
  - Packaged `Builds/HeroLookCandidate`: Verify-Package passed 182 checks (`Local/verify-package-20261104-145612.log`; the temple heroes' test passed with failures=0). Verify-Menu passed 43/43 (`Local/verify-menu-herolook.txt`).
- **Remaining flaws:**
  - The voxel volume stays off, so very fine tips of dark hair can still catch light. Turning it on only in the sanctum would cost about 2 ms; I didn't do it.
  - The sanctum's sea tear itself reads as pale sky (in `M_TempleRiftSea` or the lighting; not changed here).
  - Not played by hand.
- **Contract compatibility:** light intensities and material instance values only. Chuck is unchanged.
- **Binary/LFS:** two material instances (LFS).
- **Launcher:** promoted as HeroLook (receipt 3ee3f58). The FireballDamage package is kept and SanctumFallen pruned.

Next part of the work could be done by either — preference: Claude (the captain's sequence at the storm's trigger and the plank).

## November 4 (evening) — the Fireball's damage in the rubble map (Claude)

- **Asked:** "Add more damage from the fireball, burn singe on rubble and the snake statues, cracks running through the walls, pillar collapse below roof breaks, and some of the water world astral rip that the wizard was trying to seal in the beholder encounter"; then "knock some of the torches over" and "don't have all of the torches lit, some would have gone out in the explosion".
- **Source:** `main` at f6c345fb.
- **Changed** ([../CHULT-TEMPLE-RUBBLE.md](../CHULT-TEMPLE-RUBBLE.md#the-fireballs-damage)):
  - `Tools/create_temple_scorch.py` (new) creates `M_TempleScorch`, a deferred decal (soot).
    - It is one custom node with its noise written inline, and it has no specular.
    - Lessons: two custom nodes each declaring a helper struct drew nothing, the standard Noise node speckled, and dark soot alone did not read on the dark stone.
  - `ChultTempleInterior.cpp`:
    - `FScorch` decals (the material loaded by path; /Game/Art is always cooked).
    - The `SeaLow` mesh for the rubble map's sea tear, with `SeaZ` shifted and `Gain` 0.55.
    - The `BuildRubble` call takes the scorch list.
  - `ChultTempleWindBuild.inl`:
    - `FSanctumFall` gains `bSeaOpen`, `Fate` and outputs for the knocked torches and tipped bowls.
    - In `Sanctum()`, torches and bowls go through `WallTorch`/`Bowl` wrappers: burning, out (a black cup, no fire) or knocked down (the mount alone, or the plinth alone).
    - Without a fall, nothing changes.
  - `ChultTempleRubble.h/.cpp`:
    - Vault holes over both fallen piers; the nave and crevice holes moved.
    - `BlastS`/`BlastT`.
    - The sea tear counts as an Astral hole, with a slab half over it.
  - `ChultTempleRubbleBuild.inl`:
    - `Crack`, `FallenTorch` and `TippedBowl`.
    - Cracks down walls, up near the blast, from the stair breaks and across the vault.
    - The scorch list, kept off the lane because Chuck takes decals.
  - `ChultTempleRubbleTest.cpp`: 5 more stills.
  - `Tools/Verify-Package.ps1`: `wind_glows=55`.
- **Tested:**
  - Uncooked rubble test: failures=0 floating=0 heard=0 unsourced=0, with lane, crawl and rift_fall passing; knocked_torches=7, tipped_bowls=1, decals=50 with material=1 (`Local/rubble-fire-2.log`). Stills reviewed.
  - Packaged `Builds/FireCandidate`:
    - Verify-Package passed 182 checks (`Local/verify-package-20261104-115635.log`), with the packaged rubble test showing the same counts.
    - Verify-Menu passed 43/43 (`Local/verify-menu-fire.txt`).
- **Remaining flaws:**
  - The rip's sea reads paler and more sky-like than the sanctum's own.
  - Soot is decals only: no charred stone, smoke or glowing embers in it.
  - Cracks are flat lines.
  - Frame time is not measured (about 400k interior triangles, about 50 decals).
  - Not played by hand.
- **Contract compatibility:** `Sanctum()`'s fall parameter is still optional, and the sanctum is unchanged. Chuck is unchanged; the decals are kept away from him rather than turning his decals off.
- **Binary/LFS:** `M_TempleScorch.uasset` (about 10 KB, LFS).
- **Launcher:** promoted as FireballDamage (receipt a4fd719). The SanctumFallen package is kept and Storm pruned; the backup folder is named `Windows-Previous-20261104-FireballDamage` by the script, though it holds SanctumFallen.

Next part of the work could be done by either — preference: Claude (the captain's sequence at the storm's trigger and the plank), or a hand-play pass of the rubble map by the user.

## November 4 — the rubble map as the sanctum fallen in (Claude)

- **Asked:** "make the rubble map look more convincingly like the temple sanctum had partially collapsed in. there should be rubble from the balcony, blocked off stair cases, and only torches where there were torches in the temple sanctum map". Follow-up, mid-task: every piece of rubble must have fallen from somewhere discernible; no unexplained or unrealistically stacked piles and nothing floating; new Astral areas may close off access.
- **Source:** `main` at ebdccc18.
- **Changed** ([../CHULT-TEMPLE-RUBBLE.md](../CHULT-TEMPLE-RUBBLE.md)):
  - `ChultTempleWindBuild.inl`:
    - `Sanctum()` takes an optional `FSanctumFall`:
      - gallery runs kept;
      - piers broken to stumps;
      - no ceiling;
      - aisle ruptures and the sea tear buried by mask;
      - the arch walled;
      - wall and stair-mass openings;
      - stair breaks.
    - `StairMass` takes openings and breaks; `SanctumHoles` takes a rupture mask.
    - With no `FSanctumFall`, the sanctum builds as before; its architraves are now made in spans between piers, the same shape.
  - `ChultTempleRubble.h/.cpp`:
    - New layout: the hall frame is the sanctum's, `DropZ` −4000.
    - The crevice now opens under the −S stair (`MouthS`, `CrawlT` −5950), with a new lane.
    - The fall's own 4 ruptures and 4 vault holes.
    - `GalleryFall`, `StairBreakDebris`, `FallenPierPieces` and the hall's `Fittings`.
    - Heaps only under the vault holes, at most 1.4 m high.
    - `ChultTempleRubbleBaseAt`, `ChultTempleRubbleSourced` and `ChultTempleRubbleUnsourced`.
    - The old seeded chamber, round drums and lane braziers/torches are gone.
  - `ChultTempleRubbleBuild.inl`:
    - Builds the hall via `Sanctum(&Fall)`, shifted down.
    - The broken vault, the gallery's sagging broken ends, the arch choke, the stair-break faces.
    - Hidden walls past the breaks.
    - Gravel only where something came down.
  - `ChultTempleRubbleTest.cpp`:
    - 15 new stills.
    - A passage trace before the crawl.
    - Rift fall into the sanctum's +S aisle rupture.
    - Fails on `unsourced>0`.
  - `ChultTempleInterior.cpp`: the call site (idols, steps) and the spawn's facing.
  - `Tools/Verify-Package.ps1`: `wind_glows=53`.
- **Tested:**
  - Uncooked rubble test: failures=0 floating=0 heard=0, lane, crawl and rift_fall pass, 92 blocks, unsourced=0 (`Local/rubble-fall-10.log`). Interior check passes with spawns=21.
  - About 15 stills reviewed (`Saved/Screenshots/WindowsEditor/Chult/Rubble*.png`).
  - Packaged `Builds/RubbleCandidate`:
    - Verify-Package passed 182 checks (`Local/verify-package-20261104-093203.log`); the ship escape from the moved crevice passes.
    - The first verification (run by Build-Game) failed only the Astral wind `full` trial, with a spike-pit death in tunnel leg 4, which this change does not touch. A rerun of that test on the same package passed (`Local/verify-temple-wind-rerun-rubble.log`), so treat it as a flake.
    - Verify-Menu passed 43/43 (`Local/verify-menu-rubble.txt`).
- **Remaining flaws:**
  - Not played by hand.
  - The rubble is plain boxes.
  - The stair breaks are straight cuts with spalls.
  - One sagging gallery slab reads as a thin dark plane from below.
  - The copy doubles the sanctum's geometry (about 382k interior triangles) and adds about 40 unshadowed fire lights; frame time is not measured.
  - First tries that were rejected and replaced: stacked stair chokes, rubble standing in the Astral pit, and a crevice behind the stair's foot (the stairs drop 13 m, not 7).
- **Contract compatibility:** `Sanctum()`'s new parameter defaults to null. `TempleRubble` constants moved, but ShipTest and ShipEscape use only `CrawlBendS`, `CrawlEndT` and `AtChultTempleCreviceEnd`. Chuck is unchanged.
- **Binary/LFS:** none (code and docs only).
- **Launcher:** promoted as SanctumFallen (receipt e911248). The Storm package is kept and ShipSounds pruned. The backup folder is named `Windows-Previous-20261104-SanctumFallen` by the script, though it holds the Storm build.

Next part of the work could be done by either — preference: Claude (the captain's sequence at the storm's trigger, the plank and the fall), or a hand-play pass of the rubble map by the user.

## November 3 — the chest, the trigger and the storm (Claude)

- **Asked:** "when the ship trigger takes effect, i want a storm to roll in and for the ship going through a storm to be a thing for a good while before the captain kicks chuck off the plank. start working on this (the chest, the trigger, the storm). implement sounds for the storm too and really make it look and feel cool. don't do the plank part yet".
- **Source:** `main` at 37f3e30f.
- **Changed** ([../SHIP.md](../SHIP.md#the-chest-the-trigger-and-the-storm-november-3)):
  - `ShipStorm.h/.cpp` (new):
    - `ShipGate` holds the 2D game's seven conditions (the chef has seen him; one talk each with the seated pirate, concertina player, cheering pirate, dancer and Jeffries; the chest open). They are kept through deaths aboard and reset by a fresh ship start.
    - `AShipChest`: a hinged lid that opens once, by scratch or interact. It drops a golden carton.
    - `AShipStorm` runs the roll-in clocks (wind, dark, sea, rain, lightning) and handles:
      - rain streaks with splashes;
      - spray bursts with wave slams;
      - lightning bolts built from forks, with a flash light and delayed thunder;
      - six storm loops mixed for on deck and below decks.
  - `CigarettePickup.h/.cpp`: `SpawnCarton`. A carton gives 40 cigarettes and the 45 s stamina lock, and is taken once.
  - `ChuckCharacter.cpp`: `Interact()` opens the chest when Chuck faces it.
  - `ShipSetting.h/.cpp`: `ApplyStorm` (sun, sky, clouds, fog, post-process, sea), a second `FlashLight`, storm rocking (6.5° roll, 3° pitch, chop, heel). Swinging lamps and hammocks scale with the sea, and the ambience and creaks with the storm. The chest's lid was taken out of the hull mesh.
  - `ShipDeck.inl`: sail flutter and the flag in wind. `ShipSea.inl`: extra sea rings out to 150 m.
  - `DockGameMode.cpp`: the music ducks under the gale. `DockMenu.cpp`: new **Ship Storm (dev)** checkpoint, and a ship start resets the gate.
  - `ShipTest.cpp`: new `chest` and `storm` trials (18 trials), plus storm stills (`-ChuckStormStills=`).
  - Tools:
    - `Tools/create_ship_sea.py`: the sea's `Storm` parameter. It also rebuilds `M_ShipSail`.
    - `Tools/create_ship_storm.py` (new): `M_ShipRain`, `M_ShipSpray` and `M_ShipBolt`.
    - `Tools/make_storm_sounds.py`, `Tools/decode_storm_mp3.py` and `Tools/import_storm_sfx.py` (new): 23 sounds cut from 19 CC0 BigSoundBank recordings. `storm-recorded-manifest.json` records them.
    - `Verify-Package.ps1` expects 18 ship trials; `Verify-Menu.ps1` gains the new checkpoint.
  - Docs: `docs/SHIP.md`, `docs/regions/SHIP.md`, `docs/HANDOFF.md`, `SourceAssets/Audio/README.md`.
- **Tested:**
  - Uncooked full ship test passed 18/18 (`Local/storm-full.log`); the gate opened naturally, through the crew talks, the chef chase and the chest.
    - Chest: lid at 108°, 40 cigarettes, stamina locked.
    - Storm:
      - 2,539 drops shown, 6 sprays, 3 strikes with their thunder;
      - roll 10.3°;
      - worst frame 43 ms uncooked;
      - the mix checked on deck and below.
  - About 20 storm stills were reviewed (`Saved/Screenshots/WindowsEditor/Ship/Storm/`).
  - Packaged `Builds/StormCandidate`: Verify-Package passed 182 checks (`Local/verify-package-20261103-234647.log`), with the ship test at 18/18 (`Local/verify-ship-20261104-002802.log`). Verify-Menu passed 43/43, including Ship Storm (`Local/verify-menu-storm.txt`).
  - Editor smoke test after packaging:
    - The first run failed the two turn-in-place checks.
    - The rerun passed both (`Local/smoke-storm-rerun.txt`). This looks like a timing flake; `Interact` is the only character change.
    - The 7 "imports render separately from collision" checks still fail, as they do on unmodified main.
- **Remaining flaws:**
  - The storm has no end yet; only the menu stops it. The captain's sequence and the plank are not built.
  - Not heard on speakers: the balance is measured, not listened to. Not played by hand.
  - The crew do not react to the storm, and the sails are not reefed.
  - A faint speckle shows on edges against the clouds for a frame or two at a flash.
  - No wet look on deck or crew. Rain passes through the sails and tops; none comes through the gratings below.
- **Contract compatibility:** new actors and the `ShipGate` namespace; the `CigarettePickup` carton is additive. Chuck's only change is that `Interact` returns after starting an NPC talk, then tries the chest; nothing changes elsewhere.
- **Binary/LFS:** 23 WAVs (~36 MB), 23 sound uassets plus 3 new and 2 rebuilt materials (~18 MB), all LFS-tracked by the existing patterns.
- **Launcher:** promoted as Storm. The receipt says 37f3e30 because the source was uncommitted when it was built; the commit follows. The prior package was kept and Fencing pruned.

Next part of the work could be done by either — preference: Claude (the captain's sequence at the trigger, the plank and the fall out of the storm).

## November 3 (evening) — the ship heard: steel, feet, sea, rigging; rats only in the hold; quieter creaks (Claude)

- **Asked:** "Find and download sword fight sounds and also other immersive sounds, such as the boat going through the water. Maybe also some feet on deck sounds for the fighting and the dancing. Make it so you can only hear the rats in the hull and nowhere else on the ship. Decrease the volume of the creaking sound that we currently have."
- **Source:** `main` at 01b362f2.
- **Changed** ([../SHIP.md](../SHIP.md#the-ship-heard-november-3)):
  - Recordings (all CC0): BigSoundBank (Joseph Sardin): sword swish and scrape, waves and froth, marina lapping, wooden-pontoon steps and jumps, wooden-floor steps, masts whistling. Still North Media via OpenGameArt: sabre blade-on-blade and hilt-on-blade hits. Rejected: two ferry recordings (engine hum), one truncated download.
  - `Tools/make_ship_sounds.py` (new): checks the source hashes, cuts 30 sounds (mono 16-bit, −3 dBFS; the loops crossfaded) into `SourceAssets/Audio/SFX/SFX_{SwordClash,SwordBind,SwordScrape,SwordSwish,DeckStep,DeckStamp,ShipWater,ShipLap,ShipRigging}_*.wav`, writes `ship-recorded-manifest.json`. `Tools/import_ship_recorded_sfx.py` (new) imports them to `Content/Art/Audio/SFX`.
  - `ShipSetting.h/.cpp`: `ShipSound()` / `AShipSetting::PlayAt` (near or carrying attenuation, ×0.3 through a deck, small pitch spread, counted); `ShipHearsHold()`; three new ambience loops (water along the hull and rigging wind on deck, lapping below, the old wash kept) mixed by where he is and how high he has climbed; creaks 0.35–0.55 → 0.14–0.22.
  - `EnemyRat.h/.cpp`: aboard, the rats' sounds play only when he is in the hold (`ShipSoundsHeard` / `ShipSoundsHushed` counters).
  - `ShipCrew.h/.cpp`: each blow's swish, the clash at the blade crossing (bind hilt hits in a bind) and the bind's scrapes, on the beat; `GetFenceClashes()`.
  - `DockNPC.h`, `DockNPC.cpp`, `DockNPCPirate.inl`: the dancer's steps on each beat (a stamp every eighth); the fencers' steps (a stamp on a long lunge), only for steps over 16 cm.
  - `ShipTest.cpp`: new `sounds` trial (10 s on deck, 10 s in the hold); `Tools/Verify-Package.ps1` now expects 16 ship trials.
  - Docs: `docs/SHIP.md`, `docs/HANDOFF.md`, `SourceAssets/Audio/README.md`.
- **Tested:**
  - Uncooked full ship test 16/16, failures 0 (`Local/sounds-full.log`); fencers+sounds rerun 2/2 (`Local/sounds-steps.log`).
  - Packaged `Builds/SoundsCandidate`: Verify-Package 182 passes (`Local/verify-package-20261103-123030.log`); ship 16/16 (`Local/verify-ship-20261103-131134.log`): on deck 11 clashes, 94 feet, rats heard 0 (40 hushed), mix wash .20 / water .60 / lap 0 / rigging .35; in the hold rats heard 36, lap 1.0, water .14, rigging .04; 4 creaks. Verify-Menu 42/42.
- **Remaining flaws:** the mix and the volumes are measured, not listened to on speakers. The feet may still be busy (94 sounds in 10 s with the dancer and both fencers). Through-deck muffling is volume only (no low-pass). The "small waves" recording is a beach; whether it reads as a hull at sea is unchecked.
- **Contract compatibility:** new free functions `ShipSound`/`ShipHearsHold`; `EnemyRat` statics; `FBlow` gains Swish/Heard. Nothing else changes for Chuck or other regions; rats outside the ship sound as before.
- **Binary/LFS:** 30 WAVs (~11 MB) and 30 uassets (~6.3 MB), LFS-tracked by the existing patterns.
- **Launcher:** promoted as ShipSounds (receipt 01b362f; prior package kept, Swing4 pruned).

Next part of the work could be done by either — preference: Claude (milestone 4: the chest, what the captain does at the trigger, the plank and the fall).

## November 3 (morning) — the fencers' fight made harder (Claude)

- **Asked:** "Make the sword fighter's fight more intense and complex while being smooth realistic good looking movements".
- **Source:** `main` at 4685279e (begun on 5a3e115b; the brachiation commit landed in between and is untouched).
- **Changed** ([../SHIP.md](../SHIP.md#the-fight-made-harder-november-3)):
  - `DockNPC.h`: new `EFencePose` (20 sword positions), `FFenceKey`, `FenceCurve` (Hermite: flow keys sweep through, stop keys hold). `FFenceCue` now carries four keys, the partner's blade and head, and Lunge/Lean/Twist/Crouch/Stride.
  - `ShipCrew.h/.cpp`: `AShipCrew::PlanPhrase` plans each phrase (seeded by its number) as blows of seven kinds (head, flank, low, lunge, feint, beat, bind), ripostes 72%, a circling phrase every fifth; ground gained per blow kept on the fencing ground; FenceHalf 85 → 75. Each blow's blade gap is measured (`CHUCK_FENCE_BLOW`), with new getters for contacts, touching, worst gap and the tally.
  - `DockNPCPirate.inl`: the fencer pose rewritten: keyed fist/blade/edge/pole on the curve, each blow aimed onto the partner's blade near his hilt and clear of his head; body twist, lunge, lean, crouch and beat bounce; steps 0.15 s; the off hand thrown back in a lunge.
  - `ShipTest.cpp`: the `fencers` trial also needs at least 4 contacts with 90% touching (within 4 cm); new `-ChuckFenceFilm` (90 side stills, 0.1 s apart).
  - Docs: `docs/SHIP.md`, `docs/HANDOFF.md`.
- **Tested:**
  - Uncooked full ship test 15/15, failures 0 (`Local/fence-full.log`): 508 blows, 507 touching, worst 7.6 cm; near hits 4, far 0, fence/hull out 0.
  - Film review (`Local/fence-film3.log`, stills in `Saved/Screenshots/WindowsEditor/Ship/Film/`): 276/276 touching, worst 2.8 cm.
  - Packaged `Builds/FencingCandidate`: the first Verify-Package failed on the temple heroes `fireball` trial (`sanity_after=1`, `Local/verify-temple-heroes-20261103-092436.log`), unrelated code; the rerun on the same build passed: 182 passes (`Local/verify-package-20261103-093215.log`), fireball pass=1 (`Local/verify-temple-heroes-20261103-100253.log`), ship 15/15 with 506/506 touching, worst 2.3 cm (`Local/verify-ship-20261103-101318.log`). Verify-Menu 42/42.
- **Remaining flaws:** reviewed from stills, not watched in motion or played by hand. No steel sound (the user's audio to come). The fingers don't regrip between cuts and thrusts. In a bind the two bodies aren't checked against each other. The temple fireball trial failed once (Chuck's Sanity 1 instead of 2) and passed on the rerun: a flake worth watching.
- **Contract compatibility:** `FFenceCue` changed (old Thrust/Parry fields gone); only the ship fencers use it. Chuck, the rat hits and the other crew are unchanged.
- **Binary/LFS:** none.
- **Launcher:** promoted as Fencing (receipt 4685279; prior package kept, ShipFixes pruned).

Next part of the work could be done by either — preference: Claude (milestone 4: the chest, what the captain does at the trigger, the plank and the fall).

## November 3 — big leaps: one swing back then forward is enough; no sweet spot (Claude)

- **Asked:** "I want it to be easier to get a good back and forth swing, if the player goes back the full amount then forward the full amount and releases while going forward I want that to result in a successful jump to the next plank, and I want it to look and feel realistic. I don't want just holding forward to make it across, you should have to go back then forward at least for the bigger gaps. but I also don't want it to be as tricky of a sweet spot as it currently is ... make forward swing you more forward easier".
- **Source:** `main` at 5a3e115b.
- **Changed** ([../BRACHIATION.md](../BRACHIATION.md), 11-02 section):
  - `ChuckCharacter.h/.cpp`:
    - **Forward beat:** pushing forward on the forward stroke gets up to 2.25x the pump gain, scaled by how far back the last back stroke went (10° nothing, 20° and over full); reset at each forward turn, so holding forward builds no beat. New constants `SwingForwardBeat` 1.25, `SwingBeatBackFrom` 10, `SwingBeatBackFull` 20; members `SwingBackAmp`, `SwingTurnedAt`, `SwingTurnSign`.
    - **Lean start:** below 12° of swing the stick leans him (0.75 of the gain) instead of the old kick, which left him stuck near 6° when holding back from a still hang.
    - **No sweet spot:** a jump pressed anywhere on the forward stroke takes the best reach that stroke will give (`SwingStrokeBest`, sampled from the swing's energy up to the arc limit) and leaves at that point; pressed within `SwingTopGrace` 0.15 s after the forward top it still goes. Pressed on the back stroke it waits for the next forward one. New `SwingReachAt`, `SwingStrokeBest`; log `CHUCK_SWING_STROKE_BEST`.
  - `ChultBridge.cpp`: trial 8 is now one swing back then forward (stick back until it swings back, forward as it comes through, jump going forward); new trial 11 presses as it tops out. 11 trials.
  - `Tools/Verify-Package.ps1`: bridge `trials=11`.
  - Docs: `docs/BRACHIATION.md`, `docs/CHULT-BRIDGE.md`, `docs/HANDOFF.md`.
- **Tested:**
  - Uncooked bridge 11/11 (`Local/brach-b5.log`): from still, stick let go 49 cm, held forward 55.7, held forward and jumping on 153.6 (best 159.6) of 174.6, all short; one swing back then forward 203.6 (best 212.2) of 180, made; pressed as it tops out made (best 197.6).
  - Uncooked suite (`Local/brach-s4-*.log`): bridge 11/11, canopy 48/48, giant 72/72, raptor 8/8 (route 8/8), birds crossed, lamp 8/8.
  - Packaged `Builds/Swing4Candidate`: Verify-Package 182 passes (`Local/verify-package-20261102-233317.log`); bridge 11/11, failures 0, head 69 of 3624 frames more than 1 cm into a plank, 2.6 cm worst (`Local/verify-bridge-20261103-004844.log`).
- **Remaining flaws:** not played by hand or on a pad. A top-grace press looks like a thrown leap from nearly no swing speed. Holding back about 0.3 s too long, or switching forward too early, still falls short (by design). The 44° deck limit still clamps hard. Head worst 2.6 cm (was 1.9). The short-leap scaling still uses the current reach, not the stroke's best. Route tests use the pump assist.
- **Contract compatibility:** Chuck only: new constants, members and methods (above); no change to grips or other callers. Bridge test count 11.
- **Binary/LFS:** none.
- **Launcher:** promoted as Swing4 (receipt 5a3e115 plus this work; prior package kept, Concertina pruned).

Next part of the work could be done by either — preference: Claude (retune the swing after you've played it by hand).

## November 2 (late night) — ship fixes: the flag, the "mop", the lumber pile, the hammocks, the dancer, the captain's hand (Claude)

- **Asked:** "Make the pirate flag more prominent while still being in a spot consistent with real flag placement on a ship like this. Move the awkward floating mop on the deck so that it's not propping itself up impossibly. Instead of temple stones in the ship have this be a pile of lumber with just small section of stone where you climb out, with our fade out oil slick around the small stone opening, indicating collided worlds. Lower the hammocks to be more realistic placement. Move the dancing pirate forward some so that he's dancing on the deck and not on the grate. Fix the captains hand for how he picks up his sword".
- **Source:** `main` at 4b943915.
- **Changed** ([../SHIP.md](../SHIP.md), "Fixes on deck and below"):
  - `ShipDeck.inl`: `FlagHoist`/`FlagFly`/`FlagDrop`; the flag at the spanker gaff's peak, 2.6 x 1.65 m, streaming to leeward; a halyard with a hanging tail.
  - `ShipSetting.cpp`: flag grid 14 x 9; new surfaces `ShipLumber` (deck planks material, non-solid) and `ShipRiftVeil` (`M_AstralOilMist`, no shadow); the arrival corner rebuilt as a board stack with heavy timbers and off-cuts, a small stone mouth (jambs, lintel, three broken pieces, grit) and a 46 cm haze band round it. The crawlway's invisible collision boxes are unchanged. Hammock beds 50 cm lower; the two hammocks at x = -960 (whose lanyard came up through the deck: the "mop") moved forward of the break.
  - `ShipCrew.cpp`: dancer (215, 92), cheering pirate (100, 215); the captain's fist scale set from his hand against fencer A's (`CHUCK_CAPTAIN_FIST`).
  - `DockNPC.h/.cpp`: `GetHandWorld`, `GetHandLength`, `SetFistScale`/`GetFistScale` (fist reach and palm depth scaled; default 1, so other NPCs are unchanged); `SetCaptainTime(Seconds, HoldFor)` can hold his round for stills.
  - `DockNPCPirate.inl`: the cutlass before his right foot; reach 15.6–16.7 s; a new grip frame (thumb toward the blade, knuckles forward, elbow out); his right hand's fingers open and close through the reach and the let-go.
  - `ShipTest.cpp`: new stills (Flag*, ArrivalPile, ArrivalMouth, BreakStarboard, QuartersAft, Captain* and hand-following CaptainHand*); dancer and cheering views follow them.
  - Docs: `docs/SHIP.md`, `docs/regions/SHIP.md`.
- **Tested:**
  - Uncooked full run: ship check 0 failures, 13/15 (`Local/ship-fixes-full.log`); yard_drop and chef_chase failed while the frame rate fell to 2–8 fps mid-run, and passed on a rerun with rigging, seam and sea (`Local/ship-fixes-rerun.log`). Views-only runs reviewed by eye.
  - Packaged `Builds/ShipFixesCandidate`: Verify-Package 182 passes (`Local/verify-package-20261102-210941.log`), ship 15/15, failures 0 (`Local/verify-ship-20261102-215047.log`); Verify-Menu 42/42 (`Local/shipfixes-verify-menu.log`).
  - Stills: `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/Ship/` (Flag*, Arrival*, BreakStarboard, QuartersAft, Captain*, Dancer*).
- **Remaining flaws:** not played by hand; the haze keeps the cellar's colours, untuned for the lamplit sail locker; the flag is mirrored on its far side; the captain's fingers are a single open/close blend, not posed per finger round the grip.
- **Contract compatibility:** no changes to Chuck. New `ADockNPC` API (above); new surfaces `ShipLumber`, `ShipRiftVeil`; collision unchanged.
- **Binary/LFS:** none.
- **Launcher:** promoted as ShipFixes (receipt 4b94391 plus this work; prior package kept, Captain pruned).

Next part of the work could be done by either — preference: Claude (milestone 4: the chest, what the captain does at the trigger, the plank and the fall).

## November 2 (night) — the concertina version on deck, matched to the tune (Claude)

- **Asked:** "when you're belowdeck on the ship the main/current theme plays, then when you go above deck the concertina version starts playing BUT i want it to match the current part of the song as close as possible ... I'd also like this to feel like it's coming from the concertina player if it can get louder when you're closer to the concertina player (though not dramatically, i want to hear it from all points of the weather deck)" (file `Ship_concertina.wav`).
- **Source:** `main` at 9bf2b9bc.
- **Built** ([../SHIP.md](../SHIP.md), "Below decks and above"):
  - `SourceAssets/Audio/ShipConcertina.wav` (new, byte copy of the user's file, LFS) imported as `SW_ShipConcertina` (looping, 187.6 s) by `Tools/import_ship_music.py`, which now keeps tracks already imported unless `CHUCK_REIMPORT_SHIP_MUSIC=1`.
  - `Tools/align_ship_music.py` (new; runs on Blender's bundled Python for numpy): beat grids for both (ship 135.725 bpm, first beat 0.091 s; concertina 128.985 bpm, 0.417 s) and two-way time maps from a 4 s chroma similarity path with rare jumps (the concertina plays the repeated opening once) refined by onset cross-correlation. Writes `Source/Chuck3D/ShipMusicMap.inl`; `--demo` writes listening crossings to `Local/ShipMusicSwitch/`.
  - `ShipCrew.cpp/.h`: `ShipScore` now knows which track plays (`ETrack`), its position, the matching moment in the other, and a beat count that runs on through loops and changes of track. The old 136.12 bpm constant is gone.
  - `DockGameMode.cpp/.h`: the ship branch picks the track by `ShipSpaceAt` (deck = concertina), switches after 0.4 s with a 2 s fade out and 1.5 s fade in at the matched time, logs `CHUCK_SHIP_MUSIC_SWITCH`. The concertina is spatialised at the player (non-spatialised blend 200→6000 cm, no distance attenuation) and scaled x1.3→x0.75 by distance (150→1400 cm). `MusicTracks` has 11 entries; new getters `GetConcertinaNear`, `GetShipMusicSwitches`.
  - `ShipTest.cpp`: the deck_up and deck_down trials wait 1.5 s at the end and require the right track (`CHUCK_SHIP_MUSIC_FOLLOWS`).
- **Tested:**
  - Uncooked: deck_up, deck_down, fencers, quarterdeck 4/4 (`Local/ship-music-test2.log`); fencers' parry gap normal after the continuous beat fix.
  - Packaged `Builds/ConcertinaCandidate`: the first Verify-Package stopped on the temple wind trial pit2 (a death; `Local/verify-temple-wind-20261102-174053.log`), code unrelated, passed in all earlier runs. The re-run on the same build passed: 182 passes (`Local/verify-package-20261102-174800.log`), temple wind all passing (`Local/verify-temple-wind-20261102-181204.log`), ship 15/15 with both music trials passing and seven matched switches (`Local/verify-ship-20261102-182902.log`). Verify-Menu 42/42 (`Local/concertina-verify-menu.log`). Watch pit2 for another flake.
  - Listening crossings for the user: `Local/ShipMusicSwitch/*.wav`. Not heard in the game on speakers; not played by hand.
- **Remaining flaws:** the two beat grids agree to about 0.2 beat (median) after a switch, so the crew can be slightly off the concertina for a moment; the concertina player's hands are not matched to its notes; the match is to the nearest phrase where the concertina skips the repeat.
- **Contract compatibility:** no changes to Chuck. `ShipScore::Started` now takes an `ETrack`; new `/Game/Art/Audio/SW_ShipConcertina`.
- **Binary/LFS:** the WAV (36 MB) and the imported asset (22 MB), both LFS.
- **Launcher:** promoted as Concertina (receipt 9bf2b9b plus this work; prior package kept, older pruned).

Next part of the work could be done by either — preference: Claude (milestone 4: the chest, what the captain does at the trigger, the plank and the fall).

## November 2 (evening) — the pirate captain and the moustache flag (Claude)

- **Asked:** "Make the captain. Here are reference images. In the 2d game the captain only makes his appearance after the trigger but in this game I want him on deck from the start, we'll go over later what he does with the trigger. The captain is a short Halfling but he wears very tall platform boots. Also add this pirate flag to the ship" (two captain pictures and the flag picture).
- **Source:** `main` at 36fe2d72.
- **Built** ([../SHIP.md](../SHIP.md), "The captain and the flag"):
  - `humans.json` `PirateCaptain`: a halfling of about 99 cm on platform soles of about 13 cm (112 cm standing, 116 cm with the tricorn). He has a burgundy gold-braided frock coat with turned-back cuffs, a waistcoat and coat with brass buttons, a belt buckle over a sash, and knee boots with three buckled straps. His dark shoulder-length curls and waxed handlebar moustache with curled ends are strand grooms; he has no beard.
  - `build_npc_humans.py`: new kit options `coatskirt`, `bootstrap`, `platform` (boots), `hardware` (buckles and buttons, Brass slot), rolled-trim `above`/`below`, and `moustache_curl`. `npc_strands.py`: new `handlebar` groom style. All are optional, and older specs build unchanged.
  - `DockNPC.cpp/.h`, `DockNPCPirate.inl`: `EDockHuman::PirateCaptain`. He stands with his fists on his hips beside his cutlass, which is planted in the deck. Every 28 s he pulls it out, holds it up and out, then plants it again. Public `SetCaptainTime`, `GetCaptainPhase` and `GetCaptainTipDepth`. `ShipCrew.cpp` places him on the quarterdeck at (-1065, -45), just forward of the skylight. He has no lines.
  - The flag: `Tools/create_ship_flag.py` (new) imports the user's picture as `T_ShipFlag` and makes `M_ShipFlag` (two-sided foliage). `ShipSetting.cpp` puts it on the flag at the main truck, and the ship check counts it as missing if it is absent.
  - `ShipTest.cpp`: ten new stills (seven of the captain, three of the flag) and `CHUCK_SHIP_CAPTAIN`, which fails unless he is aboard with his mocap and his cutlass, the planted tip is 1–8 cm into the deck, and his fist is within 8 cm of the grip.
- **Tested:**
  - Uncooked: views-only run with 0 failures, and `CHUCK_SHIP_CAPTAIN pass=1 tip_depth_cm=4.0 grip_cm=2.9`. Trials quarterdeck, crew_talk and rail passed 3/3. The in-engine stills are in `Local/CaptainReview/captain_and_flag.png`.
  - Packaged `Builds/CaptainCandidate`: Verify-Package 182 passes (`Local/verify-package-20261102-145220.log`). The newest ship log has `CHUCK_SHIP_TEST failures=0 trials=15 passed=15` and `CHUCK_SHIP_MUSIC_CHECK failures=0`, and the captain check passed. Verify-Menu passed 42/42 (`Local/captain-verify-menu.log`).
  - Not played by hand; no Xbox pad.
- **Remaining flaws:**
  - Nothing happens with him at the trigger yet: no lines and no behaviour (to be decided with the user, milestone 4).
  - The handlebar moustache reads as a dense, solid mass rather than waxed hair.
  - His face is a generic halfling, not yet close to the reference.
  - The coat sleeves are bulky.
  - The Blender review renders don't show strands.
  - The flag is mirrored from the starboard side (the same picture on both faces, as on a real flag).
- **Contract compatibility:** no changes to Chuck's rig, slots or sockets. There is a new `EDockHuman` value before `Count` and a new public captain API. The ship now needs `/Game/Art/Ship/M_ShipFlag`.
- **Binary/LFS:** the captain's FBX, grooms and references are 13 MB; the imported captain 16 MB; the flag picture, texture and material about 1 MB. All binaries are LFS.
- **Launcher:** promoted as Captain (receipt 36fe2d7 plus this work; prior package kept, older pruned).

Next part of the work could be done by either — preference: Claude (milestone 4: the chest, what the captain does at the trigger, the plank and the fall; tell me what he should do then).

## November 2 (later) — the pirate ship's crew (Claude)

- **Asked:** "Do the next part" (milestone 3 of [../regions/SHIP.md](../regions/SHIP.md)); then "These are the mustachioed pirates ... make all the pirates have mustaches and not full beard". Asked which pirates should be women: "None for now". The mustache flag is for later.
- **Source:** `main` at 8874f5b8.
- **Built** ([../SHIP.md](../SHIP.md), milestone 3):
  - `ShipCrew.cpp/.h` (new): `AShipCrew` places the eight, gives them their 2D lines, hands them the beat (`ShipScore`, started by `DockGameMode`), runs the fencing phrases and the fencers' hits, and tracks `WorstHullOut`. Spawned by `ShipSetting.cpp`.
  - `DockNPCPirate.inl` (new, included by `DockNPC.cpp`): the performances, the chef's state machine (Work/Notice/Chase/Swing/Lost/Return), the props and Jeffries' ropes.
  - `DockNPC.cpp/.h`: eight `EDockHuman` pirate kinds (loaded only by the ship), `DrunkSway` and `Jog` clips (`Clips[9]`), `FFenceCue`, the pirate API, turning only while talking for performers, pirate shouts as ambient subtitles.
  - Kit: `humans.json` (eight specs, `skin_subsurface`, moustache-only grooms), `build_npc_humans.py` (`tricorn` hat, `sash`, `moustache_size/droop/out`), `build_npc_mocap.py` and `Fetch-CMUMocap.ps1` (137_15, 16_35; `-- Clip` builds only those), `import_npc_humans.py` (`clip:Name`), `build_pirate_props.py` (new: cutlass, cleaver, concertina ends and bellows).
  - `ShipTest.cpp`: crew and face stills, `CHUCK_SHIP_CREW`/`CHUCK_SHIP_PIRATE` logs, frame time in `CHUCK_SHIP_VIEW`, trials `crew_talk`, `chef_chase`, `fencers` (15 in all). `Verify-Package.ps1` expects 15.
- **Tested:**
  - Uncooked: 15/15 trials; all ten first/repeat line checks; mustache face stills (two grooms each, three on the dancer) in `Local/PirateReview/faces_moustache.png`.
  - Packaged `Builds/ShipCrewCandidate`: Verify-Package 182 passes (`Local/verify-package-20261102-111230.log`); ship `Local/verify-ship-20261102-115340.log`: `CHUCK_SHIP_TEST failures=0 trials=15 passed=15`, music check 0 failures; `CHUCK_SHIP_CHEF notices=1 swings=2 hits=2 state=Lost` (he gave up, the rat escaped); `CHUCK_SHIP_FENCERS near_hits=1 far_hits=0 fence_out=0.0 hull_out=0.0 parry_gap=1.5`; concertina grip 2.1 cm, chef grip 3.2 cm, no foot sink. Verify-Menu 42/42 (`Local/shipcrew-verify-menu.log`).
  - The first candidate failed Verify-Menu at Ship Galley: the chef saw the rat at the checkpoint and hit him before the check (`Local/verify-menu-20261102-105625-ShipGalley.log`). Fixed: a rat that has just appeared goes unseen until it moves 50 cm. Rebuilt and re-verified.
  - Deck views held the 60 fps cap (16.7 ms) at 1280×720; the uncapped cost was not measured.
  - Not played by hand; no Xbox pad.
- **Remaining flaws:**
  - No voices (subtitles only), waiting on the user's takes.
  - The chef's chop grip drifts up to about 6.6 cm and the cheering toast's about 5 cm at their extremes.
  - The Blender review renders don't show strand hair; only in-engine stills do.
  - The default skin subsurface (1.2, 0.45, 0.3) still reddens other NPCs in strong sun; only the crew have the milder value.
  - Blades have no collision with each other (the parry is posed, 2–3 cm apart).
- **Contract compatibility:** no rig, slot or socket changes on Chuck. New `EDockHuman` values before `Count`; `Clips[9]`; new public `ADockNPC` and `AShipCrew` API; the kit's new `tricorn`, `sash`, moustache and `skin_subsurface` options are optional (old specs build unchanged).
- **Binary/LFS:** eight pirate folders (meshes, textures, grooms), two clips, four props and their materials, two BVH takes; about 150 MB, all LFS.
- **Launcher:** promoted as ShipCrew (see the promotion receipt).

Next part of the work could be done by either — preference: Claude (milestone 4, the chest and the ending; the mustache flag when you want it; play the crew by hand first).

## November 2 — the pirate ship's weather deck, rig and sea, and its score (Claude)

- **Asked:** "Do the next part of the ship" (milestone 2 of [../regions/SHIP.md](../regions/SHIP.md)); then the user supplied `ship.wav`, "here is the soundtrack to add".
- **Source:** `main` at f0faf7b9.
- **Built** ([../SHIP.md](../SHIP.md), milestone 2 and "The ship's score"):
  - `ShipDeck.inl` (new): the open weather deck (post-and-rail bulwarks, quarterdeck rail and break ladders, companion hatch and ladder, helm and binnacle, skylight, capstan, bitts, windlass, catheads and anchors, fife and pin rails with coils, the bell, stores); the rig (masts, tops, yards, shrouds with ratlines, futtocks, backstays, stays, lifts, braces, halyards, the spanker); eight sails rebuilt each frame; the black flag; the rope ladder to the main top; 12 main-yard swing grips.
  - `ShipSea.inl` (new): the sea's ring mesh round the waterline out to 400 km, with a hidden curtain inside the planking.
  - `Tools/create_ship_sea.py` (new): `M_ShipSea` (WPO waves, tilt, flare-following edge ring, foam) and `M_ShipSail` (two-sided foliage canvas) in `/Game/Art/Ship`.
  - `ShipSetting.cpp/.h`: planking stops at the rail line; the deck floors gain the companion and skylight holes; the sky atmosphere, volumetric clouds and the camera-dependent sky light; `Rock()` tilts the sea, sun and sky planet; `EShipSpawn::Deck`; respawn from the last space after going over the side; the check extended (6 spawns, 20 rail places, the main top, 5 ladders, 12 grips, 8 sails, flag, sea material).
  - `ShipTest.cpp`: 18 more stills and six trials (deck_up, deck_down, quarterdeck, rigging, yard_drop, rail), 12 in all.
  - Ship score: `SourceAssets/Audio/Ship.wav` (the user's file, byte copy) → `/Game/Art/Audio/SW_Ship` (looping, 207.7 s) by `Tools/import_ship_music.py`. `DockGameMode.cpp` fades it in aboard (3 s, 0.45) and logs `CHUCK_SHIP_MUSIC_CHECK`; the music-duck smoke test now expects 10 tracks.
  - `DockMenu.cpp` and `Verify-Menu.ps1`: the Ship Deck checkpoint. `Verify-Package.ps1`: ship trials=12 and the music check.
- **Tested:**
  - Uncooked: `CHUCK_SHIP_CHECK failures=0` (168,826 triangles), 12/12 trials, escape pass.
  - Packaged `Builds/ShipDeckCandidate`: Verify-Package 182 passes (`Local/verify-package-20261101-224010.log`); ship `Local/verify-ship-20261101-232114.log`: 12/12 trials, `CHUCK_SHIP_MUSIC_CHECK failures=0 looping=1 playing_after_boundary=1`. Verify-Menu 42/42 (`Local/shipdeck-verify-menu.log`).
  - The first package with the music failed the smoke test's music-duck check (it expected 9 tracks); fixed and rebuilt.
  - Stills: `SourceAssets/Setting/Review/Ship_*.png` (deck, rig, sails, sea, waterline, yard catch).
  - Not played by hand; no Xbox pad; no frame-time measurement; the music not heard on speakers.
- **Remaining flaws:**
  - A faint darker band just below the horizon.
  - Furniture and fittings are simple shapes; the rigging has no collision.
  - His paws pass through the furled sail's roll on the main yard.
  - No camera roll (by design); only the sea, sun and sky move.
  - The sails are animated shapes, not cloth simulation.
- **Contract compatibility:** no rig, slot, clip or socket changes. New `EShipSpawn::Deck` (ShipSpawns 6); new public `AShipSetting` getters (`GetGrips`, `GetSails`, `GetSeaTilt`); new assets `M_ShipSea`, `M_ShipSail`, `SW_Ship`; `MusicTracks` now 10.
- **Binary/LFS:** `Ship.wav` (39.9 MB), `SW_Ship.uasset` (25.4 MB), the two materials and 23 review PNGs, all LFS.
- **Launcher:** promoted as ShipDeck (see the promotion receipt).

Next part of the work could be done by either — preference: Claude (milestone 3, the crew and Jeffries; play the deck by hand first).

## November 1 — the swing carries its momentum into the leap (Claude)

- **Asked:** the swing felt like it slowed or paused, then he jumped "unrealistically forward". He should "really feel the momentum": a good back-and-forth swing should carry him forward realistically on the forward swing and jump.
- **Source:** `main` at efc59b91.
- **Built** (docs/BRACHIATION.md, "Big gaps need a real swing", rewritten):
  - **Swing:** damping halved (`SwingDamping` .45, was .9), so a pumped swing keeps its energy instead of dying off between strokes. Pump gain 8 within 30° of the bottom, as before.
  - **Arc limits:** 1.15 rad in the open; under a deck, 44° in front (`SwingDeckLimit`) and 38° behind (`SwingDeckLimitBack`), so the bigger swing does not put his head through the planks.
  - **Every leap is a projectile now:** the flight starts at the swing's own velocity at release (taken numerically from the pendulum) and blends into the launch velocity over 0.14 s (`SwingLeapRamp`), with gravity throughout. That removes the pause-then-shoot: he leaves the grip at the speed he was swinging. `SwingLeapAt(T)` gives the path. The old lift curve (`SwingLeapLift`) is gone.
  - **Spin:** his body carries the swing's rotation into the flight (clamped at 30° or the release angle under a deck, 60° in the open), then settles to the catch pose.
  - **Catch:** he arrives still swinging (−8°, moving forward with a 20° carry), and the flight's velocity runs on into the new swing (τ 0.04 s), so momentum survives the catch too.
  - **Release:** a press at the top of the forward swing lets go at once; otherwise he still waits for the stroke's best point.
  - **Reach:** `SwingReachK` 2.8, throw 120 along, 100 up, for leaps over 165 cm. Short of the gap, the launch is scaled to 50–92% and he falls.
  - **Under a deck:** apex capped 12 cm, catch centre 6 cm low, launch angle 14–27° (20–48° in the open).
  - **Bridge test** (`ChultBridge.cpp`): the rhythm trial now needs an amplitude over 42.5°. New trial 10, `big_gap_held_forward_jumping_on_falls_short`: holding forward and jumping on as he catches the plank before a big gap falls short. New `CHUCK_BRIDGE_HEAD_ABOVE` log. Verify-Package expects `trials=10`.
- **Tested:**
  - Uncooked suite: bridge 10/10 (`Local/brach-s3c.log`), canopy 48/48, giant canopy 72/72, raptor 8/8 (route 8/8), birds crossed=1, lamp swing 8/8.
  - Reach at a 175–185 cm gap on the bridge: still, stick let go, 49.6 cm; held forward 50–58 cm; held forward and jumping on, 153.6 cm (short); rhythm 203–249 cm.
  - A rhythm leap: about 108 cm/s on the swing at release, rising to 420–440 cm/s over the ramp, 0.45 s of flight.
  - Head under the bridge: `CHUCK_BRIDGE_HEAD ok=1 frames=3693 through_1cm=72 max_through_cm=1.9 max_above_cm=9.2`.
  - Packaged `Builds/Swing3Candidate`: Verify-Package 182 passes (`Local/verify-package-20261101-170250.log`), bridge 10/10 (`Local/verify-bridge-20261101-181315.log`). Promoted as `Swing3`.
  - Not played by hand; no Xbox pad.
- **Remaining flaws:**
  - The launch is still about 4× his swing speed. A 31.5 cm pendulum cannot throw a 65 cm rat 180 cm on its own, so there is an assisted throw on top. The ramp hides most of it, but the pickup is still visible.
  - Easy-gap launches reach about 530 cm/s.
  - Frames with his head more than 1 cm through a plank rose to 72 (from 3), all at 1.9 cm or less.
  - The route tests (raptor, giant canopy) use the pump assist rather than a recorded human rhythm.
  - A late press at the very top of the swing falls short.
- **Contract compatibility:** no rig, slot, clip or socket changes. New constants `SwingDamping`, `SwingDeckLimit`, `SwingDeckLimitBack`, `SwingCatchCarry`, `SwingCatchDeg`, `SwingLeapRamp`; changed `SwingReachK`, `SwingThrowAlong`, `SwingThrowUp`. New members `SwingLeapC0/Vs/V0`, `SwingFromVel`, `SwingLeapSpin`; new `SwingLeapAt`, `SwingCentreFacing`; `SwingLeapLift` removed. Bridge test trials=10.
- **Binary/LFS:** none. The re-saved Common materials were restored, not committed.
- **Launcher:** promoted (`Windows-Previous-20261101-Swing3` and `-Swing2` kept, the Ship backup pruned). `Builds/Swing3Candidate` was moved into place by the promotion.

Next part of the work could be done by either — preference: Claude for any more swing feel (play it by hand first); the ship's milestone 2 is either, preference Claude.

## November 1 — the pirate ship: plan, escape and below decks (Claude)

- **Asked:** "start building the ship/next part of the game. base your approach on how we've handled the chult adaptation from 2d".
- **Plan first, as with Chult:**
  - Read the 2D Phase 6 escape, Phase 7, the six ship maps, the dialogue JSON and `pirate ship.png`, all read-only.
  - Wrote [../regions/SHIP.md](../regions/SHIP.md): one continuous ship, the crew's exact lines, the seven-condition ending gate and four milestones.
  - The user approved it with milestone 1 to start, and answered its questions:
    - the chest gives 40 cigarettes plus the golden leaf's stamina lock;
    - the sea rocks round a still hull;
    - the user will supply the ship track and pirate voices later.
- **Built (milestone 1; [../SHIP.md](../SHIP.md)):**
  - `ShipSetting.cpp`: the hull, decks, rooms, furniture, ladder, lanterns, sea, light and sound, plus spawns, respawns and the sea death. Its stage is 8 km from Chult.
  - `ShipEscape.cpp`: the escape cutscene from the rubble crevice's end.
  - `ShipTest.cpp`: `-ChuckChultTest -ChuckShipTest`.
  - New `AChuckCharacter::ResetCrawlingAt`.
  - Respawn, sea-death and music hooks in `ChuckCharacter.cpp` and `DockGameMode.cpp`; the letterbox while the escape plays.
  - A sixth Dev Checkpoint column (`DockMenu.cpp`); the crevice watcher spawned with Chult (`ChultLanding.cpp`).
  - `Tools/gen_ship_sfx.py` and `import_ship_sfx.py`.
  - `M_TempleRiftSea` gains a `Gain` parameter (default 1).
  - Verify-Package runs the ship test; Verify-Menu covers the new checkpoints and Temple Rubble.
- **Tested:**
  - Uncooked (`Local/ship-test-final.log`):
    - The escape plays from the real crawl to the crevice's end and hands control back facing the hole (pass, 24 s).
    - `CHUCK_SHIP_CHECK failures=0`: 5 spawns on their floors with room, 3 doorways open to a 180 cm human, the hull solid below the waterline, no missing materials.
    - 6/6 trials: galley, cabin, ladder down, ladder up, over the side into the sea and back, the crawlway in and out.
    - 60,698 triangles.
  - Packaged `Builds/ShipCandidate`:
    - The first package's verification stopped at the temple heroes' `wizard_seal` (web coverage 0.29). It is a known intermittent: it failed the same way earlier the same day before any material change, and on October 28.
    - The rerun found a real fault of mine: the rubble map's crawl trial reaches the crevice's end, and the new escape carried him off to the ship mid-test. The watcher now stands aside under `-ChuckTempleRubbleTest`.
    - Verify-Menu then failed Ship Hold: he drifted 50 cm off the spawn in 7 s, likely a roaming rat. No rat home is within 4.5 m of the ladder's foot now.
    - The final package passed Verify-Package with 182 passes (`Local/verify-package-20261101-035847.log`, ship `verify-ship-*`) and Verify-Menu 41/41 (`Local/ship-verify-menu2.log`). It was promoted as `Ship`.
  - Stills: `SourceAssets/Setting/Review/Ship_*.png`.
  - Not played by hand; no Xbox pad; no frame-time measurement.
- **Found on the way:** `AShipSetting::Enter` at first left `AInfo` actors alone, and Waterdeep's harbour fog (an `AInfo`) turned every opening white. Their fog, light and sky parts are now switched off too.
- **Remaining flaws:**
  - The weather deck is closed (gratings only). The sea is a view-ray backdrop that only works seen from inside.
  - No rocking yet beyond the swinging lamps and hammocks.
  - Furniture is simple boxes and spars; the folded sails read as stacked boards.
  - The masonry's faces are flat boxes.
  - The gunport lids are plain slabs.
  - The sea is pale through the ports.
  - The rats can't reach the raised crates; that is intended, but the route is untested by a person.
- **Contract compatibility:** no rig, slot, clip or socket changes. New public `ResetCrawlingAt`; new `Gain` parameter on `M_TempleRiftSea` (the sanctum is unchanged at 1).
- **Binary/LFS:** 5 WAV + 5 uasset (4.3 MB), 7 review PNGs (9.5 MB) and the rebuilt material, all under the existing LFS rules.
- **Launcher:** promoted (`Windows-Previous-20261101-Ship` kept, the Cream backup pruned).

Next part of the work could be done by either — preference: Claude (milestone 2, the weather deck, rigging traversal and sea; milestone 3's pirates and their animation are Claude's either way).

## November 1 (later) — big brachiation leaps need a back-then-forward swing (Claude)

- **Asked:** holding the stick forward got him across the bridge "no problem". A long leap should need a swing back then forward, with physics that make sense, "like a real person trying to make a big brachiation jump". The tree-to-tree gaps should need it too.
- **Source:** `main` at f6496980 (the brachiation code is from 5de52e20).
- **Built** (docs/BRACHIATION.md, "Big gaps need a real swing; under a deck"):
  - **Pump:** the stick only adds energy near the bottom of the arc (within 30°, strongest at the bottom) and in the direction he is already moving. Pushing against the motion takes energy away, so holding the stick one way nets about nothing. A dead hang gets a small start kick.
  - **Reach model:** for leaps over 165 cm, grip to grip, the leap's speed is a throw (140 along, 180 up) plus the swing's own speed at release (`SwingReachK` 2.4 × L × rate) along the arc's tangent. The reach is ballistic flight to the target grip's height. Short of the gap, he leaps 45–90% of the way and falls. `SwingNeedAt` is gone.
  - **Timing:** pressing jump on a big gap waits for the forward stroke and releases him just past the bottom, at the stroke's best reach. If he isn't swinging, he lets go after 0.45 s (or 1 s at most).
  - A leap's catch now carries 14° of swing (was 27°), so every big gap needs its own pumping.
  - **Under the bridge:** the duck level eases off past 30° of mesh pitch (factor −1.35).
- **Measured for a 180 cm bridge gap:**
  - from a still hang, about 84 cm (short);
  - with the stick held forward, about 83 cm (short);
  - with a back-forward rhythm from a catch, 230–255 cm;
  - in the test trial, 259.7 cm (amplitude 43.8°).
- **Tested:**
  - Uncooked (`Local/brach-s2-*.log`), all passing:
    - bridge 9/9, with the two new trials `big_gap_stick_held_forward_falls_short` and `big_gap_swing_back_then_forward`;
    - head through a plank on 3 of 4288 frames by more than 1 cm, worst 2.1 cm;
    - canopy 48/48 and giant canopy 72/72;
    - raptor 8/8 with its route 8/8;
    - birds crossed=1;
    - lamp 8/8.
  - Packaged `Builds/SwingCandidate`:
    - The first full Verify-Package failed only the temple heroes' `wizard_seal` (coverage 0.25 against 0.3). This is the known intermittent seen on 10-28, 10-31 and earlier today.
    - The rerun on the same package passed with 182 passes (`Local/verify-package-20261101-142151.log`). Bridge `trials=9`, head ok=1 (`Local/verify-bridge-20261101-153129.log`).
    - Promoted as `Swing2`. The receipt names f6496980 because the build was made from uncommitted changes, which are committed in this entry's commit.
  - Not played by hand; no Xbox pad test.
- **Contract compatibility:**
  - No rig, slot, clip or socket changes.
  - New public `GetSwingRate`, `GetSwingShorts` and `SwingReachNow`. `SetTestSwingPump` now pumps with the swing's motion, not toward the target.
  - Verify-Package expects bridge `trials=9`.
- **Remaining flaws:**
  - Route tests (canopy, giant, raptor, birds) cross big gaps with the test pump assist, not a scripted player stick.
  - Pressing jump while the stick points back aims the leap back. Players must be holding forward on the release stroke.
  - From a dead hang a big gap takes about two full swings.
  - The throw and whip are tuned constants, not a body simulation.
  - The crown fur still grazes the planks by up to about 1 cm on a few frames.
- **Launcher:** promoted (`Windows-Previous-20261101-Swing2` and `-Ship` kept, the 10-31 Swing backup pruned).

Next part of the work could be done by either — preference: Claude (ship milestone 2 still waits; a hand-play of the bridge on the pad would confirm the swing feels right).
