# The Feywild: the way on, through two dense woods and the Deepwood (plan)

**Status: first version approved by the user 2026-11-27; revised by the user 2026-11-28 to add two dense woods, and the
revision approved the same day with the answers below. Steps 1 (layout) and 2 (look, approved 2026-11-28) built; steps 3 to 5
(trials, flytraps, creatures and rewards) built; package verified (50 steps, 182 passes) and promoted 2026-11-28; second round after the user played it (root fields, denser plans, sideways flytraps, orchids, no walls) verified and promoted 2026-11-29.** Part of [FEYWILD.md](FEYWILD.md); written separately so as not
to collide with work on that file. It moves the Deepwood's climbs ([FEYWILD-DEEPWOOD-CROSSINGS.md](FEYWILD-DEEPWOOD-CROSSINGS.md))
into the new dense woods.

## The idea

The way on from the Crossroads to the maze becomes one road with no way round:

```
Crossroads -> Dense Wood 1 -> Deepwood -> Dense Wood 2 -> Highmeadow -> Maze
```

- **The dense woods** are two new maps. They are narrow and dense, not for exploring: each is a parkour trial along one
  winding path through roots and branches, mossy green and lit by the low sun through the canopy. They are not the
  Deepwood's spooky blue.
- **The Deepwood** stays the dark, blue, explorable wood between them, with Redcap Hollow and the hag's cottage. Its
  climbs move out into the dense woods.
- **The Crossroads' direct road to Highmeadow is removed,** with nothing left where it was, as first planned.
- **The Lily Mere** stays an optional loop off the Crossroads.

## The user's decisions

Made on 2026-11-27 (first version):

1. **The Crossroads' direct road to Highmeadow is removed.**
2. **Nothing is left where it was.** There is no stub, no arch and no clearing.
3. **The way on out of the Deepwood is plainly findable.** It was "the hidden way"; it is now the road to Dense Wood 2. (2026-12-05, the user: that road now ends at a bog crossed only on a jellyfish; see [FEYWILD-BOG.md](FEYWILD-BOG.md).)

Made on 2026-11-28 (this revision):

4. **Two dense wood maps are added,** one before the Deepwood and one after it.
5. **They are dense, narrow and mossy green.** They are parkour trials, not places to explore.
6. **The Deepwood's parkour climbs are removed** and moved into the dense woods.
7. **The path is flanked by the Feywild's ordinary oaks,** with their roots arching over the path and brachiation grips
   on the roots. Elsewhere in the Feywild these oaks already raise their roots high enough to walk under; here those
   roots are placed over the path, at a height to swing on.
8. **The trials:**
   - swings over thorns;
   - wall runs along roots over thorns;
   - loose roots to jump or slide over (his speed vault);
   - giant Venus flytraps that bob down from above and catch him if he does not get out of the way;
   - the thorn mites and the lantern moths.
9. **No mounts in the dense woods.**

## The map

**Order.**

```
Riverbank -> Orchard => Crossroads <=> Lily Mere                      (optional loop)
                         Crossroads -> Dense Wood 1 -> Deepwood -> Dense Wood 2 -> Highmeadow -> Maze
```

**Thresholds.** There are still ten, all walkable both ways:

- Riverbank to Orchard;
- Orchard to Crossroads (two roads);
- Crossroads to Lily Mere (two roads);
- Crossroads to Dense Wood 1;
- Dense Wood 1 to Deepwood;
- Deepwood to Dense Wood 2;
- Dense Wood 2 to Highmeadow;
- Highmeadow to Maze.

**Removed:**

- **The Crossroads' road to Highmeadow** (threshold 8).
- **Both Crossroads roads into the Deepwood** (thresholds 5 and 6). A road left direct would let a player skip Dense
  Wood 1. The Deepwood is no longer a loop back to the Crossroads. In their place one road leaves the Crossroads for
  Dense Wood 1.
- **The Deepwood's old way to Highmeadow** (threshold 7). It becomes the road to Dense Wood 2.

