# The Collided Desert (phase 13) — plan

Status: **approved by the user 2026-12-16, with late-afternoon light.** Eastern route built through E8, and the trio's arena (12-25), its beats silent until the user's voiced lines arrive. Slice 8, the blast and the return flight, built 12-25.

Source direction: the 2D game's `docs/development/PHASE-13.md`, its maps
`assets/maps/desert_*.txt` (hub, four spokes, `east_1`–`east_8`, `trio`) and
its final-encounter systems (`trio_encounter.py`, `orc_horde.py`,
`orc_siege.py`, `blue_dragon.py`, `red_dragon.py`). All of these are read-only.

The user's brief (2026-12-16):
- Follow the 2D game, but give the rock cliffs more natural topography.
- Make it more 3D and visually stunning in how the other worlds are collided
  into the desert.
- In the starting area, use cleverly placed dunes to hide the distant
  collided worlds and the Astral.
- Make parkour the way forward in the more collided parts, building to a
  finish that ties the whole game together, with a sense of flow and fun.
- **No cabin anything** anywhere in the desert.
- Keep the same NPCs and the same general set-up for the final trio
  encounter as the 2D game.
- The user will supply the NPC dialogue and the music later.

## Shape

This is the last long traversal of the game, and the 2D layout is kept:

```
               Orc camp (N)
                   |
   Oasis (W) — Central desert — E1 → E2 → … → E8 → Trio arena
                   |
             Undead ruins (S)
```

As in every 3D region, it is one continuous world with streamed stages,
not separate maps. Transitions are walked; there are no fades or prompts.

## Arrival (cabin → desert)

- He steps through the portal over the table map. On the desert side there
  is **no portal, no cabin and nothing of the cabin**.
- He drops out of a clear sky onto a dune's slipface and slides and tumbles
  down it into the hub (reusing the Tumble and CrashLand clips). The camera
  settles behind him.
- This takes the place of the 2D game's arrival cutscene. It is short, in
  engine, and its music is a slot for the user's track.
- (2026-12-18, the user) The journey's track fades into the desert's track the moment he comes out of the
  sky (`ADockGameMode::DesertArrived`: arrival out over 3.5 s, `SW_Desert` in over 2.5 s).

## Look

- **Time of day:** proposed as late afternoon. A low sun throws long dune
  shadows, so the land's shape reads clearly. Warm sand, rust and ochre rock,
  a pale hot sky, and a light dust haze in the distance.
- **Rock as real landforms, not tile walls:**
  - layered sandstone mesas and buttes with talus aprons;
  - wind-carved overhangs, hoodoos, a natural arch, and slot canyons with
    fluted walls;
  - all built from the same sculpted landform approach as Chult's cliffs,
    with strata bands and a desert-varnish streak material.
- **Dunes:**
  - barchan and seif dunes with sharp crests, 30–34° slipfaces, and wind
    ripples in the normal map;
  - sand streaming off the crests (flipbook sprites, as with the fires);
  - sparse scrub, dead acacia, bleached bones and the 2D game's ruins
    (columns, great pillars, a ribcage, fallen blocks).
- **New movement on dunes:** he slides down a slipface instead of walking
  it (a sand slide, related to the ice slide below), and can climb a
  windward face slowly.

## Hiding the collision from the hub

The hub is a basin of dunes ringed by mesas.

- **Dune and mesa crests mask every view outward.** From every reachable
  point in the four opening areas (including ruin tops and mesa ledges),
  each sightline to a collided fragment or Astral surface passes below a
  crest.
- **Distant haze** covers anything that is only barely hidden.
- **The route east** leaves through a winding slot canyon. Its bends block
  the view until he is inside E1.
- **The 2D game's local Astral edges stay** (south of the oasis, south and
  west of the ruins). They are torn ends of the world seen only once he is
  standing there, and they sit in hollows behind dunes, so the hub never
  sees them.
- **A sightline audit test enforces this.** It samples camera positions
  over the opening area's walkable ground and traces to marker points on
  every fragment and Astral patch. It must find 0 visible hits. It is a
  Verify-Package step, so later edits can't quietly break it.

## The opening four areas (2D content kept)

- **Orc camp (north):** in a canyon closed by cliffs on the north and west.
  - Tents, a burnt-out fire pit, and the Waterdeep pantry's scratchable
    sacks.
  - **Orcs (new):** human-sized, built from the human kit (grey-green skin,
    tusks, leather and bone). They run on the existing zombie/skeleton
    logic, a little faster than zombies and with more HP. There is no new
    combat system.
