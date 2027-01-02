# The rainy city (2D phase 11): plan

Status: **approved by the user, 2026-12-08** (with the answers in "The user's answers" at the end). Written by Claude.
The throw that leads here and the arrival street are built. The rest is to build, night city first.

Sources:
- the 2D game: `CHUCK-game/docs/development/PHASE-10.md` (sections 9-11, the throw and the arrival) and `PHASE-11.md` (the
  city: 16 maps);
- the user's direction of 2026-12-08 (below);
- the user's ten reference images in `References/City/`.

## The sluice gates' control terminal (2026-12-30)

At the foot of the catwalk, to the right of the way, its back to the first gate (`BuildGateTerminal`, `TickGateTerminal`, at the end of
`CitySewer.cpp`). A split sludge pipe drips on it; the sludge has run over its hood, screens and desk to a pool that burns as all of it
does. One screen still shows the two gates, the other is burst and spits sparks, a shower of them each time a gate slams. A pair of lamps
for each gate, on the panel and on the gate's motor: green while it is up, red as it falls. Its cables run up the wall to the motors.
Stills: `Tools/shots/city-gate-terminal.txt`. The crackle is the blue dragon's synthetic charge, pitched up.
The user, 2026-12-31: no radioactive sign on it, and less sludge. Done.

## The user's direction (2026-12-08)

- "Begin on the Zephyros throw through the sky into modern city, similar to 2d cut scene."
- As in the 2D game, it starts in the **night city**, then a **sewer crawl**, and comes out in the **day city**. Both are
  **raining and overcast**.
- **NPCs:**
  - The businessman from Phlegethos' bus stop is the main city NPC, with slight variations, alongside a **businesswoman**.
  - **Nobody carries an umbrella.**
  - The **lady in red** and the night city's **homeless man** come from the 2D game.
- **Parkour:** the night and especially the day city are heavily parkour-able, like Mario Odyssey. A rideable tricycle
  "mount" may come later.