At the Crossroads, the places of the removed roads are filled as decision 2 sets out (see
[the Crossroads](#the-crossroads)).

**Layout** (a proposal; the builder confirms the numbers against `FeyMap.cpp`'s `Table`).

The districts stand in their own rectangles, and each threshold crosses a gap of about 40 m between two of them. At
present the Deepwood (Y -45000 to -15000) lies only 40 m south of the Crossroads and 50 m south of Highmeadow. That
leaves no room between them.

- **Move the Deepwood south** by about 250 m, as one block: its land, its roads and Redcap Hollow move with it, and so
  does anything placed in absolute coordinates.
- **The band this frees** runs under the Crossroads and Highmeadow, and takes the two dense woods side by side:
  - **Dense Wood 1** lies under the Crossroads. It is entered from the Crossroads' south side and comes out on its own
    south side into the Deepwood.
  - **Dense Wood 2** lies under Highmeadow. It is entered from the Deepwood below it and comes out on its north side into
    Highmeadow.
  - The two are at least 50 m apart, and their dense walls hide each from the other.
- **The rectangles** are about 200 m long and 100 m deep. Each path winds about 300 m, so a crossing takes a few minutes.
- **Districts** are appended to the `EDistrict` enum after `Maze`, so the existing numbers stay as they are.
- **Their checkpoints and spots:**
  - Dense Wood 1: "Feywild Dense Wood" at its start, "Feywild Dense Wood Middle" halfway.
  - Dense Wood 2: "Feywild Dense Wood West" at its start, "Feywild Dense Wood West Middle" halfway.
  - A death in a dense wood returns him to the last of these he reached.

## The dense woods

**The look** (judged in stills against `general-mushroom-forest` and `deepwood-root-tunnels` for density, but green and
gold rather than blue):

- **Moss everywhere:** on the trunks, the roots and the ground. The green is bright and saturated, with gold light on
  the moss's tops.
- **Light:** the low gold sun through gaps in a closed canopy, in shafts cut as cheap cards. Under it, a warm green fill
  and a little pale green-gold mist low over the path. No overcast and no blue lanterns.
- **Few glowing things:** a few amber fungi on the roots, and no blue.
- **The walls:** trunk after trunk close together, root masses, ferns and hanging moss. The path is about 3 to 4 m wide.
  The walls are solid, so there is nothing to explore off the path and no long view.
- **The trees:** the Feywild's ordinary oaks flank the path (decision 7). They come from the Blender kit, on the shared
  bark and moss materials, with no new textures. Where a trial calls for it, a variant of the oak arches its roots over
  the path.
- **Music:** `Feywild_main` with its alternate (recommended), to set them apart from the Deepwood's dark track.

**The trial pieces.** All are crossed with his existing moves.

| Piece | What it is | His move |
|---|---|---|
| **Overhead roots** | An oak on each side of the path, their roots arching over it to meet or cross, at a height he walks under and reaches with a hop (about the maze's hoops, 95 to 110 cm at the grip). A run of them over a thorn bed | Brachiation, root to root, as on the maze's hoops: each root's crown is a swing grip |
| **Root wall** | A great root lying along the side of the path, its face flattened for the run, over a thorn bed | The side wall run. Where two face each other, the chained wall run kicking across |
| **Loose roots** | Low roots across the path, 30 to 50 cm high, some in pairs | The speed vault in stride, or a jump |
| **The root crossing** (moved from the Deepwood) | Waist-high root, thorns, waist-high root | Speed vault, the four-legged sprint leap, speed vault |
| **The thorn crossing** (moved from the Deepwood) | A thorn bed under five ivy hoops | A hop to the first hoop, then hoop to hoop |
| **Thorns** | The maze's bramble beds | On the ground he moves at 45 % speed and loses a Sanity point every 1.6 s, with a stumble back. Above them nothing happens |

**Giant Venus flytraps** (new).

- **The plant:** a Venus flytrap, as the Feywild exaggerates the familiar. Its jaws are about 2.5 m across, green
  outside and red within, with long teeth and trigger hairs. Each hangs from a great bough over the path on a thick,
  curving stalk.
- **Idle:** it bobs slowly, its jaws half open, its mouth well above his head.
- **The tell:** when he comes within about 3 m of the spot below it, it creaks and its jaws gape wide (about 0.6 s).
- **The strike:** it drops to the path, snapping shut over its spot, then rises back over about 1.5 s.
- **Getting past:** roll through under it, wait for it to rise and run, or hang back for it to strike first. It cannot
  be scratched or killed. It is a hazard to time, like the orchids.
- **If it catches him:** the jaws close round him and lift him. It holds him a beat (muffled sounds), then spits him
  back the way he came, costing 2 Sanity points (recommended). He lands in the existing `CrashLand`.
- **Build:** modelled in the creatures' kit, animated in code like the reactive flowers, and its catch tested against
  his capsule.
- **Sound:** a creak, a wet snap, a muffled hold and a spit (CC0 recordings where they exist, otherwise synthesised;
  credited in the manifest).

**Thorn mites and lantern moths.** The existing creatures:

- **Mites:** roam a few nests on wider stretches of the path, and come at him there.
- **Moths:** weave across the path, and across some brachiation runs. A touch while swinging costs a Sanity point and he
  holds on (recommended).

**The trials, in order.** Dense Wood 1 teaches the pieces one at a time. Dense Wood 2 combines them.

| Dense Wood 1 (before the Deepwood) | Dense Wood 2 (after the Deepwood) |
|---|---|
| Loose roots to vault | The thorn crossing (five ivy hoops) |
| A short run of overhead roots (3 grips) over thorns | A long run of overhead roots (5 to 7 grips) over thorns, a moth weaving across it |
| The root crossing (vault, sprint leap, vault) | Root walls facing each other over a long thorn bed, kicked across |
| Thorn mites on a wider stretch | Three flytraps in a row on offset beats, to time |
| One flytrap alone, over clear ground, so its rules are learned safely | Loose roots with mites among them |
| A root wall over a short thorn bed | A last run: vault, wall run, overhead roots, out to the mouth and Highmeadow's light |

**Rewards.** A few cigarettes on the path, and some on the harder line through a piece (on a root crown above a thorn
bed, for example). There are no side areas.

2026-11-29 (the user's request): in the dense woods the rewards are cigarette tufts instead of loose cigarettes, a
two-cigarette tuft beside the path before every other piece and a one-cigarette tuft just past each overhead run's
far end. Aiming orchids and their lights are dimmer everywhere.

**No player may be stuck.** Every piece over thorns can also be walked through on the ground, at a Sanity cost. The
stumble back must never push him out for good; if it does, it is shortened in the dense woods only. A flytrap's spit
never sends him back past the last checkpoint.

**No mounts** (decision 9). The hares and jellyfish already refuse threshold mouths, and none is spawned in a dense
wood.

## The Deepwood

- **Its climbs go.** `FeyDeepCrossing`'s two arcs round the old way's mouth are removed from the Deepwood: the root and
  thorn crossings, their walls and their corridors. The pieces themselves move into the dense woods (above). The
  "Deepwood North" spot that lay between the arcs goes, or moves onto the road to Dense Wood 2.
- **The jellyfish:**
  - Their barriers go with the arcs (`AFeyJelly::Barriers` empty again).
  - The eight that waited either side of the crossings are no longer placed.
  - The four that drift inside each way in and in the middle stay, at the two new ways in.
  - They still shake him off at a threshold, so none can carry him into a dense wood.
- **The way on is findable** (decision 3). It is the road to Dense Wood 2:
  - the Deepwood's blue lanterns line it from the ring;
  - its signposts point to it;
  - its mouth shows the dense wood's warm green light through a gap.
- **Its dangers stay:** Redcap Hollow off the road, thorn mites by its paths and the roaming redcaps. None should stand
  on the road between its two ways.
- **It moves south** with its contents (see [the layout](#the-map)).

## The Crossroads

- **Gone:** the road to Highmeadow and the two roads to the Deepwood. Their runs from the ring, their rune arches and the
  notches in the district's rim are removed.
- **New:** one road with its rune arch leads to Dense Wood 1, on the south side. The Crossroads then has five roads: two
  to the Orchard, two to the Lily Mere and one to Dense Wood 1.
- **Nothing is left where the roads were** (decision 2):
  - the ring's paving runs on unbroken past them;
  - the edge's ordinary planting fills them (grass, foxgloves, ferns, purple-moss oaks and fly agarics), and the wooded
    rise runs on where the cuttings opened.
  - Nothing may give them away: no widened paving where a road met the ring, no straight clearing through the trees, no
    arrow pointing at nothing. Anything kept clear for those roads (`FeyLifeClearings`, the threshold-mouth margins)
    goes with them.
- **The tower still pulls west.** Zephyros' tower stands over the trees where the Highmeadow road was. Walking toward
  it meets a natural wooded slope, not an invisible wall.
- **Signposts** point to the Orchard, the Lily Mere and the road to Dense Wood 1.
- **The hares:** the Crossroads' herds stay. The hare inside the old Highmeadow mouth goes with that mouth.

## Highmeadow

- Its road from the old Crossroads mouth and that mouth's notch are removed and planted over.
- Its road from the old Deepwood mouth becomes the road from Dense Wood 2.
- Its checkpoint ("Feywild Highmeadow") moves onto that road, so an old save there starts at the new place.
- The herds near its entrances are found again from the new mouth.
- The displacer beasts' rounds are checked against the changed roads.

## Building it

1. **Layout:**
   - the Deepwood moved south;
   - two dense wood districts in rough form;
   - the new threshold list, with every threshold reference renumbered (`FeyMap::Checkpoint`'s entry table, the route
     walker in `FeyMapTest.cpp`, `hare_near_entrance`, shot lists);
   - the removed roads filled at the Crossroads and Highmeadow;
   - checkpoints, spots and music.

   The route walk and `=cracks` pass before any art.
2. **The dense woods' look** in stills, for the user to approve before the trials are dressed, as the Feywild's look
   slice was.
3. **The trial pieces:**
   - the overhead-root oak variant and its swing grips;
   - root walls;
   - loose roots;
   - the two crossings moved from the Deepwood, with the Deepwood cleared of them and its jellyfish set back as above.
4. **The flytraps.**
5. **The creatures** placed, the rewards placed, and the light and frame time measured.
6. **Package verification,** then the user's hand play.

## Checks planned

- **Route walk** (`-ChuckFeyMapTest`): the new order through all ten thresholds. Results: 0 stuck, 0 late, at most two
  districts loaded. The dense woods are walked with the route walker's hops, as the crossings were.
- **See-through check** (`=cracks`): 0 leaks on every threshold, including toward the removed roads' gaps.
- **Life tests** (`=life`):
  - steps 109 to 112 move to the dense woods;
  - new steps, with no pricks:
    - he brachiates a run of overhead roots;
    - he wall-runs a root wall, and kicks across a facing pair;
    - he vaults the loose roots;
  - **flytraps:**
    - one catches him standing under it: 2 Sanity points, spat back, `CrashLand`;
    - a roll beneath it as it gapes gets him past untouched;
  - **thorns:** walked straight through each thorn piece on the ground, he gets through;
  - **creatures:** the mites and moths are there and hurt;
  - **mounts:** no hare or jellyfish enters a dense wood;
  - **the Deepwood:** its jellyfish no longer meet barriers there.
- **Checkpoints:** a death in each dense wood returns him to its start or middle. A death in Highmeadow returns him to
  the road in from Dense Wood 2.
- **Stills:**
  - each dense wood's pieces;
  - the Deepwood's way on to Dense Wood 2, from its ring and halfway along;
  - the Crossroads' filled roads, from the ring and the great tree.
- **Frame time:** each dense wood at the 60 fps cap, with the riverbank and the Deepwood no worse than now.

## Drawbacks

- **The way to the maze is longer:** two dense woods and the whole Deepwood, perhaps 8 to 12 more minutes at a run. The
  dense woods cannot be ridden through.
- **The parkour is compulsory,** including a sprint leap, brachiation and wall runs. A player who struggles has no way
  round.
- **Moving the Deepwood is the riskiest step,** since anything placed in absolute coordinates there must move with it.
  It is done first and walked before the art.
- **A new creature and a new tree variant** add memory and build time. Both use the shared materials, with no new
  textures.
- **No loop through the Deepwood.** Going back to the Crossroads from the Deepwood means Dense Wood 1 again.
- **The Lily Mere can still be missed.**

## Answered by the user (2026-11-28)

1. **The flytrap's catch:** 2 Sanity points, and it spits him back the way he came.
2. **The Crossroads' roads into the Deepwood:** both removed, replaced by one road to Dense Wood 1.
3. **The dense woods' music:** `Feywild_main` with its alternate. The user then supplied `Feywild_densewood.wav` for the
   dense woods: they play it and `Feywild_main` in turn, as the main areas alternate `Feywild_main` and `Feywild_alt`.
4. **A moth touch while swinging:** a Sanity point, and he holds on.
5. **Names:** Dense Wood 1 and Dense Wood 2 (checkpoints "Feywild Dense Wood 1" and "Feywild Dense Wood 2", and each one's
   "Middle").

## Built layout (step 1, 2026-11-28)

- The Deepwood moved 140 m south as one block (`FeyMap::DeepShift`, Y -59000 to -29000), not the proposed 250 m: that
  is what leaves the dense woods (100 m deep) a 40 m threshold gap on either side, as every other threshold has.
- Dense Wood 1: X -77000 to -57000, Y -25000 to -15000. Dense Wood 2: X -104000 to -84000, the same Y. 70 m apart.
- Thresholds 0 to 4 and 9 are unchanged. 5 is the Crossroads to Dense Wood 1 (at the old second Deepwood road's mouth),
  6 Dense Wood 1 to the Deepwood (into the Deepwood's old first road, past the hag's cottage), 7 the Deepwood to Dense
  Wood 2 (the old way to Highmeadow's mouth and road), 8 Dense Wood 2 to Highmeadow (the old Deepwood road's mouth there).

## Built trials (step 3, 2026-11-28)

`FeyDeepCrossing.h/.cpp` (the Deepwood's climbs, moved and generalised). Each piece is set across the path at the first
straight stretch after the last, with 4 m clear of bends either side; places are kept after them for the mites and
flytraps (`FeyDeep::Slots`).

- Dense Wood 1: loose roots, three overhead roots over thorns, the root crossing, (a mites stretch and a flytrap), a root
  wall over a 2 m bed.
- Dense Wood 2: the thorn crossing, six overhead roots over thorns, the facing pair of root walls over a 4.6 m bed,
  (three flytraps), loose roots (mites), then the last run: loose roots, a root wall, three overhead roots.
- Measured in tests, so set from them: a side run carries him about 2.6 m (root-wall bed 2 m); his kick across lands
  short of 1.8 m on flat ground (the pair's faces 1.3 m apart); the overhead beds end short of the first and last roots.
- **No player stuck:** in the dense woods only, thorns never take his last Sanity point, so every bed walked straight
  through costs 2 to 4 points and always lets him out (with 5 points, an 8 m bed at thorn speed killed him every time).
- The Deepwood: its arcs are gone; its jellyfish meet no barriers, and only the three at its two ways in and its middle
  remain.

## Trials from real trees (2026-12-02)

The user: natural trees crowding the path with roots sticking up where Chuck can swing over the thorns, not long
straight roots bent down at two corners; the root walls as large logs or roots of big trees that are really there; "taking
advantage of the natural environment", not a contrived course.

- **Trial trees** (`FeyDeep::Trees`, `FTree`): each overhead field, loose-root run and root crossing now has the dense
  oaks its roots come from, 7-7.6 m out from the path and 5.2 m apart. They are planted by the district (`FeyMap`
  `PlanDistrict`, as kit `SM_FeyOakDense0/1` with collision) before its other oaks, which keep their distance from
  them.
- **Roots** (`FArc`): each one runs out of its tree's trunk (`TrunkRadius` mirrors the kit oak), humps, bends in plan
  (30-65 cm either way, still crossing the path at its set point), runs at grip height over the path, then dives into the
  ground on the far side. It is thick at the trunk and thin over the path (50·S to 15 cm), with knots. The overhead fields
  are rows of such roots from two or three trees. Their grips are read off the roots where they run at grip height
  over the corridor, and a chain search checks each field can be swung end to end (`CHUCK_FEY_TRIAL_FIELD_LAID`).
  Loose roots are low arcs, the vault in stride.
- **Logs** (root walls, the facing pair, the root and thorn crossings' cheeks): fallen trunks of 1.45 m radius, with a
  torn root ball standing up at one end and a splintered break at the other, broken boughs and moss. The collision is
  the flat face for the wall run, as before.
- **Vanishing roots and logs:** the roots no longer block the camera (that is what made it jump in front of them and
  back). They fade in a dither only between the camera and Chuck (`M_FeyRootFade`, `ROOT_CODE` in
  `chult_foliage_fade.py`). The logs still block the camera and also fade.
- The mound's spit takes the clearest way out (an oak beyond the path had stopped him within its reach).

## Previously open for the user (now answered above)

1. **The flytrap's catch.** Recommendation: 2 Sanity points and spat back the way he came. The alternative is a death
   back to the last checkpoint.
2. **The Crossroads' roads into the Deepwood.** Recommendation: both removed and replaced by one road to Dense Wood 1,
   so the dense wood cannot be skipped. The alternative is to keep one as a way home from the Deepwood, which would also
   let a player go round Dense Wood 1.
3. **The dense woods' music.** Recommendation: `Feywild_main` with its alternate. The alternative is the dark track, as
   in the Deepwood.
4. **A moth touch while swinging.** Recommendation: a Sanity point, and he holds on. The alternative is that it knocks
   him off.
5. **Names.** Working names are Dense Wood 1 and Dense Wood 2 (the checkpoints "Feywild Dense Wood" and "Feywild Dense
   Wood West"). Any name the user prefers.

## Tree rings, toadstools, tree bases, ferns (2026-12-03)

- Log and trunk ends carry `M_FeyTreeEnd` (ambientCG TreeEnd002, CC0; `Tools/Fetch-FeyTreeEnd.ps1`).
- Oaks outside the Deepwood are sunk in place (`FeyMap.cpp` `OakZ`) so their flares and inner roots meet the ground. The sink is capped at 2 m times scale. No tree is moved or dropped, and the Deepwood is left as it was.
- The Feywild's ferns no longer fade near the camera (Chult's are unchanged).


## Opposing root trees, round logs (2026-12-03, second pass)

The user: logs could be walked into, the spikes round their ends looked weird, their ends had see-through gaps, the swing
roots were so low his head went into them, and the wanted layout was two trees facing across the path, their high roots
staggered and almost meeting, swung from one to the next, not bars joining two trees. The side run should look like
it is on the log itself, not on a flat plane laid against it.

- **Overhead fields:** one dense oak on each side. (Same day, the user: closer trees so the roots are shorter.) These are smaller dense oaks (scale 0.55-0.62) standing at the path's edge, 3.8-4.1 m from its middle line. The rows alternate sides, 1.1 m apart. Each root fans
  out of its trunk, then bends to cross the path square. It ends in the air 0.7-1.15 m past the middle in a thin,
  slightly upturned tip, so roots from opposite sides are staggered and never touch. Over the path the root's
  underside is at `FeyDeep::RootGrip` (106 cm), where his paws hold it, and his head hangs clear below. No higher: his
  standing jump lifts his paws to 84 cm, and he catches a grip up to 30 cm above them.
  - Grips are placed every 85 cm along each root, counted from where it crosses the path's middle, out to 10 cm past
    the path's edge.
  - That makes a line of grips straight down the middle, from alternating sides, plus diagonals about 1.4 m long.
  - At the path's edge there is no lane along it: from the side, he swings in toward the middle first.
  - Nothing hangs from these roots.
- **Logs:** radius 1.05 m, with the middle line at 80 cm (the middle of a side run) for the root wall and the facing
  pair, and 1.2 m at 95 cm for the crossings' cheeks.
  - Collision is a smooth hidden tube just inside the bark, closed at both ends, plus the boughs and butt roots. There
    is no flat face any more, and the cheeks' hidden slabs are gone.
  - Both ends are closed by discs built from the bark's own end ring (`FMapSurf::CapRing`). The break shows its rings
    with no slivers. The butt is a mossy domed root plate with four thick roots bending down into the ground.
  - The thorn beds stay out of the logs.
  - Each run log's near flank is placed at the run's chest height, about 40 cm up: its middle line is 0.9 R behind the face. That keeps the root wall within the side run's 50 cm reach. The facing pair keeps its 1.3 m spacing.
- **Overhead beds** are narrowed to ±1.85 m, which leaves a strip along each edge where he can stand before the first catch.
- **Third pass (same day).** The user saw the opposing roots still reading as one bar from tree to tree, and asked for:
  "two or three pairs of close trees per field, staggered"; each root rising "out of its trunk in a real arch, then
  curves down toward the path, with its tip and grips near the middle"; tips offset sideways and in height; "the first
  grip at each end low enough to jump to".
  - A field has its plan size + 2 rows (6-9). The rows go in threes. Each three is a pair of close trees facing across
    the path at its edge: one tree sends two roots (the three's first and last rows), the other sends one (the middle
    row). The next three's pair is the other way round. Trees on one side stand about 3.3 m apart (PlaceTree's
    MinGap 300).
  - Each root leaves its trunk 1.4-1.75 m up, toward its row, and turns square over its first 2 m. It rises in an arch
    to a crown 2.25-2.85 m up (underside), about over the path's edge. It falls in a long curve to its last grip, 0-40 cm
    past the middle, and its thin tip runs on 55 cm, turned up.
  - Every other root's last grip is high (RootGripHigh, 145 cm ± 6); the rest, and both end rows, are low
    (RootGrip, 101-108 cm). Each root has one more grip 85 cm back toward its tree, about 30 cm higher. Grips are kept
    within 48 cm of the root's last grip. The chain check refuses hops rising 60 cm or more.
  - The trial (step 113) takes the fields from each end and from a corner. The side approach was dropped because the
    roots arch high over the edges.
  - The pieces' spacing along the path is now 3.8-6.2 m (from 4.5-7 m), so the longer fields still leave room for the
    same pieces: Dense Wood 1 has 11 pieces and 7 creature places, Dense Wood 2 has 12 and 8.
- **Naturalness (same day).** The user: "My biggest concern is wanting to to look not too artificial like a contrived
  obstacle course", and that the path or thorns may be narrowed if that helps.
  - The thorn beds are ragged clumps, not rectangles. On open sides they spread up to 55 cm past the bed, with wavering
  edges and thinner patches. Only the old rectangle pricks.
  - The rows are unevenly spaced (78-122% of the even gap, the field's length kept). The paired trees are 3.35-3.7 m
  across and stand slightly off from each other along the path.
  - The mound's place is kept 15 m (times scale) from any trial tree. A loose piece's big tree had stood 13 m from it,
  and the mound's spit and roll checks failed.
  - The root wall's run logs stand 10% of their radius nearer the path, so his side run reaches their round flank.

## Swing launch, lower high grips, solid logs, the facing pair (2026-12-05)

The user: once, swinging up to a higher root, Chuck "run super super fast into the sky"; the high holds lift him higher
than looks natural; the run logs need not turn see-through; on the back-and-forth logs he always falls on the jump to
the second log.

- **The launch into the sky.** A moth's bite landing mid-leap between roots set his gait back to walking while his
  movement stayed in the swing's flying mode, so he ran on air. A bite now never changes his gait while he swings, leaps
  between grips or hangs from a jellyfish (it only shows the hurt), the moths count a leap between grips as swinging,
  and any bite that does end a hold drops a flying or frozen movement back to falling.
- **High grips.** `FeyDeep::RootGripHigh` is 128 cm (was 145), and a root's other grips are kept within 30 cm of its
  last grip (was 48), so the swing between them stays lower. The low grips (106 cm) are unchanged.
- **Logs.** The root wall's run logs and the facing pair use the plain root material, not the fading one, so they stay
  solid when the camera is close.
- **The facing pair.** On the jump to the second log his chest-height probe met the round log's facet at too steep an
  angle and the catch was refused. The side run's catch now also tries 20 cm lower, and 35 cm lower in the air, and the
  check ahead along the wall uses the same height. The trial (step 115) kicks off the first log at 0.35, 0.55 and
  0.7 s, steering to the far log (`CHUCK_PAIR_KICK`, `CHUCK_PAIR_STEER`); all caught.