- **Oasis (west):** water, palms, turf and scratchable cigarette grass. No
  enemies. Cliffs on the north and west, and the Astral on the south. A
  quiet reward area.
- **Undead ruins (south):** one ruined building with rooms, a courtyard and
  the one intact gate arch.
  - Patrolling skeletons, which reuse the temple's.
  - The captain's-quarters treasure chest in the courtyard.
  - Ruins worth climbing: wall tops and pillar hops.
- **Route east:** looks no different from the other exits. There is no
  marker and no path drawn in the sand.

## The collided road east (E1–E8)

The collision grows step by step. Early stages are walkable with light
parkour; from E4 on, parkour is how he gets forward.

**Kit rule:** fragments come from the game's existing kits, so each world is
recognisable at a glance: city, Chult, Feywild, Phlegethos, ship, Waterdeep
stone, temple. Each fragment carries its own weather and light, limited to
its own volume: city rain falls only on the road slab, snow only over the
frozen world, and the Feywild has its glow. Torn edges show Astral
starfield beneath.

**Stages (2D content in brackets):**

- **E1 — the first tear** [Astral tear north–south; a slab of rainy city road
  is the only way over]
  - The road slab hangs at a tilt across the Astral with streetlights, a
    hydrant and a parked car. It rains on it and nowhere else.
  - Gentle: a walk, with one hop across a crack.
- **E2 — Chult** [jungle wedge, snakes, a stream, city-road debris]
  - Jungle shoved into a dune field: trees growing from sand and a stream
    running out into the dunes.
  - Light parkour: fallen trunks, vines over scattered Astral scars.
  *Built 12-17 evening:* 40 m east of E1 behind a rock band, joined by a 60 m gate canyon at Y 1800; checkpoint Desert Jungle Wedge.
