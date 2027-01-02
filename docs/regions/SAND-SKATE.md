# The desert: the sand skate (plan and record)

**Status: asked for by the user 2026-12-29, with a picture of the animal; built and promoted 2026-12-30 (SandSkate, 9cfdbf95); not yet played by hand.** A mount for the Collided Desert ([COLLIDED-DESERT.md](COLLIDED-DESERT.md)), as the great hare is for the Feywild.

## What the user asked for

> "desert mount: wakeboard sized sand skate which Chuck rides like a skateboard (standing skateboard stance but it self-propelled), I want it to work on snow and ice too, for suitable dunes Chuck should be able to do Tony hawk proskater n64 esque jumps as if it were a half pipe, I want it to feel fun and realistic physics. Similar to feywild mounts where F or jumping on it mounts the sand skate"

## The animal

A ray that swims through loose sand: about a metre from snout to the root of its tail, 86 cm across, its tail held up behind it like a sickle. Sand-coloured with brown patches, white beneath, thorns on its snout and down its tail, tattered fringes along its leading edges, gold eyes with a dark bar. A smooth raised back where he stands. Modelled for this game after the picture (the page it is from is a published book's sample, so it was not copied). `Tools/build_sand_skate.py`, `Tools/import_sand_skate.py`; no new downloads.

Unridden it lies half buried, glides a few metres now and then, and comes up out of the sand when he is near. Nine of them: six round the opening desert (near where he lands, the hub's pan, the mouth of its trough, the neck north, the cove and the ruins), one before the first tear (E1), two in the frozen world (E6).

## Controls

| Input | On the ground | In the air |
|---|---|---|
| F, or a jump at it | gets on; F again steps off | F: leaps off |
| Stick / WASD | steers (camera-relative); its wings drive it | left and right spin it |
| Run | faster | |
| Jump held | crouches: a little faster, and winds up the pop | |
| Jump let go | pops | |
| Roll | steps off | flips it (forward held: over the nose; otherwise backward) |
| Slash held | | grabs its edge |

No score, no words on screen beyond the "F   Ride" prompt.

## The physics

It is not a walking capsule. It is a point on the ground with a velocity (`ASandSkate`, SandSkate.cpp):

- gravity pulls it down whatever slope it is on; its wings push it along its nose; the ground drags on it (more the faster it goes);
- its edge grips sideways. A turn within that grip is a carve, which keeps most of its speed; past it, it skids and scrubs speed off. Sand grips most, snow a little less, ice hardly at all;
- it leaves the ground wherever the ground falls away faster than it would fall, and flies a true arc (980 cm/s2);
- landing on a slope that runs the way it is falling keeps its speed; landing on the flat keeps only what it had along the ground.

**The half pipe.** Popped while climbing a steep face, what would have carried it on over the crest carries it up instead: straight up, half round, and back down the same face just inside the lip, with nearly all its speed. That is the one liberty taken with the physics, the one the Tony Hawk games take. Not popped, it flies on over the crest. After it comes down, the camera swings round behind it, and the stick counts as if it already had, so holding forward keeps going forward.

**The trough.** The dunes all have one steep side, downwind, so one face could be ridden again and again but none faced another. The hub's south-east now has a blowout: a hollow the wind scours along its own way, 26 m from crest to crest and about 4.7 m deep, both inner sides at the angle sand rests at (`Desert::TroughZ`, DesertLayout.h). A skate lies at its west mouth. Wall to wall in the test: five airs in a row, 3.6 to 4.3 m over the lip.

**Coming off.** Landing in the middle of a flip, or hitting rock at speed, throws him: he tumbles and gets up, at no cost. A landing backward swings round by itself; one a little sideways straightens.

**Where it goes.** Loose sand, snow and ice. On rock, stone or other worlds' turf it only crawls. It turns away from torn edges and will not cross them, so the parkour between the pieces stays his.

## Second pass (2027-01-01, the user)

- **Fins and the ground:** where a fin dips in, the sand (or snow) heaps and shifts round it: a collar of grains that rises, runs back along the
  fin and slumps as it turns. On ice and on anything hard the fins are held clear of the ground.
- **Twenty-three of them:** one or more wherever a new stretch of sand begins, such as beyond the piece of city street. None waits in the snow:
  they lie in the last sand before it, to be ridden in.
- **The half pipe and the great jump (E3):** the stones, the cap bounce and the rock stack over the Feywild canyon are gone. Beside the Feywild
  land the sand is a half pipe, 335 cm of ramp at its end. Crouching (Space held) on the way down and letting go at the lip adds speed each time;
  in time with the slope it adds more. Fast enough, the ramp carries him over the Astral canyon; without pumping it does not.

## Checks

`-ChuckChultTest -ChuckSkateTest` (SandSkateTest.cpp), the `skate` step of `Tools/Verify-Package.ps1`: F and a jump mount it, cruise, run, carve, a spin, a grab, a flip, the arrival dune's face three times, the trough wall to wall, a crest, three edges it must not cross, a flip landed late, snow, ice, stepping off, all nine home after a reset. Its stills go to `Saved/Screenshots/.../Skate`.

`StandZ` in SandSkate.h must match `stand_z_cm` in `SourceAssets/Enemies/Desert/Skate/skate.json`.
