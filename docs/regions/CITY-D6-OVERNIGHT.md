# D6 overnight run (2026-12-13): plan and resume notes

The user, going to bed after slice 2 was started: "please do several slices with a plan for resuming if usage limits hit".
A session that finds this file part done picks up at the first unchecked step. Rules as ever (CLAUDE.md, AGENTS.md): one
heavy Unreal/Blender process at a time; commit with an explicit file list (never `Content/Common/Materials/M_*.uasset`,
the Feywild jpgs, `SourceAssets/Props/Feywild/Satyr/Source/`, `SourceAssets/Audio/SFX/City/Source/`, the
`SourceAssets/Props/City/Textures/*` downloads); run `git checkout -- Unreal/Chuck3D/Content/Characters/Heroes/Fabrics
Unreal/Chuck3D/Content/Characters/Heroes/Textures` first; promote only from a log with `CHUCK_PACKAGE_VERIFIED_ALL`.
Helper script (not in Git): `Local/run-1208-city.ps1` (modes `build`, `carnage <tag>`, `raptor <tag>`, `leap <tag>`,
`sfx <glob>`), packaging `Local/run-1208-city-package.ps1` (edit the candidate name).

Direction (the 2D game's `docs/development/PHASE-11.md` sections 12-14 and CITY.md "D6"): the massive dinosaur over one
prone businessman is a spectacle to avoid, not a boss, restrained (no gore); police are stationary ranged hazards with a
readable tell and avoidable bullets that cost Sanity and are blocked by geometry, firing toward the dinosaurs; one spins
while firing (the Beholder fight's archer's language); D6 plays the Beholder fight music; the way out is a ragged tear
where the worlds grind together (no ring, frame, runes or glow), the Douglas fir forest seen through it. The forest region
has no approved plan: the tear's far side stays a placeholder until the user approves one. No new NPC lines.

## Progress notes (keep current)

- 04:20: the slice 2 package failed smoke twice (the smith never struck): the panic member `DownTime` shadowed the smith's
  constant in DockNPC.cpp; renamed `FellTime`. That package is dropped; slices 2-4 are packaged together.
- 04:45: slices 3a, 3b and 4 built, compiled and trialled in the editor: carnage s3e failures=0 (see the handoff's top entry).
  Docs updated. Next: commit + push slices 2-4, then package `Builds/D6CarnageCandidate`, verify, promote as D6Carnage.
- 04:50: committed and pushed as 177cfdee; package running (`Local/run-1208-city-package.ps1` -> `Builds/D6CarnageCandidate`,
  log `Local/sc-d6carnage-package.log`, ~3 h). Promote with `Tools/Promote-Build.ps1 -Candidate
  'C:\GameDev\CHUCK-3D\Builds\D6CarnageCandidate\Windows' -Label D6Carnage -VerificationLog <verify log>`.
- If the package fails: read the verify log's `CHUCK_TEST FAIL` lines, fix, rebuild, re-run with `-RetryFailed`
  (see memory verify-steps), then promote; fill PACKAGE_RESULT in the handoff entry.

## Steps

- [x] Slice 2, the raptor attack (`CityCarnage.cpp`, panic NPCs, CC0 screams). Editor trial passed (`Local/city-1213-carnage-c4.log`).
- [x] (dropped: smoke failed; packaged with 3-4) Slice 2 package `Builds/RaptorCarnageCandidate` verified, promoted as RaptorCarnage, PACKAGE_RESULT filled in the
      handoff's top entry, candidate removed, committed and pushed (files: CityCarnage.h/.cpp, DockNPCPanic.inl, DockNPC.h/.cpp,
      ChultRaptor.h/.cpp, CitySetting.h/.cpp, CityTest.cpp, ChultLanding.cpp, Tools/Verify-Package.ps1,
      Tools/Fetch-CityScreams.ps1, Tools/build_city_scream_sfx.py, Tools/import_city_traffic_sfx.py,
      SourceAssets/Audio/SFX/City/SFX_Scream*.wav + SFX_CrowdPanicLoop_*.wav, Content/Art/Audio/SFX/SFX_Scream*.uasset +
      SFX_CrowdPanicLoop_*.uasset, the docs, this file).
- [x] Slice 3a: the massive dinosaur's feeding tableau over a prone businessman (reuse `AChultTRex` if it can stand and
      feed in place), well off the trike line; D6 plays the Beholder fight's music while he is in D6.
- [x] Slice 3b: police: stationary officers (the businessman kit in navy, a cap, a pistol held two-handed), a tell (aim,
      muzzle flash), avoidable bullets that cost Sanity and stop at geometry, firing at the raptors and the dinosaur and at
      Chuck when he is in their line; one spins while firing. Nothing unavoidable at the D6 spot or the landing roof.
- [x] Slice 3 trial(s), stills, docs, commit and push (editor-verified); package at the end of the night.
- [x] Slice 4: the tear: street and jungle torn and folded at its rim, chunks turning in it, the forest beyond, uneven light
      and wind; the far side a placeholder (no region yet).
- [x] Final package of everything built, verify, promote, push, report to the user.
- 12:43 UTC: package verified (68 steps, 0 failed; cityTour/swing passed on retry) and promoted as D6Carnage. Run complete.
