# Handoff — CHUCK 3D full game

Started 2026-10-12, when the Waterdeep prototype was declared done. Newest entries first. Keep entries short: what changed, what actually ran, the evidence, the remaining flaws, and launcher status. Per-agent detail goes in `agent-handoffs/`. The prototype log (2026-09-24 to 2026-10-12) is [archive/HANDOFF-PROTOTYPE.md](archive/HANDOFF-PROTOTYPE.md); the dated October entries are in [archive/HANDOFF-2026-10.md](archive/HANDOFF-2026-10.md).

## Current state

- **January 2, 2027, Claude, launcher = GreatJump (717ded72).** Sand skates push the sand and snow aside and ride on top of ice; more of
  them about the desert; the mushroom crossing replaced by a half pipe and a great jump over the canyon; a lone raven; the deafening
  wind after many deaths fixed; help text Off / Essential / Full; better cars. Also a lost tiefling at the dead end of Chult's road, legs in
  the wizard's robe, and real swords for the knights. Package: all 86 steps (new: `skate`, `raven`, `tips`, `tiefling` among them), no retries.
  Menu: all 54 points, PhlegGorge too this time. Judged from stills and tests: not played by hand, sounds not listened to.
  Waiting on the user: the tiefling's lines, Dougmond's line. Details in `docs/agent-handoffs/CLAUDE.md`.
- **January 1, 2027 (day), Claude, Homeward (2c6e93a5).** The cutscene after the last fight is remade (about 82 s, cut to the
  arrival track): the real worlds heal in films shot in the game, without Chuck; between them he flies through an astral vortex; only the
  castle and the frost are still seen coming together, with no bell. Package: all 83 steps, no retries; all nine films play in it. Menu: 53
  of 54 points; PhlegGorge fails as before. Judged from stills only: not watched in motion or played by hand, sounds not listened to.
  Waiting on the user: Dougmond's line. Details in `docs/agent-handoffs/CLAUDE.md`; design in `docs/regions/COLLIDED-DESERT.md`.
- **January 1, 2027, Claude, DragonVoice (7aa8db77).** The user's seven recordings: the cabin's four light Entities (subtitles
  unchanged), the dwarf's new voice with a return line, the alchemist's return line. The Entities no longer put their hands into their
  heads nor their legs into the seats. The red dragon of the last fight has sounds of its own (CC0). Package: all 83 steps;
  `sound-Waterdeep` (eight rat, zombie and anvil sounds from wanderers; that code is untouched) and `feyLife` passed on a retry. Menu: 53 of
  54 points; PhlegGorge fails as before. Not played by hand, sounds not listened to. Waiting on the user: Dougmond's line. Details in
  `docs/agent-handoffs/CLAUDE.md`.