- **E3 — Feywild** [a Feywild mass filling the middle, redcaps]
  - Glow pools, mushrooms, Feywild growth over sand.
  - Sod islands lifted into the air on roots. The route hops across them,
    and a mushroom bounce lifts him onto a mesa top.
  *Built 12-19 (overnight):* 40 m east of E2 behind a rock band, a 60 m gate canyon at Y 1800 (`DesertEast3.cpp`). The 2D map's
  Feywild mass (M_FeyGround turf over the sand, grove oaks with trunk collision, ferns, broad leaves, foxgloves, celandines, grass,
  glowing caps and amber giants, 20 glow-pool cells lit teal and violet, five pollen beds, bell-flower lamps along the way), the
  hub's kind of ruins at both ends with the way through them left open, scrub, dunes, its own small scars, six redcaps
  (`ATempleSkeleton` Kind 6: the Feywild redcap in the desert's frame), its own rim (seed 20261219, the east tall).
  The parkour: a rift of Astral torn through the mass from rim to rim (`Desert::RiftIn`, X 74675, west half 8.6 m, east 7.2 m,
  edges unragged at the crossing and its banks' brinks crisp). Four sod islands hang in it on their roots, 70 cm apart (a running
  hop is about a metre), within 15 cm of each other's height; out of the last grows an amber cap 27 cm under its sod, with no
  collision on its top: a fall through it throws him up as the city's awnings do (`TickEast3`, `AChuckCharacter::AwningBounce`), the
  jump held for the full height, onto a butte of the desert's rock 3 m over the banks against the far bank; he drops from it to the
  far bank. Checkpoints Desert Feywild Mass, Desert Feywild Rift (west bank), Desert Feywild East. On the road east a fall now brings
  him back to the last checkpoint behind him, not the nearest (`DesertRespawn`). On turf or jungle floor a step raises no sand.
  *Changed 01-01 (the user):* the islands, the cap bounce and the butte are gone. The Feywild land stays on this side of the rift;
  beside it the sand is a half pipe for the sand skates with a ramp at its end, and a skate at speed jumps the rift
  ([SAND-SKATE.md](SAND-SKATE.md)). A lone raven now and then flies high over the rock canyons (`DesertRaven.cpp`).
- **E4 — Phlegethos** [basalt, three lava channels with fords, a lava fall
  into the Astral, spined devils]
  - Basalt column stepping-stones across lava.
  - A wall run along a basalt cliff, and a ledge shimmy past the lava fall.
  *Built 12-22.* Enter from E3 east at Y 1800. The Desert Phlegethos checkpoint is before the first channel.
  Cross four basalt columns, run the second channel's south wall, then face south and jump to the pale lip.
  Shimmy east and pull up onto the far shelf. Four devils guard the last bank (`DesertEast4.cpp`).
- **E5 — a medieval courtyard (never visited)** [flagstones, ashlar walls,
  armoured knights; NE an Astral tear with lava running in; a length of
  ship deck]
  - Castle towers seen across the Astral. The way on is over the
    battlements: crenellations, banners as rope, and a ship's spar bridging
    the tear.
  - **Knights (new):** human kit in plate. They patrol; avoid them.
  *Built 12-22* (`DesertEast5.cpp`). E4's east wall of sandstone is open (its random draws kept). A walled courtyard
  (X 102200-107000, Y -600-4200) on a patch of sand over the Astral: ashlar walls 2.4 m thick with a wall-walk at 7.5 m and
  merlons on the outer edge, a square tower at each corner (a room at the walk's height with a door to each walk, roof
  merlons, a pennant), gates on all four sides with only the west one open (its portcullis drawn up), crimson banners with a
  gold cross, a well, a trough, carts, hay, barrels, a weapon rack and a quintain, and two low inner walls for cover.
  Five knights (`ATempleSkeleton` Kind 7, `SK_Knight`, plate with a crimson surcoat, `Tools/build_desert_creatures.py
  --only knight`) walk rounds of the yard; one that sees him chases; a scratch skids off the plate (they cannot be hurt).
  The way: up the long banner down the north wall's inside (a climbable), or the stone stair up the south wall past a
  knight's round; along the walk and through the north-east tower to the east wall's broken embrasure; along the ship's
  fallen yard (a spar 40 cm wide) over the tear and the lava pouring into its north end off a slab of Hell; a length of
  ship's deck on the far bank; down the torn sail hung over its east end. Checkpoints Desert Courtyard (outside the west
  gate), Desert Battlements (on the north walk, by the NE tower) and Desert Ship Deck. A fall into the tear returns him to
  the battlements; a death inside the yard never puts him on the walls. A castle stands on its own island across the
  Astral to the south (no way to it). Material `M_DesertCourt` (ashlar / flagstones / deck planks by vertex alpha).
  *Reworked 12-23* (the user: "another world ... now it looks too much like a desert fortress ... a woodland castle area fused
  here with castle stone with some moss"; `DesertCastle.cpp`). The court came with its wood: the ground is forest floor to its
  torn edges, sand only along the west side, the two running into each other under the slick (`Desert::Wood`). 198 conifers
  and oaks round the walls, on the castle's island and on five clods adrift; ferns, salal, grass, logs, mossy rock, roots
  hanging over the Astral; an oak in the yard. Grey rubble walls, dressed blocks, mossy cobbles giving way to turf, slate tower
  roofs, ivy, a round gate arch, firewood for the hay (five CC0 Poly Haven sets, `Tools/Fetch-CastleTextures.ps1`). The
  banners carry the symbol of a sword, dyed flat into the cloth (`SwordBanner`, `M_DesertBanner`), not a cross. The knights walk with the city people's walk (CMU 16_15, `AS_Skeleton_WalkKnight`) at
  92 cm/s and stand upright (77_02). The rock closing the east is crags, not domes. Same route and checkpoints.
  **Oil slick:** every other world's edge in the desert has it (`DesertVeil.cpp`, `VeilLine`/`VeilField`, E1-E6).
  **Knights and ship, 12-23 night (user):** the knights walk as people do, on their rounds and coming for him (the leg phase now
  advances with the ground covered; the two clips are hard-referenced, since the skeleton folder is not always cooked), with
  their soles down, and have recorded CC0 armour and sword sounds. The ship is a wreck (`DesertWreck.cpp`): the pirate ship's own
  hull lines at 1.5x, fallen bow-down and heeled south, broken across the tear. Fore part on the east bank with bare frames,
  splintered strakes, an open tween deck and a stove-in side; stern half hanging in the Astral; mainmast fallen onto the castle
  wall (still the way over); foremast through the bulwark; the fore course over the side (still the climb down); sand banked up it.
- **E6, slice 1 built 12-23** (`DesertEast6.cpp`; X 116850-133200, Y -6800-8200). Snow (`M_DesertSnow`, keeps his trail), snowfall
  over it only, a glacier (`M_DesertFrost`) with a frozen fall he climbs at Y 1950, an ice channel that slides him down its back
  (`TickEast6`; `AChuckCharacter::SetOnIce`: a held crouch, paws not planted), a frozen pool with five ridges of upheaved ice to
  shelter behind, a mountain range north and east. The long safe way winds south on the sand round two walls of rock. Bot
  times: quick 68 s, long 97 s. Checkpoints DesertE6 and DesertE6Ice. **Slice 2 built 12-24, the
  blue dragon** (`DesertDragon.cpp`, `Tools/build_blue_dragon.py`): on the rise at the pool's head (129500, 3900), about 5 m to the brow, never leaves it,
  cannot be hurt (the 2D's "weather with a temper"). Sees him on the pool only; roars once, draws up for 1.5 s while its lane lights in
  the ice, then strikes down exactly that lane (.75 s, one sanity and a shove), then 2.3 s spent. The five ridges stop it, so ridge to
  ridge is the quick way (78 s against 97 s round the south). The 2D's wind-up is 1.15 s; longer here because the ice is slippery.
  The way on, since E7 was built, is a pass through the range at Y 1800.
- **E6 — a frozen world** [snow and ice, a blue dragon breathing lightning
  along a frozen pool; a long safe way round the south]
  - **Blue dragon (new):** built like the beholder (SDF-sculpted). It
    cannot be hurt and does not chase. Its lightning breath sweeps a lane
    on a readable wind-up.
  - The quick way is timed dashes, ice slides and an ice-wall climb. The
    long way round costs time, not danger.
- **E7 — nine worlds, no majority** [Chult in two corners, two desert
  pieces, a ship deck against a snowfield; six kinds of enemy, each in its
  own world]
  - The remix stage: a city wall run into ship ratlines, a Feywild hedge
    hop, a Chult vine swing, a Waterdeep awning bounce.
  - One flowing line through all of it, with optional side branches.
  - **Layout (`DesertEast7.cpp`, 12-24).** A pass through E6's range leads
    onto a patchwork of nine worlds: frozen, Feywild, desert, city, Hell,
    ship, castle, Chult, Waterdeep. Four tears cut it from north to south.
    The line, along Y 1800:
    1. five clipped hedges on drifting clods over the first tear;
    2. a run along a city block's wall over the second (E4's 240 cm gap);
    3. up a mast's ratlines to its top (4.5 m);
    4. eleven looped vines under a Chultan bough over the third;
    5. off the jungle's ledge onto a shop's awning; with Jump held it
       throws him onto the shop's roof; a stair leads down to the desert.
  - A missed awning costs a climb back up the ledge's vines, not a death.
    A fall into a tear returns him to the stage's start, or to the mast
    once he is past the city wall.
  - Side branches, each with its own creature: a skeleton and an orc in the
    desert ruin, a redcap, a spined devil by Hell's lava pools, a castle
    knight, a snake. A sack with a cigarette in three of them.
  - The east ends at a torn edge, E8's causeway leaving it.
- **E8 — the archipelago** [the Astral is the map: islands joined by narrow
  causeways that change material halfway; islands you can only look at]
  - The parkour climax before the trio.
  - Fragments drift in the Astral and you time your jumps between them.
  - A golden-leaf leap and a vortex fling.
  - Islands you can see but never reach.
  - The trio's light is visible ahead.
  - **Built 2026-12-25** (`DesertEast8.cpp`), west to east:
    1. a causeway a few paces wide, sand turning to jungle, onto Chult's
       island;
    2. four pieces adrift (road, deck, Feywild, Hell), each on its own path,
       one a ferry: jumps timed to them, onto the temple's floor;
    3. a column of wind out of the Sea off the temple's brink: hold Jump to
       rise, push out of its side at the top, and it flings him onto the
       castle's broken tower;
    4. along the wall over two breaks to a golden leaf, and with it lit the
       long leap (15 m) down to the frozen island. Without the leaf the same
       jump falls short;
    5. ice turning to road, three more pieces adrift, and the last shore,
       with the trio's light standing over the Sea.
  - Off the line, down causeways of their own: the Feywild's grove and a
    length of ship's deck, a sack in each. Only to be looked at: a city
    road under its lamps, Chult's crag, Hell's with its lava running off.
  - Falls return to the last island reached (six checkpoints in the menu).
    A fall inside the castle climbs back up by its banner.
  - The Astral Sea here is its own material, out to the horizon; E6 and E7
    look down on the same one.
  - The shore's east is a torn edge until the arena is built.

**New mechanics, kept to a few:**
- sand slide and ice slide;
- drifting fragments (moving platforms);
- the blue dragon's lightning lane;
- the trio's churning floor.

Everything else reuses moves he already has.

**Flow rules:**
- One readable main line per stage.
- An ashtray checkpoint every stage, plus one at mid-stage in E6–E8.
- A death restarts from the last ashtray, never the whole stage.
- Enemies stand in their own worlds: snakes in Chult, redcaps in the
  Feywild, devils in Hell, knights in the courtyard, orcs on desert ground.

## The final trio encounter (2D set-up kept)

**Arena:** nine worlds jammed together underfoot. The danger is above the
floor and the floor stays readable. The fighter, wizard and ranger stand on
a shelf between Chuck and the rift the wizard is opening in the east.

**Rules carried over from the 2D game:**
- **The orc horde ignores Chuck.** It charges the fighter and the ranger.
  He is only in the way, and running into an orc costs Sanity. The ranger
  drops orcs with arrows; the fighter cuts down any that reach him.
- **The siege, on the encounter's clock:**
  1. orc archers stand off and shoot at the heroes;
  2. after the midpoint, a catapult lobs rocks that roll;
  3. a red dragon's first pass burns the catapult; after that it sweeps
     the arena. The ground glows first, then catches fire behind it.
- **The encounter's clock:** it runs on time, not triggers.
  - The heroes talk at the 2D game's beats; play keeps moving between
    them.
  - From the midpoint on, the rift eats the floor toward the west, but
    never under Chuck or the heroes' shelf.
- **Final escalation:** the floor churns through every world faster and
  faster. It changes what he stands on and never kills, blocks or cuts off
  a route.
- **Death:** a death keeps the running encounter, the same as the 2D game's
  respawn fix.

**Dialogue and music:**
- The order of the 2D game's lines stays: opening, early, midpoint,
  "another minute", "I found it", resolution, and "Where he belongs!".
- The user's script of 2026-12-30 (30 lines, seven groups) is in: `DesertTrioTalk.cpp` says each group on its beat, one line after another,
  with subtitles, and the blast waits for "Where he belongs!". The 30 recordings are the
  user's (ElevenLabs, 2026-12-30); the battle now holds to 183 s so that the last is heard out.
- Music: the user's trio track (`SW_DesertTrio`, imported 12-17) loops while
  the encounter runs. The 2D game changes to a second track
  (`desert_trio_pressure`) at the "early" beat; the user has not asked for
  that one here.

**Ending:** "Where he belongs!", then the blast (built 12-25, lengthened 12-27: see "The return, longer").
- The collided terrain separates around him.
- In a flight cutscene, fragments of every world rush past and fall away
  (the culmination of the game's world-transition sequences).
- It ends with him arriving at the Waterdeep docks in a clean state.
- The midday Waterdeep finale, Bobert, the credits and anything after are
  **phase 14, out of scope.**

## Wind-blown sand, the oasis, the butte (2026-12-19)

- **The user:** sand coming off the dune tops in the wind and sand in the wind overall, as in real deserts and other desert
  games; a more stunning oasis (other games as inspiration); a better butte. The redcaps' animation stays as it is.
- **Sand in the wind (`DesertSand.cpp`, `DesertSetting.cpp`):** at start the dunes are searched for crests (a drop of 0.7-3.2 m
  over 2.2 m downwind and nothing higher upwind; one per 6.5 m cell). Crests within 140 m and roughly in view stream long
  pale veils of sand off their lee as the gusts rise, which grow, settle and fade; far drift sheets cross the open sand; at
  strong gusts fine grains fly low over the ground. The haze thickens and warms with each gust.
- **The oasis (`DesertOasis.cpp`, after the springs of Assassin's Creed Origins' Siwa, Breath of the Wild's Gerudo springs and
  Journey's warm light):** clear water from the sand bed through turquoise to deep teal, caustics in the shallows, a wet line at
  the edge, fine wind ripples (`M_DesertWater`); about thirty full date palms (ringed trunks, arching pinnate fronds, a skirt of
  dead fronds, dates), the shore palms leaning over the water, the 2D map's palms each in a clump, young palms among them;
  papyrus in the shallows, lilies with pink and white lotus flowers, flowering oleander, thick grass, dragonflies. Trunks keep
  their collision; the west walk in to the shore is kept clear.
- **The butte (`DesertEast3.cpp`):** no longer a drum: a rounded caprock rim (where the cap's bounce lands him), hard beds
  jutting and soft beds worn back, fins and gullies down its faces, two lobes in plan, narrowing and jagged below the banks into
  the Astral, with broken pieces drifting under it; stones and dry grass on its top.
## Build order (each slice is verified and promoted before the next)

1. **Look slice:** arrival, hub dunes and mesas, sky and light, the sand
   slide, and the sightline audit.
2. **The four opening areas:** orcs, camp, oasis, ruins, the chest.
3. **E1–E3.**
4. **E4–E5**, with the knights and the medieval kit.
5. **E6**, with snow, ice and the blue dragon.
6. **E7–E8**, the parkour finale.
7. **The trio arena:** horde, siege, red dragon, clock, rift and churn,
   with placeholder beats until the user's voiced lines arrive.
8. **The blast and the return flight to the docks.**

**Slice 1 notes (2026-12-16):** layout in `DesertLayout.h` (hub oval, three spoke ovals, necks, the slot canyon's six
capsules); the dunes are two transverse trains meeting (max) on half a smooth draa, slipfaces laid at .5 so nothing passes
~40 deg; the arrival barchan at (-6400, 2600). Slipfaces (>23 deg) slide him; uphill he wades at half pace. The sightline
audit traces from every 3 m of the opening area's sand at 45 and 300 cm to 35 marks (the east collision's boxes, E1's tear,
the local Astral tears) and must see none. Still to do in the look: butte silhouettes (slopes, benches, fins, an arch, hoodoos).

**Slice 2 notes (2026-12-16 night, overnight run, `docs/regions/DESERT-OVERNIGHT.md`):** the 2D maps (camp, oasis, ruins)
are read by `Tools/make_desert_areas_data.py` into `DesertAreasData.h` (225/210/225 cm a tile, centred on the spoke ovals;
every placement checked on walkable sand). `DesertAreas.cpp` builds them as `ADesertSetting` steps:
- **Camp (north canyon):** three hide ridge tents (patchwork roof panels, a closed end, the open end's flaps tied back,
  poles and guy ropes), two weapon racks, the war drum, four cold fire pits in scorched ground, bones. Seven orcs
  (`ATempleSkeleton` Kind 4, `SK_Orc` from `Tools/build_desert_creatures.py`): the three nearest a fire asleep, four on
  their feet; kept to the canyon. Ten burlap sacks (`ADesertSack`): a scratch splits one and it slumps; every third holds a
  cigarette.
- **Oasis (west cove):** a shallow pool carved into the sand (`Desert::Pool`, 38 cm deep, he wades), its water
  (`M_DesertWater`, depth in vertex alpha), turf round it, reeds, nine palms with trunks, stones, ten cigarette-grass tufts.
  No enemies.
- **Ruins (south pan):** one building from the map's wall cells (piers joined to their neighbours, broken heights, fallen
  stretches), the gate arch whole on the north wall, flagstones half drifted over, ten great pillars (some broken), columns,
  fallen drums, spilled blocks. Ten skeletons (Kind 5, the temple's body) kept to the building, some lying. The chest in the
  courtyard (`AFeyHagChest::SpawnDesert`) drops a carton.
- **Look:** scrub and dead acacias over the opening desert; butte feet in talus aprons, a third of the big ones tiered, three
  hoodoo clusters, a natural arch south-east of the hub.

**Slice 3 notes (2026-12-17, E1):** `Tools/make_desert_east_data.py` turns each `desert_east_<n>` map into a tile mask
(`DesertEastData.h`); `DesertEast.cpp` builds from it. The way in: a blind bend after the slot canyon (south, then north-east), with
small buttes in the slot's old dead end; nothing of E1 is visible from the opening area (audit still 0). E1: the tear (blurred
'V' cells, torn edge), earth crusts under its edges, the Astral sea below; the two-piece road slab (55 cm crack) with three lit lamps,
a hydrant, a parked sedan; rain only over it; the map's ruins, scrub and dunes. E1's own rim of buttes is appended to the mesa list
(older mesas on its ground marked gone); its east rim stands tall until E2 opens it. Checkpoint "Desert First Tear".

**Look pass (2026-12-18):** the user: the desert is the climax, "really stunning", better cliffs, sand effects walking, subtle
wind on the sand, realistic sand going down the dunes, free resources welcome.
- Materials (`Tools/create_desert_assets.py`, CC0 Poly Haven photo sets fetched by `Tools/Fetch-DesertTextures.ps1` into
  `SourceAssets/Props/Desert/Textures`, not committed, imported to `/Game/Art/Desert/Tex`): **sand** on aerial_beach_01's relief
  laid across the wind at two scales, warped, fading with distance, slipface streaks, sparkle; **rock** triplanar on
  worn_rock_natural_01 and rock_face (varnish streaks), a warmer palette, deeper bed partings; the oasis's **turf** on the Chult
  gorge's aerial_grass_rock photo (`M_DesertTurf`, was flat green).
- Cliffs (`BuildMesa`): front faces finer (60 x 36), with vertical fins between deep gullies and fluting, no shelves; 1,557
  fallen boulders round the feet, only outside walkable ground.
- Light: a stronger, warmer sun (7.6, shadows to 240 m, contact shadows), a cooler, weaker sky; contrast and saturation 1.1.
- Sand in motion (`DesertSand.h/.cpp`, `ADesertSandFx`, sprite pools like the Feywild's spores): every paw step on sand
  kicks dust (the Unity Labs flipbook) and grains, presses a print (decals, fading after 24 s) and plays a sand step; a landing
  throws a burst and a pour; sliding down a slipface sprays sand off his feet, sends rills down ahead of him and plays the
  slide loop by speed; the wind (a slow gust noise) blows low sheets of sand over the ground round him and spindrift off the
  crests, and drives the wind loop's level.
- Test: `DesertTest.cpp` logs `sand_fx` (steps, prints, landings, slide sprays, drift) and the still `15_SandWalk`; Verify's
  desert step needs it.

**Look pass 2 (2026-12-20):** warmer ochre sand with iron-red drifts and lee/windward tone; a higher, warmer sun and a less
blue shade; notched rims (never below the old rim), steps varying round each butte, bays and spurs, buttressed back mesas,
rain-cut runnels in the rock.

**The return, remade (2027-01-01; the user; this replaces the flight and "The return, longer" below):** about 82 s, cut to the arrival
track (`HomeTime`, `HomeVortex.h`). Lifted, his face, the whole arena from far off, the blast; then three kinds of shot by turns:

- **The vortex**, live, with Chuck in it (`AHomeVortex`; materials from `Tools/create_home_assets.py`): a nebula wall, veils, ribbons,
  splinters of glass with the worlds in them, lightning, and a warp on the picture. Each great hit of the track changes its colour and
  speed; after the last it turns gold and slow. In close shots he floats; only in the fast ones does he flail.
- **The real worlds healing**, without him: Chult's gorge, the temple, the ship, Phlegethos, the Feywild, the night city, the cabin, the
  desert's oasis, then a montage of all eight, and Waterdeep's harbour in the last rent. Only one region can stand at a time, so these are
  films shot in the real game (`AWorldHeal`, `-ChuckFilm=`) and played by `AHomeFilm` from `Content/Movies/Home/*.mp4`. Each shot's cameras,
  rents and colours are in `Tools/films/<name>.txt`. **When a region's look changes, film it again:** `Tools/Film-Worlds.ps1 <name>` (about
  3 minutes), then `Tools/Film-Worlds.ps1 montage -EncodeOnly` while all the frames are in `Saved/Film`. `-Stills` gives a quick look.
- **Two collided lands coming together**, the castle and the frost, one bar each (`ADesertMend`), close and in part. No bell, no Chuck.

Sounds: `Tools/build_home_sfx.py` (booms, risers, whooshes, the vortex, a world shutting), made from the project's own sounds.

**Slice 8 notes (2026-12-25):** `DesertBlast.h/.cpp`, 19.4 s in the desert and 14.6 s on the docks, no control, Esc skips either half.
- At the clock's end (180 s) he is lifted wherever he stands and turned from the rift while the arena's own plates part around him; from
  far off, only the heroes' shelf still stands; the blast; white.
- The flight: those 150 plates and the 12 crags again, all nine worlds, streaming past him in the Astral
  (`M_DesertAstralSky`). The worlds leave in the 2D scene's order (city, Chult with its temple, Feywild, Phlegethos, ship, castle, frost,
  desert last) until there is only the starry Astral. Music: the user's arrival track, as in the 2D scene, on through the load.
- The docks: the level is loaded afresh under the white (0.8 s in the editor), so nothing is hidden or left over; cigarettes and Sanity come with
  him. He stands at the pier's end where the title found him (the 2D scene has him by Bobert's barrel; in 3D that corner is too
  tight for a lens), looks left, right and back, takes a drag, and is playable with the docks' own music.