- **Hazards:**
  - roads use the 2D game's **car dodge**;
  - **raccoons** in the night city;
  - a **radioactive alligator** in the sewer (the 2D game's crocodile).
- **Look:**
  - the night city is rougher and run down;
  - the day city is cleaner and grander;
  - both feel jazzy.
- The user will provide the soundtracks later.

## The reference images (`References/City/`)

| File | What it sets |
| --- | --- |
| `night-street.png` | The night city's street: wet asphalt and puddles; brick and stone walls with graffiti; a dumpster, bin bags, a box; roller shutters, wall lamps, fire escapes; red and amber autumn trees with leaves on the wet ground; a manhole; an arched viaduct closing the view; an Art Deco tower lit against a dark cloud sky. |
| `night-jazz-street.png`, `night-shop-street.png` | The nicer night blocks: café tables with candles, benches, lamp posts in a row, tree grates, planters, neon (saxophone, coffee cup), hanging shop signs (martini, coffee, bread, barber, beer, shopping bag), a barber pole, a tailor's window. The street's warm light and its pink and teal neon pooled in the wet road. |
| `night-rooftops.png` | Night parkour: a wet grated walkway with rails along a brick wall, a plank bridge between buildings, fire-escape stairs, rooftop air-conditioning units, a water tower, a torn tarp, ivy and autumn leaves, lit windows, a ladder up a wall, an alley far below. |
| `sewer-canal.png` | The first sewer: a brick vault over a canal of dark water, a ledge walk each side, a grated catwalk across, a ladder to a round grate of daylight, an inflow spilling from a barred culvert, wall lamps, rusted pipes, crates, a barrel, pallets, graffiti. |
| `sewer-toxic.png` | The deeper sewer: riveted iron rings, upper catwalks with rails and a ladder, a big pipe pouring glowing green sludge that runs in channels across the floor, a radiation sign, valve wheels, a round grate with light shafts, floor grates. |
| `day-avenue.png`, `day-arch-street.png`, `day-fountain-plaza.png` | The day city: pale granite blocks and tall towers with warm lit windows under a grey sky; a stone bridge or arch across the street; lamp posts, planters, trees in railings; steps up to grand entrances; blue banners with a star; a fountain plaza with benches; wet paving everywhere. |
| `day-rooftops.png` | Day parkour: scaffolding with blue tarps, plank bridges, fire escapes, balconies with plants, awnings (red and blue), AC units, a water tower, ladders, pipes, an alley of crates below. |

## Shape: three parts, sixteen places

The 2D game's 16 maps become three connected parts. Each place has one spot (checkpoint) and a dev menu entry. Loading works
as in the Feywild: one part stands at a time, and the next loads under a threshold.

1. **Night city:**
   - **N1, Arrival:** the throw lands him on a sidewalk here; the first spot.
   - **N2-N4:** blocks of streets, alleys and rooftops.
   - **N5:** the highway, crossed in stages.
   - **N6:** the sewer entrance, an open service grate he drops into, as in Waterdeep, with a ladder down the shaft (the user, 2026-12-09: no prompt, unlike the 2D game).
2. **The sewer:**
   - **S1-S2:** the brick canal, long, narrow and winding.
   - **S3:** the toxic works, with sludge and the Astral jump challenge.
   - **S4:** the alligator's reach, ending at the ladder up (no prompt: he climbs it).
3. **Day city:**
   - **D1-D5:** the grand avenues, plaza and rooftops.
   - **D6:** the collided street and the portal out (as in the 2D game; the portal is a tear, see the answers).

Edges where a street would run on use Astral fall blocks, as in the 2D game, not hidden walls.

## Size, high points and the big city (the user, 2026-12-08)

> "Walkable size of day city should be about the same as the pre-river size of Chult, same for night city, sewer about
> the same size as temple crawl. But there should be points where you can get to a high point through parkour and distant
> vista should read as in different parts of the same big city when you're in day vs night city. The distant vista should
> make it feel like a very big city"

**Walkable size.** Measured from what is built:
- **Night city and day city, each about Chult before the river.** That is the landing floor (130 × 130 m), the
  expansion (150 × 135 m, overlapping it) and the canyon (180 × 90 m). Together they make about 45,000 m² of walkable
  ground, about 350 m end to end. Each city part gets about the same:
  - The ground is streets, sidewalks, alleys, courtyards and plazas.
  - Rooftops add walkable area above it, not instead of it.
  - The arrival street (184 m) becomes N1, one street of the night city.
- **The day city (the user, 2026-12-09):** "the walkable size of Chult to the canyon, not just to the river, or maybe a
  little bigger if fitting everything needs a little more room". Chult to the canyon is the landing floor, the expansion
  and the canyon floor up to the bridge gorge's near rim: the 45,000 m², about 350 m end to end, measured above. The day
  city takes at least that, and more where its avenues, plaza, scaffolding and five summits need the room (it is the more
  vertical part, so it may well run larger). Across the bridge, the far bank's river valley to the river head would add
  about 30,000 m² more.
- **The sewer, about the temple crawl.** The crawl runs from the Great Hall through the spike corridor, pier hall,
  darts, snakes, trap run and Astral wind to the sanctum. Its footprint is about 120 × 100 m, a winding route of about
  350 m through rooms and narrow connectors. The sewer gets the same:
  - broad chambers (the junction halls, the toxic works, the alligator's reach);
  - long narrow canals between them;
  - one main way through.

**High points by parkour.** Each city part has several summits reached only by climbing, Odyssey-style.
- Each is a route up a building's own things: awnings, sills, fire escapes, pipes, scaffolding, signs, then the roof
  line, water towers, billboards and a spire.
- Each summit is a lookout over the whole city, and a spot.
- **Night city, about four summits:**
  - a water tower;
  - a rusted billboard gantry;
  - the viaduct's signal mast;
  - the Art Deco tower's lit crown (the hardest).
- **Day city, about five summits, and higher (the day city is the more vertical):**
  - a clock tower;
  - a glass office tower's maintenance cradle;
  - the plaza's monument;
  - a construction crane;
  - the tallest skyscraper's spire (the hardest).
- Lower rooftop runs link the blocks, so most of each part can also be crossed above the street.

**One big city in the distance.** Both parts stand inside one metropolis, set once at its true size.
- **The distance is one shared model, many kilometres across:**
  - downtown towers;
  - a river with bridges, and the harbour;
  - rail lines and the elevated highway;
  - warehouse and tenement districts;
  - skyline layers fading into the rain to the horizon.
- **Each part is placed at its own position within it:**
  - the night city in the old, run-down east side by the viaduct and the river;
  - the day city downtown, about 2-3 km west.
- **So each part sees the other from outside:**
  - From the night city's summits, the downtown towers stand off in the rain, the day city's landmarks among them: the
    tallest skyscraper with its spire, the clock tower, the glass towers.
  - From the day city's summits, the old east side lies behind: the viaduct, the water towers, the Art Deco tower's crown,
    the river bridge.
  - The same landmarks, seen from both sides, show they are one city.
- **Night and day are the same model under different light:**
  - At night: windows lit at random, red aircraft lights on the towers, lit signs and street-light lines tracing the
    avenues.
  - By day: overcast, wet and grey-blue, with the windows dark against it.
  - Both in rain and low cloud, the tallest tops in the cloud.
- **The sewer** sees no distance. Its exit ladder comes up in the day city, which the night summits have shown.
- **Making it read as very big:**
  - Thousands of buildings in layers, none repeated close together.
  - Haze in steps with distance, and parallax between the layers.
  - Landmark silhouettes kept recognisable.
  - The rooftops of the near blocks continue past the walkable edge, so the walkable city sits inside the skyline rather
    than in front of a backdrop.
  - Where a street would run on, the Astral break still ends it (the 2D game's rule). Beyond the break the city
    continues in the distance.

### Scale

Chuck is 65 cm. A human's street is huge to him:
- a curb is a step up;
- a car's tyre is his height;
- a dumpster is a climb.

Parkour lines are made from the city's own things, kept at reachable spacing:
- awnings, sills, ledges, fire-escape landings and stairs;
- balconies, AC units, scaffolding boards, pipes;
- lamp posts (the thin-pole climb), signs on brackets, banners, ivy (climbable);
- tarps, washing lines (rope), water towers.

The existing moves are enough:
- ledge hang and mantle, hang-up perch and hop;
- side and chained wall runs, the thin-pole climb, ropes, swing grips.

**One new move: the awning bounce** (the user, 2026-12-08), as in Odyssey:
- Landing on a stretched awning (or a tarp, a market canopy) from a fall throws him back up, higher than he fell from,
  up to a cap.
- Jump held on landing adds height. A bounce can carry him to the next sill, fire escape or ledge.
- Awnings sag and spring visibly where he lands.
- Placed so a bounce chain is a route up a building, and on the summit routes.

**Built (2026-12-09; `CityAwnings.cpp`, `AChuckCharacter::AwningBounce`):** every shop awning in the night city (12),
the market stall on N4 and the chain's three wall awnings are stretched sheets with no collision. Coming down onto one
throws him back up at 1.12 times the speed he fell at (at least 5.2 m/s, about 1.7 m), plus 3.8 m/s with Jump held or
pressed just before landing, up to 13.5 m/s (about 11.6 m); the stick drifts him (2.6 m/s) toward the next. The sheet
dips up to about 20 cm round where he lands and springs back, ringing for 1.6 s, with a canvas thump. From below or the
side he passes it. The billboard building's N4 face carries the chain: a pile of five produce crates (36 cm steps) up to
a market stall's canvas canopy (1.4 m), then wall awnings at 4.3, 8.3 and 12.3 m zigzagging across it, the last
throwing him above the roof's parapet (16.3 m). Each bounce needs Jump held to reach the next; the building's own shop
awning is left off that face. Trial `-ChuckCityAwningTest` (package step `cityAwning`).

### Night city (rough, run down, jazzy)

- **Arrival (N1):**
  - a narrow street like `night-street.png`;
  - the first spot is a curbside bin, with no ashtray on it (the user, 2026-12-08);
  - a manhole, a dumpster and bin bags;
  - wall lamps and a viaduct closing the view;
  - rain, wet reflections and autumn leaves.
- **N2-N4:**
  - the jazz street (neon sax, café tables, a club door);
  - the alleys and the rooftops of `night-rooftops.png` (a route over the street on fire escapes, planks and walkways);
  - the shop street with its hanging signs.
  - Optional pockets hold single cigarettes.
- **N5, the highway:** several lanes with medians to stop on; patterned traffic, readable windows.
- **N6:** a construction pit with the open sewer hatch.
  - **Built (2026-12-09):** in the pit's far corner the iron grate stands propped open on its hinge over a concrete collar; the shaft drops 8.1 m (a roll on landing, no harm) to a short brick tunnel with a gutter of dark water, a caged lamp and pipes, opening at its west end onto the sewer's first canal (since the S1-S2 build; it was a barred gate before). An iron ladder on the shaft's wall climbs back out. The rain is muffled below. Two sawhorses stand near it, not round it.
  - **Cigarettes (building order 9, built 2026-12-09):** single cigarettes on about every third fire escape's top landing, on each summit, on the roof the awning chain reaches and at the tunnel's mouth (trial citySewer).

- **Look pass (2026-12-10; the user: "much more jazzy ... more run down ... more city dressing", with three references:
  a wet neon jazz street, a run-down roof and alley, a TMNT sewer):**
  - **Darker:** moon .12, sky light .7, exposure bias -.85; lit windows dimmer and warmer (some rooms far-lit, curtains,
    blinds, a TV's blue), the far-window average stopping their shimmer.
  - **Rain:** 2000 streaks (was 3200), shorter and thinner; wide puddles on the road and pavement, rain rings in them;
    wet surfaces darker and glossier. The reflections are screen-space (no Lumen): what is off screen is not reflected.
  - **Photo surfaces (CC0, `Tools/Fetch-CityTextures.ps1`):** Poly Haven asphalt, paving slabs, two red bricks, castle
    brick (the sewer), damaged plaster; soot streaks, grime low on the walls, salt bloom; rusted metal, chipped paint.
  - **Dressing (`CityDressing.cpp`):** neon on the jazz and shop streets (fascia words, blade signs, OPEN signs, a sax,
    a cocktail glass, notes and a coffee cup high on the walls, each with its coloured light); bistro tables, carriage
    lanterns, benches and planters on the jazz street; 47 autumn maples in iron tree pits (ambientCG leaf clusters,
    fallen leaves round them); graffiti (ambientCG) on shutters, low walls, the alleys and the viaduct's piers;
    drainpipes, window AC units, bin bags; steam from four manholes and three striped stacks.
  - **Fire escapes:** every escape's roof ladder now stands at the end the top stair arrives at (it was always the right
    end, and the walk along the wall to it crossed the stair hole); shop awnings are split round the drop ladder. Trials
    `-ChuckCityRoofTest` (every roof ladder from its landing) and `-ChuckCityEscapeTest` (whole climbs, street to roof);
    the Verify-Package step `cityEscape` runs both.
  - **Sewer:** lamps 38 cd (were 90), a low green glow off the water under every other lamp, graffiti by the lamps,
    castle brick and green slime at the waterline; no rain or highway sound underground.
- **Revisions (2026-12-10, the user's review of the look pass):** the jazz street's benches and planters stand on the
  sidewalk at the curb, between the lamps and the trees (they were in the road); the planters are iron boxes thick with
  evergreen leaf cards, chrysanthemums (rust, gold, burgundy, cream) and trailing ivy (`M_CityLeaf` modes by vertex
  alpha); the highway's hum is quieter (.34); the billboard building's wall ladder up from N1 (on its corner pier) was
  hidden behind the window panel's sills and stands 14 cm off the wall now, on brackets every 3 m (the user meant this
  one); the board's own ladder no longer climbs its lit face: it goes up its west end, off the catwalk carried round
  that end, as a real billboard's would; sewer graffiti is fitted to the walls by traces (tags that hang
  off a wall's end or float are dropped: 33 kept, 6 dropped); the toxic works and the cistern are brighter (lamps 140
  cd and warm fill lights along the route); the sewer's cigarettes lie on the floor; the city track no longer returns on
  the halls' catwalks and ladders (the sewer's music below -1.5 m, was -4 m).

### Night city layout (first build)

The frame is N1's: X along the arrival street (east), Y across it (north), metres. The whole night city stands at once,
as Chult does: about 350 × 200 m. No district loading.

**Streets.** Each is 13 m of road with 5 m sidewalks. Blocks are 60-90 m, and building mass fills most of each block
(the 2D rule: big, solid buildings). Inside a block there are alleys, courtyards and gaps:

| Place | Where | What |
| --- | --- | --- |
| N1, Arrival | the existing street, X -96 to +88, Y 0 | Kept as built; its far end opens on N4 instead of the Astral break |
| N2, Jazz street | parallel, Y +95, X -60 to +150 | Neon (a sax, a club sign), café tables under awnings, a club door with a lit canopy, the homeless man's doorway |
| N3, Alleys and rooftops | the block between N1 and N2 | Two alleys through it, a courtyard with washing lines, fire escapes on every back wall, and a rooftop route right across: planks, walkways, a water tower |
| N4, Shop street | crossing N1 and N2 at X +100, Y -60 to +150 | Hanging signs, shutters, market awnings (the bounce chains), the billboard gantry over the corner |
| N5, Highway | along X +190, six lanes with two medians, under and beside the viaduct | The patterned traffic crossing in stages; the viaduct's signal mast |
| N6, Sewer works | past the highway, X +215 to +260 | A fenced works yard and construction pit with the open service shaft (an open grate, no prompt) |

- **The west end** (beyond N1's closing building) and the north and south edges are building backs and street ends
  broken into Astral blocks, never hidden walls.
- **Each place has its spot** (a curbside bin, a bench or a step), on the dev checkpoint page.

**Summits:**
1. The water tower on N3's highest roof (the first, easiest: fire escape, ledge, ladder).
2. The billboard gantry at the N1/N4 corner (an awning bounce chain to a sign bracket, then the gantry).
3. The viaduct's signal mast over N5 (the viaduct's piers and girders, then the mast's rungs, the thin-pole climb).
4. The Art Deco tower's lit crown at N2/N4 (the hardest: setbacks, ledges, the chained wall run, the spire).

**Built (2026-12-08):** all four, each ending in a ladder to its top (`ACitySetting::BuildSummits`; trial
`-ChuckCitySummitTest`, package step `citySummit`):
1. The water tower stands at the back of the highest N3 roof with a fire escape: a ladder from the roof to its catwalk, then
   up the tank to its flat top.
2. The billboard stands on the roof of the N1/N4 corner building, facing the crossing, lit from its catwalk. A wall ladder
   comes up from N1's sidewalk (on the corner pier, clear of the windows); then a ladder to the catwalk, round its west
   end, and up the board's end to the walk along its top (2026-12-10: the face is left clear). The awning
   bounce chain comes with the awning bounce.
3. A service tower on the highway's east walk (its ladder on the east face) has a bridge over the lanes onto the viaduct's
   east parapet. The signal mast stands on the deck; its rungs lead to the lamp platform (red, amber, green).
4. The Art Deco tower (30 m square, four setbacks to 59 m, a spire, lit bands, a lit crown) stands on the N2/N4 corner, with
   an alley behind it. A service ladder from the alley reaches the first roof (24 m). The second and third setbacks are
   each climbed by a chimney: wall jumps between the setback's face and a 20 cm fin a metre out. The fin is too thin to
   stand on and rises 1.5 m past the roof, so the setback's lip is the only edge the last kick can catch. The crown has a ladder from the
   third roof.

**Rooftop runs:**
- N3's roofs join N1 and N2 above the street.
- Plank and pipe bridges cross the alleys.
- One cable crosses N4 (rope).

**The distance:** the shared metropolis, set from the night city's place in the old east side.

**Built (2026-12-09):** the metropolis (`CityMetropolis.cpp`, material `M_CityFar`), about 11 km across round the night city:
- the avenue grid, 80 m blocks, its street lights drawn by the material from the world position so they trace the avenues
  to the horizon; about 9,300 buildings in the blocks, 2-4 lots near and one or none far out (about 164,000 triangles);
- the old east side round the night city: tenements with about 430 water towers, neon near the streets, warehouses south;
- the river 800-1,100 m west with four bridges (a suspension bridge with lit cables, the rail truss, a girder bridge and an
  arch bridge), traffic moving on them; the bay and harbour south, with piers, container stacks and cranes;
- downtown 2-3 km west, rising toward its middle: the tallest skyscraper (three setbacks and a spire, 54 m of it in the
  cloud), the clock tower with four lit faces, three glass towers (`City::SpireAt`, `ClockAt`, `GlassAt`: the day city
  will stand among them);
- the elevated highway running on north and south, the elevated rail line to the north with a lit train going along it;
- red aircraft lights blinking on every tall top; haze thickening with distance; the tallest tops fading into the cloud;
  the day light is one parameter (`Day`) for the day city.
- The building across N1's west end was one 52 m wall the whole way across the city, which hid all of this from every
  roof; it is now a row of buildings 22-34 m high, only N1's end keeping its height.

**Building order:**
1. The ground plan, buildings, rooftops and parkour lines.
2. The summits.
3. The distant metropolis.
4. People: businesspeople and the homeless man.
5. The raccoons.
6. Traffic and the highway.
7. The awning bounce.
8. The sewer entrance.
9. Cigarettes.

### Sewer

- **S1-S2:** the canal of `sewer-canal.png`: ledge walks, catwalks across, culverts, inflows, ladders up to grated daylight.
  The water is a fall hazard, like Astral (the user, 2026-12-08): falling in costs him as a fall does and he re-forms
  at the last spot. There is no swimming. There are rats.
  - **Built (2026-12-09/10, `CitySewer.cpp`):** under the works yard and the highway, about 9 m down. Canal A runs
    west from the entry tunnel (now opening onto it) with a walk each side to hall 1 (16 x 16 m: a pool, a low catwalk
    over it, a ladder up to a catwalk under a round grate whose street light falls through). Canal B runs north: its
    walk is on the east side, then both sides for 6 m with a grated catwalk across, then the west side. A turn chamber
    bends the water west. Canal C (S2), the longest, runs west to hall 2; its north walk has fallen in four times
    (1.1 m gaps over the water, to jump), its south walk only in pieces. Hall 2's water ends in a drain; a ladder
    reaches a catwalk round two walls under its grate; an iron gate in its west wall (open since S3) is the way on.
    Throughout: brick barrel vaults with ribs, eight barred culverts spilling into the canals (looped water sound),
    caged lamps (shadowed), rusted pipes, crates, drums, pallets. Ten rats on the walks, which no longer walk off
    ledges. In the water (feet 1 m under the walks) he dies as a fall and re-forms at the nearest of the spots City
    Sewer Canal, City Sewer Junction and City Sewer Hall. The sewer track (`SW_CitySewer`) plays 4 m below the
    street. About 120 m of way through so far; S3 and S4 carry it on. Trial `citySewerWalk` follows the route
    (`ACitySetting::GetSewerRoute`) and jumps the gaps.
  - Fixed on the way: cars on the highway could hit him in the canal under it (the lane check had no floor); the
    roof-leap smoke check's bound (he can run past -1240 cm on the roof before being measured).
- **S3, the toxic works** (`sewer-toxic.png`):
  - Sludge slows him and costs Sanity at a steady beat (the 2D game's thorns plus pollen).
  - The Astral jump challenge: committed jumps over Astral gaps between narrow landings, with turns.
  - **Built (2026-12-10, `CitySewer.cpp` `BuildToxicWorks`):** hall 2's gate now stands open (its lock broken, the
    leaf swung back). A riveted iron tunnel runs west from it and ramps down 3.5 m to the works (30 x 28 m, 10 m high,
    brick with iron ribs). A broken outfall in its north wall pours glowing sludge into a walled basin; channel A (about
    80 cm) runs south from it and is jumped at a run; channel B (160 cm) runs west across the floor to a drain, with a
    steel plate laid over it as the dry way; puddles by the basin. A catwalk round two walls by a ladder (a cigarette at
    its end), pipes with valve wheels, a radiation sign, floor grates, barrels, pallets and a round grate in the roof
    with the street's light. South through a door, the cistern (26 x 28 m): its floor has fallen into the Astral (blocks
    drifting far below, glowing; Astral blocks broken through its walls up near the roof). From the ledge inside the
    door, 18 landings (brick pillars 1.2 m square, three rusted pipe stubs, three rests 2.2 m square) with 95 cm gaps
    lead in four legs and three turns to a ledge in the east wall; the second half is 50 cm lower; sludge covers the
    third rest's far half and pours from a broken pipe past the second. A passage east leads through a gate (open since
    S4 was built) into the alligator's reach.
    - **Sludge** (`M_CitySludge`, `CitySewerSludgeAt`): on the ground in it he moves at .45 speed
      (`CityGroundSpeedScale`, beside the Feywild's pollen) and loses a Sanity point every 1.2 s with a hiss; each
      burn's flinch carries him on through, never back into it. It can kill.
    - **Falls:** below 4.5 m under the works' floor he leaves the sewer and dies as an Astral fall; he re-forms at the
      new spot City Sewer Cistern by the cistern's door (`UnderCitySewer`), never inside the jumps. A second new spot,
      City Sewer Toxic Works, stands at the ramp's foot. Two rats roam the works' far corners.
    - A sprint leap (about 2.7 m by the clip data, not measured) would overshoot the 1.2 m landings: the run's jump
      is the one that fits (the trial's take-offs land 30-60 cm into each landing).
    - Trial `citySewerToxic` runs the whole way at a run (29 points, 20 jumps), wades channel B (222 -> 102 cm/s, two
      burns) and falls off the exit ledge.
    - Fixed on the way: every sewer block now has an underside (the halls' ceilings and the catwalks were open from
      below, showing the city overhead).
- **S4 (built 2026-12-10, `CitySewer.cpp` `BuildReach`, `CityAlligator.cpp`):** the alligator's reach, a 52 x 26 m brick
  hall east of the cistern's passage, 9 m high. A channel of deep glowing sludge, 12 m wide, runs its length with a west
  arm; a walk each side, and a landing at the west end where he comes in. The channel takes him as the canals' water
  does (he re-forms at the new spot City Sewer Reach on the landing; the cistern's exit ledge still sends him to the
  cistern's door). Two ways over to the north walk: a catwalk bridge whose middle has fallen (an 1.1 m gap jumped at a
  run), and further east five fallen slabs with 1 m gaps. Caged lamps down both walls (brighter than the works, as the
  user asked), green glows off the sludge, outfalls pouring into its east end with their sound, pipes, drums, crates (a
  stack he can get up on out of its reach), pallets, a radiation sign. In the north-east corner a shaft: an iron ladder up
  9.7 m to a landing under a shut manhole with grey light round its rim (the day city is not built; no prompt there).
  - **The alligator** (`Tools/build_city_alligator.py`, 3.3 m, 26 bones, imported by `Tools/import_city_alligator.py`;
    `ACityAlligator`, posed in code like the raccoon): it lies in the channel with only its back, eyes and snout over the
    surface, drifting about its home. When he comes within 9.5 m it comes for him: 240 cm/s through the sludge; it hauls
    itself up the channel's side (up to 1.4 m) and follows along the walks at 165 cm/s, slower than his run (222). Within
    2.15 m and facing him it opens its jaws wide with a hiss (half a second, the tell), then snaps: two Sanity and a
    throw, as a zombie's blow. From the sludge it can snap at him on the bridge or a slab. Fourteen slashes kill it (a
    zombie's); it rolls over and sinks. When he is out of its hall, 15 m away or up high for 2.5 s it gives up and goes
    back to its home. When he dies it is home and whole. Green drips fall off it on land.
  - Trial `cityGator` (Verify step): the way through with the bridge's gap jumped and the ladder climbed, the slabs, then
    noticed, the tell, the bite (5 -> 3), outrun (its best on land 165 cm/s), given up, killed, reset.
  - Not yet: its sprawled walk has only been seen in the trial's stills, not judged in motion by the user; it climbs only
    the channel's side.

### Day city (cleaner, grander, jazzy)

- The avenues, arch street and fountain plaza of the day references.
- Many rooftops with scaffolding (`day-rooftops.png`). This is where the Odyssey-style vertical routes are richest: up the
  scaffolding, across awning rows and planks, along cornices, to a water tower.
- Astral blocks grow more common toward D6.
- **Traffic** on the avenues too, as in the night city (the user, 2026-12-08).
- **Animal Control and police** (the 2D game's day-city enemies; the user, 2026-12-08: in). See "Hazards and creatures".
- **D6, the collided street** (kept as in the 2D game): Chult ground breaks through the street, raptors chase the
  businesspeople, a big dinosaur and police firing at it. Then the way on to the Douglas fir forest.
  - **The user's direction (2026-12-12):** it must really feel chaotic. PG-13 violence, as far as can be done safely: the
    raptors attack the businessmen (no female NPCs are attacked here; the businesswomen flee or are absent from the
    attacks). The user plans a trailer for the finished game whose memorable moment is Chuck riding the tricycle through
    the raptor attack: the carnage against the whimsy should be funny. Build D6 so that works: room to ride the trike
    through the chaos (a tricycle there or ridden in), attacks staged along its line, readable from a chase camera.
  - **The way out is not a conjured portal:** it looks like an accident of the collided worlds.
  - It is a ragged tear where the two worlds' edges grind together: street and jungle torn and folded into each other at
    its rim, chunks of asphalt and earth hanging and turning in it, the forest beyond seen through it, uneven light and
    wind spilling out.
  - No ring, frame, runes or magic glow.
  - **The way in (the user's choice, 2026-12-12):** "climb the crane, pick up a golden leaf at the top, and use it for a
    long leap off the crane's arm across the Astral to the new section". D6 is its own section east of the building site
    across the Astral. A golden leaf waits on the crane's slewing deck (another 2 s after he has none lit); its 45 s lock
    gives here one new rule: off the counter-jib's end heading east he makes a long leap (750 cm/s forward, 450 up, eased
    onto the landing roof as the ship's foremast leap is). Without the leaf the jump falls short into the Astral and he
    comes back at the building site.
  - **Slice 1 (built 2026-12-12, `BuildCollided`/`TickCraneLeap` in `CityDay.cpp`):** the counter-jib a railed walk; the
    landing building (north side, six floors, 26 m roof, fire escape to the street); the street east between two rows,
    road Y 8900-10300 to day X 36000; two breaches into the Astral; Astral blocks smashed into the fronts and hanging
    over the road; Chult's ground heaved up through the asphalt (X 28300-31300) with its ferns, rocks, a tree and a palm;
    the Astral sea round it all. Spot "City Collided Street". Not yet: raptors, businessmen, the dinosaur, police, cars,
    sound, dressing, the tear.
  - **The user's notes (2026-12-13):** the oil-slick veil (the pantry's, a faint day version `M_AstralOilDay`) all round
    Chult's ground, on every Astral block in the sky (up off its top edge, down off its bottom), round both breaches,
    and along four of the day city's ground edges into the Astral (D1's east end, D4's lane end, the building site's east
    edge, D6's west end); the brief's new rule makes it standard for every collided patch. The breaches are filled with
    the Astral sea up to just under their lips (they were grey pits seen from the crane). A tricycle on D6's road between
    the west breach and Chult's ground, pointed east. The raptors' jaw grab (below, Chult's raptor class) carries to D6's
    raptors when they are built.
  - **Slice 2, the raptor attack (built 2026-12-13, `CityCarnage.h/.cpp`, `ChultRaptor` city mode, `DockNPCPanic.inl`):**
    asleep until he comes east of the building site (the crane's leap, a respawn in D6); then four raptors break out of
    Chult's ground into a street of nine businessmen and three businesswomen, who run in a panic (the jog clip) up and down
    the two stretches either side of Chult's ground, away from the nearest raptor, round the holes, apart from each other.
    Each raptor is given the nearest man on his feet: it runs him down (470 cm/s against his 250-400), pounces (its jump
    clip), and stands over him tearing at him for 3.6-5.4 s, its head down and worrying side to side, a bite and snap
    every second or so, while he lies on his back flailing (the zombie's collapse played fast; arms and legs beating over
    it). Then it takes the next. A man left alone 4.5-6.5 s scrambles up (the collapse backward) and runs again, so it never
    runs out. Women run and scream but are never taken (the user). Chuck is ignored unless he comes within 6.5 m, when a
    raptor left its man for him (its jaw grab and fling); (changed later on 2026-12-13, the user: only one raptor here goes
    after him, and it keeps to the far side of the tear: the three hunters ignore him, the fourth guards the south side
    short of the tear, X 34300-35250, and the north side past it is clear); on the tricycle he can only be bitten, and on Run the trike
    outpaces them. PG-13: no wounds; a dark stain on the street where each man was mauled, and the street strewn with
    dropped briefcases (some burst) and papers. Sound (the user: "screaming in the background"): CC0 Freesound screams
    (`Tools/Fetch-CityScreams.ps1`, `build_city_scream_sfx.py`: six men's, four women's), a man's at each takedown and
    while mauled, panicked ones from the crowd every half second to second and a half, and two 30 s crowd-in-panic loops
    along the street. (Changed later on 2026-12-13, the user: the single screams less, "more overall like background
    screaming": about a third as loud, dulled and further apart; the loops as they were. One man's scream, an 8 kHz
    recording, replaced.) Trial `-ChuckCityCarnageTest` (Verify `cityCarnage`).
  - **Slice 3, the big dinosaur and the police (built 2026-12-13):** Chult's T-rex (`AChultTRex` city feed mode,
    `SetCityFeed`) stands at the street's east end on the south side over a businessman it has taken down, bent right
    over him (a new body stoop in the dinosaur animator: torso, shoulders and neck pitched, the tail up), its head worrying
    at him, a tug with the attack clip, a snap or growl every 2.4-3.8 s; a spectacle, not a boss: it turns on Chuck only
    when he comes within 11 m on the ground, roars, chases a little, and goes back to its kill. Three police officers (the
    businessman kit in navy, a peaked cap and badge, a pistol held two-handed by arm IK, `ADockNPC::SetAim/PoseAim`): two
    at the east end firing at the nearest dinosaur they can see within 42 m, and at Chuck when he is on the street close in
    front of them (a longer aim first, fewer shots); one at the west end turning round and round firing blind in bursts.
    Each shot: the aim held still first (the tell), a muzzle flash and light, a tracer, a shell case; bullets are swept
    and stopped by geometry (sparks) and cost Chuck a point of Sanity if one reaches him. CC0 shots, shell cases and a
    siren loop (`Tools/Fetch-CityPolice.ps1`, `build_city_police_sfx.py`). D6 plays the Beholder fight's music (city
    music part 3, `InCityD6`).
  - **Slice 4, the tear (built 2026-12-13, `ACitySetting::BuildTear`):** the road's east end runs into a block of the
    Astral sea with a ragged rip in it from the road up, about 6 m wide and 10 m high, no frame or glow: the asphalt and
    Chult's earth folded and broken at its foot, chunks of road and earth turning in it, fir needles blowing out onto the
    street, a wind sound. Through it, the Douglas fir forest at night (needle floor, firs, stars, moonlight). He walks in;
    no prompt. The far side is a placeholder until the forest region is planned: a closed room of forest.
    No cars in D6 (the user, 2026-12-13: no more traffic in the day city).
  - **A second tricycle (2026-12-13)** stands at the foot of the landing building's fire escape, where the crane leap
    brings him down.

### The tricycle (2026-12-10; `CityTrike.h/.cpp`)

The user: "build a tricycle 'mount' for Chuck in city ally, it should be slightly slower than running hare, make
animation for Chuck pedaling it, and download squeaky tricycle wheel audio for it (not too loud)".
- A child's red tricycle (chrome bars, white-wall wheels, a black saddle, a ribbed step, streamers on the grips), built
  in code on `M_CityCar`, left in N3's east alley near its N1 end, facing up the alley.
- He gets on as onto the great hare: the "F   Ride" prompt and F, or a jump at it. Off with F, a roll or a jump, onto his
  feet beside it.
- The stick steers it round a turning circle (it cannot turn on the spot or slide sideways); pedalled at 240 cm/s, with
  Run toggled at 470 (the hare bounds at 550). It will not ride off a drop. When he dies it is back where it stood.
- His `TrikePedal` clip (`Tools/build_chuck_v1.py`: 24 frames, feet on the pedals round a 4.5 cm crank, hands on the
  grips) plays at the pedals' own angle, so his feet stay on them; the front wheel turns with the cranks, the back wheels
  at their true speed; the handlebar turns into a turn and the whole leans a little.
- Sound: a squeak at each half turn of the pedals and a faint roll under it, both quiet (BigSoundBank CC0 "repetitive
  squeaking" and a plastic pedal tractor: `Tools/Fetch-TrikeSounds.ps1`, cut by `Tools/build_city_trike_sfx.py` into
  `SFX_TrikeSqueak_00-07` and `SFX_TrikeRoll_00`).
- Trial `-ChuckCityTrikeTest` (package step `cityTrike`).

### Day city layout (Claude's plan, 2026-12-10; the user: "if questions come up over this part of the phase just implement whatever you would suggest")

**Where it stands.** Downtown, 2.4 km west of the night city in the shared frame (`City::DayAt` = local (-240000, 0)), among
the metropolis's towers, which leave its footprint clear. The night city is real geometry seen 2.4 km east from the day
city's summits (the old east side), as the plan wanted. Day-local frame: X east along D1, Y north, Z up from the road.
Footprint about 400 × 320 m (day-local X -20000..20000, Y -16000..16000), a little over Chult to the canyon, since the
day city is the more vertical part.

**Getting there (S4's end).** The reach's shaft ladder ends on the landing under the shut manhole. A short ladder on the
shaft wall goes on up to the lid: at its top he pushes the lid up, a short fade (no prompt, no load screen), and he
climbs out of an open manhole on D1, the lid slid aside, into grey daylight and rain. The sewer has no way back up, as
the 2D game. While he is in the day footprint the light is the day's (one switch, `ACitySetting::SetDay`): an overcast
cold-white sky light and sun-less directional fill, the sky dome and the metropolis at `Day` 1, lighter grey fog, the
day track.

**The six places (the 2D game's City Day 1-6, as streets of one connected district):**
- **D1, the avenue** (`day-avenue.png`): a broad granite avenue along X, four lanes, 7 m sidewalks; pale granite towers
  40-90 m both sides with lit office windows, entrances up steps under metal canopies, trees in iron railings, lamp posts,
  planters, wall lamps, a red awning; a stone skybridge across its east end. The manhole and the first spot are here.
  Its west end breaks into the Astral.
- **D2, the arch street** (`day-arch-street.png`): north off D1, a paved street of setts under a double stone arch
  carrying a balustraded bridge, blue banners with a white star on the lamp posts and the colonnaded civic building with
  its terrace and steps; benches. Traffic and its crossing (the night's car dodge) on D1 where D2 meets it.
- **D3, the fountain plaza** (`day-fountain-plaza.png`): at D2's north end, a round plaza with a three-tier fountain,
  benches, raised planters with steps, lamp posts and maples, arched granite fronts. The lady in red patrols here.
- **D4, the scaffold quarter** (`day-rooftops.png`): east of D2, narrow lanes and an alley of crates under rendered
  walk-ups with scaffolding (blue tarps, plank decks), fire escapes, balconies with plants, red and blue awnings
  (bounces), AC units, pipes, a water tower. The richest climbing: the low roofs connect across planks.
- **D5, the broken overpass**: south of D1, an elevated road that ends in the Astral; the committed jumps along it
  (the 2D game's D5).
- **D6, the collided street**: at the district's far end. Chult ground through the asphalt, raptors after businesspeople,
  the big dinosaur, police firing, the damaged northern building, and the tear to the Douglas fir forest (CITY.md
  answers: an accident of the collided worlds, no ring or glow).
- Astral blocks grow toward D6 (the 2D game's density ratchet: each place at least as broken as the one before).

**Five summits** (CITY.md "High points"), placed so each is a lookout over a different part: the clock tower over D2's
arch, a glass office tower's maintenance cradle on D1, the plaza's monument (a column with a statue) in D3, a
construction crane in D4 (its scaffolding the route up), the tallest skyscraper's spire north of D3 (the hardest; it
replaces the metropolis's far spire, which stands at the same place).

**The broken overpass and the high points, as built (2026-12-13; `CityHeights.cpp`, trial `-ChuckEscapeHigh`, package step
`cityHigh`):**
- **D5:** an on-ramp opens on D1's south side (X 34-46 m) and climbs to an elevated road 9 m up, the Astral under it. West:
  a crack (a running leap), a 1.9 m gap (a sprint), one girder snapped in the middle, a side wall run on the sound wall,
  four slabs adrift on Astral blocks, the last length and its sign gantry. Only stopped cars. Two spots.
- **Clock tower:** up the arch by wall jumps between a buttress and its face, a ladder, the ledge under the four dials, the
  belfry, the railed walk at its spire's foot (40 m).
- **Statue column:** a ledge winds up it, broken in five places (leaps round the curve); a bronze businessman in a
  bowler on top (24 m).
- **Glass tower:** wall jumps to its terrace from the ramp; the cradle rides up by itself; two leaps along the maintenance
  ledge, a ladder, the roof crane (96 m).
- **The spire:** down the lane north of the plaza; the builders' hoist to the second setback (340 m); three pairs of wall
  jumps, a broken ledge, a wall run, three ladders, the mast's deck (406 m). It replaces the metropolis' far spire by day.

**People and hazards.** Businessmen and businesswomen on every street ("Ah! A rat!"), the lady in red on the plaza, no
homeless man. Traffic on D1 and D2. Animal Control (nets, the four-second hold) from D2 on; police (aimed, telegraphed
shots) from D3 on, and firing at the dinosaur in D6. Cigarettes as in the night city.

**The walk (2026-12-16).** The user: the city NPCs' walk "looks overly ridged and their feet stick up in a weird way". It was
CMU 74_01 ("stiff walk", taken for the skeletons) with arms laid on, and its toes came up ~30 deg at each heel strike. With the
user's approval ten ordinary CMU walks were downloaded (`Tools/Fetch-CMUMocap.ps1`) and auditioned on the humans' rig
(`build_npc_mocap.py` Try clips, side and front frames): the crowd now walks on 16_15 "walk", the lady in red on 08_04
"slow walk", each with its own hips, back, arms and head, and `style_walk` keeps the foot's toes-up at landing to 40% of the
take's (the push-off 80%). `WalkClipSpeed` 114 (their planted-foot speed).

**Built, building order 1 (2026-12-11; `CityDay.cpp`, trial `-ChuckCityDayTest`, package step `cityDay`):**
- The climb out: a short ladder on the S4 landing's north wall under the lid; 40 cm up it the view dims (.45 s), and he
  stands beside the open manhole on D1's south sidewalk, the lid slid aside (spot "City Day Avenue"). No way back down.
  (Changed 2026-12-12: both ways, no dim; see the user's notes after slice 3.)
- The daylight (`ACitySetting::SetDay`, switched whenever he is in the day footprint): the directional light 3.2 at a
  steep angle, cold white; the sky light 2.4, recaptured; fog lighter and grey; exposure -.35; the sky dome
  (`M_CitySky` gains `Day`: an even pale grey overcast with darker drifts) and the metropolis at `Day` 1 (`M_CityFar`'s
  walls by day are stone and glass greys; the random window seeds had painted whole towers purple and pink); the road
  less glossy by day (`Wet` .6, `Puddles` .45), so it reads dark and wet rather than white.
- D1: 240 m of four-lane avenue with 7 m slab sidewalks, lane dashes, a double centre line and a zebra at D2's mouth;
  40 granite towers (style 3, 40-115 m) in two rows each side, lit windows; 16 black lamp posts with lanterns, 13 maples
  in iron railings, 4 grand doors up three granite steps with brass rails under a canopy with downlights, 36 granite
  planters of shrubs, three benches; the stone skybridge over its east end (a deck at 10.4 m, balustrades, two
  lanterns under it); the Astral past both ends and at the end of D2's first 30 m. The metropolis leaves the footprint
  clear (its middle glass tower moved 160 m south, out of it).
- Not yet: D2-D6, any climbing route (the towers are plain boxes), people, traffic, cigarettes, Animal Control, police,
  the summits. The maples' crowns read thin by day.

**Built, building order 2 (2026-12-11; `CityDay.cpp`):**
- D2, the arch street (`day-arch-street.png`): setts from D1 north between slab sidewalks; six lamp posts with blue banners
  and a white compass star; four maples in railings; on its east the civic building (a low broad granite block) behind a
  raised terrace (1.65 m) with a ten-step stair (a hidden ramp under it: he cannot step 15 cm), brass rails, shrub
  planters along its edge, a nine-pillar colonnade under an entablature with lanterns, and two benches below; on its west
  shopfronts of warm glass between iron mullions under a long maroon awning with gooseneck lamps. At its north end the
  double arch (two 13 m round arches on a middle pier, impost bands, keystones, hung lanterns, banners on the pier)
  carrying a balustraded bridge 15 m up; the setts ramp up under it to the plaza's paving.
- D3, the fountain plaza (`day-fountain-plaza.png`): 80 x 53 m, a three-tier fountain (basin with a moulded lip and a
  sloped step, two bowls, a finial jet; `M_FountainBasinWater` water, 92 falling streams of `M_FountainJetWater`; its
  splash looping, `SFX_FeyFalls_00`), two dark granite rings in the paving, eight lamp posts and six benches round it,
  seven maples in round raised planters ringed with shrubs, and granite arcades over warm glass on every front facing it.
  The blocks round it front the plaza; a lane leaves it east toward D4 and breaks off into the Astral 40 m on. New spot
  City Day Plaza.
- By day the leaves have their own brighter instance (`Dim` 1.25) and the iron is painted black (the metal kind's rust
  read as orange blotches).
- Not yet: climbing on any of it (the bridge deck and the colonnade top are reachable only by a jump from nothing), the
  lady in red, people, traffic, the clock tower summit over the arch.

**Built, building order 3 (2026-12-11; `CityDay.cpp`, trial `-ChuckCityEscapeTest -ChuckEscapeDay`, package step
`cityQuarter`):**
- D4, the scaffold quarter (`day-rooftops.png`), east of the plaza along its lane: 13 walk-ups of three to six floors
  (pale stone and brick, roofs of dark pavers) either side of a 14 m lane of setts, an alley of crates across it (crate
  stacks, two dumpsters, drainpipes) closed at its north end; fire escapes on five (their roof ladders and the shops'
  bouncing awnings as in the night city), gooseneck lamps and AC units along the lane, roof gardens, a water tower on
  the six-floor walk-up. The lane breaks off into the Astral at its east end (X 14200).
- Three scaffolds (decks every ~3.9 m out 1.3 m, galvanised tubes, braces, toe boards, rails, blue tarps; ladders against
  each deck's outer edge at alternate ends, standing on a landing of the deck below): on the south-west walk-up's front,
  on the low north-west one's front, and up the alley side of the south-east one. Their top decks are level with the
  parapet, so he walks onto the roof.
- Three plank bridges (boards, a rail on one side, timber wedges up onto each parapet) join four bare roofs round the
  crossing: over the alley south, over the lane, over the alley north. The trial goes up the south-west scaffold and
  round all four roofs.
- New spot City Day Scaffolds. `FCityLot.bBareRoof` keeps hatches and AC units off a route's roofs.
- Not yet: balconies with plants, wall ladders between roofs of different heights (the step-ups are jumps or the fire
  escapes).

**The user's notes after slice 3 (2026-12-11), all done before slice 4:**
- A fall off the distant vista looped death and respawn in a void: the city's bounds did not reach the day city's
  falls, so the respawn chose the hidden dock start. `InCity` now covers them and any fall west of the halfway line
  between the two cities re-forms him in the day city.
- Shimmer on the day trees' and planters' leaves and on some windows: the leaf cards now sample their texture with
  gradients from the unwrapped UVs (`Texture2DSampleGrad`), and the window frames and mullions are anti-aliased by
  screen-space width, fading to an average far off (`create_city_assets.py`; M_CityLeaf, M_CityStreet, M_CityFar).
- Hands on the tricycle: the paws are placed on the grips by two-bone IK in the anim instance (`GripCS`, palms down,
  knuckles over the grip), blended in as he mounts.
- A tricycle in the day city, by the plaza's south-west bench facing the fountain.
- Another by the manhole he climbs out of (2026-12-31); the slab that stuck out of the sidewalk there is sunk.
- The manhole as in modern 3D games: open, both ways, no fade. One chamber is built in both places (`BuildManhole`:
  brick shaft, landing, ladder, the lid off to one side in the day city); climbing up the ladder past the halfway mark
  (or down it from the street) moves him across to the other copy at the same height, the camera cut that frame
  (`AChuckCharacter::ShiftAcross`), so the climb never stops. The day trial climbs out and later back down.

**Built, building order 4 (2026-12-12; `CityDay.cpp`, the summit trial and `cityQuarter`): the building site and the
crane, across the Astral.** The user: the Astral should stop plain walking into the next part, with a real need for
parkour, "not just ladder climbing + jumping".
- The lane and the ground past D4's walk-ups have fallen into the Astral (X 14200 to 15500). What still spans it is what
  the building that stood on the site left when it came down: two pairs of brick party walls, 1.8 m apart (their inner
  faces plaster, old wallpaper, a hearth's soot), and a stub of the lane adrift between them. There is no ladder, stair or
  jumpable gap: he runs along one wall, kicks across to the other (the chained wall run), and comes down on the stub;
  then again onto the site.
- The site (X 15500-19500, an island of the old ground): blue hoarding, site cabins stacked two high, a skip, pallets,
  beams, rebar, a mixer, cones, floodlight masts; a five-floor steel frame with concrete decks (the top floor decked only
  down its middle) and a scaffold up its west face.
- The tower crane: a yellow lattice mast to a slewing deck 42 m up, the cab, apex, jib west over the frame with its
  trolley and a bundle of beams on the hook, the counter-jib and weights, red warning lights. Its ladder below the
  frame's top floor is caged and its gate shut, so the way up is the scaffold, across the top floor, out along a beam
  stub and a running leap to the mast's landing, then the ladder inside the mast to the deck: the fifth summit (a
  cigarette there).
- New spot City Day Building Site. A death on the site's side re-forms him there, and on the plaza's side never on it
  (no crossing by dying); never at a summit.
- Trials: two new day routes (the party walls with two chained kicks; the crane from the scaffold to the deck), the
  summit trial climbs the crane (5/5), stills Day_20..24.

**Built, the user's overnight list (2026-12-12): the sewer's storm drain, railings, people.**
- The user: the sewer should have more parkour like the temple run, with things fitting a sewer; railings on the bridges
  after the first; the homeless man's legs; half the businesswomen Caucasian, half the businessmen Asian.
- **The storm drain** (`CitySewer.cpp` `BuildSewerRun`, `TickSewerRun`), a way up from the reach to the manhole's landing
  now that the shaft's ladder has rusted away below 3.8 m (it is climbed down, the last of it a drop, never up). From a
  door in the reach's works room north:
  - the overflow culvert, 1.8 m wide: its floor has fallen into the Astral in three places (2.2 m, 4.6 m, 1.7 m), each
    crossed by a side wall run (the long one a run, a kick across and a run on the far wall);
  - the steam main east: five split pipes on alternating walls vent scalding steam across it on a beat (a hiss and a
    puff before; one Sanity);
  - the gantry south over the Astral on a catwalk, three broken dredge buckets swinging across it on chains (a hit costs a
    Sanity point and throws him);
  - two sluice gates that slam down to 38 cm and rise again (stand under one and it hits; roll under as it drops);
  - a low door into a 1 m chimney, 9.7 m up by wall jumps, to the landing's east opening.
- New spot City Sewer Storm Drain; a cigarette at the chimney's top. A fall in the drain re-forms him at the nearest
  sewer spot.
- Railings: every catwalk bridge after canal A's first has a top rail, mid rail, kick plate and posts.
- People: the homeless man sits knees up with his feet planted; kits `BusinessmanAsian` and `BusinesswomanCaucasian`;
  in the night city two of each beside the originals, and eight people in the day city (D1, the plaza, D4's lane).
  Cigarettes at the end of every day climb.
- Trial `-ChuckCityEscapeTest -ChuckEscapeSewer` (Verify step `citySewerRun`): the route with the traps held, then each
  trap tried on him. The alligator trial checks the ladder is out of reach.
- **For D6 (the user's direction, 2026-12-12):** see D6 above; the raptors attack businessmen only, chaos, trike through it.

**Building order:** 1. the climb out, the daylight switch and D1; 2. D2 and D3 with the arch and fountain; 3. D4's
scaffold climbing and the rooftop links; 4. the summits (the crane built; the spire, the overpass and the collided street's
summits come with D5-D6); 5. people, traffic, cigarettes; 6. Animal Control and police;
7. D5; 8. D6 and the tear.

## People (lines only from the 2D game)

- **Businessman:** the Phlegethos bus-stop kit, with a few variations (suit colour, tie, hair, glasses, briefcase or
  coffee). Some stand; some walk a short stretch.
  - His line: "Ah! A rat!" (PHASE-11.md: "Every businessperson uses this exact interaction text"). Voiced 2026-12-31: three men's and three women's recordings shared out (`CityMan1-3`, `CityWoman1-3`).
- **Businesswoman:** a new kit human (skirt or trouser suit, coat, bag).
  - Her line: "Ah! A rat!"
- **The homeless man** (night only): seated on the sidewalk among bottles; he does not walk.
  - His line: "Hey there buddy!"
- **The lady in red** (day only): a red dress, a longer patrol.
  - Her line: "Ah! A rat!"
  - Built 2026-12-13 (the user: "lady in red is a matrix reference so design accordingly"): blonde, a fitted red dress; she strolls
    round the plaza's fountain against a stream of ten people all in black suits. They part for her and their heads turn
    after her. An original character, not an actor's likeness.
- **No umbrellas.** Hair, shoulders and coats look wet.
- Voices: subtitles until the user supplies recordings, as before.

**Built in the night city (2026-12-09; `CityPeople.cpp`):**
- four businessmen (the commuter's kit in charcoal, navy, brown, grey and black suits with different ties) and four
  businesswomen (a new kit: trouser suit, blouse, shoulder-length hair; `humans.json` `Businesswoman`) on the sidewalks of
  N1, N2, N4 and by the highway, each saying "Ah! A rat!";
- the homeless man (`HomelessMan`: long worn coat, scarf, grey beard) sat on cardboard against a building on N2, knees
  up, forearms over them, seven bottles round him; first "Hey there buddy!", then "The street runs out a few blocks on.
  Only way on from there is down, buddy." (the 2D game's two lines).
- They all stand: none of the motion-capture takes on disk is an ordinary walk. The short patrols need a walk clip
  (a CMU take to download, with the user's approval).

## Hazards and creatures

- **Traffic** (the 2D game's "Frogger" crossing):
  - modern cars, vans, a bus and taxis in fixed lanes, at fixed patterns and speeds;
  - they enter and leave out of sight at the street's ends;
  - a hit throws him and costs Sanity hard (exact cost to tune);
  - he can never be pinned inside a car or pushed out of the map;
  - headlights and spray on the wet road.
- **Raccoons** (night): pursuit and contact damage, slightly stronger than rats, weaker than Chult zombies. They reset after
  death. Avoidable; they climb bins and walls.
**Built in the night city (2026-12-09; `CityRaccoon.cpp`, `Tools/build_city_raccoon.py`):** eight raccoons, modelled at
real size (52 cm nose to rump plus a 30 cm ringed tail: nearly Chuck's size) with the black mask, white brows and muzzle,
rounded white-rimmed ears and dark paws, posed in code as the rats are. They rummage round the arrival's dumpster, down N3's
alleys, in the courtyard, the car lot, the works yard and the alley behind the Art Deco tower, each over 10 m from a spot.
One notices him within 4.5 m and comes at a lope (2.5 m/s, slower than his run); before every bite the rat's tell, longer
(a crouch and a hiss, .55 s); a bite costs one Sanity and shoves him back. Three slashes kill one (a rat takes two). If he
gets up on something up to 3 m over its feet (a bin, a dumpster, crates, a low roof) it climbs the face after him and comes
over the top; higher, it sits up under him looking up, then gives up. When he dies, all are home and alive again. They use
the rats' sounds, pitched lower; their warning growl is a recorded cat's, raised (BigSoundBank has no raccoon).

**Traffic built on the highway (2026-12-09; `CityTraffic.cpp`):** eight lanes (three southbound west of the first median,
three northbound between the medians, two northbound past the viaduct), 43 vehicles: saloons in nine paints, yellow taxis
with lit roof signs, vans and three red buses with lit insides (modelled in code, `M_CityCar`: glossy beaded paint, glass,
lights; clear coat is not reachable from Unreal's Python). Each lane has its own speed (7.6-14.5 m/s) and a fixed pattern of vehicles and gaps that repeats every loop, so
the crossing can be learned: a carriageway in a gap, a median, the next. The highway's ends now run into tunnels under a
building across it (18 m in from each end, sodium strips in the dark bore), so vehicles come and go out of sight. A
vehicle never blocks him (no collision: he cannot be pinned); one bearing down on him in its lane sounds its horn, and a
hit throws him tumbling onto the nearest median or sidewalk, for two Sanity. The six nearest light the wet road with their headlights and
are heard (synthesised tyres in the wet and engines, with Doppler: `Tools/build_city_traffic_sfx.py`). Recorded CC0
(BigSoundBank, `Tools/Fetch-CitySounds.ps1`): car and bus horns, a skid under the hit, a pass-by when one goes by him
close, and the highway's roar, louder the nearer he is. No spray yet.

**Day traffic on D1 (2026-12-12, the user: "proceed with day traffic"):** the same vehicles in four lanes on the day avenue,
two each way, driving on the right (eastbound south of the centre line), 7.2-10 m/s, 23 vehicles, more taxis. Where D1
breaks off into the Astral at both ends the cars drive on down into it (nose down, a curve steepening to about 45°) and
are hidden once under; the other way they rise out of it onto the road. No headlight beams by day; dry-road sounds
(synthesised, `SFX_CarDry_00/01`, `SFX_BusDry_00`), no recorded wet pass-bys. A hit throws him onto the nearer sidewalk
for two Sanity; on the tricycle it puts him off it first. D2 and the plaza have no traffic, and
none is to be added (the user, 2026-12-13). In the manhole's sewer-side chamber (under the night's highway) no traffic or rain is
heard; the day's fades in as he climbs (the user, 2026-12-13).
- **Sewer rats:** the ship hold's aggressive chasers.
- **Radioactive alligator** (S4):
  - much bigger than Chuck, faster than a zombie, with a zombie's durability;
  - straightforward pursuit, escapable;
  - a faint green glow in its scales and eyes, and green drips.
- **Animal Control officers** (day): they spot him and come with nets. A net catch holds him for four seconds (the 2D
  game), then lets him go. He can outrun them or break their line of sight.
- **Police officers** (day): aimed shots, telegraphed like the Spined Devil's (a visible aim, then the shot), dodgeable
  with a roll. At D6 they fire at the dinosaur.
- **Built 2026-12-13 (`CityDayLife.h/.cpp`, trial `-ChuckCityDayLifeTest`, package step `cityDayLife`):**
  - Animal Control (kit human `AnimalControl`: khaki shirt, olive trousers, ball cap): two, each walking a beat with a net
    on a long pole, on D2's east sidewalk and in D4's lane. One sees Chuck within 10 m, jogs after him at 1.95 m/s (his run
    is 2.25), draws the pole back (.75 s, the tell) and swings the net down where he stood. Caught, he is held four
    seconds and let go, no Sanity lost; then left alone 12 s. Out of sight 2.5 s, 17 m off or up out of reach: the man
    goes back the way he came. Four scratches see him off.
  - Police (kit human `PoliceOfficer`; D6's three use it too): one at the plaza's north-east corner, one at the north end of
    D4's alley. Within 21 m and in sight: a red aiming light on him for 1.25 s, fixed on one spot for the last .2 s, then one
    shot (a swept bullet; one Sanity).
- **Toxic sludge:** slows him and costs Sanity, glowing green, and clearly unlike water.
- **Sewer water:** a fall hazard (no swimming).
- **Astral blocks:** falls, as everywhere.

## Who builds it

Claude builds all of it (since 2026-12-08: settings, parkour routes, NPCs, creatures, traffic, transitions).

## The throw (built 2026-12-08; `ZEPHYROS-TOWER.md` slices 3-4)

After the 2D game's PHASE-10 sections 9-11, in in-engine 3D:

1. **On the desk.** Zephyros' three lines, then the 2D game's last two panels, "... Now then!" and "I shall fling you onward!"
   (his full conversation, 19 panels, comes later with the user's voice).
2. **He takes Chuck up.** He scoops Chuck onto his palm, straightens and turns to the stained-glass window over his desk.
3. **The throw.** An easy underarm flick, and Chuck is gone. (2026-12-29: now a spoken scene, and an overarm throw from the air; `ZEPHYROS-TOWER.md`, "His voice".)
4. **Outside.** A wide shot of the whole tower; Chuck is a speck flung out in a long flat arc, effortless.
5. **The flight between worlds.** Level at first, then slowly dropping. Astral blocks hang in a dusk sky; among them, more
   and more pieces of a modern city: wall sections with office windows, concrete slabs, a lamp post, a street sign.
6. **He hits a city fragment.** The view turns, and he flies diagonally down through a rainy night street canyon.
7. **Arrival.** He loses momentum, falls and hits the sidewalk. His Sanity goes to zero, he vanishes as in any death, and he
   re-forms at the first spot by the curbside bin. He looks round, takes a drag, and control returns in the arrival street.

Music: the user's own throw track (`City_ZephyrosLaunch.wav`, 2026-12-08), from the scene's start, faded over its last four seconds. Esc skips, as in every cutscene.

**Built (2026-12-08):** `CityThrow.h/.cpp` (the scene, 58.6 s), `CitySetting.h/.cpp` (the arrival street only: one night
street of brick, stone and render fronts with lit windows, shopfronts, awnings, fire escapes, lamp posts, a dumpster and
bin bags, the curbside bin (its ashtray top to be removed), a viaduct at the far end, Art Deco towers beyond, the Astral break past the viaduct, rain and its
sound), `Tools/create_city_assets.py` (`M_CityStreet`, `M_CitySky`, `M_CityRain`, `M_CityVoid`, all procedural). The
throw is reached by staying on Zephyros' desk after his three lines. Dev menu page "City": "City Night Arrival" and
"Zephyros Throw (dev)". Trial: `-ChuckChultTest -ChuckCityThrowTest` (package step `cityThrow`). The street is only the
arrival; the rest of the night city waits for this plan's approval.

## Music (the user's tracks, 2026-12-08)

- The throw: `City_ZephyrosLaunch.wav` (`SW_CityThrow`).
- The night city: `City_Night.wav` (`SW_CityNight`), looping.
- The sewer: `City_Sewer.wav` (`SW_CitySewer`), looping.
- The day city: `City_Day.wav` (`SW_CityDay`), looping.

They are chosen by part (`CityMusicPart`; DockGameMode music regions 60-62). Each keeps its place while another plays.
Only the night city stands yet, so the sewer and day tracks are imported and wired but not heard until those parts exist.

## The user's answers (2026-12-08)

1. Animal Control and police in the day city: **yes**.
2. D6 with the dinosaurs and the portal: **keep**, but the portal should look like an accidental feature of the collided
   worlds, not an intentional conjured portal.
3. Awning bounce: **yes**, the one new move.
4. Traffic in the day city: **yes**.
5. Sewer water: **a fall hazard**, no swimming.
6. The first spot by the curbside bin: **yes, but no ashtray**.

## The user's notes, 2026-12-14

- **Window glitch** (their video, night city by a fire escape; also by day): dark window glass (M_CityStreet kind 5) was at roughness
  .05 and sparkled with reflection noise; now .34 (`Tools/create_city_assets.py`). Both cities use the same windows.
- **Music in D6:** the day city's own track plays on through the dinosaurs (the Beholder fight's track no longer comes in; music region
  62 there). Package step `cityCarnage` checks it.
- **The T-rex** stays at its kill and never goes after him (`ChultTRex.cpp`, city feeder). The test stands him 10 m in front of it
  and checks it stays.
- **Floating Astral blocks** (the seven hanging over D6's road and the four holding up the overpass's adrift slabs) are fall hazards: his body
  in one is an Astral death, back at the place's spot (`CityFloatingAstralSwallows`). The test drops him into one over the road.

## The cars' windshields (2026-12-15)

The user: "give the cars in the city front and back windsheilds". `CityTraffic.cpp` `BuildBody` makes the roof's steep slopes
between the glass stations glass (the windscreen and the back window), keeping the painted pillars at their sides. Box bodies
(vans, buses) get a glass pane on their end caps: on the back of every box body, and on the front too when it is a bus. The van's
glass now ends before its hood. Checked on the day overpass's stopped cars (`Local/shots/shots-cars`, not committed).

## The overpass's way on to the collided street (2026-12-18)

The user: the broken overpass was a dead end; a parkour route past it, "thematically appropriate", not "a contrived obstacle
course", joining the collided street (D6) and the fir portal, as a second way beside the crane's golden-leaf leap.
`CityHeights.cpp` `BuildInterchange`, east from the overpass's far deck (spot **City Day Overpass East**, day-local 9000,-11500):
- the interchange broke with the collision: a **dropped span** fallen at a slant to a lower ramp, a **sign gantry** whose
  catwalk crosses to the **sagged span** beyond;
- an elevated **railway viaduct** (deck at 3 m) running north, broken in two places: over the first break a commuter **train of
  three cars** stopped, the middle one riding up on its broken ends (leap from car roof to car roof); off the last car's end a
  **signal cabinet** and a **cable drum** step down to the track; over the second break the two rails hang across on their
  sole plates, sagging, and he walks a rail (spot **City Day Railway**);
- at the viaduct's north end a **signal gantry** with a ladder, and from it the **fallen tower**: a skyscraper's top storeys lying
  across the street on their side, a crack in its length, down its broken stump and the **rubble heap** (four tiers) and a
  crushed car to the sidewalk that joins D6 (spots **City Day Fallen Tower**, **City Day Tower Foot**); a cigarette on the way;
- two Astral hazards in the breaks under the spans; a fall respawns at the stretch's own spot (`CityRespawn`).
Trial: high route 1 (`-ChuckCityEscapeTest -ChuckEscapeHigh -ChuckHighOnly=1 -ChuckHighStills`), 39 steps, reached
(`Local/city-1213h-ic4.log`, stills `Saved/Screenshots/WindowsEditor/CityHigh/R1_*`). Walked legs must be run over the cabinet
and drum: a walk off an edge is a drop hang.

**Far windows (2026-12-18):** the windows of the distant towers round the overpass were speckled lit/dark pixel by pixel
inside one window. The window hashes were seeded with the interpolated vertex colour, which varies a hair across a face; they
now use the colour rounded to its 8-bit value (`tq` in `M_CityStreet` and `M_CityFar`, `Tools/create_city_assets.py`). Zoom
stills `Tools/shots/city-overpass-windows-zoom.txt`: each window wholly lit or dark.

## The overpass in calamity, the yellow bar, the tower lights (2026-12-19)

- **The user:** fewer cars on the broken overpass, headlights off, more signs of abandonment and some crashes; the yellow bar at
  the train track's ladder had no collision; what are the orange flashing lights on the towers?
- **Cars (`CityHeights.cpp`):** the overpass's parked rows are gone; eight wrecks tell what happened instead: a sedan rear-ended
  into a van (both crumpled, the van's back door open), a car that swerved into the parapet, one on its roof, an abandoned taxi
  with its door open, two left with doors open along the way, and a bus hanging over the end of the dropped span. Skid marks
  lead into each crash; glass, oil, a bumper, a trim strip, papers and a burst suitcase lie round them. Every car on the
  overpass, and the crushed car and the E1 sedan in the desert, has its lamps dark (`ACityTraffic::Shape(..., bDark, bCrazed)`;
  crazed glass on the crashed ones). The street traffic still has its lamps on.
- **The yellow bar:** the third-rail cover along the viaduct was drawn without collision, and both of the track's ladders
  stand on it. It is now solid, with a 1.6 m gap at each ladder so the climb is unchanged; the route's waypoint by the first
  ladder moved off it.
- **The tower lights** are aircraft obstruction beacons. They read orange because they were 6 m bright red boxes blooming; now
  they are smaller (2.6 m, the spire's 3.2 m) and deep red, and each fades on and off slowly about thirty times a minute, out
  of step with its neighbours (`M_CityFar` kind 3).

## The overpass's parkour (2026-12-19 plan, approved: "go ahead and write the plan then implement")

The user asked for real parkour on the way from the overpass's east stub to D6, picked side and chained wall runs, the plain
brachiation swing (no flip-up onto the bar, no new swing clips) and crumbling slabs, and asked that the temple, Chult's trees,
the Feywild's dense woods, the sewer and Phlegethos be looked at first. From that review: the chained wall run is used often
(the temple twice, the sewer's culvert, the crane's party walls, Phlegethos), so each use here has its own twist; crumbling
ground already exists at Phlegethos and its look is reused; every hazard shows itself before it acts (no "invisible things
hit me", the user's words when the Phlegethos geysers were removed). Day-local cm; the way runs east, then north.

1. **The dropped span crumbles** (X 9520-12300). Most of its deck is gone into the Astral. What is left is a lane of cracked
   deck panels on the girders (Y -11300 to -11000), the stub's foot (to X 9900) and the far end on its pier (from X 11520,
   one car still against the parapet) solid. The south parapet is broken over the gap. Each panel warns first: violet Astral
   light in its cracks, dust, the crack's sound; then it drops with an earth rumble. Taught in order: one panel alone (it
   cracks under him and falls 1.2 s later), a solid panel on a pier, then a run of four that crack as a wave the moment he
   steps on the first, each falling a second after a runner would have left it (walk, and it goes from under him), and in
   that run the twist: a short panel ahead goes early, as he reaches the run's second panel, and has to be jumped. All of it
   comes back after a death and once he is 15 m from it.
2. **A wall run, then a chained one between two trains.** The sagged span's deck over the tracks has fallen back to Y -11000,
   too far to jump to the stopped train's roof. A piece of it hangs down beside the train into the corridor between it and a
   second train, derailed against it on the viaduct's east side, 1.5 m apart. First a single wall run on a noise wall: a
   hole across the sagged span with the noise wall along it. Then the corridor: the viaduct's first break is 10 m (Y -8950
   to -7950) and is crossed with two kicks between the two trains' sides. The derailed train's carriages are parted where an
   early second kick would land, so a kick too soon meets the gap. The ladder up the stopped train is removed, so its roofs
   are no longer the way.
3. **A swing along the fallen catenary.** Over the second break (Y -1500 to -500) the sagging rails are gone. In their place
   the overhead wire hangs across from masts on both broken ends, with its dropper arms hanging from it: a low first arm he
   can jump up to from the deck, the next ones at about the same height, one wide gap (over 165 cm, so a real swing back and
   then forward), and a step down onto the deck at the end. The plain brachiation only.
4. **A finale on one beat** before the signal gantry: a third break (Y 2900-4500) crossed by two crumbling panels, a wall run
   along a relay hut's side over the gap after them, and two dropper arms to swing from down onto the deck beyond.

Respawns: a death after the dropped span returns him to the gantry's foot on its far end; in the corridor, to the foot of
the hanging piece; from the railway to the swing, the railway's spot (before it); past the swing, a new spot on the deck
after it. The rest of the way (the signal gantry, the fallen tower, the rubble down to D6) stays as built. The earth rumble
(CC0, Freesound) also replaces the Phlegethos falling sound in its parkour and in the Pit Fiend's encounter.

### Built (2026-12-19/20)

All in `CityHeights.cpp` (`BuildInterchange`; the panels are `ACitySetting::AddCrumble`/`TickCrumbles`, beside the lifts).
As planned, with what the trial taught:

- **The crumbling lane**: eight panels (`CHUCK_CITY_INTERCHANGE ... crumbles=8 arms=11`). A panel he stands on does not
  shake from under him (only sinks): a moving floor's velocity goes into his jump, and the shudder flung him sideways off
  the lane at the short panel.
- **The noise wall** stands on the sagged span's hole's north side (grey-green painted panels, steel posts); the way is
  along its north face at a run.
- **The corridor** is 1.5 m wide, not 1.9: a kick only catches the far wall within 0.7 s (`WallChainOut` 230 cm/s), and
  1.9 m took 0.9 s. The stopped train's cars have an underframe skirt down the corridor's side, unbroken across the
  coupling over the lip (the middle car rides up, its body's side from 390 cm, above his chest), deeper over the break; the
  derailed train has one too, off the deck's edge. Its cars are parted at Y -8840 to -8700: the trial's first kick, 2 m
  along the first wall, catches the far wall about 2 m further on (Y -8555); a kick under 0.8 m along meets the gap.
- **The catenary**: eight arms 108 cm over the deck (Y -1560 to -520, 140 apart, one gap of 200); the finale's three at
  4170, 4310, 4450, the last 30 cm from the deck's end so the step down finds it.
- Respawn spots `CityDayGantryFoot`, `CityDaySagged`, `CityDayCorridor`, `CityDayCatenary` (`CityRespawn`).
- The high-route trial's interchange route has two new moves: 7 (a chained wall run, two kicks) and 8 (a brachiation
  line: short gaps leapt at once, the wide one pumped as a player does, the step down on the forward swing).

**Cars (2027-01-01, the user: "Make cars look better in all places they appear"):** all of them come from one place, `ACityTraffic::Shape`, and were rebuilt
there: a saloon's proportions, a bonnet and roof modelled as one curved surface each, panels that follow it, a grille, lamps with reflectors, bumpers, wipers,
mirrors, two seats and a dashboard behind real glass, wheels with tyres, rims and brakes, letters on the plates, a lined interior where a wreck's door
stands open. 11,000 to 15,000 triangles each. `M_CityCar` was rebuilt with them. The night highway, the day avenue, the overpass's wrecks, the crushed car
and the desert's sedan all use it. `-ChuckChultTest -ChuckCarReview` takes twelve views.