- **December 31 (evening), Claude, MerchantsWard (bb3d4a12).** The user's 18 recordings: the "Ah, a rat!" lines in the city and
  at the Phlegethos bus stop, and the townsfolk of the return. Lips mended on all 47 people: they had never been split properly (the
  centaur's were sealed). Also in this build (439c2c36): the district is the Merchants' Ward, and quieter; Chuck's free hand in his pocket;
  Zephyros' hands and beard; closed gables across the water; the alley guard; a tricycle by the day city's manhole; a plainer sluice
  terminal. Package: all 83 steps, no retries. Menu: 53 of 54 points; PhlegGorge fails as before. Not played by hand, sounds not listened
  to. Waiting on the user: Dougmond's line. Details in `docs/agent-handoffs/CLAUDE.md`.
- **December 31, Claude, TitleLean (c56843e3).** The centaur trio gesture with their lines (the gnome points left on "LEFT").
  The start screen is Chuck leaning and smoking on a wall of the region last saved in, at 118 of 146 checkpoints; at the rest he stands and
  smokes. Music comes back on starts within Chult, the ship and Phlegethos. Also in this build (e9d2ef95): the squiggly body, griffons and
  the vortex quiet while Zephyros talks, a sparking terminal at the first sluice gate, the skate's back arm, the drifting pieces' tops,
  Chuck down on the ground in the Feywild arrival. Package: all 83 steps (new: `body`, `title`). `desertTrio` passed on a retry (first
  time: the test's Chuck was not where the dragon's fire fell). `cityThrow` failed twice only because the check's pattern lacked the new
  `wind=` field; pattern corrected, step passed with `-CompleteFrom`. Menu: 53 of 54 points; PhlegGorge fails as before (a devil's spines
  push him off the spot). Not played by hand, sounds not listened to. Details in `docs/agent-handoffs/CLAUDE.md`.
- **December 30 (evening), Claude, WardVoices (a2934354).** The river to the Feywild recut to the user's arrival track, with a
  crawl ashore; Bobert's return lines, the second when all three chests were opened; a golden carton in the hag's chest and new pumpkins;
  skirts and lips closing the desert's joins; an orc weapon stroke; sounds in the merchants' ward; the trio's last fight voiced with the
  user's 30 recordings, the blast waiting for the last. Package: all 81 steps (new: `desertOrc`, `desertGaps`), `hero` and `feyLife` on a
  retry. Not played by hand, sounds not listened to. Waiting on the user: the district's name, Dougmond's and the townsfolk's lines.
  Details and flaws in `docs/agent-handoffs/CLAUDE.md`.
- **December 30, Claude, SandSkate (9cfdbf95).** The desert has a mount: a sand skate Chuck rides standing, on sand, snow and
  ice, with half-pipe jumps on steep dune faces. The opening desert's south-east has a new trough to ride wall to wall. Also in this build
  (38e13032): one slow ship at a time off Waterdeep, on the return only; dusk at the start again; the centaur trio's and Zephyros' recorded
  lines, with the lore scene ending in the hover and overarm throw. Package: all 79 steps (new: `skate`), `feyLife` on a retry. Not played
  by hand, sounds not listened to. Details and flaws in `docs/agent-handoffs/CLAUDE.md`; design in `docs/regions/SAND-SKATE.md`.
- **December 28 (day), Claude, launcher = WaterdeepReturn (b27cde40).** Waterdeep reworked (stone, plaster, roofs, sea, distance) and region
  14 built: the return is at midday with the sewer grate shut, a ship at the big pier, more people and the plaza's gate open on a new ward
  (working name Castle Ward) made to be climbed. Talking to Bobert in its alley rolls the credits; play goes on after them. Package: all 77
  steps (new: `ward`, `wardshut`, `credits`), no retries. Not played by hand, sounds not listened to. Waiting on the user: the district's
  name and all new lines. Details and flaws in `docs/agent-handoffs/CLAUDE.md`; design in `docs/regions/WATERDEEP-RETURN.md`.
- **December 28, Claude, launcher = IdleSmoke (58fa3f78).** After 20 s without input Chuck takes the cigarette from his mouth, holds it
  and smokes; with a wall close by he turns, backs up and leans on it. Any move or hit ends it. Also a small level change in Phlegethos:
  the lava lake's landing pillar after the slab run is 8 cm wider and 17 cm nearer. Package: all 74 steps (new: `idle`), no retries. Not
  played by hand. Details and flaws in `docs/agent-handoffs/CLAUDE.md`.
- **December 27, Claude, launcher = DesertMended (3819041a).** The user's desert fix list: ship timbers no longer shimmer, the docks'
  barrels, solid large mushrooms and catapult, knights' swords clear of their bodies, a landed kick floors Chuck and the knight runs him
  through, rebuilt orcs (half with axes), and the return to Waterdeep at 80 s with nine worlds mending. Also fixed: turning on the spot slid
  Chuck off a drifting piece in E8. Package: all 73 steps passed without a retry. Not played by hand, sounds not listened to. Flaws are in
  `docs/agent-handoffs/CLAUDE.md`. Open in the desert: the trio's voice lines, from the user.
- **December 25 (night), Claude, launcher = DesertBlast (d4164df6).** Slice 8, the last of the desert: the blast ends the trio's fight,
  Chuck flies between the nine worlds as they leave one by one, and he comes home to the docks, loaded afresh, at the pier's end. The
  user's trio track now loops through the arena (it had been imported since December 17 with nothing playing it). Package: all 73 steps
  passed without a retry. An earlier package (3d534af9) failed `smoke` only because the check expected 30 music tracks and there are now
  31; `run` and `motion-ShipArrival` needed a retry in that one. Not played by hand, sounds not listened to. Flaws are in
  `docs/agent-handoffs/CLAUDE.md`. All eight slices of `docs/regions/COLLIDED-DESERT.md` are built; phase 14 needs its own approved plan.
- **December 25 (day), Claude, launcher = DesertTrio (ba14d30a).** The trio's arena on the far shore: a floor of nine worlds, the orc
  horde, archers and a catapult, the red dragon's three passes, the rift and the churn, all on one clock. The story beats are silent
  placeholders until the user's voice lines arrive. Also fixed: a long frame on arrival could fling Chuck 20-150 m across the dunes
  (since about December 23, so probably in DesertIsles too). Full editor desert test 0 failures at 50 fps. Package: all 73 steps passed,
  `hero` (the wizard's seal) and `feyLife` (the maze mound brushed a hedge) on a retry; both had failed at random in earlier builds too.
  Not played by hand, sounds not listened to. Flaws are in `docs/agent-handoffs/CLAUDE.md`. Next in the desert: slice 8, the blast and the
  return flight.
- **December 25, Claude, launcher = DesertIsles (e1c06475).** E8, the archipelago over the Astral Sea: ten islands, causeways, seven
  pieces adrift, a wind column and the golden-leaf leap to the last shore. Editor desert test 0 failures at 50 fps. Package: all 72 steps
  passed without a retry. Not played by hand. Flaws are in `docs/agent-handoffs/CLAUDE.md`. Next in the desert: the trio's arena
  (`docs/regions/COLLIDED-DESERT.md`).
- **December 24 (night), Claude, launcher = DesertNine (c691046c).** E7, the nine worlds, and the second sand set. Editor desert test 0
  failures. Package: 71 of 72 steps passed (`phleg` on a retry); `desert` failed only because the check expected exactly 6 redcaps on the
  ground and E7 adds a seventh. The check now expects 7/7 and the step was rerun on the same build with `-CompleteFrom`: passed.
  Not played by hand. Flaws are in `docs/agent-handoffs/CLAUDE.md`. Open: `phleg` keeps needing retries (18 so far) and should be fixed at
  its source. Next in the desert: E8, the archipelago (`docs/regions/COLLIDED-DESERT.md`).
- **December 24 (afternoon), launcher = DesertDragon2.** The blue dragon build with the every-frame log warning fixed (code of 90c2f309;
  the receipt names 506397b5, a docs-only commit after it). All 72 steps passed without retries; the desert log is 0.3 MB with no loop
  warnings. Sand ideas dropped by the user: sand on Chuck, heat shimmer and mirages, dust devils, animal tracks and scarabs. New desert work
  waits for the user's word (second sand set or E7).
- **December 24, Claude, DesertDragon promoted (9d9a2e4d).** The knights walk like people and have recorded sounds; the ship is a
  broken wreck; E6, the frozen world, with its ice slide, seracs, snowfall, and the blue dragon whose lightning runs one marked lane
  down the frozen pool (ridges of ice shelter him). Package: all 72 steps passed, `cityCarnage` and `smoke` on a retry.
  Known fault in it: a warning written to the log every frame in the desert (about 1 MB a minute; play is not affected). Fixed in
  DesertDragon2 (the desert no longer waits for Chuck's tick; `Verify-Package.ps1` now fails on such a loop). Not played by hand, sounds not listened to. Next in the desert: E7.
- **December 23 (evening), launcher = DesertCastle:** the knights' area is a woodland castle fused into the desert (wood, mossy stone, slate
  roofs, banners with a sword dyed into the cloth, knights on the city people's walk); the oil slick marks every other world's edge
  in the desert (E1-E5); wind moves Chuck's jacket, fur and ears there; footfalls differ by surface. See
  `docs/agent-handoffs/CLAUDE.md`. Next in the desert: E6, the frozen world (`docs/regions/COLLIDED-DESERT.md`).
- **December 23, Claude, DesertSand promoted.** Collided Desert E5 (the courtyard: walls, knights on rounds, banners, the Hell
  slab, the ship's spar and sail over the tear) and the first set of sand ideas (paws sink, a lasting trail that fills in, quartz
  sparkle, ripple shadows, slipface sloughing). Editor desert test 0 failures; package verified all 72 steps without retries.
  See agent-handoffs/CLAUDE.md and regions/DESERT-SAND-IDEAS.md.
- **December 22, Codex, DesertE4 promoted.** Launcher checked at cfd698ae. Three lava crossings, four devils
  and checkpoint recovery passed in editor and package. All 72 checks passed without retries. E5 courtyard next.
  See [pickup notes](agent-handoffs/CODEX.md) before building.

- **December 22, Codex, DesertCamp.** Eased the north camp dune, rounded large fallen slabs and aligned low gusts
  with the ground. Editor and packaged desert tests passed. All 72 steps passed after citySewerRun retried.
  Promoted 893c16b5 and checked launcher. See [review and pickup notes](agent-handoffs/CODEX.md).

- **Desert surface pass (December 21–22, Codex).** New sand and rock materials, travelling gusts and haze.
  Editor and packaged desert passed. All 72 Windows steps passed after one smoke retry. Promoted DesertSurface
  (cd2eace1) and checked launcher. See [pickup notes for Claude](agent-handoffs/CODEX.md) for logs and remaining review.

- **Scope:** [PROJECT-BRIEF.md](PROJECT-BRIEF.md). Waterdeep is done ([regions/WATERDEEP.md](regions/WATERDEEP.md)). The user authorized Chult's landing, canopy grove, adjacent parkour ruins and October 14 northeast forest/stream and October 15 far-bank river extensions; later encounter/region milestones remain proposed ([regions/CHULT.md](regions/CHULT.md)). Partial western/southern boundary cliffs are built ([CHULT-CLIFFS.md](CHULT-CLIFFS.md)); the northeast canyon is verified ([CHULT-CANYON.md](CHULT-CANYON.md)) and its broken rope bridge is crossed by brachiation ([CHULT-BRIDGE.md](CHULT-BRIDGE.md)).
- **Playing and building:** [PLAYING.md](PLAYING.md). The launcher is `Launch-Chuck.cmd`.
- **Desert terrain (December 21, Codex):** 5f88728b gives the mesas projecting shelves and broken crowns, groups tilted slabs
  and chips around the basin edges and curves the dune crests. Editor desert test passed all four routes and E1–E3 with
  zero sightline leaks. All 72 Windows checks passed without retries. Promoted as DesertErosion and launcher checked.
  No manual playthrough. See agent-handoffs/CODEX.md.
- **Desert look pass 2 (December 20, Claude):** warm ochre sand with iron-red drifts and lee/windward shading, a higher warmer
  sun, notched cliff rims, varied steps, bays and buttresses on the mesas, rain-cut runnels on the rock; a stills-only desert test
  mode. Editor desert test 0 failures, audit seen=0; package verified (72 steps, feyLife on its retry) and promoted as DesertLook2
  (2357afb). Not played by hand. See agent-handoffs/CLAUDE.md.
- **Overpass route, far windows, desert look pass (December 18-19, Claude):** past the broken overpass a parkour way through the
  broken interchange, a stopped train on a railway viaduct, a rail walk and a fallen tower down to the collided street (D6); the far
  towers' speckled windows fixed; the journey's track fades into the desert's on arrival; the desert's photo-textured sand and rock,
  finned cliffs and boulders, warmer light, oasis turf, and sand in motion (step dust, prints, sounds, slide spray, wind-blown sand).
  Editor tests 0 failures; package verified (72 steps) and promoted as DesertLookPass. See agent-handoffs/CLAUDE.md.
- **Desert music and arrival (December 17 afternoon, Claude):** the user's arrival, desert and trio tracks imported; through the
  portal a ~10 s scene (a vortex of light, then out of the desert sky onto the dune) to the arrival track, which plays on before the
  desert track loops; two Entities' beards removed and the couch sitters lean back. Editor cabin test 0 failures; not packaged.
- **Collided Desert E2 (December 17 evening, Claude):** the jungle wedge 40 m east of E1 through a gate canyon: Chult floor, trees,
  ferns, a stream, 8 snakes, road slabs, small scars (fall = death, back at "Desert Jungle Wedge"). Editor test 0 failures, audit 0;
  package verified (72 steps) and promoted as DesertE2, with the music, arrival scene and couch changes. See agent-handoffs/CLAUDE.md.
- **Collided Desert E1 (December 17 morning, Claude):** past a blind bend after the slot canyon, the first tear: an Astral tear with torn
  earth edges, the two-piece road slab over it (lamps, hydrant, parked car, rain on it only), ruins and scrub; checkpoint "Desert First
  Tear". Editor desert test 0 failures; package verified (72 steps) and promoted as DesertE1. See agent-handoffs/CLAUDE.md.
- **Collided Desert slice 2 (December 17 overnight, Claude):** the orc camp (tents, racks, drum, fire pits, 7 orcs, 10 sacks),
  the oasis (wadeable pool, palms, reeds, cigarette grass), the ruined building (walls, gate arch, pillars, 10 skeletons, the chest),
  scrub, hoodoos, a natural arch. Editor desert test 0 failures; package verified (72 steps) and promoted as DesertAreas. See agent-handoffs/CLAUDE.md.
- **Cabin rework (December 16, Claude):** the Entities as four people in the seats the user named, the desert battle mat,
  a slower awakening (doors, nodding, walls one by one, show-only intense part, nodding after). Editor cabin test 0 failures;
  package verified (72 steps, wind/cityQuarter on retry) and promoted as CabinRework (56c78ec); the launcher runs it.
- **Collided Desert slice 1 (December 16, Claude):** the plan approved with late-afternoon light
  ([regions/COLLIDED-DESERT.md](regions/COLLIDED-DESERT.md)). Built: the cabin's portal drops him onto the arrival barchan's
  slipface; the hub's dune basin ringed by layered sandstone buttes, the four ways out (camp canyon N, oasis cove W, ruins'
  pan S, winding slot canyon E), the far desert, the ruins, the low sun, sky and haze; slipfaces slide him (he wades up them at
  half pace); a Desert checkpoint page; the sightline audit. Editor `-ChuckDesertTest` failures=0 (6338 sand points, seen=0,
  4/4 walks). New Verify-Package step `desert`. Package with the city walk below: the first run (12-16) passed 71 of 72 steps, desert included, and failed only smoke on the alchemist wrist gap (9.5 cm, the two arms aimed from their own shoulders); fixed in 16efddd1 (one shared meeting point, editor smoke 5.0 cm, 0 failures). The rebuilt package (receipt eb6c27b) passed all 72 steps (feyLife on its retry: the maze mound touched a hedge on the first pass) and is promoted as DesertLook; the launcher runs it.
- **City walk (December 16, Claude):** the city's walkers on natural CMU walks (16_15 crowd, 08_04 lady in red) instead of
  the "stiff walk"; feet land near flat. Day-life test 0 failures. Its own package failed verify on two repeat failures
  (Fey thorn wall pair, a frame hitch landed him short; the alchemist's wrist gap read 8-9.5 cm off the mesh, intermittent
  since before the walk): the alchemist check now reads his solved pose; it ships in the desert package.
- **The cabin's activation (December 15 night, Claude):** the cabin 26% longer and wider and 12% taller; once all four Entities
  are heard, the next walk in through the front door starts the user's Cabin_Awakened: Astral doorways, lamps down, the two
  projectors' light show, then the house breaks into a ring of floor tiles over the Astral (a gap to outrun), orbiting walls and
  furniture, a kaleidoscope fold, a low-gravity stutter and the build, then home; the show stays on and a sling-ring portal stands
  over the table map (walking into it is only logged: the desert waits for its plan). Verified (71 steps, smoke retried;
  the packaged cabin test awaken=1 portal_through=1) and promoted as CabinAwakening (f3221af8).
- **Cabin grounds and Entities (December 15 evening, Claude):** cabin 17% bigger, the drive levelled back up, the special fir at
  the undergrowth corner, a bigger craft opening, the trail moved back, Chult's bush fade, and the 2D game's four Entities on
  the couches and chairs with their exact lines (on men's bodies). Also front and rear windshields on the city's cars. Verified
  (71 steps, phleg retried) and promoted as CabinEntities (3ee59cf1).
- **The special Douglas fir (December 15 afternoon, Claude):** the user's tree by the craft's driver side, from their photographs
  (flared foot, furrowed plates, lichen, moss curtain away from the craft, cushion moss and a small wound). Verified (71 steps) and
  promoted as CabinOldFir.
- **Cabin trail start (December 15, Claude):** he comes out of the fir at the foot of a forest trail and climbs 3 m to the craft (where
  the user's SUV parks); the floor line at the counter; scale checked, unchanged. Verified (71 steps) and promoted as CabinTrail.
- **Tracks, city fixes, bigger cabin (December 14 evening, Claude):** the user's tower and cabin tracks play (awakened one imported
  for the activation); city window sparkle fixed; D6 keeps the day track, its T-rex stays at its kill, floating Astral blocks kill;
  the cabin 12% longer and wider, a rowboat and junk under it. Verified (71 steps) and promoted as CabinGrown (9bd4be66).
- **The cabin matched to the photographs (December 14, Claude):** the ceiling, the loft's corner, the breaker panel and the rolled-up
  blinds. All the cabin's corrections are verified (71 steps, none failed or retried) and in the launcher as CabinDecor (24d79ce1).
  Not played by hand. Waiting on the user: music and the Astral activation.
- **The cabin corrected (December 14, Claude):** the shut doors' corner, the two wall hangings, the ceiling and the drive after the user's
  videos and photographs. Packaged with the entry above.
- **The cabin, first slice (December 14, Claude):** 2D phase 12, [regions/CABIN.md](regions/CABIN.md): the user's real cabin on a
  starlit night, entered through the burnt fir in the city's torn end. No music yet; its Astral activation waits for the user.
  Verified (71 steps, cityCarnage and citySewerRun on their retry) and in the launcher as Cabin (bc4ff2b8). Not played by hand.
- **The rainy city, night part (December 8-9, Claude):** 2D phase 11, plan [regions/CITY.md](regions/CITY.md) approved
  by the user with their answers.
  - **The throw:** staying on Zephyros' desk after his lines, he says "... Now then!" and "I shall fling you onward!"
    (2D lines, subtitles) and flicks Chuck out of the study window. Chuck flies between worlds past Astral blocks and city
    fragments, hits one, falls down a rainy street canyon, dies on the sidewalk and re-forms by the curbside bin (no
    ashtray). Esc skips.
  - **The night city** stands whole, about 350 x 200 m:
    - the arrival street (N1), the jazz street (N2), the alley block with its courtyard (N3), the shop street (N4), the
      six-lane highway with two medians under a viaduct (N5), and the fenced sewer works with its pit (N6);
    - 82 buildings with fire escapes, 55 climbable ladders, 133 lamps and rain;
    - Astral breaks where the streets run out;
    - a ring of 70 distant towers.
  - **Spots:** each place has one (dev menu page "City"), and a death respawns at the spot of the place he is in.
  - **Music (December 9):** the user's tracks: the throw plays its own; the night city its own (sewer and day are wired
    for when those parts exist).
  - **Summits (December 9):** the water tower, the billboard, the viaduct's signal mast and the Art Deco tower (setbacks
    climbed by chimneys between the face and fins), each with a trial.
  - **The metropolis and people (December 9):** an 11 km city round it (downtown 2-3 km west, river and bridges,
    harbour, a moving train; unlit, no collision); four businessmen and four businesswomen ("Ah! A rat!", standing:
    no walk clip yet) and the homeless man on N2 with his two 2D lines.
  - **Raccoons and traffic (December 9):** eight raccoons (bite, a crouch-and-hiss tell, three slashes, they climb bins
    and low walls after him, reset on his death); 43 vehicles in the highway's eight lanes with learnable gaps, tunnels
    at both ends, horns, and a hit that throws him onto a median or sidewalk for two Sanity.
  - **Awnings, the sewer grate, cigarettes (December 9):** every shop awning bounces him (higher with jump held; a
    chain of them on the billboard building); recorded CC0 traffic and raccoon sounds; in the works pit an open grate
    he drops through (no prompt, the user's rule: he moves to places by moving there) to a tunnel, and climbs back out
    by a ladder; 13 single cigarettes.
  - **The sewer, first part (December 9-10; CITY.md S1-S2, `CitySewer.cpp`):** from the tunnel a brick canal west to
    a junction hall, north up a canal whose walk changes sides over a catwalk, round a turn, and west along the longest
    canal (its walk broken by four gaps he jumps) to a second hall, where a shut gate stands for the toxic works.
    Vaults, culverts spilling into dark water (their sound), caged lamps, pipes, crates and drums, a ladder in each
    hall to a catwalk under a round grate with the street's light through it; ten rats on the walks (they keep off
    the water). The water is a fall: he re-forms at the sewer's nearest spot (three new spots). The sewer track plays
    below ground.
  - **The toxic works (December 10; CITY.md S3, `CitySewer.cpp` `BuildToxicWorks`):** through hall 2's open gate an
    iron tunnel ramps down to a tall works chamber where an outfall pours glowing sludge into channels across the floor
    (one jumped, one crossed on a steel plate); sludge slows him to under half speed and costs a Sanity point every
    1.2 s. South of it the cistern's floor has fallen into the Astral: 18 landings and three rests, 95 cm apart, in four
    legs, to a ledge and a passage ending at a shut gate (S4). A fall re-forms him by the cistern's door (new spots City
    Sewer Toxic Works and City Sewer Cistern). New material `M_CitySludge`; trial `citySewerToxic`. Package verified (`Local/verify-package-20261210-044559.log`: 60 steps, VERIFIED_ALL; hero passed on its retry) and promoted as **SewerToxic**. Not played by hand.
  - **The look pass (December 10; CITY.md "Look pass"):** darker night, lighter rain with puddles and rain rings, CC0
    photo brick, asphalt, slabs and plaster, neon on the jazz and shop streets, café tables, benches and planters, 47
    autumn maples, graffiti, AC units, drainpipes, bin bags and steam vents; every fire escape climbs to its roof (roof
    ladder at the top stair's end; trial step `cityEscape`); the sewer dimmer and greener with graffiti, and silent of
    rain and traffic. Dev checkpoint names show in full. Package verified (`Local/verify-package-20261210-110411.log`: 61 steps, VERIFIED_ALL, none retried) and promoted as **CityLook**. Not played by hand.
  - **S4, the tricycle and the day city's first slice (December 11):** the alligator in the sludge reach (CityAlligator)
    and a ladder up through the lid into the day city (a short dim, no prompt); a rideable tricycle in N3's east alley
    (CityTrike, pedalling clip, quiet CC0 squeaks); the day city plan in CITY.md ("Day city layout", Claude's) and D1
    built (CityDay.cpp: daylight, 240 m granite avenue, skybridge, Astral ends, spot City Day Avenue). Package verified
    (`Local/verify-package-20261211-020612.log`: 64 steps, VERIFIED_ALL; sound-Chult passed on its retry) and promoted
    as **TrikeDay**. Not played by hand.
  - **D2 and D3 (December 11, day):** the arch street (banners, civic terrace and colonnade, shopfronts, the double arch
    and its bridge) and the fountain plaza (three-tier fountain with water and sound, arcaded fronts, maples, benches);
    spot City Day Plaza. Package verified (`Local/verify-package-20261211-110402.log`: VERIFIED_ALL; smoke passed on its
    retry) and promoted as **ArchPlaza**. Not played by hand.
  - **D4 (December 11, evening):** the scaffold quarter (walk-ups round a lane and crate alley, three climbable
    scaffolds, plank bridges joining four roofs; spot City Day Scaffolds; trial `-ChuckEscapeDay`, step cityQuarter).
    Package verified (`Local/verify-package-20261211-170817.log`: 65 steps, VERIFIED_ALL; feyLife passed on its retry)
    and promoted as **ScaffoldQuarter**. Not played by hand.
  - **The user's notes and the crane (December 12):** the vista's death loop fixed, leaf and window shimmer fixed, paws IK'd
    onto the tricycle's grips, a tricycle in the plaza, the manhole open both ways with no fade; then building order 4:
    the chasm east of D4 crossed only by chained wall runs along standing party walls, the building site and the tower
    crane (scaffold, beam leap, mast ladder; the fifth summit); spot City Day Building Site. See the Claude handoff for
    the package and promotion.
  - **The overnight list (December 12):** full railings on every sewer bridge after the first; the homeless man sits
    knees up with his feet planted out in front (his heels were jammed against his seat); new kits `BusinessmanAsian` and
    `BusinesswomanCaucasian` (half of each in the city); the storm drain (`CitySewer.cpp` `BuildSewerRun`, a sewer run
    like the temple's: three pits over the Astral crossed by side wall runs, scalding steam vents on a beat, swinging
    dredge buckets over a catwalk, sluice gates to roll under, a 9.7 m wall-jump chimney to the manhole's landing; spot
    City Sewer Storm Drain); the shaft's ladder rusted away at its foot, so the drain is the way up; eight people and
    cigarettes in the day city. Verify step `citySewerRun`.
  - **Day traffic and fixes (December 12, afternoon):** D1 has four lanes of traffic (`CityTraffic.cpp`, the highway's
    cars generalised: lanes along X or Y), driving on the right, dry-road sounds (`SFX_CarDry_00/01`, `SFX_BusDry_00`),
    no beams; at D1's broken ends the cars drive down into the Astral and come up out of it. A hit throws him onto the
    nearer sidewalk (off the trike first if he is on it). Fixes: his paws let go of the trike's grip pose after he gets
    off; the day manhole's ladder rails stop at the collar; the square round the manhole matches the paving and its
    walls no longer share a face with its top. Verify `cityTraffic` now needs the day lanes too.
  - **D6 raptor attack (December 13, slice 2):** four raptors loose on the collided street once he comes east of the site;
    nine businessmen and three businesswomen run in a panic; the raptors run the men down, pounce and maul them (the man
    on his back flailing, the raptor's head down worrying him), men get up again later; women are never taken; Chuck only
    when he comes close. Stains, dropped briefcases and papers; CC0 screams and crowd-panic loops. `CityCarnage.cpp`;
    package D6Carnage with slices 3-4 (see the handoff).
  - **D6 dinosaur, police, tear (December 13, slices 3-4):** Chult's T-rex bent over a businessman at the street's east
    end (turns on Chuck only close, then back to its kill); three officers with pistols (two firing at the dinosaurs and
    at Chuck when he is close in front, one spinning and firing blind; a tell, flash, tracer, avoidable bullets stopped
    by walls); the Beholder fight's music in D6; the tear out at the road's end into a placeholder fir forest at night.
  - **Wall run fix, oil veils, jaw grabs (December 13):** the storm drain's culvert no longer kills him up a wall run
    (feet over 2.5 m up counted as the canals' water above); the collided street has the faint Astral oil veil round
    Chult's ground, its breaches (now filled with the Astral sea), every sky block and four ground edges (a new brief
    rule: every collided patch gets it); a tricycle by Chult's ground; the cistern's jump pillars are 60 cm of brick
    over a lump of earth hanging into the Astral. The sewer alligator and Chult's raptors seize him in their jaws on
    every other bite that lands (the first among them): lifted, shaken hard side to side (a procedural slack-body shake
    in `ChuckAnimInstance`), flung tumbling to crash-land; package CollidedVeils (see the handoff).
  - **Sewer notes, crane leap, D6 slice 1 (December 12, evening):** the storm drain has six more respawn spots (each death
    respawns on its own stretch), no swinging bucket, brighter lamps, no sludge on the lone pillar, and the rusted
    ladder starts 6.5 m up; the Astral's stars are back (`M_AstralDepth` lost them to float precision 23 km out). The
    crane's counter-jib is a railed walk; a golden leaf on its deck gives a long leap off its end east across the Astral
    onto D6's landing building (without the leaf he falls short). D6 slice 1: the collided street, breaches into the
    Astral, Astral blocks, Chult's ground through the asphalt. Trial `-ChuckEscapeLeap` (`-ChuckLeapNoLeaf`), Verify
    step `cityCraneLeap`.
  - **Day life (December 13, evening; `CityDayLife.cpp`):** the lady in red walking against black suits round the plaza's
    fountain, two Animal Control men with net poles (D2, D4), two police with an aiming light (plaza, D4's alley). People
    can walk now (`DockNPCWalk.inl`, `AS_Human_Walk/WalkLady`). In D6 only one raptor goes for Chuck, on the tear's far
    side; its single screams are quieter; a tricycle stands by the crane leap's landing building. No traffic is heard in
    the manhole before the day. The user wants no more day traffic. Promoted as **DayLife**
    (`Local/verify-package-20261213-131140.log`: 69 steps, VERIFIED_ALL, none retried).
  - **The overpass and the high points (December 13, night; `CityHeights.cpp`):** D5, the broken elevated road south of D1
    (on-ramp by the glass tower), and four summits: the clock tower on the arch, the plaza's statue column, the glass tower
    (its cradle is a lift) and the tallest tower's spire (a hoist to 340 m, then by hand to 406 m). Trial
    `-ChuckEscapeHigh`, Verify step `cityHigh`. Every planned area and high point of the city is built.
  - Package verified (`Local/verify-package-20261210-014204.log`: 59 steps, CHUCK_PACKAGE_VERIFIED_ALL; phleg passed
    on its retry) and promoted as **SewerCanal**. Not played by hand. See
    [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **Zephyros' tower, inside (December 6-8, Claude):** the user's slice 2 specification ([regions/ZEPHYROS-TOWER.md](regions/ZEPHYROS-TOWER.md)).
  - **The tower is one building:** the arch stands open to a vestibule and a blue curtain he walks under; inside, the hall
    (100 ft, crystals on chains, a giant's table and chair), the study (80 ft, bed, shelves at 20/40/60 ft, desk, chest,
    the navigation orb) and the Aerie under the hat (four nests, open arches), all to a cloud giant's scale.
  - **The vortex** is the only way between floors: walking in, the wind holds him; Jump held rises, Dodge held sinks, the
    stick drifts him, and out of its side he drops onto the floor he is level with. Falling into it catches him.
  - **Zephyros (December 7, evening, after the user's notes):** 30 ft, at his desk. He notices Chuck only when Chuck is
    on the desk (the future way to advance: a vortex fling onto it; the lore cutscene and a golden-cigarette lure are not
    built). Then he turns, bends down with his hand open and says "Hello little friend!", "...", "Yes... YES!" (2D game
    lines, subtitles only). Grey wrinkled skin, pale grey eyes, big ears with gold plugs, a slimmer strand beard with a
    little fog, receding cloud "hair" (mist, no real hair), gold stars on the purple robe; no collar.
  - **Getting about:** the Ascension now hands control back on the platform (he had been frozen). Out of the vortex's
    side while rising, with the stick outward, he is flung (950 cm/s) and can reach the desk or the bookshelf. The
    ladders are no longer climbable (too big); collision added to the scrolls, books, desk things and the rest.
  - **Griffons:** four rest in the Aerie's nests, warn when he comes close, then strike (knockback, one Sanity) and
    settle; two circle outside.
  - **December 8 (the user's notes):** his beard hangs straight down as he bends instead of through his back; the land
    seen from the Ascension and the tower is one continuous surface (no district rims, gaps or loose pieces); the swans
    (Highmeadow and the Ascension) are rebuilt with feathered two-part wings.
  - Package verified (`Local/verify-package-20261208-082751.log`: 51 steps, CHUCK_PACKAGE_VERIFIED_ALL, none retried) and
    promoted as **BeardLandSwans**. Not played by hand. See [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **Interrupted moves, a fairer bog, the hag's cottage opened, jumping onto mounts (December 6, Claude):** the user's list.
  - **Grabbed or thrown, he can no longer act:** a roll pressed while a lemure held him was kept and fired on the crash
    landing, leaving him floating on his side. Now roll, jump, slash and talk do nothing while held or thrown and leave
    nothing queued; a grab is refused while he is thrown, riding, swinging, crawling or in a cutscene; a hit mid-throw keeps
    the throw; a holder that vanishes drops him into a throw; a safety net clears any body turn left over. New packaged
    trial `interrupt` (`-ChuckInterruptTest`).
  - **The bog hands:** ripples first (1.25 s of wide rings and a gulp), then the hand; fewer (four at most, 1-1.6 s apart),
    shorter reach and catch, no following his height. A swerve when a ripple shows gets past it; the test pilot crosses
    swerving only from ripples it can see, uncaught.
  - **The hag's cottage is open:** the door stands open, the room is furnished (hearth, table, shelves, herbs, rug) and
    lit, and an iron-bound chest in the back corner opens to a golden leaf. The cottage's lights, cauldron fire, chimney
    smoke and collision had been mirrored across the house since 11-23 (the kit's +Y is the mesh's -Y); fixed.
  - **Jumping onto a hare or a jellyfish** mounts it, as the talk key does.
  - Package verified (`Local/verify-package-20261206-160829.log`: 51 steps, CHUCK_PACKAGE_VERIFIED_ALL, none retried) and
    promoted as **HagCottage**. Not played by hand. See [regions/FEYWILD-BOG.md](regions/FEYWILD-BOG.md),
    [regions/FEYWILD.md](regions/FEYWILD.md) (the hag's cottage), [regions/FEYWILD-HARE.md](regions/FEYWILD-HARE.md),
    [regions/FEYWILD-JELLYFISH.md](regions/FEYWILD-JELLYFISH.md), [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **Rupture voices, a dark iron mace, bog hands that catch and drip (December 5, later, Claude):** the user's list.
  - **The five rupture lines are voiced** with the user's recordings (wizard x3, fighter, ranger); the jaws follow them.
  - **The music under them:** ducked again, the encounter track lost its voice to the surge's sounds and skipped 20 s; it
    now keeps top priority, and the `bleed` trial fails on any jump (editor: `clock_jumps=0`, ends with the track).
  - **The fiend's mace head** is dark iron, steel at its edges, not red-hot (its fire unchanged).
  - **Bog hands:** more of them on his line and more often, reaching further and following his height, catching from
    nearer and for longer. They **drip**: a stream as one comes up, then drops off the arm and fingers, a swelling drop
    hanging from each fingertip, small rings where they land.
  - Package verified and promoted as VoicesDrip (`Local/verify-package-20261205-155309.log`: 50 steps, CHUCK_PACKAGE_VERIFIED_ALL, phleg retried once). The phleg step is flaky under load: the first full run failed it twice on lake_slabs (the slab wall run carried past column B into the lava; the live RuptureBog package also failed it once this morning and passed on baseline; the candidate passed it alone), and the second run's first attempt failed the bleed trial at the river walk (drowned_early, no intoriver), passing on retry. In every run the voices played (lines=5) with clock_jumps=0.
  - See [regions/PHLEGETHOS.md](regions/PHLEGETHOS.md), [regions/FEYWILD-BOG.md](regions/FEYWILD-BOG.md).
- **Phlegethos rupture and the Deepwood bog (December 5, Claude):** the user's list.
  - **Light:** Phlegethos is a little brighter (sun, sky light, exposure floor), and a warm fill spot lights the battle's island.
  - **The first river is a death:** knocked down, pulled under struggling, back by the breach. It no longer starts the Feywild.
  - **The rupture's five lines** (wizard, fighter, wizard, ranger, "BRACE YOURSELVES!"), subtitled, text only until the user
    supplies the recordings; timed so the last ends as the surge breaks. They no longer duck the music (see the flaw below).
  - **The surge is a cutscene:** the wizard close, the tear and the wall of water, the battle struck (heroes thrown back,
    the fiend and lemures hit), then Chuck taken. He rides **in** the water now, tumbling and struggling, not over it.
  - **The bog:** the Deepwood's road to Dense Wood 2 ends at a black half-ring bog round the mouth; it cannot be walked round.
    A jellyfish waits on the near bank. Dark hands rise out of the water where he is heading (rings first); one that
    catches him makes the jellyfish flee and drags him under; wading in brings one at once. He respawns on the near bank.
  - Also fixed: a crash building the Deepwood on the packaged worker (a dangling reference in the lantern posts' plan code).
  - (The duck flaw noted here was found and fixed in the later entry above: the track's voice priority.)
  - Package verified (Local/verify-package-20261205-054433.log: 50 steps, 182 passes, phleg retried once — its first run failed only `lake_slabs`, the fall stage's slab hops, untouched by this work and a known flake) and promoted as **RuptureBog** (receipt, launcher check, MazeMound kept, TitleMenu pruned). Editor: bleed run 8 clock_jumps=0, feyLife bog steps 160-164 all ok.
  - See [regions/PHLEGETHOS.md](regions/PHLEGETHOS.md), [regions/FEYWILD-BOG.md](regions/FEYWILD-BOG.md) and
    [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **Feywild: the river cutscene's swim and sounds (December 1, Claude):** Chuck's struggle in the river into the
  Feywild is a new clip, `RiverStruggle`: an uneven, desperate dog-paddle pitched forward, chin up, with bursts, a lunge
  and slap, and tiring. It replaces the flailing fall clip that looked like dancing. The river tosses him unevenly. Paddle
  sounds and paw splashes follow his strokes. All the river's water is now recorded (CC0 BigSoundBank): torrent and falls
  loops, a muffled underwater loop while his head is under, body splashes and paddles. These sounds have not been
  auditioned by ear. Verified 50/50 and promoted as RiverSwim. See [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **Feywild: maze planters, maze flytraps, the Ascension's aerial view (December 1, Claude):** the maze's foxglove urns
  were half invisible (their lathe faced inward) and had no collision; both fixed, benches given collision too. Five of
  the dense woods' Venus flytraps now guard the way through the maze (never a dead end). During the Ascension and above
  the tower's foot, the distance turns into an aerial Feywild: about 51,000 far trees, 1,600 tree-sized amber mushrooms
  in groves, greens and gold with no pink, under haze (`AFeyMap::SetAerial`, `M_FeyFar` `Aerial`). Verified 50/50 and
  promoted as MazeVista. See [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **Feywild: the Deepwood jellyfish (November 26, Claude):** the user's Deepwood mount, built from
  [regions/FEYWILD-JELLYFISH.md](regions/FEYWILD-JELLYFISH.md). Four drift in the Deepwood, one inside each way in and
  one in the middle. Walk under one and press F/Y to hold on.
  - **Control:** the stick steers it at up to 5 m/s, with no toggle and no up or down. It follows the ground with his
    feet about 1.2 m up, and goes round trunks.
  - **The ride:** he swings under it like a pendulum. Roll or F lets go.
  - **The edges:** it drifts back from the ways out and from Redcap Hollow. It shakes him off only on its way out.
  - Verified 50/50 and promoted as FeywildJelly. Not played by hand.
- **Feywild: spores, white marble, trio, beast, cigarettes (November 27, Claude):** the user's list.
  - **Spores:** puffballs, seed heads, fairy rings and the slowing pollen beds now show glowing spore clouds (CC0 Unity
    Labs flipbook) and grains (`AFeySpores`).
  - **Maze statues:** the satyr statues are white marble, and the hooded turning statues are gone.
  - **Trio:** the satyr is taller and the centaur's man shorter and set lower, so the satyr's head is above the
    centaur's. The horse's breast rises into his belly in a V with a coat-coloured fringe.
  - **Beast:** Highmeadow's displacer now patrols the road to the maze, not the overlook.
  - **Cigarettes:** each fairy ring gives one, and cigarette grass grows in every district and the maze.
  - Verified 50/50 and promoted as FeywildSporesTrio.
- **Feywild: the Deepwood's climbs, the jellyfish's second look, bluer Deepwood light (November 27, Claude):**
  - **The climbs:** two crossings guard the Deepwood's hidden way to Highmeadow, each an arc from wall to wall.
    - Roots: vault a root, sprint-leap a strip of thorns, vault a second root.
    - Thorns: five ivy hoops over a thorn bed.
    - The jellyfish cannot pass them, and two wait on each side ([regions/FEYWILD-DEEPWOOD-CROSSINGS.md](regions/FEYWILD-DEEPWOOD-CROSSINGS.md)).
  - **The jellyfish's look:** a dome with an inner bell, radial canals, lights round the rim, and ruffled ribbon arms.
  - **Light:** the Deepwood's sky light is dimmer and bluer, and its fog thinner; its blue lights are stronger.
  - Verified 50/50 and promoted as FeywildDeepClimb.
- **Feywild: hares no longer run from him; the Deepwood jellyfish planned (November 26, Claude):** he can run straight
  up to a hare and ride (verified 50/50 with phleg retried once, promoted as FeywildHareCalm). The user's Deepwood mount
  is planned in [regions/FEYWILD-JELLYFISH.md](regions/FEYWILD-JELLYFISH.md): a jellyfish he hangs from, at 5 m/s. The
  plan awaits the user's approval and is not built.
- **Feywild: the hare's legs, entrance herds and fewer throws (November 26, Claude):** fixes from the user's play.
  - **Legs:** the forelegs were folded into the chest because the leg solver found no child joint for any limb bone. The
    forelegs now stand straight under the shoulders; when grazing, its head reaches down on straight forelegs; sitting
    up, the forelegs hang against its chest.
  - **More hares:** a herd of two sits just inside each way into the hare districts along the route.
  - **Throws:** the hare throws him only when it is leaving its district. Everywhere else it refuses (mouths, the
    overlook's brink, deep water). Seeds, moths and streams no longer throw him.
  - Verified 50/50 and promoted as FeywildHareLegs.
- **Feywild: the great hare (November 25, Claude):** a rideable great hare, built from
  [regions/FEYWILD-HARE.md](regions/FEYWILD-HARE.md) with its recommended answers. There are herds in Highmeadow (two),
  the Crossroads, the orchard and the Lily Mere, and none in the Riverbank. Walk up to one and press F/Y to ride. The
  stick steers, Run gives the bound (550 cm/s), Jump leaps, and Roll or F slides him off. It refuses threshold mouths,
  and it throws him at the overlook, on the way down to the maze, in water, and when a seed or a moth hits him.
  Procedural gait (`FeyHare.cpp`); Chuck's new clips are RideSit, RideBound and Mount. Verified 50/50 and promoted as
  FeywildHare. Not played by hand yet.
- **Feywild: the trio in the package (November 24, Claude):** the Crossroads trio had never been cooked into the
  package; the user found none in game. `/Game/Characters/FeyTrio` is now always cooked, and a missing trio fails the
  feyMap verify step. Verified 50/50; the trio confirmed in the packaged game; promoted as FeywildTrioCook.
- **Feywild: the Crossroads trio, third round (November 24, Claude):**
  - The horse is shorter behind the hips, with normal forelegs. Their pinch was a twist in the walk's IK.
  - The centaur wears a leather Troy-style helmet without plume.
  - Travellers' gear is lashed behind the satyr.
  - The satyr's hands rest on the centaur's shoulders; he has matte cloven hooves, furred hips, and legs that hang naturally.
  - See [regions/FEYWILD.md](regions/FEYWILD.md).
  - Package verified 50/50 on a second full run; the first full run failed Phlegethos `lake_slabs` twice, and it passed
    alone. Promoted as FeywildTrio3. Not played by hand.
- **Feywild: the Crossroads trio, second round (November 24, Claude):**
  - The horse re-sculpted on a riding horse's lines (bay, black points); the satyr's legs round its barrel, the gnome
    piggyback on his shoulders; the centaur in a leather vest, the satyr in a velvet waistcoat, neckerchief, sash, wreath
    and panpipes. See [regions/FEYWILD.md](regions/FEYWILD.md).
  - Package verified 50/50, 182 passes; promoted as FeywildTrio2. Not played by hand. Some leg penetration remains.
- **Feywild: aiming orchids, the wonder pass, the hag's cottage, the Crossroads trio (November 24, Claude):**
  - Orchids wake, turn and spit at Chuck like the spined devils. Giant bell flowers, spires, fly agarics, blue caps, giant lilies, the great wisteria, purple-moss oaks, stone arch ruins, seven floating islands and a 24 m glowing jellyfish over Highmeadow; mirror water at the lily crossing.
  - A hag's cottage (thatch, daub, cauldron fire, chimney smoke) just off the Deepwood trail. The centaur, satyr and gnome mill by the Crossroads tree in one 60 s loop (no lines yet). See [regions/FEYWILD.md](regions/FEYWILD.md).
  - Editor: `=life` 0 failures; route 1 stuck at the Lily Mere moat (known walker flake). Package verified 50/50, 182 passes; promoted as FeywildWonders. Not played by hand.
- **Feywild: the start's narrow cut, the maze laid from its way, marble satyrs (November 23, Claude):**
  - The cut beside the arrival: no blue streaks down its walls, and no floating petals.
  - The maze laid from its way through: all hazards, parkour, crawl gaps and smiling marble satyrs are on the way. Frowning satyrs (the same public-domain scan, re-carved) are in the dead ends.
  - A squeeze to chimney-jump to the hedge tops, where the bees knock him down.
  - Dim blue lanterns, low fog patches, urns, benches and plants throughout. See [regions/FEYWILD.md](regions/FEYWILD.md#the-starts-narrow-cut-and-the-mazes-third-round-2026-11-23).
  - Editor: `=life` 0 failures; route 0 failures, 0 stuck. Package verified 50/50, 182 passes; promoted as FeywildMaze3. Not played by hand.
- **Feywild: parkour on the way through, walkway timber, modelled bees (November 23, Claude):**
  - Three ivy hoops over thorns on the maze's way through itself.
  - The raised walkways in weathered timber (`M_FeyPlank`), with board steps.
  - The hedge-top bees modelled (striped bodies, beating wings).
  - Editor: `=life` 0 failures; route 0 failures. Package verified 50/50, 182 passes; promoted as FeywildMazeParkour2. Not played by hand.
- **Feywild: the maze's parkour and thorn hazards (November 23, Claude):**
  - Bramble beds that slow him and cost Sanity on the ground; over them a trellis to wall-run, five ivy hoops to swing along, and a raised walkway with a ladder and steps (two of each, on straight runs off the way through, cigarettes past those ending in dead ends); two short beds on the way itself to jump; six root gaps he crawls through. See [regions/FEYWILD.md](regions/FEYWILD.md#the-mazes-parkour-and-thorns-2026-11-23).
  - Editor: `=life` from step 50, 0 failures (new thorn, trellis, hoop, walkway and gap checks); route 0 failures, 0 stuck. Package: FeyParkourCandidate verified 50/50 steps, 182 passes, no retries; promoted as FeywildMazeParkour. Not played by hand.
- **Feywild stages 6 to 8: the maze, the Cloud Staircase, polish (November 23, Claude):**
  - The maze's heart behind vines opened by a hit plant; hidden hit plants revealed the longer he is lost, each sinking a shortcut hedge; bees on the hedge tops that knock him back down; statues that turn while unseen; creatures in the maze. The Cloud Staircase walked from the heart to a landing 19 m up, with rails and a boundary there. The maze's hedges split so reaching it no longer stutters for 48 ms. See [regions/FEYWILD.md](regions/FEYWILD.md#stages-6-to-8-the-maze-the-cloud-staircase-and-polish-2026-11-23).
  - Editor: `=life` 0 failures (new maze and stair checks); route 0 failures, 0 stuck. Package: FeyStage6Candidate verified 50/50 steps, 182 passes, no retries; promoted as FeywildStages6to8. Not played by hand.
- **Feywild: the Deepwood's blue lanterns and overcast, stage 5 part two, the creatures' fur and sounds (November 22, Claude):**
  - Blue lanterns on crooked posts along the Deepwood's paths, lighting it a deep blue; its floor lights and sky light turned down. The creatures: thorn mites (orchard, Deepwood), the redcaps' camp in Redcap Hollow (three redcaps on the skeleton rig, a hollow behind a low root they cannot pass), the displacer beast in Highmeadow (six legs, two tentacles, its image displaced; four hollow logs as refuges), and a flower that raises lily pads to an islet. Then the Deepwood under an overcast sky, CC0 fur on the beast (its image shimmering as it slips), and CC0 recorded sounds for every creature and mechanic (not auditioned). See [regions/FEYWILD.md](regions/FEYWILD.md#stage-5-part-two-the-creatures-2026-11-22).
  - Editor: `=life` passed twice (25 checks); route one stuck after a missed moat-pad hop (the known walker flake), Deepwood 17.9 ms as before. Package: FeyStage5bCandidate verified 50/50 steps, 182 passes (the hero step passed on its retry), promoted as FeywildStage5b. Not played by hand.
- **Feywild: canyons through ridges, tunnel mouths, Deepwood glow, the maze from above, stage 5 part one (November 21-22, Claude):**
  - Every canyon is now cut through a ridge that meets the districts' rims (no view out past its walls); root tunnels end in an earth bank under arching roots; the Deepwood lit from its glowing caps instead of bright floor lights; the maze from the overlook with rounded hedges casting shadows over a real valley, nothing blocking the view. Stage 5 part one: a reactive flower (scratch: its vines open a boulder nook), slowing pollen beds, spitting orchids and lantern moths. See [regions/FEYWILD.md](regions/FEYWILD.md#stage-5-part-one-the-first-mechanics-and-hazards-2026-11-21).
  - Editor: `=cracks` 0 leaks in every canyon and tunnel; `=life` passed; route failures 0, all 17 spots. Package verified (50/50 on its second full run; the first run's temple run/wind failures also failed on the old launcher package that night) and promoted as FeywildStage5. Not played by hand.
- **Feywild: the user's fixes (November 21, Claude):**
  - The canyons no longer show holes (the threshold ground is closed inside each district; a ray check, `-ChuckFeyMapTest=cracks`, finds 0 leaks, 5,504 before in the first canyon); ten spots within the districts to start, save and respawn at once reached (dev menu's tenth column); the Tower's cloud a billowing heap and the Cloud Staircase one continuous stepped band of cloud (`M_FeyCloud`, feathered edges); hedges covered in small leaf sprigs; the Deepwood's blue lights brighter, fog denser, moss as hanging strands. See [regions/FEYWILD.md](regions/FEYWILD.md#the-users-fixes-2026-11-21) and [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
  - Editor: route `Local/feyfix-route-2.log` (failures 0, all 17 spots OK; one lily-pad drowning recovered; Deepwood 17.8 ms). Package: verified first time, 49 steps, 182 passes (`Local/verify-package-20261120-164026.log`), promoted as `FeywildFixes`. Not played by hand.
- **Feywild: the art pass and the user's changes (November 20, Claude):**
  - The user: the art pass, plus solid canyon ends, the distant vista out of the canyons, deep water crossed only on lily pads with collision, a much deeper, darker, bluer, foggier Deepwood with rooty mossy trees and hanging moss, wooden arrow signs with nonsense glyphs leading through every part (mischievous toward the end), a maze at a person's scale (Goblet of Fire), and the main areas alternating Feywild_main with Feywild_. All built; see [regions/FEYWILD.md](regions/FEYWILD.md#the-art-pass-and-the-users-changes-2026-11-20).
  - Editor: full route `Local/feyart-route-3.log` (5.0 km, stuck 0, drowned 0, late 0, checkpoints all OK, every district at the 60 fps cap, Deepwood 16.9 ms); stills `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/Art_*.png` (`-ChuckFeyMapTest=stills`). Package: verified first time, 49 steps, no retries (`Local/verify-package-20261120-103224.log`), promoted as `FeywildArt`. Not played by hand; the music handover not heard.
  - Flaws: the maze's corridors are dark under the low sun; the Deepwood still shows sky over its paths; ground, plants and districts other than those named are still the first kit; creatures and mechanics are later stages.
- **Verification: named steps, retries, a time limit per launch (November 20, Claude; from the cloud session's plan "Game verification efficiency", user: "Yes please do so"):**
  - `Tools/Verify-Package.ps1`: every check is a named step (49), and all of them run even when one fails. `-Only a,b` reruns named steps (a partial run never prints `CHUCK_PACKAGE_VERIFIED`). `-RetryFailed` reruns each failed step once at the end; retries go to the flake ledger `Local/verify-flakes.csv`, and three retries of one step print `CHUCK_VERIFY_FLAKY` (fix it at its source). Each game launch has a 30-minute limit: a GPU hang (`DXGI_ERROR_DEVICE_HUNG`) on 11-19 left one frozen for ten hours. `-FixedStep a,b` runs steps at a fixed frame step; none by default (the temple heroes failed under it). (2026-12-10, the user approved) `-CompleteFrom <log>` finishes a full run whose only failures were out-of-date expectations: it reruns exactly the steps that run failed, only on the identical build (exe hash and pak sizes/times; `CHUCK_VERIFY_INCOMPLETE` in the full run's smoke log), once, and the receipt names both runs and the diff of the verify script (`Local/verify-script-diff-*.txt`). Any rebuild needs a full run. Counts that grow while a region is built (the city's lots, ladders, awning sheets, raccoons, lanes, vehicles, summits) are minimums via `Test-AtLeast`: raise a floor when content is added; a missing item still fails.
  - `Tools/Build-Game.ps1` verifies with `-RetryFailed`. `Tools/Write-BuildReceipt.ps1` now requires `CHUCK_PACKAGE_VERIFIED_ALL`, which only a complete run with every step passing writes.
  - Not done from the plan: the manifest-driven runner, batching trials into fewer launches, the per-run summary, and archiving old handoff entries.
- **Feywild: the whole map walkable in rough form, stage 3 of [regions/FEYWILD.md](regions/FEYWILD.md) (November 20, Claude):**
  - Seven districts west of the look slice (Riverbank and Blooming Path, Orchard and Needle Garden, Crossroads, Lily Mere, Deepwood with Redcap Hollow, Highmeadow with its rapids and the Maze Overlook, the hedge maze), ten winding thresholds that load the district ahead on a worker thread and drop the one behind, a painted distance with Zephyros' tower and the cloud stair, a checkpoint per district (dev menu's ninth column), and music zones (the user's dark, open and maze tracks, imported). Placeholder land, planting and blockout from the look slice's kit until stage 4. See [regions/FEYWILD.md](regions/FEYWILD.md#the-rough-map-as-built-stage-3).
  - Editor: `-ChuckFeyMapTest` walked 5.4 km through all ten thresholds into the maze: stuck 0, late 0, at most two districts loaded, every district at the 60 fps cap (Chult's landing 23 ms), the worst threshold frame 25 ms, all seven checkpoints OK (`Local/feymap-test-3.log`; stills `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyMap/`). Package: verified (`Local/verify-package-20261119-222217.log`, 49 steps, 182 passes, the hero step passed on its retry), promoted as `FeywildMap`. Not played by hand.
  - Flaws: everything is blockout (hedges, arches and tower are plain blocks); the map is large for a 2.25 m/s rat (the full route about 40 minutes); memory figures include Chult, which stays loaded behind the Feywild; frame headroom above the 60 fps cap unknown; no bees, creatures or mechanics yet.
- **Feywild: the river cutscene and the arrival, stage 2 of [regions/FEYWILD.md](regions/FEYWILD.md) (November 19, Claude):**
  - The Phlegethos sweep now ends in the river cutscene (`AFeyRiverScene`, about 37 s; Esc skips): 7 s of sound in near darkness inside a root tunnel (water rushing, muffled under and sharp on surfacing, four irregular dunks), then "Fall to Chult" from 48.5 s to the song's end. The tunnel opens onto the Feywild river between oaks and ferns; a two-step fall and plunge; he drifts, washes onto the pond's bank, lies still, pushes up, and control returns on the shore where Feywild_main begins.
  - The river set (`BuildRiver` in `FeywildSetting.cpp`) lies south of the look slice: a Catmull-Rom course, heightfield banks, the root tunnel, the water ribbon (`M_FeyRiver`, `M_FeyRoot`, new), the slice's planting. The streams over the falls use the river material now.
  - Checkpoints: "Feywild Riverbank" (the arrival, also the save point and area start) and "Feywild River (dev)" (plays the cutscene). The Phlegethos Forecourt placeholder return is gone.
  - Editor: `-ChuckFeyRiverTest` passed (`Local/feyriver-test-6.log`; stills `Unreal/Chuck3D/Saved/Screenshots/WindowsEditor/FeyRiver/`), about 56 fps at 720p. Package: verified on the third run (`Local/verify-package-20261119-040325.log`, 182 passes, the new fey-river check `Local/verify-fey-river-20261119-051244.log`), promoted as `FeywildRiver`. The two failed runs were known flakes, each passing on another run: the temple `wizard_seal` trial (fails the same on the previous launcher package) and the docks' gnome alchemist. Not played by hand.
  - Flaws: the tunnel mouth reads as darkness more than an arch; the upper lip looks blocky for about a second; in the pond he looks as if standing while he drifts; sound levels unjudged by ear.
  - See [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **Phlegethos: the encounter voiced, the fiend's Infernal in its script, its face, the unavoidable river timed to the track (November 18, Claude):**
  - The user's five ElevenLabs takes: the entrance is now the fiend (Infernal), the fighter, the wizard, the ranger and the fiend again, each on its own shot, about 26 s. The fiend's subtitles are made-up Infernal; the music ducks only about 3 dB under it (9 dB under the trio).
  - The fiend's lines are drawn in the user's Infernal script (glyphs cut from their strip), and its face is rebuilt in detail after their face image (brow, eyes, nose, snarl, teeth and tusks, chin spikes, ears), lit in its entrance shots.
  - The unavoidable river: after the collapse a surge of the river comes down the whole island (the kept ground too) and carries him to the far tear. Its timing follows "Ritual of the Broken Sun": the surge on the track's last return (73 s), over the lip as it falls away, dark as it ends. Taken by the river earlier, the track is brought to its end with the 7 s ride. The end is still the placeholder return to the Forecourt.
  - The package (`Tools/Build-Game.ps1 -Package -SkipBaseAssets`, `Local/phleg-face-package.log`) passed its full verification, 182 checks (`Local/verify-package-20261118-221406.log`), and is promoted as PhlegethosRiverSurge. Not played by hand.
  - See [regions/PHLEGETHOS.md](regions/PHLEGETHOS.md#the-voices-the-fiends-infernal-the-unavoidable-river-2026-11-18) and [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **Feywild: the look slice, stage 1 of [regions/FEYWILD.md](regions/FEYWILD.md) (November 18, Claude):**
  - A small finished piece at the dev checkpoint "Feywild Look (dev)": a path through old oaks to a lily pond under a two-step waterfall, low sun, blue-to-peach sky, fireflies, gold dust, mist, glowing and plain fungi, bell-flower lamps, the main Feywild track. The user approved the look on 2026-11-18 ("Approve, start stage 2").
  - Second pass (the user: "Fix the flaws first", plus slow colour veins in the oaks): the pond mirrors the glade and the falls (a one-off cube capture); an overlook at the path's end above a valley, with ridges to the horizon, far crowns, a great oak at the sun and amber giants; the fungi, leaves, petals and lily pads are painted by their materials (gills, spots, veins, dew); faint veins in the oak bark and a soft wash in the leaves fade slowly through teal, blue, gold and rose; wading rings, drops and splash steps; a looping falls sound.
  - Editor stills: `Local/shots/feywild-look/` (`Tools/shots/feywild-look.txt`), `missing=0`, light audit `lights=3 grooms=20 risky=0`. Package: verified (`Local/verify-package-20261118-181323.log`, 182 passes), promoted as `FeywildLook2`. Robot playtester: 90 s, 193 m, 0 inside, stuck, void or falls (`Local/feylook-playtest-2.log`). Frame time on the package at 1080p (`Tools/shots/feywild-perf.txt`, `-ChuckFeyPerf`): a steady 16.7 ms (vsync 60) at every view, about 18.6 ms for the second after each cut (`Local/feywild-perf.log`). Not played by hand.
  - Flaws: far crowns are simple shapes; the sky is still cream round the sun; the bark veins are faint enough to miss in a still; the robot did not reach the overlook's edge.
  - See [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **Phlegethos: shut in on the battle's side, a fiercer fight, one fiend, the encounter's music (November 17, Claude):**
  - The bleedthrough's slab field now lies under the trio's battle: he walks onto it and the moat falls away behind him, shutting him in with the trio and the fiend. A death there does not reset it: he comes back on the ground by the breach (which holds) and it goes on. The battle's slabs hold while they stand on them.
  - The fiend has three new moves (a leap onto the fighter with the mace brought down as it lands, a mace sweep at waist height, a two-beat wing buffet) and fights faster; three lemures up at once; the wizard bolts it more often. The wastes' Pit Fiend is gone (one fiend only).
  - The user's "Ritual of the Broken Sun" plays from the trio's entrance on (`SW_PhlegFortressBattle`).
  - The devils throw only when he is in front of them and in sight; the bus stop dimmer; braziers larger with their own light; the mace's fire visible (it burned inside the iron); the idols moved to a ledge at the wall across the front moat.
  - Editor: 22 of 23 in the last full run (`devils`, then fixed and passed alone). Package: full verification passed (182 passes, 23/23 Phlegethos trials), promoted as `PhlegethosArenaFight`. Not played by hand.
  - See [regions/PHLEGETHOS.md](regions/PHLEGETHOS.md#the-trap-on-the-battles-side-a-fiercer-fight-one-fiend-2026-11-17-second-pass) and [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **Phlegethos: spined devils aim at him, quieter; stake bars and the ascent's lava fall gone; dimmer hot cracks (November 17, Claude):**
  - The spined devils now throw at Chuck when he is in front of them, in sight and within 26 m: at where he is as the tail winds back (no lead), 60% of throws 35-110 cm wide. Their sounds are about 40-60% of what they were.
  - The stakes beside the path lost their cross bar; the lava fall pouring onto the stone at the ascent's foot is removed; the basalt's hot cracks glow at about half.
  - Fixed: `M_FeyTear` and `M_CityPaint` (from the bus stop/bleed work) had never compiled and showed the default material.
  - Editor: all 23 Phlegethos trials pass. Package: built and verified first time, 182 passes (`Local/verify-package-20261117-141739.log`, Phlegethos 23/23). Not played by hand.
- **Phlegethos: the bus stop, and the Feywild bleedthrough up to the river's sweep (November 17, Claude):**
  - **The bus stop** (the user: the 2D fractured way's modern city bus stop and businessman, no umbrella, small Astral ruptures): half way across the wastes beside the path, a fragment of a city street fallen into Hell (road with its markings and bus box, kerb, paved pavement, a glass shelter with a lit panel, bench, sign and timetable, bin), with its commuter: a new human NPC in a charcoal suit and tie (no umbrella) who watches the rat; talking to him gives the 2D line "Ah! A rat!" (subtitle only). Five small Astral ruptures round it, three on the path (hop them or go round); into one is an Astral death.
  - **The bleedthrough** (the user: the river's appearance and the sweep into it, not the cutscene or the Feywild; keep him in the staging area with appearing ruptures, like the temple's falling slabs): the front of the forecourt is now 240 basalt slabs over the Astral. When the trio's entrance ends, a moat of them cracks and falls away round him (behind, in front, at both sides): he is shut on an island. Waves of the island's slabs crack and fall (a cracking slab he stands on drops 0.6 s later, as in the temple). At 31 s two Feywild tears open and a glowing river pours down the island's middle; at 41 s the rest of the island collapses in toward him. Stepping into the river sweeps him down it into the far tear and the view goes black. **For now** he then comes back at the Phlegethos Forecourt checkpoint and it re-arms (the river cutscene and the Feywild are later slices). A fall into the Astral re-arms it the same way.
  - To make room the wizard, the ranger, the lemures' posts and the idols moved back beyond the slab field.
  - Editor: all 23 Phlegethos trials pass (new `bus_stop`, `bleed`). Package: built (`Local/phleg-bleed-package.log`); its first verification failed once on the docks' gnome alchemist (wrist gap 9.5 cm, a timing flake: 4.2-4.6 cm in every other run, no code reaches him); the rerun passed with 182 (`Local/verify-package-20261117-112254.log`, Phlegethos 23/23). Not played by hand.
  - See [regions/PHLEGETHOS.md](regions/PHLEGETHOS.md#the-feywild-bleedthrough) and [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **Phlegethos: the trio's battle at the fortress (November 16, Claude):**
  - The user: "go ahead and do the trio encounter". On the forecourt before the shut gate the fighter, wizard and ranger fight a second Pit Fiend (the 2D Phase 8 fortress climax): the wizard binds a new Astral breach in the forecourt (into it is an Astral death) and throws bolt fans at the fiend; the ranger shoots it; the fighter holds off lemures and cuts at its legs; the fiend brings its mace down on the fighter and hurls fire at the other two, by turns, roaring and beating its wings. Chuck is no one's quarry, but under the fiend it strikes at him, and its blasts and fire knock him down.
  - The entrance (13 s, once a session, Esc skips) shows the battle while the trio say their three 2D lines. **Subtitles only: there are no voice takes** of these lines yet.
  - New checkpoint "Phlegethos Forecourt" at the forecourt's edge.
  - Editor: all 21 Phlegethos trials pass (new `trio`). Package: 182 passes (`Local/verify-package-20261117-004146.log`; the first run tripped once on the unrelated Xbox A jump check, which passed on the rerun). Not played by hand.
  - See [regions/PHLEGETHOS.md](regions/PHLEGETHOS.md#the-trios-battle) and [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **Phlegethos: the Pit Fiend's motion, its mace, and lemures that throw (November 16, Claude):**
  - The Pit Fiend now moves as itself over the skeleton's motion capture: feet set on the ground under them, a heavy bent-kneed stance that dips at each footfall (ash, a tread, the ground shaking), leaning into its going and its turns, stepping round as it turns; wings on their own bones (folded on its round, half open coming for him, spread and beating in its roar and now and then as it charges); a swaying, lifting tail on eight bones; a reared-back roar.
  - Its main attack is now its mace: swung up over its shoulder and brought down into the ground in front of it. Under it Chuck dies (a well-timed roll saves him); near it the blast knocks him off his feet (he tumbles, crash-lands and gets up).
  - It walks its round along the wastes' path, not 15 m off it among the boulders (the user could not find it), and a warm light moves with it so it reads in the dark.
  - Lemures now pick Chuck up by the leg and throw him, as the temple skeletons do.
  - Editor: `fiend` and `lemures` trials pass (fiend killed by the mace; lemure threw him); new review trial `fiend_show` (stills `Show_*`). Package verified (`Local/verify-package-20261116-195926.log`, 182 passes) after one rerun: the first run failed only on the Waterdeep world audit (a dock NPC's pipe-smoke wisp counted as floating, 118 vs 117), now allow-listed (`SM_CigaretteSmoke*` in `Content/Data/Audit/Allow.txt`). Not played by hand.
  - See [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md) and [regions/PHLEGETHOS.md](regions/PHLEGETHOS.md#creatures).
- **Phlegethos: lemures, spined devils and the Pit Fiend (November 16, Claude):**
  - All of the region's creatures are now built (2D Phase 8; no horned devils, by the user's choice). The trio's battle with the Pit Fiend is still out of scope.
  - 8 lemures (melting flesh masses on the temple skeleton's rig and lifecycle, slower, 17 scratches; 3 lie in the ash and rise) in the hills, the wastes and before the gate.
  - 6 spined devils on basalt columns (3 beside the gorge shelf, 3 beside the wastes' path) flick burning spines across the lane every 2 s, staggered; brushing one costs a point, scratching one costs all.
  - The Pit Fiend, 4.2 m, modelled on the user's goal image (horns, charcoal armour, skull belt, great wings, a flaming mace in its fist), walks a round through the wastes; it notices Chuck from 22 m ahead (8 m all round), roars and strides after him; one blow takes all his sanity; it cannot be scratched.
  - Models sculpted in Blender by `Tools/build_phleg_creatures.py` (no downloads).
  - Editor: 20/20 trials (new `lemures`, `devils`, `fiend`) and the fall cutscene pass. Package: verified 182 passes (`Local/verify-package-20261116-162735.log`) and promoted as PhlegethosNPCs (receipt 6562b93 plus the uncommitted creature work, committed right after). Not played by hand.
  - See [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md) and [regions/PHLEGETHOS.md](regions/PHLEGETHOS.md#creatures).
- **Phlegethos: second geysers out, a quieter splash, flameskulls and fire snakes (November 16, Claude):**
  - The ascent ramp's lava bombs (the "second flame geysers") are removed; the volcano still erupts in the sky while Chuck climbs.
  - The lava falls' splash is about a third as busy and lower, and its hiss is much quieter and fades with distance.
  - Creatures begun (2D Phase 8 bestiary, no horned devils by the user's choice): 12 flameskulls (7 can reach Chuck: on the road and the ramp; 5 over the lava) and 11 fire snakes (the temple snake with a burning skin, following the ground) in the hills, the wastes and before the gate.
  - Not built yet: lemures, spined devils, the Pit Fiend colossus.
  - Editor: 17/17 trials (new `skulls`, `fire_snakes`; `bombs` became `ramp`) and the fall cutscene pass. Package verified first time (182 passes), promoted as PhlegethosCreatures. Not played by hand.
  - See [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md) and [regions/PHLEGETHOS.md](regions/PHLEGETHOS.md#creatures).
- **Phlegethos landing hills, hot cracks, fall splash, light and spawns (November 16, Claude):**
  - Chuck now lands in a new hilly land mass before the arrival plain. A winding flagstone path runs about 85 m over two rises to the plain's neck. No hazards yet; creatures come later.
  - The road's lava geysers and their visuals were removed. The ground is kept for the flame skulls planned there.
  - The basalt's hot cracks now follow the user's goal image (`References/Phlegethos/phlegethos-goal-hot-cracks.png`): broad bevelled plates, cracks a hand wide with a yellow core and fire in them, lit lips, and dark hairlines.
  - The lava falls' feet throw molten spray in arcs, with boiling domes, smoke, a flickering glow and a hiss.
  - The region is a little brighter.
  - Spawns went from 6 to 13 (menu columns 7 and 8).
  - Editor: 15/15 trials (new `hills` trial) and the fall cutscene pass. The package was verified first time (182 passes) and promoted as PhlegethosHills. Not played by hand.
  - See [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **Phlegethos lava from CC0 scans (November 16, Claude):**
  - ambientCG Lava001 and Lava005 (CC0) drive a rewritten `M_PhlegLava`, toward the user's two goal images.
  - The lava sea: rounded dark crust plates on thin bright veins, opening into molten pools with swirling lines; no stripes or horizon grid.
  - Flows, rivers and falls: bright melt with darker red streaks, moving with their speed.
  - Editor: 14/14 trials and the fall cutscene pass. Package verified first time (182 passes); promoted as PhlegethosLava. Not played by hand.
  - Open: no spray or steam at the falls; the basalt's straight glowing cracks; the goal's columns. See [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **Phlegethos geysers, badlands and the wastes (November 16, Claude):**
  - The road's geysers now visibly arc onto a warning mark, and burn only there.
  - Inaccessible badlands with lava rivers, flows, fire rain and a distant city of fire replace most of the open lava.
  - The fortress moved 153 m out, behind the wastes: open broken ground with a winding flagstone path.
  - The cutscene's crane is higher and wider.
  - Editor: 14/14 trials and the fall cutscene pass. Three package verifications failed on flaky checks in other regions; the fourth rerun passed (182 passes) and was promoted as PhlegethosWastes.
  - See [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **Phlegethos second look pass and hell lightning (November 15, Claude):** faceted basalt crags over the slabs, cliffs, chimney and mesa (plain collision boxes kept underneath); a dark red-orange sky with billowing cloud; crusted lava with Voronoi plates, glowing seams and flow streaks; glowing cracks on rock faces; a far volcano and ranges rescaled so the sky shows; a rising ash plume; and forked red lightning with return-stroke flashes that light the sky and the stage, with delayed thunder. Strikes come faster on the ascent and while the volcano erupts. Phlegethos 13/13, the fall cutscene and the full package verification (182 passes) ran; promoted as PhlegethosLook. Details in [regions/PHLEGETHOS.md](regions/PHLEGETHOS.md) and [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **Phlegethos and the fall into it (November 14, Claude):**
  - The ship's storm ending now leads into a 67 s fall cutscene on the fall-to-Chult score, cut one phrase later. Chuck falls past the volcano, dies his quiet death on the basalt, is summoned back, looks round and takes a drag; the camera cranes over the region as the volcano erupts.
  - Phlegethos is built as one parkour stage in six stretches to the shut fortress gate, each with a checkpoint (menu column 7). It has a lava road with geysers, a column lake with sinking columns and a slab wall run, a gorge crossed by wall run and hanging chains, an ascent under lava bombs with crumbling steps and a wall-jump chimney, and the idol processional. Lava is an Astral death.
  - The user's two scores play; Phlegethos_2 starts from the ascent.
  - The look follows the user's goal art (`References/Phlegethos/`). CC0 Poly Haven and ambientCG textures come from `Tools/Fetch-Phlegethos.ps1`.
  - Not built: creatures, the trio vs the Pit Fiend, the Feywild river.
  - Also fixed: a sea knocking Chuck into the air on deck restarted the captain's 30 s count for the clear order.
  - Verified: Verify-Package 182, Phlegethos 13/13, fall cutscene and ship ending passing. Not played by hand.
  - Plan and gaps: [regions/PHLEGETHOS.md](regions/PHLEGETHOS.md). Launcher: Phlegethos.
- **Playtester ship faults fixed (November 14, Claude):** Chuck no longer catches an edge with no room to hang under it (he was left inside the lumber stack over the crawlway and inside the hull under a gunport); the crawlway's crawl space stops at its roof; the galley chef no longer walks into him; a safety net moves him out after half a second inside solid. Ship playtest limit now 0. Launcher: PlaytestFixes.
- **The robot playtester (November 14, Claude):** `-ChuckPlaytest=<checkpoint>` (PlaytestAudit.cpp) drives Chuck with seeded random input for 90 s and reports where he gets inside geometry, stuck or out of the world, with a planted probe. Verify-Package runs it on all three regions (limits 0/0/2). It found two ship faults, not fixed yet: the crawlway mouth (the crawl restarts every frame inside the stone) and the hull under the gunport. Also fixed: `GetGaitName()` had no name for Thrown. Launcher: Playtest.
- **Motion and sound audits (November 13, Claude):** `-ChuckMotionAudit=<checkpoint>` (MotionAudit.cpp) records every animated mesh near Chuck for 15 s while he idles, walks, stops and slashes, and finds one-frame pops and jitter. `-ChuckSoundAudit=<checkpoint>` (SoundAudit.cpp) puts the listener at places behind walls, floors and rock and finds sounds heard through them, with a planted probe sound. `Tools/Check-VoiceLoudness.py` reports voice files off their speaker's level. Verify-Package runs both audits on all three regions against baselines. The findings (loop-seam pops on the keeper and the ship's dancer, fencers' thumbs; temple sounds heard above ground; the smith's voice +5.5 dB) are in [AUTOMATION-DEFECT-CATALOG.md](AUTOMATION-DEFECT-CATALOG.md) and are not fixed yet. The ship's galley stove funnel no longer rises through the deck (user's request).
- **The world audit (November 13, Claude):** `-ChuckWorldAudit=<checkpoint>` (WorldAudit.cpp) checks every region for walk-through solid-looking meshes and floating props, with planted probes and an allow list (`Content/Data/Audit/Allow.txt`). Verify-Package runs it on Waterdeep, Chult and the ship and fails if counts rise above the baseline (Waterdeep 18 pantry crocks / 117 floating to triage; Chult and ship 0). Fixed: walk-through tower cap, Chult palms and back trees. Launcher: WorldAudit.
- **The defect catalog (November 13, Claude, documentation only):** [AUTOMATION-DEFECT-CATALOG.md](AUTOMATION-DEFECT-CATALOG.md) lists the kinds of problem the user has corrected by hand, what checks them today and a proposed audit for every map, as the first step towards automated checking. Nothing built; the launcher is unchanged.
- **Saving and a pause menu; build tooling (November 13, Claude):** Esc / Start opens a pause menu (Resume, Save Game, Quit Game); one save slot resumes at the checkpoint Chuck last reached, with Continue on the title. New tools: shot lists (`Tools/Take-Shots.ps1`), a placement table (`Content/Data/Placements/`), a light-on-hair audit; the editor smoke test's 7 old failures fixed; October logs archived; local LFS cache 21 GB to 3.6 GB. Details in [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **The squiggle; thrown by the leg (November 12, night, Claude):**
  - Squiggle:
    - The earlier tail-twist change is off.
    - The squiggle was the tail jumping between frames (up to 18 cm at the tip), smeared by TAA.
    - Each tail bone now follows with a 45 ms lag and at most 360°/s.
    - Still open: whole-body pops at the start of the walk-start and slash cross-fades.
  - Skeleton grab:
    - It now takes Chuck by the ankle, rises and hucks him with an overhand throw (CMU mocap) in a random direction.
    - He hangs and kicks, tumbles through the air, crash-lands face down, skids and gets up.
    - Against a wall he slams back first, slides down and slumps (one more sanity).
  - Verified: skeleton 10/10 in the editor.
  - Verified: Verify-Package 182 (after a slow-machine night of timing failures in the traversal trials, which the old package failed too). In the launcher as Throw.
  - Not played by hand.
  - Details in [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **The user's 23-item list (November 12, Claude):**
  - Audio: no sewer zombies heard from the streets, no temple interior sounds outside, new CC0-based dinosaur voices (unauditioned).
  - Collision: the side gate's stone jambs by the sewer hatch, found by the new `-ChuckCollisionAudit`; the ship's mast cap, the tops round the masthead, the binnacle hood; a push out of any sanctum pier.
  - Chuck: the tail's twist taken off (the squiggle); landing leaves still; 1.6 s fall into the gorge; a real forward swing before big leaps; ladders stick-up/stick-down.
  - Chult: dino faces no longer smeared (head UVs; meshes reimported, materials kept); T-rex 15% larger and clear of the first two giants; the river's path zombies only by the river.
  - Temple: the skeleton's stoop grabs and throws him in a random direction.
  - Ship: hammocks re-hung, a new bed, stove and lumber stack, the seated pirate louder, the storm crew's jitter fixed (a phase bug).
  - Verified: editor suites (ship 22/22, skeleton, T-rex, bridge, river, canopy, raptor, fall) and Verify-Package 182. In the launcher as ListFix. Not played by hand.
  - Details in [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **The ship spruced up; up from any hang (November 11, Claude):** the view through the rubble crevice's crack is now the ship's own lumber crawlway (stacked boards, plank floor, stone mouth, the compartment beyond) instead of a striped box; a domed, iron-banded, brass-studded treasure chest; an ornate Persian-style rug (procedural texture, fringe); smoother hammocks with hem cords, fanned clews and blankets; jute sacks with dog-eared bottoms, tied necks and frilled mouths. Climbing: holding up (or jump) while hanging now pulls him onto a narrow top and stands him on it (rail caps), or hops him up to the next edge within 60 cm (a double rail's middle bar to its cap). Verified: ship 22/22 in the editor and the package (new `rail_climb` trial), Verify-Package 182. In the launcher as ShipSpruce. Not played by hand. Details in [SHIP.md](SHIP.md#spruced-up-the-cracks-view-the-chest-the-rug-hammocks-sacks-up-from-any-hang-november-11).
- **Ship storm fixes (November 10, Claude):** larboard and starboard are now on their real sides (the code had them mirrored). The intense storm's lines are louder over a deeper duck. The guide lights come on only after the orders are spoken. Jeffries' strain and choke sounds are gone. The captain pauses longer before "rue the day". After the first reef, he can cross the main yard's middle with a pumped swing and a leap. Details in [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **The tavern's rubbish bin (November 10, Claude):** a sawn-down cask with its lid knocked off and kitchen refuse in it stands in the alley behind the tavern, the bin the keeper's night line mentions. Details in [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **The heroes' hair fixed in the beholder encounter (November 9, Claude):** strand self-shadowing (hair voxelization) now switches on only near the temple heroes, so the sanctum's unshadowed lights no longer turn the fighter's dark hair grey or the ranger's red hair pale; the ranger's roots and the wizard's white were retuned to match. Details in [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **The storm ending's knock-down (November 9, Claude):** the storm's lines are louder and the storm sinks under them. In the cutscene a great sea knocks the brig over and Chuck loses his grip on the yardarm (new clips `SwingSlip`, `FallFlail`) and falls straight down into the burning rupture. New wide shots of her in the storm: SeaLevel, Aerial, Astern, Comber. Details in [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **The ship's gold glow softened; no purple hair (November 9, Claude):** the main-top golden leaf (`SetSoftAura`) and the ending's guide lights are a gentle warm glow with shadowed lights; the storm's and cutscene's purple rupture lights cast shadows, so Jeffries' hair and the crew's beards no longer blaze purple through the mast. Details in [agent-handoffs/CLAUDE.md](agent-handoffs/CLAUDE.md).
- **The storm ending's ruptures reworked (November 9, Claude):** they are holes in the sea now, not flat discs. The sea pours down the sides of each, the Astral ones are lit violet from below over a nebula, and the burning one opens onto cracked basalt over molten rock. The burning and below shots were moved clear of the sails. Details are in [regions/SHIP-STORM-ENDING.md](regions/SHIP-STORM-ENDING.md#what-was-built-2026-11-08).
- **The ship's storm ending built, with all 61 voiced lines (November 8, Claude):** the reef at both main yardarms, the fore ratlines carried away, the golden-leaf leap from the main top to the fore top (ship only), up the fore topmast shrouds, the fore topsail cutscene and the fall into a burning rupture, ending on the end card (the fall into Phlegethos is not made). Guidance lines and background orders as planned. Details, and where it differs from the plan, are in [regions/SHIP-STORM-ENDING.md](regions/SHIP-STORM-ENDING.md#what-was-built-2026-11-08).
- **The fore course clear of the ratlines; the masts solid to the truck; the landing's leaves (November 8, Claude):** the fore course's clews come in to the ship's side, forward of the foremost shroud, with a sheet and tack to the rail, so the sail no longer runs through the fore ratlines (ship check: 0 crossings, 53 cm clear). The topmasts and topgallants have a hidden collision shell faired over the doubling, and the golden leaf's long climb now stays square to a thin pole, so he can climb from over the topsail yards to the truck (new trial `mast_climb`, every face of both masts). After the fall to Chult the litter thrown up when he lands settles in about a second and a half and lies still. Details in [SHIP.md](SHIP.md#the-fore-course-clear-of-the-ratlines-the-masts-solid-to-the-truck-the-landings-leaves-november-8). Verified: Verify-Package 182 passes, ship 21/21; Verify-Menu 44/44. In the launcher as Masts. Not played by hand.
- **All the ship's rope (November 8, Claude):** the standing rigging is tarred rope and the running rigging natural hemp (the storm lines' CC0 rope); Jeffries' lashings lie taut round his body and the mast without passing through him (tested: under 0.6 cm); the floating coil below deck is on the floor and the ship check now catches any coil off its surface. Details in [SHIP.md](SHIP.md#all-the-ships-rope-jeffries-lashings-the-floating-coil-november-8). Launcher promoted as Rigging.
- **The ship storm's voice takes split (November 8, Claude):** the user's ElevenLabs takes for the storm ending (one file per script section) are cut into 61 lines: `SourceAssets/NPCs/Voice/ShipStorm/` (originals + `lines.json` with speaker, text, start/end), and `Tools/split_ship_storm_voice.py` writes the clips to `Local/ShipStormVoice`. The cut points were found from silences, Windows' offline speech recognizer and alignment in script order, then checked clip by clip ([regions/SHIP-STORM-ENDING.md](regions/SHIP-STORM-ENDING.md#the-voice-takes)). Not in the game yet; the launcher is unchanged.
- **The ship's new ending planned (November 8, Claude, documentation only):** [regions/SHIP-STORM-ENDING.md](regions/SHIP-STORM-ENDING.md). The reef points on the main yard, the fore rigging carried away, the golden-leaf leap from the main top to the fore top, the fore topmast shrouds to the crosstrees, the cutscene on the fore topsail yard with the ruptures and Jeffries, and the fall into a Phlegethos rupture. The user's storm lines plus proposed lines (marked, awaiting approval), guidance lines by situation and nautical notes. Nothing built or tested; the launcher is unchanged.
- **The storm's lines as rope (November 7, Claude):** the user's request; details in [SHIP.md](SHIP.md#the-storms-lines-as-rope-november-7).
  - The lines the crew haul in the storm are now three-strand hemp rope (CC0 ambientCG Rope001 textures) bending smoothly: over lead blocks stropped to the deck, through each man's fists, slack to the deck and coiled down; the halyard goes over a fife-rail pin. The strands run along as it is hauled.
  - Verified: Verify-Package 182 passes, ship 20/20 (rope within 1 cm of every gripping fist, no turn over 18°); Verify-Menu 44/44. In the launcher as Rope. Not played by hand.
  - The user's plot change (not built): no plank walk; reef points on the main, then the fore ratlines torn loose, the gold-cigarette jump to the foremast, knocked into a Hell rupture, the fall to Pythegoes.
- **The nets' feet on deck, every yard, the door frames (November 5, night, Claude):** the user's follow-up; details in [SHIP.md](SHIP.md#follow-up-the-nets-feet-on-deck-every-yard-the-door-frames-november-5-night).
  - The climb starts at a short net rising from a sheer pole on the deck, lashed to the stanchions' feet, leaning out over the rail into the shrouds.
  - Brachiation on both course yards and both topsail yards (40 grips); from the top of the topmast shrouds he reaches up onto the topsail yard. The sails give way round him.
  - The door frames below decks no longer flicker (no shared faces).
  - Verified: ship test 20/20 editor and package; Verify-Package 182 passes; Verify-Menu 44/44. In the launcher as RatlinesYards. Not played by hand.
- **The ship's ratlines climbable; climbing sideways (November 5, evening, Claude):** the user's request; details in [SHIP.md](SHIP.md#the-ratlines-and-climbing-sideways-november-5).
  - The rope ladder to the main top (and its lubber's hole) is gone. All eight ratline nets are climbed: both masts' lower shrouds from the deck (up the bulwark, over the rail, round onto the outer face, over the top's rim) and their topmast shrouds from the tops (up to under the crosstrees). Walking out over a top's rim at the lower shrouds' heads lowers him onto them.
  - The lower shrouds now end at the tops' rims (they ran under the tops to the mastheads).
  - Sideways: across a net with the stick (up to 45 cm either way, narrowing upward), and across any wall climb when the stick is held clearly across it, including round the golden leaf's giant trunks.
  - Verified: ship test 20/20 (new `ratlines` trial) in the editor and the package; Verify-Package 182 passes (`Local/verify-package-20261105-160832.log`); golden-leaf trees 0 and 1 pass; Verify-Menu 44/44. In the launcher as Ratlines.
  - Not yet: no clip for climbing across (the climb clip plays); not played by hand.
- **The heroes' distant LODs fixed (November 5, Claude):** the user's follow-up (the beard still grey and the skirt still white in play). From the gallery the heroes draw reduced LODs whose material maps were stale (the wizard's skirt drew white, the fighter's beard shade as mail). They now draw their own materials, and the hero import repairs it after regenerating LODs. Details in [CHULT-TEMPLE-HEROES.md](CHULT-TEMPLE-HEROES.md#follow-up-the-distant-lods-november-4-night). Verified: forced-LOD captures in the editor and the package; Verify-Package 182 passes (on the second run; the first failed only a borderline roll-drift check, which passed rerun); Verify-Menu 43/43. In the launcher as HeroLod.
- **The fighter's beard and the wizard's robe (November 4, night, Claude):** the user's request; details in [CHULT-TEMPLE-HEROES.md](CHULT-TEMPLE-HEROES.md#the-fighters-beard-and-the-wizards-robe-november-4).
  - The fighter's beard is a deep young brown with dark roots and a matte finish. It read grey because strands lost their self-shadowing on October 30.
  - The light from the wizard's own effects (his gem's gather and cast, the seal's glow and flash, the sea tear's under-floor light) is cut by about half or more, so his dark velvet no longer blows out white. The effects themselves are as bright as before.
  - Verified: sanctum captures; Verify-Package 182 passes; Verify-Menu 43/43. In the launcher as HeroLook.
- **The Fireball's damage in the rubble map (November 4, later, Claude):** the user's request; details in [CHULT-TEMPLE-RUBBLE.md](CHULT-TEMPLE-RUBBLE.md#the-fireballs-damage).
  - Fires, by distance from where the Fireball burst:
    - 7 torches were knocked off their mounts onto the floor, half still smouldering;
    - 4 were blown out;
    - one great fire bowl was knocked over with its embers burning, and the other went cold;
    - the far fires still burn.
  - Soot (a new `M_TempleScorch` decal) lies under the blast, across the dais and up the end wall, on the serpent colossi and guardian serpents, on the rubble near the blast and under each knocked torch.
  - Cracks run down the walls and across the vault; each toppled pier has a roof hole above it; and the water-world rip the wizard was sealing is open, with a slab half over it.
  - Verified: the rubble test uncooked and packaged; Verify-Package 182 passes; Verify-Menu 43/43. In the launcher as FireballDamage.
  - Not yet: the rip's sea reads paler than the sanctum's; the soot is decals only; the cracks are flat lines; not played by hand.
- **The rubble map is the sanctum fallen in (November 4, Claude):** the user's request and follow-up; details in [CHULT-TEMPLE-RUBBLE.md](CHULT-TEMPLE-RUBBLE.md).
  - The Fireball now throws Chuck into the sanctum itself, partly collapsed. It is built by the sanctum's own builder and set 40 m under the real hall: the same walls, piers, dais, idols and torches. Only the sanctum's torches, braziers and fire bowls light it.
  - What came down:
    - the balcony's middle 16 m fell into the Astral pool, its broken ends sagging;
    - both stairs broke in the middle into new Astral ruptures;
    - two piers toppled;
    - four holes opened in the vault, with earth and roots over them;
    - the arch high in the wall is walled with rubble.
  - Every piece of rubble lies under one of those sources, and the test fails on any that does not (unsourced=0), floats, or stacks up past 1.4 m.
  - The crevice now opens under the −S stair; the lane crosses the hall to it.
  - Verified: the rubble test uncooked and packaged; Verify-Package 182 passes (one earlier run failed the tunnels' long run-through on a spike-pit death, and it passed on a rerun); Verify-Menu 43/43. In the launcher as SanctumFallen.
  - Not yet: played by hand; the rubble is plain boxes; the stairs' breaks are straight cuts; the frame time with the copy's extra lights is not measured.
- **The chest, the trigger and the storm (November 3–4, Claude):** the user's request; the plank is not built yet. Details in [SHIP.md](SHIP.md#the-chest-the-trigger-and-the-storm-november-3).
  - The captain's chest opens (scratch or interact) and drops a golden carton: 40 cigarettes and the stamina lock, taken once. When the 2D game's seven conditions are met, a storm rolls in over about a minute and keeps on.
  - The storm brings:
    - dark storm cloud, a grey light and haze;
    - a storm swell, with the ship rolling about 6.5°;
    - slanted rain with splashes, and seas coming over the bow and the weather rail;
    - forked lightning lighting the ship, and thunder after it;
    - recorded CC0 rain, gale, canvas, sea, slams and thunder, mixed for on deck and below decks. The music ducks under it.
  - The new **Ship Storm (dev)** checkpoint starts on deck with the storm coming.
  - Verified: ship test 18/18 uncooked and packaged; Verify-Package 182 passes; Verify-Menu 43/43; in the launcher as Storm.
  - Not yet: heard on speakers, played by hand, an end to the storm, the crew reacting to it, a wet deck. A faint speckle shows on edges at a flash.
- **The ship heard (November 3, Claude):** recorded CC0 sword clashes, swishes and scrapes for the fencers, deck feet for the fencers and the dancer, the sea along the hull and the wind in the rigging on deck, lapping below; the rats heard only in the hold; creaks quieter. Details in [SHIP.md](SHIP.md#the-ship-heard-november-3).
- **The fencers' fight made harder (November 3, Claude):** the user's request; details in [SHIP.md](SHIP.md#the-fight-made-harder-november-3).
  - Each eight-beat phrase is now a run of four to six blows, mostly riposted, of seven kinds: cuts at the head, flank and leg, a lunging thrust, a feint, a beat and lunge escaped by leaping back, and a bind with the blades crossed near the hilts. Every fifth phrase they circle and the pair turns on the deck.
  - The sword moves through 20 positions on smooth curves (sweeping through a wind-up, stopping dead where a blow lands or a parry holds), each blow aimed at the other's blade near his hilt, so steel meets steel. Shoulders, hips, knees, lean, quicker steps and the free arm go with it.
  - Verified: ship test 15/15 with a new blade-contact check (packaged run: 506 of 506 blows touching, worst 2.3 cm); Verify-Package 182 passes, Verify-Menu 42/42; in the launcher as Fencing. Reviewed from still sequences only; not watched in motion or played by hand; no steel sound yet.
- **Fixes on deck and below (November 2, late night, Claude):** the user's six requests; details in [SHIP.md](SHIP.md#fixes-on-deck-and-below-november-2-night).
  - The flag is larger (2.6 x 1.65 m) and flies from the spanker gaff's peak over the quarterdeck, on a halyard, where a ship like this wore its colours; the main truck is bare.
  - The "floating mop" was a hammock lanyard poking up through the deck at the quarterdeck break; those two hammocks now hang forward of the break, and all eight hang 50 cm lower.
  - The temple blocks in the arrival compartment are now a pile of the ship's spare lumber; the crawlway comes out through a small piece of temple stone ringed with the cellar's oil haze. Collision unchanged.
  - The dancer dances on the planking forward of the main hatch grating (the cheering pirate moved a little to make room).
  - The captain's cutlass stands before his right foot; he reaches for it over 1.1 s, his hand opening and closing round the grip, the thumb toward the blade; his fist is scaled to his halfling hand (0.68).
  - Verified (Verify-Package 182 passes, ship test 15/15; Verify-Menu 42/42) and in the launcher as ShipFixes. Not played by hand.
- **The concertina version on deck (November 2, night, Claude):** the user's request; details in [SHIP.md](SHIP.md#below-decks-and-above-the-concertina-version-november-2).
  - Below decks the ship track plays; on the weather deck the user's concertina version takes over at the matching moment of the tune (a 2 s crossfade after 0.4 s on deck), and back again going down.
  - The two recordings differ in tempo (135.7 vs 129.0 bpm) and the concertina plays the opening phrase once, so `Tools/align_ship_music.py` maps one onto the other by harmony and note onsets (`ShipMusicMap.inl`, generated). The crew's beat follows whichever track plays, counted on without a jump.
  - On deck the concertina is heard everywhere, a little louder near its player (x1.3 next to him, x0.75 at the far end) and placed toward him when close.
  - Verified (Verify-Package 182 passes, ship test 15/15 with two new music trials; Verify-Menu 42/42) and in the launcher as Concertina. Not heard on speakers or played by hand.
- **The pirate captain and the flag (November 2, Claude):** the user's request; details in [SHIP.md](SHIP.md#the-captain-and-the-flag-november-2).
  - The captain, a halfling on tall platform boots from the user's pictures, is on the quarterdeck from the start (in the 2D game he appears only at the trigger). He wears a burgundy gold-braided frock coat and a tricorn, and has a handlebar moustache.
  - He stands with his fists on his hips beside his cutlass, which is planted in the deck. Every 28 s he pulls it out and holds it up, then plants it again. He has no lines yet, and what he does at the trigger is to be decided with the user.
  - The user's mustachioed skull-and-cutlasses flag flies from the main truck.
  - Verified (Verify-Package 182 passes, ship test 15/15 with the captain check; Verify-Menu 42/42) and in the launcher as Captain. Not played by hand.
- **The ship's crew (November 2, Claude):** milestone 3 of [regions/SHIP.md](regions/SHIP.md); details in [SHIP.md](SHIP.md#milestone-3-the-crew-november-2).
  - Eight mustachioed pirates (the user: moustaches, no beards; all men for now), in tricorns, sashes and headscarves: the chef in the galley, the seated pirate at the mess table, and on deck the concertina player, the cheering pirate, the dancer, two fencers and Jeffries tied to the main mast.
  - Each performs on the ship track's beat (136.12 bpm, measured from the track): squeezing the concertina, toasting and drinking, a jig, eight-beat fencing phrases, Jeffries heaving at his ropes.
  - The 2D first and repeat lines, word for word, as subtitles; no voices yet.
  - The chef sees the rat in the galley, calls out and chases it with his cleaver (one Sanity a blow); the rat outruns him and is safe under the tables. The fencers' feet and bodies cost one Sanity; their blades pass over his head.
  - Verified (Verify-Package 182 passes, ship test 15/15 with the music check; Verify-Menu 42/42) and in the launcher as ShipCrew. Not played by hand.
- **The ship's weather deck, rig and sea (November 2, Claude):** milestone 2 of [regions/SHIP.md](regions/SHIP.md); details in [SHIP.md](SHIP.md#milestone-2-the-weather-deck-the-rig-and-the-sea-november-2).
  - The weather deck is open to the sky: post-and-rail bulwarks, the quarterdeck with its break ladders, the companion ladder from the crew quarters, the helm, binnacle, skylight, capstan, bell, windlass, anchors and deck stores.
  - Two masts with tops, yards and full standing and running rigging. Eight canvas sails (two-sided, sunlit through) breathe with the swell; the main course is furled. A black flag.
  - Optional climb: a rope ladder up to the main top (the lookout's jar), then hand over hand out along the main yard (12 grips).
  - A real sea round the hull out to the horizon, with travelling waves, foam at the hull, bow and wake. The sea, sky and sun rock round the still hull (1.5° roll, 0.6° pitch); no camera roll.
  - The user's ship track (`SW_Ship`) loops aboard from the escape's arrival on.
  - New Ship Deck checkpoint. Verified (Verify-Package 182 passes, ship test 12/12, music loop check; Verify-Menu 42/42) and in the launcher as ShipDeck. Not played by hand; music not heard on speakers.
- **The pirate ship begins (November 1, Claude):** the Phase 7 plan [regions/SHIP.md](regions/SHIP.md) is approved, and milestone 1 is built ([SHIP.md](SHIP.md)).
  - Crawling to the end of the rubble crevice plays the 2D escape: black, then he crawls out of temple masonry grown through a ship's timbers into a lamplit sail locker, gets up and looks out through broken planking at the open sea. Esc skips.
  - Below decks, in one continuous human-scale ship at sea: the arrival compartment, the galley, the crew quarters (hammocks, round mess table), the captain's cabin (stern windows, bed, the closed chest) and the hold (cargo, shelves, 22 jars, 16 rats). A ladder joins the hold to the deck above it.
  - Synthesised sea wash and creaks (the ship track came November 2). Five Dev Checkpoints in a sixth column.
  - Verified (Verify-Package 182 passes, ship test included; Verify-Menu 41/41) and in the launcher. Not played by hand.
- **Brachiation swing (October 31, reworked November 1 and 2, Claude):** leaps longer than 165 cm (the bridge's big gaps, the canopy's tree-to-tree gaps) need a real swing. One full swing back, then forward, is enough: pushing forward on the forward stroke pumps harder the further back he went, and a jump pressed anywhere on that forward stroke (or just as it tops out) makes the gap. Holding the stick one way, letting it go, or holding forward and jumping on falls short (49–154 cm of a 175–185 cm gap); one swing back then forward reaches about 204–212 cm. He leaves the grip at the speed he was swinging and catches still swinging. Under the bridge the arc is limited (44° front, 38° back): 69 of 3624 frames go more than 1 cm into a plank, 2.6 cm at worst. See [BRACHIATION.md](BRACHIATION.md). Verified (Verify-Package, 182 passes; bridge 11/11) and in the launcher as Swing4.
- **Strand hair (October 28, Claude):** every haired human and hero has Unreal strand grooms (hair, beards, braids) from the CC0 MakeHuman hair editor pack, fitted by `Tools/npc_strands.py` and attached rigidly to the head, jaw or upper spine. The tavern keeper has a face rig. See SourceAssets/NPCs/README.md ("Strand hair").
- **NPC faces and beards (October 28, Claude):** every human NPC and temple hero.
  - Bearded ones (dwarf, tavern keeper, gnome, sailor, fighter, wizard) show their lips through the beard: the moustache rests on the lip's border, and the hair under the lower lip is short and set back.
  - Beards are finer.
  - Speaking mouths show teeth and a tongue.
  - Skin is subsurface with a pore and fine-line relief, its glow following each skin's colour.
  - Brows are softer.
  - Details: [SourceAssets/NPCs/README.md](../SourceAssets/NPCs/README.md). The dwarf's bushy beard still hides much of his mouth from very close below. Verified (Verify-Package, 182 passes) and in the launcher.
- **Golden leaf (October 15, Codex):** Premium Buhetian Halfling Leaf gives a 45-second maximum-stamina lock, continuous wall climb and gold stamina glow/countdown. Since a950552 the pickups look like ordinary cigarettes in a glowing gold aura, with four round each of the first two giants (a trail from the road side to each climb); both climbs reach the fork and first grip; death/reset restores them ([CHULT-GOLDEN-LEAF.md](CHULT-GOLDEN-LEAF.md)). Verified and in the launcher.
- **T-rex (October 15, Claude):** Quaternius's CC0 T-Rex (downloaded with approval), 12 m, rules the giants' ground: patrols, roars, outstrides his sprint, one bite kills; safe up in the giants; never leaves S 35600–50400 ([CHULT-TREX.md](CHULT-TREX.md)). Since 1640622 the raptors and T-rex keep their feet on the ground (idle and walking) and have a matte, weathered hide; verified and in the launcher.
- **Temple exterior (October 15–17, Claude):** since October 16 a mega temple after the user's reference: the 2D map 5 pyramid twice over, joined to a Khmer-style central temple (three terraces, naga stair to the sanctuary's dark doorway, now the Phase 6 way in, a 44 m conical spire, eight corner towers, two gate pavilions); the precinct floor widens to |T|≤105 m; jungle retakes the plaza and ledges, the old road stays clear up the middle, and the back is closed by dense growth over a hidden wall; skull-stake avenue, stelae and **Chult Temple** spawn/checkpoint as before ([CHULT-TEMPLE.md](CHULT-TEMPLE.md)). Since cf7708b the user's "Chult 3" scores the last stretch of road and the precinct, its swell timed to the reveal, and the masonry's hollow undersides and balustrade ends are closed. Since 4c46eea the summit houses, gate pavilions and top-terrace corner towers open into eight small torch-lit ceremonial rooms holding 30 tan jars and 10 new clay urns, all breakable for cigarettes; since c504d94 the skull stakes carry a CC0 skull on lashed bark poles and the serpent heads and idols are modelled statues. Verified and in the launcher.
- **Temple interior (October 20, Claude):** the sanctuary's doorway leads down a hidden stair in the masonry and round a 12 m well (an Astral pit at its foot) to 2D maps 1-4 rebuilt under the precinct: the Great Hall, a spike-band corridor, a pier hall split by an Astral rift (collapsing slabs or brachiation rings) and a serpent-mouth dart gallery, ending at a choked arch. Torch-lit on its own light channel with its own exposure; 17 synthesised trap sounds; five new spawns/Dev Checkpoints. Skeletons, the snake chamber and later maps are next ([CHULT-TEMPLE-INTERIOR.md](CHULT-TEMPLE-INTERIOR.md)). Verified and in the launcher.
- **Temple skeletons (October 21, Claude):** 17 realistic human skeletons (Blender Studio's CC0 model, CMU motion capture) in the spike corridor and pier hall, as the 2D maps place them: some stand guard, most lie among the bones and get up when he comes near; a stiff walk a little over his walking pace; a low kick, a floor grab and a swat, each landing only where its bones meet him; kept to their own gap or side of the rift; ten scratches and they fall flat ([CHULT-TEMPLE-SKELETONS.md](CHULT-TEMPLE-SKELETONS.md)). Verified and in the launcher.
- **Temple snakes and snake chamber (October 21, Claude):** the dart gallery's arch now opens into the 2D map 5 snake chamber: 28 × 20 m, five piers in lanes, serpent idols, a choked arch on to map 6, a **Temple Snakes** checkpoint. Twenty procedural 1.8 m pit vipers lie coiled through it. Each crawls by real lateral undulation (the body follows the head's track), rears into an S, strikes with jaws wide (a bite only where the snout reaches), and dies to one scratch ([CHULT-TEMPLE-SNAKES.md](CHULT-TEMPLE-SNAKES.md)). Verified and in the launcher.
- **Temple trap run (October 22, Claude):** the snake chamber's choked arch is now climbed: the rubble by mantles, then a 4 m wall-jump chimney to an upper level. There a parkour run follows:
  - spike pits crossed on the walls, with the new chained wall run;
  - an axe causeway, a fire hall and a saw passage (roll under);
  - a gauntlet of all four on one beat, then an antechamber whose way on is choked.

  Six new checkpoints ([CHULT-TEMPLE-RUN.md](CHULT-TEMPLE-RUN.md)). Since 3ce14ca the wall flamethrowers are a particle sim with Unity Labs' CC0 Houdini fire, flame and smoke flipbooks. Verified and in the launcher.
- **Astral wind and sanctum (October 22, Claude):** the trap run's antechamber now opens on winding tunnels (2D map 6): four 1.8 m legs and three 3 m bends. Each leg has a spike pit crossed only by wall runs kicked back and forth: one kick (4.6 m), two (9 m), two past broken walls (9 m), three (15 m). There are 24 sewer-style Astral ruptures in the floors, always walked round. Leg 4 opens onto the gallery of the sanctum (2D map 9): a 46 × 22 m hall with twin stairs, colonnades, idols, braziers and a dais. It is empty for now, the stage for the adventurers' beholder battle. Eight new checkpoints in a fifth column ([CHULT-TEMPLE-WIND.md](CHULT-TEMPLE-WIND.md)). Verified and in the launcher.
- **Temple heroes (October 23, Claude):** the 2D game's fighter, wizard and ranger now stand on the sanctum floor before the dais, fighting skeletons that rise out of the bones (three at a time while Chuck is in the hall; it is their fight, nothing hurts him yet).
  - New, much more detailed MPFB-based models: articulated plate with rolled edges and rivets on the fighter (sword, heater shield); robes, hat and gem staff on the wizard; mantle, quiver and longbow on the ranger.
  - Authored, physically driven combat motion: blade-led cuts at 26-32 m/s, the hips leading the chest leading the arm. The blade's actual sweep must meet the bones. A hit freezes both for 75-110 ms with a bone crack, splinters and dust; the level cut takes the skull off.
  - Shield blocks, spring-driven hit reactions, arrows that stand in the bone, the wizard's homing bolt.
  - Beholder still to come ([CHULT-TEMPLE-HEROES.md](CHULT-TEMPLE-HEROES.md)). Verified and in the launcher.
- **Temple music, shield, grander sanctum (October 23, Claude):**
  - "temple 2" plays from Temple Pits through the Astral wind, and "boss_battle" in the sanctum.
  - The fighter carries his heater shield across his forearm, and an intersection check finds no shield contact in any frame.
  - The sanctum is now 54 × 34 × 17.5 m: a 13 m gallery and 25 m stairs, great colonnades, colossi and a carved disc.
- **The heroes' arms and wrists (October 25, Claude):** the ranger's arm no longer goes through her body, and the fighter's sword wrist is no longer bent.
  - The arm solver now chooses each elbow for a natural wrist, clear of the body.
  - The fighter's sword turns about its blade to suit his wrist; its path and contacts are unchanged.
  - The ranger holds her bow as an archer does, the bow turned on its grip apart from her fist.
  - Several keys are reworked.
  - A new checker measures both problems on every frame.

  Details in [CHULT-TEMPLE-HEROES.md](CHULT-TEMPLE-HEROES.md#arms-and-wrists). Verified and in the launcher.
- **The heroes speak (October 25, Claude):** the fighter, wizard and ranger speak their 2D sanctum lines in the user's ElevenLabs takes, with subtitles; their jaws move and the boss music ducks.
  - Their calls start 8 s after Chuck comes into the sanctum, 2.8 s apart.
  - The argument before the Fireball starts 24 s after that, 1.2–2.2 s between its lines, and ends on "FIREBALL!!".
  - As the user asked, there is no Fireball, casting or cutscene yet: the fight goes on.
  - Leaving the sanctum for 4 s, or a respawn, restarts the scene.

  Details in [CHULT-TEMPLE-HEROES.md](CHULT-TEMPLE-HEROES.md#their-lines). Verified and in the launcher.
- **The wizard seals the sea tear (October 25, Claude):** he turns to the tear on his left and works it:
  - New authored clips: a braced, trembling 6 s sealing loop, with his palm pushed at the tear, the staff's gem high over it, and threads gathered and driven down twice a loop. A strain when the tear surges.
  - Threads of sea-green light run from his gem and hand to a web of light that knits inward from the tear's rim.
  - The tear surges back every 6–10 s in spray, tearing the web.
  - The beholder's cone shatters it. It never closes in the fight.

  Details in [CHULT-TEMPLE-HEROES.md](CHULT-TEMPLE-HEROES.md#sealing-the-sea-tear). Verified and in the launcher.
- **The beholder encounter finished (October 26, Claude):** an entrance cutscene as Chuck first comes out onto the gallery; the playable fight; then the heroes' argument as the Fireball cutscene, its blast throwing him into the **rubble map** at half Sanity. The rubble map is a caved-in chamber of fallen masonry and Astral ruptures with one lit lane to a **crawlable crevice**, which he crawls on all fours (a new `Crawl` clip; he goes down by himself in it). The crevice ends at a crack of lamplit timber: the escape onto the ship is next. [CHULT-TEMPLE-BEHOLDER.md](CHULT-TEMPLE-BEHOLDER.md#the-cutscenes), [CHULT-TEMPLE-RUBBLE.md](CHULT-TEMPLE-RUBBLE.md).
- **The beholder fights (October 25, Claude):** its attacks and movements for the planned battle (an entrance cutscene, the playable fight, the wizard's Fireball cutscene; the cutscenes were made on October 26). They follow the 5e beholder and the 2D game:
  - Eye rays from curling stalks, singly or in volleys of 2–3: disintegration (a skeleton goes to dust), enervation, telekinetic (a hero thrown), paralysing (held), fear (driven back).
  - The bite: a roaring lunge onto the fighter's shield; he answers with a rising cut.
  - The central eye's cone, the area attack: it looms, its gaze lights the cone's wedge as a searchlight, then a blast shakes the hall. It throws the heroes, snuffs the wizard's magic and flattens skeletons. Chuck in it loses two Sanity and is flung, unless he is out of the wedge or behind a pier. A beam passing through him costs one.
  - It drifts and banks between attacks and reels when the ranger's arrows (they stick), the wizard's bolts and the fighter's counter hit it.
  - Every move can be ordered by a script for the cutscenes.

  Details in [CHULT-TEMPLE-BEHOLDER.md](CHULT-TEMPLE-BEHOLDER.md#the-fight). Verified and in the launcher.
- **Chult's Astral matches the sewer's (October 24, Claude):** the Astral in Chult's ruptures (temple, tunnels, jungle wreck) lacked the sewer's stars and looked pale.
  - Two causes, both fixed in `M_AstralDepth` (`Tools/create_sewer_cave_materials.py -ChuckAstralOnly`):
    - Chult lies 25 km from the world origin, where the shader's floats lost the stars. Its position is now taken relative to Chult's landing spot first.
    - Chult's auto exposure brightened the self-lit Astral. It is now held at the sewer's fixed exposure.
  - Seen from far off, the stars hand over to larger cells, so they don't crowd into speckle.
  - Waterdeep is unchanged. Verified and in the launcher.
- **The sanctum's broken floor (October 24, Claude):**
  - Both stairs now stand on solid masonry, with a string course and plinth.
  - The floor between them, from under the gallery to 15 m out, is a cellar-style Astral rupture: a ragged hole with the Astral's well and an oil haze. The piers in it stand on broad floating islands of floor, each with a rubble clod hanging under it like the cellar's cheese island. A sprint leap off the stair's head dies in it; the same leap from 5 m down the stair clears it.
  - Four smaller cellar-style ruptures lie in the aisles.
  - To the wizard's left, a 1.1 m tear opens onto another world's open sea (the cellar's sky-hole kind, with its oil slick): a fall death.
  - Details in [CHULT-TEMPLE-WIND.md](CHULT-TEMPLE-WIND.md#the-sanctums-ruptures). Verified (Verify-Package, 182 passes) and in the launcher.
- **The beholder rebuilt after the user's references (October 24, Claude):** the user supplied a colour concept and a clay render and asked for "free resources where helpful". The beholder now has:
  - a lumpy cranium tapering to a chin;
  - a green slit-pupilled eye under a massive brow and stacked bags;
  - a huge open maw with rows of long fangs and a tongue lolling out;
  - ten thick question-mark eyestalks with big green eyes;
  - wet maroon skin. Its grain is ambientCG's CC0 Leather037 (`Tools/Fetch-BeholderSkin.ps1`).
  The modelling code is now `Tools/sdf_kit.py`; details in [CHULT-TEMPLE-BEHOLDER.md](CHULT-TEMPLE-BEHOLDER.md). Verify-Package passed on the first run (`Local/verify-package-20261024-135941.log`). Promoted as `BeholderRef`; the receipt names a766960.
- **Ranger's bow and the beholder (October 23–24, Claude):**
  - The ranger's longbow was strung inside-out (limbs curving away from the string). It is now braced properly: limbs toward her, string straight at 15 cm.
  - A beholder now hangs over the sanctum's dais where the heroes look: a 2.1 m mauve orb with a bulging red-irised eye under a scowling brow, heavy blinking lids, a fanged grin that snarls, chitin plates down its back, and ten ringed eyestalks that writhe and each watch someone. It is built procedurally in Blender (sculpt-detail bake) and posed live in code. It does not fight yet ([CHULT-TEMPLE-BEHOLDER.md](CHULT-TEMPLE-BEHOLDER.md)).
  - The far-bank zombie dodge check had become flaky. Its bot rolled 0.18 s into a zombie's windup, and a roll with the stick held ends at 0.56 s, so its immunity ran out 0.02 s after the bite. The launcher build failed it too. The bot now rolls at 0.34 s, mid-windup; five uncooked runs passed every trial on the first attempt. Tests turn zombie grabs off, so this check was never random.
  - Verified and in the launcher: Verify-Package passed (`Local/verify-package-20261024-113915.log`), including the packaged beholder trial. Promoted as `Beholder`; the receipt names 6374473.
- **Temple screen and far canopy (October 19, Claude):** 15 scenery giants (no grips) across the valley at the deep jungle's start hide the temple from the T-rex's trees. A light far canopy stands in for jungle trees beyond their 100 m draw distance ([CHULT-UPRIVER.md](CHULT-UPRIVER.md)). Verified and in the launcher.
- **Jungle birds (October 19, Claude):** scarlet and blue-and-gold macaws, modelled in Blender and flown in code (flapping two-part wings, banking, gliding). On the bridge a flock crosses just ahead of Chuck and a pair overtakes him low over his head, once each per crossing. Over the temple two wheels of pairs circle, two pairs fly a figure of eight, a pair swoops through his view every 15-24 s in the precinct, and a flock rises up the road at the reveal ([CHULT-BIRDS.md](CHULT-BIRDS.md)). Verified and in the launcher.
- **Upriver (October 15, Claude):** the far bank now runs 360 m past the river's old end: a spring-fed source fall, twelve giant brachiation trees (crotches 15–17 m, the later T-rex zone, now reached using the golden cigarette, plus a dev checkpoint), then dense jungle to the temple's space; the road continues; far-bank deaths return to their stretch's spawn; every Chult spawn point has a Dev Checkpoint ([CHULT-UPRIVER.md](CHULT-UPRIVER.md)). Verified and in the launcher.
- **Ancient road:** dry-bank, overgrown paving remnants now run from the cliffs behind the landing through the grove/raptor territory, align with both bridge ends, then follow the far river to its current upstream limit ([CHULT-PATH.md](CHULT-PATH.md)). Verified in the root launcher, including route/geometry checks and six actual walks.
- **Gorge and light:** Claude rebuilt the bridge gorge, both walls, both rims, the falls and the vista: stratified walls with rolled rims, benches, undercuts and plunge alcoves, hanging valleys, 18 falls plunging into a mist sea, and one blended rock/jungle material ([CHULT-GORGE.md](CHULT-GORGE.md), superseding the geometry in CHULT-VISTA.md). Shade is lifted by a stronger sky term, an unshadowed bounce fill and local exposure. The far bank's floors are unchanged and its land beyond them is scenery, available for the later walkable expansion.
- **Vegetation/mist:** additive fern/broad-leaf colonies, mossy outcrops, trees and ruin creepers plus low mist and cooler sunlight are in the verified launcher build ([CHULT-OVERGROWTH.md](CHULT-OVERGROWTH.md)). Existing setting elements remain; art is still below the reference.
- **Cliffs/watercourse:** the far-bank extension adds a broad meandering river and ~49 m waterfall ([CHULT-RIVER.md](CHULT-RIVER.md)). Opposite it, varied rock shoulders, forest-to-rock planting and a 3 m source cascade feed a continuous shallow creek to a roughly 47 m canyon cascade ([CHULT-CLIFFS.md](CHULT-CLIFFS.md), [CHULT-WATERCOURSE.md](CHULT-WATERCOURSE.md)). Authored canopy/ruin/bridge coordinates remain; scenery is still below the references and needs human play/camera review.
- **Canyon/bridge:** the broken horizontal-plank rope bridge is crossed hanging from 31 surviving planks, both ways, with its own score ("Chult 2") on the bridge and far side ([CHULT-BRIDGE.md](CHULT-BRIDGE.md)).
- **Jungle life:** fifteen landing-side zombies plus **72 river zombies** (16 close path attackers, eight road-shoulder singles, 24 inland and 24 across the river), five canopy raptors and the existing zombie grab-and-bite are in the verified launcher ([CHULT-LIFE.md](CHULT-LIFE.md)). The 24 path/shoulder zombies now mill slowly near home amid 16 additional low fog pools along both banks. Three live dodge routes produce attacks and finish at 3 Sanity; human whole-route difficulty/camera review remains.
- **Props grounded, see-through undergrowth, flipbook fire (October 27, Claude):** every Chult tree is lowered onto the ground under its foot when the set loads (70 over drops removed), the two fallen logs are capped and solid, and the four temple jars inside masonry are moved out ([CHULT-PROP-AUDIT.md](CHULT-PROP-AUDIT.md)). Leaves of shrubs, ferns and palms near Chuck, or between him and the camera, dither to about a third ([CHULT-FOLIAGE-FADE.md](CHULT-FOLIAGE-FADE.md)). Every torch, brazier, lamp, fireplace, forge and candle now burns with the trap jets' CC0 flipbook flame, sparks and smoke ([FIRE.md](FIRE.md)). Verified and in the launcher.
- **Open user decisions:** combat depth (saving was decided 2026-11-13: a Save Game option in the pause menu). See the brief. Cutscenes are decided: 2D beats, authored in 3D, on the user's music.
- **Next work:** the Chult canopy brachiation works on four redesigned trees branching all round ([CHULT-CANOPY.md](CHULT-CANOPY.md)): 127 grips on chains and spurs, a staggered line of four more trees into the open ground, branch-gap leaps, lianas, step-down dismounts, all exercised by `-ChuckCanopyTest`; buttresses on all trees are smooth parts of their trunks. Still to do: a person's play-feel and camera-comfort review in the canopy (crown fading if needed), Xbox controller, primary forest tree/crown forms and ground relief. The first giant now teaches the golden cigarette climb. Claude can address the inherited alchemist pose/check and intermittent keeper polishing separately.