- `ChuckGameInstance.h` gives each loaded level its own timers and climbing lists; keep no raw asset pointer in a `static`.

**The return, longer (2026-12-27, the user's request):** `DesertMend.h/.cpp`; the desert half is now 80.4 s (it was 19.4), so the arrival
track plays to near its end. After the flight the nine worlds hang broken before him in the Astral. Each in turn has the picture for about
five seconds: its pieces fly in and lock, the last break shuts in a ring of light, and its life comes back. In the 2D scene's leaving
order: city (windows light), temple (braziers), Chult (trees, waterfall), Feywild (oak and toadstools), Phlegethos (lava), ship (afloat,
sails drop), castle (sword banners), frost (spires of ice), desert (arch, oasis, palms). Then all nine hang whole, leave one by one, and the light
of home grows on him before the white. Chuck is small in every picture, watching. Esc still skips.
- It is made while the trio fight goes on (`ADesertMend::Ready` at the midpoint beat): shapes on another thread, then about 1.5 ms a frame.
- Everything is a function of the blast's clock. Shots, cuts and each world's light are tables at the top of `DesertMend.cpp`.

**Fixes of 2026-12-27 (the user's list):** the wreck's timbers no longer shimmer; its barrels are the docks' own (`DesertProps.cpp`); large
mushrooms and the catapult are solid; knights carry their swords clear of the body, and a kick that lands floors Chuck on his back for a
sword through him (one hit; no more picking up and throwing); orcs are rebuilt on the human kit (`Tools/build_desert_orcs.py`), half with
axes, half with bones.

Development checkpoints for the opening desert, each E stage and the trio
arena go through the existing checkpoint system, with no separate debug
teleports.

## The orcs' weapon stroke and the joins (2026-12-30)

- **The stroke** (the user: an orc that does not pick him up and throw him should "deliver a powerful cool looking weapon strike").
  `OrcStrike.cpp`: axe or club dropped back, both hands overhead, a stamp and a slam that flings him about 5 m and costs two Sanity; a sidestep
  makes it miss and leaves the weapon in the sand for a moment. Camp, ruins and the trio's horde share it. Test: `-ChuckDesertOrc`.
- **The joins.** Grounds had no thickness, so where one ended a little above the next the eye went in under its edge. Every open edge of a
  ground now hangs a skirt of its own surface (`HangSkirts` in `DesertSetting.cpp`): 55 cm between grounds, and only a thin lip on the outer worlds'
  cliffs, which keep the Astral's film. Audit: `-ChuckDesertGaps` (slits, steps, and low sight-lines that end under a ground). What it still
  reports was looked at: undersides of the raised street, the sod islands and leaning ice, all solid. `-ChuckNoSkirts` shows it without.

## The sand skate (2026-12-30)

A mount, ridden standing like a skateboard, and a scoured trough in the hub's
south-east that is its half pipe: [SAND-SKATE.md](SAND-SKATE.md).

## The red dragon's sounds (2026-12-31)

The user: "Find and implement more impressive cinematic sounds for the dragon in the final encounter." It had the blue dragon's roars and the
temple's fire, and they faded out at 108 m, while its passes begin 95 m off. Now it has 20 of its own, which travel with it and reach 182 m:
four roars (arriving, each pass and take-off, leaving), growls on the floor, a breath drawn in the 1.35 s before the fire (its jaws part and
glow), the fire catching, burning and dying away, wing beats, the rush of it passing overhead, its landing, and the balls it spits. The blue
dragon is unchanged.

Sources: CC0 recordings (`Tools/Fetch-RedDragonSounds.ps1`; each file's page, size and hash in `SourceAssets/Audio/SFX/RedDragon/manifest.json`)
from BigSoundBank and OpenGameArt, layered with synthesis by `Tools/build_red_dragon_sfx.py`, imported with `Tools/import_desert_sfx.py`
(`CHUCK_SFX_MANIFEST=red-dragon-sfx-manifest.json`). `CHUCK_DESERT_RED_DRAGON_HEARD` counts what was played. Judged by spectrum, not by ear.

## Rules for this region

- No cabin props, light show, Entities or portal visible anywhere in the
  desert.
- NPC lines only from the 2D game or the user. Music only from the user.
- CC0 sounds only. Downloads only with the user's approval. New creatures
  are procedural unless the user approves an asset.

## Open questions for the user

- Light: late afternoon (decided 2026-12-16).
- The trio's lines: voiced, with subtitles (2026-12-30).

**Knights' swords, 2027-01-02 (user: "make the knights swords look better"):** the sword was a dark round rod shaped with the body's soft
field. It is a mesh of its own now (`knight_arms` in `Tools/build_desert_creatures.py`): a flat tapering blade with ground edges, a ridge and
a fuller, a gilt guard with flared ends, a wire-bound leather grip, a wheel pommel with a crimson face, and a flat scabbard with gilt fittings.
Satin steel with its own slot (`MI_KnightBlade`), because a mirror was black or sky blue in the yard's shade. The grip and the point are where
they were: the game's blows read them.
