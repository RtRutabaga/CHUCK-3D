# Zephyros' tower (2D phase 10)

**Status (2026-12-06):** the user's full specification of the tower's interior (below, "Slice 2") approves and
replaces the later slices' Aerie, rope and meeting. The throw, the flight and the city stay later slices.

**Earlier status:** the user asked on 2026-11-30 to "start building the cloud ascension cut scene and tower, reference our docs
for this and also look up Tower of Zephyros in DnD (and in the module storm kings thunder if helpful) to guide dev".
Slice 1 (the ascension cutscene and the tower's exterior platform) is built under that instruction. **The later slices
below still need the user's approval,** together with the open questions at the end.

Claude owns the cutscenes, Zephyros, the griffon and the traversal. The tower's setting is a Codex item by default, but
the user assigned it here.

## Sources

- **The 2D phase** (`CHUCK-game/docs/development/PHASE-10.md`, read only):
  - a peaceful approach to the Cloud Staircase;
  - a tower-arrival cutscene seen from the side, with the stair drawing up into the tower as he climbs;
  - a round stone platform on the south side, in open sky with drifting cloud, and a great arch on the north side;
  - the Aerie: four huge griffon nests, one griffon (a slow roaming hazard that is easy to outrun), open walls, and a
    hole in the middle of the floor with a rope going down;
  - the Zephyros cutscene: Chuck climbs down the rope, the giant's face comes into frame, blinks and smiles, and his hand
    rises under Chuck;
  - Zephyros' exact lines (`data/dialogue/zephyros.json`, 19 panels);
  - the throw, the flight between worlds, and arrival in the rainy city.
- **The goal image** `References/Feywild/maze-tower-overlook.png` sets the tower's exterior:
  - a pale stone tower on a cloud, its base tiered and buttressed with pinnacles and tall lit arched windows;
  - a tall, narrow shaft with small lit windows;
  - a flared brim under a blue wizard's-hat roof with gold stars and a bent tip.
  - Feywild decision 7 still holds: the stair does not glow.
- **D&D (Storm King's Thunder; secondary sources):**
  - Zephyros is a cloud giant wizard, kindly, eccentric and a pacifist.
  - The tower is his flying home. It rides a cloud and is held up and steered by a glowing blue orb inside. He offers
    visitors a staircase of cloud.
  - Inside: bookshelves set into the walls at 20, 40 and 60 ft hold his hundreds of journals; there is a bed, windows to
    look out of, and a hole in the floor down to a level 100 ft below.
  - Sources read: a DM's blog on the chapter and search summaries of the module. The official text was not reachable,
    so the details are approximate.

## Scale

Cloud giants are about 7.3 m (24 ft) tall, so everything Zephyros uses is built to his size. Chuck is 0.65 m.

- The great arch is 14 m high and the doors are his.
- The tower stands about 137 m from its floor to the tip of its hat (the tip bends over). Its foot is 34 m across, its
  second tier 28 m, the shaft about 20 m, and the open Aerie ring under the brim about 22 m.
- The tower and its cloud hang 380 m above the maze's heart (as built in 2026-11, unchanged).

## Slice 1: the Ascension and the platform (built 2026-11-30)

- **The trigger.** He walks up the plaza in the maze's heart onto the stair's first tread, and the Ascension begins.
  - There is no YES/NO prompt: the brief allows no question prompts for transitions.
  - The walked climb (and the landing's boundary) is replaced. The stair's footing stays under the first treads only.
- **The cutscene** (no control; Esc skips). Rebuilt twice the same day to the user's direction. First: not an escalator,
  but walking, a jolt, the spiral retracting until his step is its last, then retracting upward and pulling him with it,
  cinematic, "like something that would be a scene in a movie". Then: "I don't want to see clouds falling away, you can skip
  to him up close with the cloud platform he's on as the end of the staircase, then ... the very top-most clouds to be
  disappearing out of sight of these shots, so that it's like the spiral is retracting ... more cinematic too with some swans
  flying by". So nothing is seen to vanish: the steps behind him go at a cut, and once his step is the end, the whole spiral
  lifts and turns about the tower's axis like a spring drawn up, its upper steps going up into the tower's cloud one by one,
  out of sight inside it. Cut to the user's track (91 s of it):
  1. Foot (0 s): low behind him on the courtyard floor as he walks onto the first treads, the stair winding up ahead;
  2. Climb (8 s): beside him a little way up, still walking, the fountain behind;
  3. Lurch (15.5 s): toward him on the stair; at 19 s, on the music's swell, the treads tremble and jolt (every step
     shudders, the camera too); he braces and turns to look back down the stair;
  4. Last (22 s, a cut): close on him, his step now the stair's end, open air where the steps behind him were;
  5. Catch (28 s, the music's hit): from the heart's side: the spiral lifts and turns, him on its end; he braces again;
  6. Lift (33 s): beside him rising, the hedges sinking;
  7. Reel (41 s): far and wide: the spiral rising into the sky, coil over coil, a speck at its end; swans cross;
  8. Look (50 s): close on him high up, looking left and right; swans fly past behind him;
  9. Over (58 s): high behind him, the Feywild far below, swans beneath;
  10. Ahead (66 s): from inside the spiral, its coils rising above him into the cloud;
  11. Loom (72 s): from far out under the tower's cloud, the last coils drawn up into it; swans cross;
  12. Draw (77.5 s, the music's new section): the 2D game's side view, the tower on its cloud, the stair drawn up into it;
  13. Arrive (83 s): from the air beyond the platform's mouth, his step rises out of the cloud there and swells into a cloud
      platform; he turns to the tower and steps onto the stone toward the doors (91 s); control returns.
  - The Feywild's music is faded out as the scene starts and comes back after it (it stayed on under the scene before).
  - The stair stays drawn up afterwards; only his cloud platform is left at the platform's mouth.
  - **Music:** the user's own `Zephyros_Ascension.wav` (`SourceAssets/Audio`, whole, 226 s). `Tools/import_zephyros_ascension.py`
    imports its first 96 s as `SW_ZephyrosAscension`; the scene fades it out over its last 3 s. The cuts follow its
    loudness: a quiet start, a swell at 19-21 s, a hush at 22-27 s, a hit at 28 s, a new section at 77.5 s.
    (`SW_ZephyrosTower`, the 2D game's piece, is no longer played.)
- **The tower's exterior** (`FeyTower.cpp`), rebuilt after the goal image, at a closer level of detail, as one exterior
  seen both from far off and from the platform:
  - a tiered pale-stone base with buttresses, pinnacles and lit arched windows;
  - the tapering shaft with string courses and small lit windows;
  - a balcony ring under the brim;
  - the starred blue hat with its bent tip.
- **The southern platform:**
  - a round paved stone floor, 22 m across, on the cloud's south side, with a low broken balustrade on which drifting
    cloud gathers;
  - a broad paved way north to the great arch, whose doors stand shut (the boundary until the Aerie is built);
  - "Feywild Tower Platform" as its respawn spot;
  - stepping off the edge puts him back on the platform after a fade, as a fall would.
- **Tests:** life step 57 (it replaced the walked climb's check): he walks onto the first tread and it begins; 16 stills
  through the shots (`Life_Ascend*`); the region's music is out under the scene's own; he walks the lower treads with the
  stair whole; at the cut his step is its end (none shown behind it); high up it has lifted him over 70 m and its upper steps
  have gone into the cloud; it runs its 91 s and leaves him on the platform with the stair drawn up; the doors stop him
  (about 1781 cm from the axis, walked straight at the tower), the platform's far edge and side stop him; started again and
  skipped 4 s in, he is on the platform. Stills `Life_TowerDoors`, `Life_TowerUp`, `Life_TowerSide`, `Life_TowerFromMaze`.
- **As built, differences from the plan above:** no fade-back when stepping off the edge (hidden walls stop him instead);
  the walked stair's landing and its respawn spot are still there but unreachable except from the dev menu; the music
  plays once and the maze's music returns after it.
- **Also:** from 383 m up the painted land ended in black a few kilometres out; a skirt of far hills now runs from the
  painted distance to the horizon (`FeyDistanceSkirt`).

## Later slices (need the user's approval)

1. **The Aerie** (through the arch): a vast open polygonal top chamber with four huge nests and one griffon, built from
   the dinosaur and mound behaviours: it is slow, easy to outrun, and never mandatory. There is a hole in the middle of
   the floor, with a giant rope tied to an iron cleat.
2. **The rope and Zephyros:**
   - Walking to the rope starts the cutscene. He climbs down past giant bookshelves (D&D: 20, 40 and 60 ft) into
     the dim room below. An immense, warm face comes into frame, blinks and smiles, and the hand comes to him and he
     steps onto the palm.
   - The 19 panels follow, exactly as written, advanced as dialogue panels.
   - Zephyros: ancient, bald, warm-faced, and dressed in purple and gold. He is kindly and quietly whimsical, never
     threatening.
3. **The throw:** a whole-tower side shot, with Chuck as a speck, thrown with no effort. Then the flight between worlds:
   at first level, Astral blocks with pieces of a city among them, until he hits a fragment.
4. **The rainy-city descent and arrival:** he hits the sidewalk, reaches zero Sanity, re-forms at the city's first spot,
   and lights a cigarette. The rainy city itself is phase 11.

## The user's answers (2026-11-30)

- **Voice and music:** the user will supply Zephyros' voice lines and the soundtrack.
- **References:** the user will supply reference images (the Aerie, Zephyros).
- **Griffon:** a danger, but asleep: it wakes only if he goes close. The griffon slice is built to this once approved.
- **First, before the later slices:** the maze's heart at the stair's foot becomes a small ruined fey temple courtyard
  (see `FEYWILD.md`, "The heart's ruined courtyard").

## Open questions for the user (answered above; kept for the record)

- **Zephyros' voice:** subtitles only, or voiced lines (as the temple heroes and the Phlegethos trio were), and whose
  voice?
- **Music:** keep the 2D game's three Zephyros pieces (tower, conversation, launch/city), or supply new tracks?
- **References for the interior** (the Aerie, Zephyros himself), as FEYWILD.md expects from the user.
- **Griffon:** a hazard as in the 2D game, or only scenery?

## Slice 2: the tower as one explorable building (the user's specification, 2026-12-06)

The user specified the whole tower with six reference images (the Aerie, the study, the curtained vestibule, the arch on
its cloud, the hall with Chuck, Zephyros). Summarised here with the decisions taken to build it; where it differs from the
2D phase (a rope down from the Aerie, a cutscene meeting), the user's specification wins.

### Scale (measured in world space, not model scale)

- An average human NPC is 175-183 cm; Zephyros is about 4.1 times that: about 7.4 m from his soles to the top of his head,
  his whole body in proportion (not stretched). A test measures both in the engine (`zephyros_scale`).
- His furniture is a human's times 4.1: the table top about 3.1 m up, the chair's seat 1.9 m, the bed 8.2 m long and 2.3 m
  up, books about 1 m tall and 12-20 cm thick. Chuck (65 cm) walks under the table and between the chair's legs; books are
  obstacles he jumps or mantles.

### Heights (above the platform's floor)

| | floor | ceiling | notes |
|---|---|---|---|
| Hall (level 1) | 0 | 30.5 m (100 ft) | hexagonal, 30 m across |
| Study (level 2) | 31 m | 54.9 m (80 ft) | round, 27 m across; shelves at 6.1, 12.2 and 18.3 m (20/40/60 ft) |
| Aerie (level 3) | 55.5 m (about 182 ft) | the hat | eight piers and open arches, under the hat |

- The openings between floors are 6.1 m (20 ft) across, one above the other on the tower's axis.
- The exterior is reshaped to hold these: the old tall narrow shaft goes. The foot (17 m radius) rises to the hall's roof,
  a narrower second tier holds the study, the Aerie is a ring of piers and arches, and the starred hat with its bent tip
  crowns it (about 125 m to the tip, over 400 ft). Same stone, windows and pinnacles.

### The way in

- The great arch's doors are gone: an open arch leads into a short vestibule (about 7 m) through the wall's porch. At its
  inner end hangs a translucent blue curtain whose hem stops 1.5 m above the floor; Chuck walks under it without touching
  it (it has no collision; it sways a little).
- Nothing on any route needs a door to be opened. Every floor stays reachable for the whole visit.

### The vortex (the only way between floors)

- A spiralling column of wind on the tower's axis from the hall's floor to the Aerie, a little narrower than the openings:
  white wisps, faint ribbons, slowly circling motes, a few feathers, soft light, a rushing wind loop.
- Chuck gains a new movement state, **Vortex**: inside the column the wind holds him up. The stick moves him across (as on
  the ground, camera-relative); **Jump held** rises, **Dodge held** sinks, neither hovers him gently where he is. Out of
  the column he falls normally, so he steps off onto whichever floor he is level with. Falling into it catches him and
  slows him to a hover. It never runs out and needs nothing. No other flight.
- Tuned so a floor takes a few seconds (rising up to about 7 m/s, sinking about 6 m/s, easing in and out); the column stops
  him a few metres over the Aerie's floor and at the hall's floor.

### The hall (level 1)

- Zephyros is not here. An enormous wooden table and a stone chair to his size, six glowing crystal spheres hanging from
  the ceiling on long iron chains (the hall's lights), giant books, scrolls, parchment, a quill and ink, a rug, scattered
  magical things (a brass globe, jars, a lantern), banners. The opening in the ceiling's middle; the vortex through it.

### The study (level 2)

- Warmer and cluttered: the bed (blankets falling to the floor), tall narrow stained-glass windows, bookshelves in the
  wall at 6.1, 12.2 and 18.3 m with hundreds of books, a writing desk with an open spellbook and diagrams, instruments (a
  telescope, an armillary sphere, potions), the treasure chest, a rug, and the navigation orb hovering 3 m above the floor.
- Places for Chuck: under the bed and the desk, between stacks of books, along the blankets' fall (he can climb the
  draping blanket as a climbable face where the existing climbing allows; nothing new).
- **Zephyros** is here at his desk, at work. Nothing starts when Chuck arrives. When Chuck comes within about 7 m of him,
  he notices: turns, bends down low toward Chuck with a hand open on the floor near him, and speaks the 2D game's first
  panels exactly ("Hello little friend!", "...", "Yes... YES!") as subtitles (the user will supply his voice). He stays
  bent toward Chuck while he is near and goes back to his work when Chuck leaves. Chuck can ignore him, go up first and
  come back. The full conversation and the throw are the next slice. (2026-12-07: he now notices Chuck only on his desk; see "The user's notes after slice 2".)

### The Aerie (level 3)

- Under the hat (its timber rafters inside), eight great stone piers with broad open arches to the sky; clouds drift
  through; stronger wind. Four big nests of branches, straw and feathers with hollows Chuck can get into; barrels and
  crates; feathers and bones scattered.
- **Griffons** (D&D Large: about 2.5 m long, a cat to Zephyros): one at each nest, resting, watching Chuck (heads turn),
  grooming, shifting their wings, an occasional cry. Two more circle outside the tower now and then. Too close to one or
  in its nest: it rises with wings raised and screeches (a warning); staying close, it strikes (a knock back and one
  Sanity point) and settles again once he is away. Never a chase.
- Hidden walls in the arches stop him falling off the tower (as the platform's edge); the griffons fly through.

### Built with

- `FeyTower.cpp` (the exterior, reshaped), `FeyTowerInside.cpp` (the floors, walls, furniture, curtain, lights),
  `FeyTowerLife.*` (the vortex's column, look and sound; the lights, the orb's rings, the ladders and blanket as climbables, the cigarette packs), `ChuckCharacter` (the Vortex gait), `FeyGriffon.*` (Blender build
  `Tools/build_fey_griffon.py`, posed in code like the hare), `FeyZephyros.*` (the human kit, as the Crossroads trio, scaled
  4.1 in game), three new spots (Tower Hall, Tower Study, Tower Aerie) for respawn and the dev menu, and life steps for the
  walk in, the vortex both ways, Zephyros' notice and the griffons' warning.

## The user's notes after slice 2 (2026-12-07)

- **The Ascension's end:** play no longer stays frozen on the platform. `BeginFeyAscension` kept whether his input was on by
  asking whether his InputComponent was in the controller's input stack, which is never true for a pawn's own component, so
  it was never switched back on; it now keeps `InputEnabled()`. Life step 57 checks `ascension_gives_control`.
- **Zephyros notices Chuck only on his desk.** On the study floor, however close, he works on (`zephyros_ignores_floor`).
  When Chuck stands on the desk's top (`FeyTowerInside::OnDesk`) he turns, bends to him with his hand open and speaks the
  three lines; when Chuck leaves the desk he straightens back to work. This is meant to become the way on: a jump out of the
  vortex onto the desk (perhaps lured by a golden cigarette there) starts his lore scene, which is not built.
- **Flinging out of the vortex:** rising (Jump held) and pushing the stick outward as he leaves the column's side throws him
  out along the stick at 950 cm/s with a 300 cm/s lift (`EndVortex(FlingDir)`, `CHUCK_VORTEX_FLING`). From the study's height
  this reaches the desk's end and the first bookshelf (6.1 m) at the right bearing (`vortex_fling_to_desk`,
  `vortex_fling_to_shelf`). Leaving the column without rising, or without the stick outward, drops him as before.
- **The ladders are no longer climbable** (too big for him); the bed's blanket still is.
- **Collision on everything he can reach from the vortex:** floor and table scrolls, inkpot, quill, armillary, lantern, the
  chair's bar and cushion, the crystals' cages and chains, the tent covers, globe, cushions, braces, shelf uprights and the
  books' rows, ladder rails and rungs, the bed's headboard, finials and pillows, the lanterns, the desk's back, pigeonhole
  scrolls, drawers and candle, the coins, the orb, potions, telescope and the Aerie's leaning sticks.
- **Zephyros 30 ft** (914 cm), standing back from the desk.
- **Look:** no collar. Gold star appliqués on the robe (70) and skirt (40) (`stars` in `trio.json`, `add_stars` in
  `Tools/build_npc_humans.py`). A slimmer beard: one chin groom (`BeardJaw`, no moustache or sideburns) with a thin fog
  drifting down through it. His head's "hair" is cloud only, in a receding line: puffs from behind the temples round the back
  to the crown, none over the brow (`AFeyZephyros::UpdateMist`, the spore cloud flipbook, after
  `References/Feywild/zephyros-cloud-hair.png`). The desk candle's light is dimmer (8 cd), because it bleached his grey skin
  white when he bent over it.

## The user's notes, 2026-12-08: the beard, the land below the Ascension, the swans

- **The beard through his back.** It was strand hair rigid on his jaw, so as he bent over the desk (36° at work, 64° bent
  down to Chuck) and looked down, its lower end swung back through his chest and out of his back. It now hangs from his
  chin: each frame `AFeyZephyros::HangBeard` takes where the jaw would carry it and turns it about its root (the top of the
  groom's bounds) so it falls straight down, a touch out in front of him; the beard's fog puffs follow the same turn. Trial
  166 checks `zephyros_beard_in_front` (its lower end more than 0 cm in front of his spine while he is bent down; measured
  314 cm) and takes `Life_Tower_ZephyrosBack` from behind him.
- **The land below the Ascension and the tower** (`AFeyMap::BuildDistance`, `ShowAerialLand`). The painted distance lay
  8-10 m under every district so it never shows through one, so from above the loaded maze was a raised square slab with
  cliff sides, and the brink and the thresholds stood alone beside it. In the aerial look a separate land replaces it:
  inside each district's rectangle that district's own land 1.5 m under (shown only while the district is not ready, with
  open woods on it: `AerialInTrees`, thick in the dense woods and the Deepwood, sparse in the meadows); between and beyond
  them it stays at the districts' rim height and falls gently to the distance's hills over 250 m; under the brink valley
  the valley's own fall. The far forest and giant caps stand on it. `M_FeyFar`'s aerial ground was unlit and read half as
  bright as the districts' sunlit grass and teal beside them: within about 4 km it is lifted and warmed, and the distance
  haze starts 900 m out. Shot list `Tools/shots/feywild-aerial.txt` (from the platform's height, the rim from low, and the
  Ascension's Over view).
- **Swans** (`FeySwan.h/.cpp`, used by Highmeadow's line and the Ascension's passes): a modelled mute swan instead of
  blobs and flat card wings: one smooth loft from tail to crown, the neck stretched ahead, the orange-red bill with its
  black knob and nail, black eyes, a fan of tail feathers, feet tucked under the tail; each wing an arm and a hand, each a
  covert skin over separate overlapping flight feathers (13 secondaries, 10 primaries with the outer four slotted). The
  hand follows the arm's beat a little late and sweeps back as the wing rises. Stills `Life_SwanClose`, `Life_SwanUnder`
  (step 75).

## Slices 3-4, 2026-12-08: the throw into the rainy city

The user: "begin on the Zephyros throw through the sky into modern city, similar to 2d cut scene". Built as
`ACityThrow` (details and the city plan in [CITY.md](CITY.md)). After his three lines, if Chuck stays on the desk,
Zephyros says the 2D game's last two panels ("... Now then!", "I shall fling you onward!"), scoops him onto his palm,
straightens, turns to the stained glass over the desk and flicks him out through it (`AFeyZephyros::BeginThrow`,
`ThinkThrow`). A far shot of the whole tower with Chuck a speck; a fade; the flight between worlds 3 km over the city
(Astral blocks and more and more city pieces); he hits a wall fragment; down a rainy night street canyon; the sidewalk;
he vanishes and re-forms by the ashtray, looks round, takes a drag, and plays on. Under `-ChuckFeyMapTest` Zephyros never
throws (the tower trial leaves the desk later than the lines).

## His voice, 2026-12-29: the muttering, the talk and the throw

The user's recordings (`SourceAssets/NPCs/Voice/Zephyros/source`), with their own text as subtitles (`dialogue.json`, `cues`):

- **Muttering.** At his desk, before he notices Chuck, he mutters the first recording, is quiet for 7 s, then the second, and so on. It is
  heard from where he stands; the words show while Chuck is on the study's floor. His jaw follows the sound.
- **The talk.** When Chuck lands on the desk the scene begins (`ACityThrow`, clock from `Speech` to 0). Zephyros turns to him, lays his hand
  down, takes him up on his palm and speaks for a minute, with gestures and fifteen camera shots cut on the recording's pauses
  (`UpdateTalkCamera`). Chuck stands, looks at him and smokes.
- **The throw.** On the last lines he rises 3.9 m off the floor, level with the great window, closes his fingers round Chuck, winds up and
  throws overarm; he lets go on "ONWARD!". The study is 23.8 m high and he is 9.1 m tall, so there is room. This takes the place of
  the underarm flick and of the 2D game's three text lines, which only the Feywild's life trial still uses.
- The Feywild's sun is out while the scene is in the study: it came through the tower's wall and burnt his face white.
- Checks: `-ChuckChultTest -ChuckFeyVoiceTest` (muttering, with the Crossroads trio) and `-ChuckChultTest -ChuckCityThrowTest`
  (add `-ChuckThrowTalkOnly` to stop after the throw).

## His hands and beard, 2026-12-31

His hands keep off his trunk, head and beard, the beard lies out over his chest, and his chin stays out of his collar.
`-ChuckZephyrosClip` measures it from the skinned mesh. What is left: the right hand up to 7 cm into the beard once, and 11 cm for half a
second in the return; the beard up to 17 cm into his chest for half a second in the throw's wind-up.

## Music, 2026-12-14

The user's "Wizard's Tower in the Clouds" (`SourceAssets/Audio/Zephyros_TowerClouds.wav`, `SW_ZephyrosTowerClouds`) loops up at the
tower: within 65 m of its axis and above its platform's foot less 7 m (the Feywild's music zone 5, DockGameMode). The Ascension's own
track still plays under the Ascension; the tower's comes in on the platform after it. The life trial's tower step checks the region.
