# Desert overnight run (2026-12-16 night): plan and resume notes

The user, going to bed after the cabin rework: "when you're ready, do considerably more work on the desert, account for possible
session usage limits pausing work". A session that finds this file part done picks up at the first unchecked step and keeps the
progress notes current. Rules as ever (CLAUDE.md, AGENTS.md, COLLIDED-DESERT.md "Rules for this region"): one heavy Unreal/Blender
process at a time; no source edits while a package *compiles* (editing during its verify phase is fine, building is not); commit with
an explicit file list (never `Content/Common/Materials/M_*.uasset`, the Feywild jpgs, `SourceAssets/Props/Feywild/Satyr/Source/`,
`SourceAssets/Audio/SFX/City/Source/`, `SourceAssets/Props/City/Textures/*`, `docs/cabin/`, the people's photos); run
`git checkout -- Unreal/Chuck3D/Content/Characters/Heroes/Fabrics Unreal/Chuck3D/Content/Characters/Heroes/Textures` first; promote
only from a log with `CHUCK_PACKAGE_VERIFIED_ALL`. No NPC lines, no music (the user supplies them); CC0 sounds only; no downloads.

Helpers (not in Git): `Local/run-desert.ps1` (`build`, `assets [only]`, `test <tag>`), packaging `Local/run-1214-cabin-package.ps1`
(copy it and change the candidate name/log).

Direction: COLLIDED-DESERT.md build order step 2, "the four opening areas", after the 2D game's PHASE-13.md sections 4-6 and its
maps `chuck/chuck/assets/maps/desert_orc_camp.txt`, `desert_oasis.txt`, `desert_undead_ruins.txt` (read-only):
- **Orc camp (north canyon):** tents (three 'ꟈꟃꟈ' rows), three scorched rings each round a burnt-out fire pit, the Waterdeep
  pantry's scratchable sacks (about ten), orcs (about eight) on the skeleton logic: human-sized, a little faster than zombies, more
  scratches to put down. Cliffs north and west.
- **Oasis (west cove):** a pool ringed by turf, palms on turf and sand casting shade, scratchable cigarette grass, no enemies; the
  south is an Astral edge.
- **Undead ruins (south pan):** one building, not rubble: standing and broken walls round rooms and a big courtyard, four great
  pillars, the one whole gate arch he walks under, standing/fallen columns and spilled blocks outside, the chest near the middle in
  the courtyard (the captain's chest's look), patrolling skeletons (about twelve). West and south are Astral.
- **The look still owed from slice 1:** butte silhouettes (talus slopes, benches, fins, an arch, hoodoos).

## Progress notes (keep current)

- 21:30: cabin rework committed (13e36171) and packaging as `Builds/CabinCandidate` (log `Local/sc-cabin-package.log`); in its
  verify phase. Promote it (label CabinRework) before building the desert's next package.

## Steps

- [x] 0. Promote the cabin package (CabinRework) when it verifies; on a failure, read the verify log's FAIL lines, fix or rerun with
      `-RetryFailed`. Fill the cabin handoff entry's package line.
- [x] 1. Orcs: `Tools/build_desert_creatures.py` (SK_Orc on the temple rig, SDF like the redcap), its import, `ATempleSkeleton` Kind 4
      (desert frame, speed/health, sounds), stills.
- [x] 2. Orc camp: `DesertCamp.cpp` (tents, fire pits, scorched ground, sacks, racks, bones), orc posts with leashes in the canyon.
- [x] 3. Oasis: pool, turf, palms, reeds, cigarette grass, the Astral edge's look.
- [x] 4. Ruins: the building, pillars, arch, columns, the chest, skeleton patrols (Kind 5: the temple skeleton's body in the desert).
- [x] 5. Buttes: silhouettes (benches, fins, hoodoos, an arch) without breaking the sightline audit.
- [x] 6. `DesertTest.cpp`: camp/oasis/ruins checks (orcs chase and are put down, sacks/grass shred, chest opens, skeletons patrol,
      audit still 0), stills; Verify-Package `desert` pattern widened.
- [x] 7. Docs (COLLIDED-DESERT.md slice 2 notes, HANDOFF.md, agent handoff, memory desert-plan), commit, push.
- [x] 8. Package `Builds/DesertAreasCandidate`, verify, promote as DesertAreas.
- [ ] 9. If time remains: slice 3 (E1-E3) begins only after 8, one stage at a time, each committed.

- 22:35: source written, not built (package still verifying): DesertAreas.cpp (BuildScrub, BuildArch, BuildCamp, BuildOasis,
  BuildRuinHouse, SpawnLife), DesertSetting.h/.cpp steps + counters + SpawnLife in Wake, mesa Forms (talus apron, tiered, hoodoos),
  DesertTest phase 5 (areas checks) + stills 40-49b, Verify-Package desert pattern widened. Next: after the package, Blender orc,
  import, materials, editor build, `Local/run-desert.ps1 test areas1`.
- 22:45: step 0 done: CabinRework verified and promoted (56c78ec), candidate removed.
- 01:10: steps 1-7 done (editor test failures=0, `Local/desert-test-areas3.log`), committed; next: step 8 package.
- 01:15: step 8 started: `Local/run-desert-areas-package.ps1` (background), log `Local/sc-desert-areas-package.log`. If cut off: check that log for CHUCK_PACKAGE_VERIFIED_ALL, then promote `Builds\DesertAreasCandidate\Windows` as DesertAreas; on failure rerun Verify-Package with -RetryFailed.
- 01:20: step 8 done: verified 72/72 first pass, promoted DesertAreas (receipt a7fc71b), candidate removed. Next: step 9 (slice 3, E1).
- 04:50: step 9, E1 written and built, not yet passing: `Tools/make_desert_east_data.py` -> `DesertEastData.h` (E1 mask), `DesertEast.cpp`
  (tear field, E1 floor, torn crusts + ledge, Astral sea, two-piece road slab with lamps/hydrant/car/pipe, ruins, scrub, slab-only
  rain), `DesertLayout.h` (EastWays bend, E1In/EastWalk, SandZ blend + tear brink, marks, spot DesertE1), `DesertSetting.cpp` (gone
  mesas Form -1, E1 rim/fill/outcrops appended, deep butte feet over the tear, 12 sand chunks east, sand holes, far desert sunk,
  BuildEast1 step, rain tick), `DesertTest.cpp` phase 6 (built, walk over the slab, rain, tear fall) + stills 60-69c, Verify-Package
  desert pattern. Testing `Local/run-desert.ps1 test e1a`. If cut off: rerun that, fix failures, then commit E1 and package.
- 06:10: E1 passing (editor `Local/desert-test-e1i.log` failures=0, audit 0 seen after e1a-e1h fixes), committed; next: package
  as DesertE1 (`Local/run-desert-e1-package.ps1`), then E2.
- 06:20: stopping after the E1 package (weekly usage 73%, to keep the user's week). **E2 next session:** add 'E2' to
  `Tools/make_desert_east_data.py` STAGES (desert_east_2.txt, its column 0 at E1's east border X = 23200 + 67*225 = 38275, entry rows'
  middle at Y 1800), open E1's east rim the way the bend was opened (old mesas on E2's ground Form -1, append E2's rim after E1's,
  keep the east rim tall, rerun the audit), then the Chult wedge from the Chult kit (ChultCanopy trees, the stream, snakes), the road
  debris, the scattered Astral scars (Tear() per stage), test phase 7 and stills.
- 06:10-14:10: the E1 package verified (72 steps, none retried) and promoted as DesertE1; candidate removed. Next: E2 as above.

- 12-17 evening: E2 built (jungle wedge, 40 m east of E1 behind a rock band, 60 m gate canyon at Y 1800); editor test failures=0, audit 0. Next: E3, then package.

## 2026-12-19 overnight: E3 (the Feywild mass)

The user, going to bed: "continue working when you're able to". The look pass is promoted (DesertLookPass, f195c923).
Plan, one step at a time, each committed:
- [x] 1. `Tools/make_desert_east_data.py`: add E3 (desert_east_3.txt, 76x56) east of E2 behind a rock band with a gate canyon,
      points for its Feywild trees/shrubs/mushrooms/redcaps/pollen/ruins.
- [x] 2. `DesertLayout.h`: E3In/E3Walk, gate, EastWalk, E3Tile, Feywild amount; spot DesertE3 "Desert Feywild Mass".
- [x] 3. `DesertEast.cpp` BuildEast3: Feywild ground (M_FeyGround-like), growth, glow pools, grove trees, shrubs, mushrooms,
      pollen (FeySpores), redcaps (skeleton Kind 3, desert frame, leashed), the map's Astral scars, ruins, dunes; the plan's
      parkour: sod islands on roots over a scar, a mushroom bounce onto a mesa top. E2's east rim opened like E1's.
- [x] 4. `DesertTest.cpp` phase 8 (built, cross, islands, bounce, scar fall), stills 80-89; Verify desert pattern; audit 0.
- [ ] 5. Docs, commit, push; package `Local/run-desert-e3-package.ps1`, verify, promote as DesertE3.
If cut off: read the log lines below, rerun `Local/run-desert.ps1 test <tag>`, fix, continue the list.

- 12-19 05:40-06:35: E3 built and tested in the editor (e3a: the whole crossing on the first run, 2 failures = too few oaks and
  the scar-fall respawn ahead of him; e3b: a lumpier butte top let the bounce carry him past it; e3c: failures=0, audit 0).
  Rift moved to X 74675 (clear of the map's glow pools). Respawn on the road east now = last checkpoint behind him. Committed
  c662556d; package `Local/run-desert-e3-package.ps1` started 06:40 -> Builds/DesertE3Candidate, log Local/sc-desert-e3-package.log.
  If cut off: check that log for CHUCK_PACKAGE_VERIFIED_ALL, then promote as DesertE3 (Tools/Promote-Build.ps1), remove the candidate.
