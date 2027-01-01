# The cabin (2D phase 12): plan and state

Status: **the place itself is asked for by the user (2026-12-13) and being built; what happens in it is not planned yet.**
Written by Claude.

## The user's direction (2026-12-13)

- "For the cabin I want it to be during a star lit night, this is a real cabin of mine so I want to get dimensions as close to
  real as possible. The bedroom and bathroom will be closed."
- "When we get to the cabin activation instead of lights and music alone changing we'll have astral sea consume the area and
  have the space become psychedelic and impossible and make it a parkour challenge of leaping and parkouring around shifting
  small platforms of land appearing and disappearing in the astral chaos but for all this **I'll give you more info later**."

- "The woods are Douglas fir, western hemlock, western white pine, with salal and evergreen huckleberry underbrush, very mossy."
  (2026-12-14)

So this slice is the real place on a clear night. **Not built, waiting for the user:** the activation and its Astral parkour; the
seated light entities and their glyph lines (2D `cabin.json`); the awakened map; the region's music.

Sources: the user's photographs, videos, plans and drawn map. They are private and stay out of Git (`docs/cabin/`). The
address, the street number, the parcel and the family's name on the sign are in no file here and nowhere in the game.

## How it was measured

The front and side photographs show grooved siding sheets: a groove every 8 inches, six to a 4 ft sheet. Counting grooves and
sheets gives one clean 4 ft module everywhere: 20 ft across, 8 ft porch, 16 ft of rooms, 8 ft bay beside the rear porch. The
modeling brief's estimates (6.1 m wide, 9.9 m long) agree. `CabinKit.h` (`Cabin::`) holds them:

| What | cm | Certainty |
|---|---|---|
| Width | 610 | counted |
| Front porch depth | 244 | counted |
| Front wall to the rear door's wall | 488 | counted |
| Closed bay beyond it (half the width) | 243 | counted |
| Side walls (plate) / roof pitch | 230 / 4.8 in 12 | measured from photographs |
| Porch floor above the front ground / rear ground | 140 / 65 | 7 and 3 risers |
| Windows | 122 x 117, sills 84-98 | counted grooves |
| Bedroom and bathroom doors | 68 / 66 wide | the user: the corner right of the rear door, "the corners of either wall are the doors"; seen in their video. The corner is an 86 x 81 step back (its depth estimated); the bathroom's door faces the kitchen, the bedroom's is in the rear wall |
| Ties, ceiling | level, at the plate | from the video: bare ply, a dark wiring slot the lamps hang from |

## The grounds (from the user's drawn map)

Cabin frame: X from the closed side to the forest side, Y front to rear, Z up from the porch floor.

- The old Douglas fir he walks out of stands at the foot of the forest trail (2026-12-15, the user's video and words): down the
  hillside behind and beside the craft, 3 m below the yard. The trail climbs from it through salal and sword fern to the craft's
  passenger side; the dirt-and-moss drive runs on the craft's driver side, out to the road as before. The 2D game has him emerge
  from a fir.
- The woods: about half Douglas fir, a third western hemlock (most of the young trees too), the rest western white pine; salal and
  evergreen huckleberry below, a few sword ferns, rhododendron only by the cabin as in the photographs. Moss up the trunks, beard
  moss on the limbs, green windfalls and old stumps with huckleberry growing out of them; the trodden ground stays bare.
- Forest along the +X side with colour-changing solar mushroom lights along its edge and the cabin's side.
- (2026-12-15 evening, the user) The cabin is bigger than measured: 26% longer and wider (12%, then 17%, then 26%) and 12% taller over its floor ("the cabin is still a bit too small so make the cabin a bit bigger overall"). The ground rises back up at the drive, which now
  slopes only gently down to the side (50 cm over its length) instead of falling with the hillside. The craft's opening is bigger,
  reaching about 4 m round a point a little toward the trail (`LandAt`, `LandR` in CabinWoods.cpp). The trail was moved back
  about 1.4 m so it still looks the same. The undergrowth fades round him and between him and the camera, as in Chult
  (`AChultFoliageFade`, the leaves, dead leaves and needles).
- The user's special Douglas fir (2026-12-15, their photographs from all round it; moved that evening to the corner of
  undergrowth that sticks out between the craft and the drive, where an ordinary tree stood) stands by the craft's driver side, at (785, -700) (`SM_CabinOldFir`, its own generator `oldfir` in build_cabin_kit.py): about a metre through, a flared
  foot and a gentle lean low down, furrowed plates in a slight spiral with grey-white lichen, a curtain of stringy moss in clumps
  from 1.5 to 6 m on the side away from the craft, a band of cushion moss up that side's foot beside a small raw wound, a dark seam
  higher up, mossy dead limbs, the crown high above; salal and a sword fern round its foot. Bark vertex A: lichen and raw wood.
- The craft stands where the user's silver SUV parks, off the porch's +X corner, facing the cabin, dark.
- The fire, its log benches and the turf strip are behind the rear steps; the clearing is about 12 m across.
- The firewood shed straddles the **Astral's line**, which runs close along the closed side.
- The forest breaks off into the Astral about 30 m out. No hidden walls.

## The Entities (2026-12-15 evening)

After the 2D game's Phase 12 §6: four seated figures made of light, one on the long couch, one on the futon, one in each mustard
chair (`CabinEntities.cpp`). They are four men's bodies (the user: "Entities should all read as male"; `ADockNPC`, `SitOnCabinSeat`) dressed in `M_CabinEntity`: grey light with slow
tie-dye swirls, each out of step, brighter at its rim, each with a soft colour-cycling light. They are still and harmless, with their
hair hidden. Each says its one line from the 2D game's cabin.json, unaltered (`SourceAssets/Setting/Cabin/entity_lines.json`,
`CabinEntityLines.h`). No font in the game draws the lines' Yi syllables and stacked marks, so `Tools/make_cabin_entity_lines.py`
renders them to `T_CabinEntityLine0..3` (Segoe UI and Microsoft Yi Baiti, rendered to images), which the HUD shows in the
subtitle's place. Talking to an Entity marks it heard (`GetEntitiesSpoken`, a bit each); this is not yet saved. What hearing all
four wakes (the map on the table, the south door) waits for the user's plan.

### Their likenesses and seats (2026-12-16)

The user sent four photographs (private, not in the repository) and asked that the Entities look vaguely like those four people
while keeping the same light, with no hair or beard colours shown. They also set the seats. Only the shapes carry the likeness:
`CabinEntities.cpp` builds a mesh on each head (`DressEntities`, carried by the head bone, in the Entity's own light).

- The long couch by the fire: a cap with its brim, a short beard and an ear stud (`Worker` body).
- The futon by the television: short hair, glasses and a full short beard (`Businessman`). He sits back so that his knees come
  just past the futon's front edge (from his thigh's length) and his shins hang clear of it (the user: his legs "sit naturally").
- The rear mustard chair, nearest the fire: bald, with glasses (`BusinessmanAsian`).
- The front mustard chair, nearest the couch: his hood up, a long full beard down his chest and the hood's strings
  (`HomelessMan`, 7% broader: the user asked for a little thinner than in his picture).

Through the activation they act (`ADockNPC::FEntityAct`, set each frame by `TickEntities`): a nod on the track's beat (the
steady beat fitted to its onsets, `CabinAwakenedBeat::BeatPeriod`; two of them nod every other beat); turning and leaning in to
talk to one another with an open hand; both hands out, leaning back, at a vision; bent over with the head in the hands. Once the
cabin is whole they nod to the cabin's own track (`CabinMusicBeat.h`, the playback time from `ADockGameMode::CabinMusicNow`).

### Their voices, hands and seats (2026-12-31)

The user's four recordings (`CabinEntity1..4`, `SetupVoice` in `CabinEntities.cpp`) play with the lines; the images of the words are
unchanged. Files and seats are paired by number in `entity_lines.json`'s order: 1 the long couch, 2 the futon, 3 the chair nearest the
fire, 4 the chair nearest the couch. They are the user's own pairing only if the files were numbered that way.

- **Hands to the head:** the palms come to the temples from outside, the elbows on the knees; the vision is one hand reaching and the other
  lifted palm up. Before, the backs of the hands went up to 5.5 cm into the heads.
- **Legs:** the seats' places dated from before the room was made 26% bigger, so the shins stood 6 to 13 cm inside them. Each Entity now
  sits by its seat's real front edge.
- **The measure:** `-ChuckEntityPoses` (EntityPoses.cpp, editor only) holds each Entity in every pose and logs how deep hands, arms and
  legs go into heads, trunks and seats, with stills.

## The activation (2026-12-15 evening)

The user: "for the activation first the music for activation starts, the doors become astral sea fall hazards, the lights dim and
the light show comes on, this is from these two light projectors, then do whatever you can to make this a very cool trippy reality
bending things with the environment shifting and moving and requiring player to jump and parkour around bits of surface through a
lot of astral sea and overall give it a dr strange live action feel ... after this plays out following the song, reality restores
itself in the cabin but the light show stays on and the portal is open over the table map, the player can then climb up the counter
and walk through the portal when they're ready or they can spend more time around the cabin". Their photograph and short video of
the real light show are private (docs/cabin, not committed).

`CabinAwakening.*` (ACabinAwakening). It is armed once he has heard all four Entities, and it starts the next time he comes in
through the front door (the 2D game's rule). While it is armed, a worker thread cuts the house's meshes along a 2 m grid at three
heights (floor, furniture and walls, roof). The pieces are made a few a frame and stay hidden. The song is the user's
Cabin_Awakened (187.6 s, `SW_CabinAwakened`). Its loudness and onsets are read into `CabinAwakenedBeat.h`
(`Tools/make_cabin_awakened_beat.py`), and its sections set the timing:

- 0–14 s: the region's music gives way to the song. The lamps go down to 6%. The two projectors (`CabinProjectors`: the white
  sphere on the little table by the couch, the black dome on the TV's shelf) cast a blue, violet and magenta nebula with blue and
  green laser stars, and red, green and blue aurora ribbons. They are drawn by M_CabinSurface from where each stands (MPC_CabinShow)
  on whatever faces it. From 3 s both doorways show the Astral, and walking into one drops him through (an Astral fall).
- 14 s, the drop: the real house is hidden and its pieces take over. The floor's tiles fly out into a turning ring over the Astral sea
  (a slab to stand on in each). The roof, walls and furniture peel away and orbit, tumbling, and the Entities ride their seats.
  M_CabinMirror folds the picture into turning kaleidoscope wedges toward its edges and splits the colours.
- 40–117 s: a gap of three tiles goes round the ring. Its tiles drop into the Astral and rise again behind it, and the tiles ahead
  of it shake first. He keeps ahead of it, jumping tile to tile. A fall brings him back on a tile ahead of the gap.
- 118–130 s, the stutter: everything stops and shudders on the track's hits. He is light (gravity 0.32) and the gaps are wider.
- 131–174 s, the build: the orbits speed up and draw in, the gap runs faster, and the fold is at its strongest.
- 175–186 s: every piece flies home, carrying him. Then the real room is back, the lamps at 30%, the show on.
  The portal opens over the map (M_CabinPortal: grey and tie-dye light drawn into a spiral inside a ring of thrown sparks).
  It always turns to face the camera, like a sling ring's portal, so it is never seen edge-on. He can climb the counter by a
  stool and walk into it along the counter.

**Reworked (2026-12-16).** The user asked for "a slower build, immediately the doors become astral then the entities start head
nodding to the song then slowly one by one each wall starts doing the dr strange effect then the full blown sequence". They also
asked that the Entities stay seen until the full sequence, and that the most intense part be only a show ("impossible to live
through"). The timing above is now:

- 0 s: both doorways are Astral at once. The front door only drops him once he has stepped clear of its sill.
- 7–14 s: the Entities start nodding.
- 22, 29, 36 and 43 s: the left, right, front and rear walls start moving in pieces, one at a time, and the ceiling starts
  turning at 49 s. The house's shell is swapped for its cut pieces (`Swap`), and its collision stays, so the walls still stop
  him. Along each wall, neighbouring pieces slide past each other, rise and fall, turn in the wall's plane and fold out on the
  track's hits (`WallPose`). The ceiling turns over the room with a ripple running out through it.
- From 24 s the Entities talk among themselves, see visions and hold their heads.
- 56 s: the full drop (was 14 s). The Entities go, and they come back riding their seats home at 175 s.
- 70 s: the gap starts (was 40 s).
- 131 s until the cabin is whole: only a show. His tile is held out of the gap, and if he falls from it he is put back on it
  with no death (`IsShowOnly`, `CHUCK_CABIN_AWAKEN_CAUGHT`).

The table map is now a battle mat about 84 by 58 cm, the size of theirs: an inch grid with paper terrain tiles over it
(sandstone roads, dunes, a walled ruin, a rock shelf, an oasis), painted figures, two stones and the dice.

**When the cabin is whole again (2026-12-19, the user found it):** he could end the show standing where the closed rooms come back
(the bedrooms and bath behind the partition), and the walls then closed round him. At the moment the cabin is whole he is now put
on the living-room floor by the fire if he is out of the house, inside the closed rooms' plan below the partition's top (the
alcove excepted), or if his capsule overlaps anything solid (`CHUCK_CABIN_AWAKEN_SAFE away= shut= stuck=`). The awakened track
(SW_CabinAwakened, looping) is the only music from then on: the cabin's region is 71 while the awakening runs or is done, and the
region timer no longer fades SW_Cabin back in over it when the hold runs out; if the awakened track has stopped, it is brought
back (`ResumeSong`, `CHUCK_CABIN_AWAKEN_SONG_BACK`). The cabin test puts him in the shut bedroom just before the cabin is whole
and checks both (`whole_open=1 one_track=1`). The Entities, who nodded on to SW_Cabin once the cabin was whole, now nod to the
awakened track's beat (`GetAfterSongTime`, its looping time from the moment the cabin is whole).
Not yet: the desert beyond the portal waits for its plan, so walking through it is only logged (CHUCK_CABIN_PORTAL_ENTER). Whether he
has heard the Entities and whether the cabin has woken are not saved; a reload starts the cabin over.

## The way in

The city's torn end (D6) has a fir in line with its opening. It and the cabin's fir are now the same tree with a fire-burnt
passage through its foot. He walks in on one side and out on the other: halfway, he is carried across between two identical
passages, as at the city's manhole. No prompt, no fade. The region is built a piece a frame while he is in the tear.

## Files

`CabinKit.h` (measures, builders), `CabinBuild.cpp` (shell, porches), `CabinRoom.cpp` (inside), `CabinCraft.cpp` (the two wall hangings), `CabinWoods.cpp` (grounds, forest),
`CabinSetting.*` (the actor, night, lamps, spots), `CabinTest.cpp` (`-ChuckChultTest -ChuckCabinTest`);
`Tools/make_cabin_leaves.py`, `Tools/build_cabin_kit.py` (Blender), `Tools/create_cabin_assets.py` (materials, imports);
`CabinEntities.cpp` (the Entities), `Tools/make_cabin_entity_lines.py` (their lines as images);
`Tools/shots/cabin.txt` (cameras matching the user's photographs; `origin cabin`).

## Checklist

- [x] Measure, plan the grounds, write the kit, materials and code
- [x] Build the kit, import, compile
- [x] Stills against the photographs, inside and out; fixed: paint and panelling colours, goose turned to the front door, fir
  sprays, rhododendron and huckleberry leaves, lamp shadows, porch chairs, the tin closet
- [x] The test passes in the editor (20 places, 6 spots, the fall and back); package step `cabin`
- [x] Packaged and promoted as Cabin (December 14, bc4ff2b8, 71 steps, `cabin` passed first time)
- [x] First corrections (December 14): the two doors' corner, the jute owl by the front door and the woven hanging
  (`CabinCraft.cpp`, after their photographs), level ties and spare boards, kitchen curtains, darker panelling, the drive's moss strip
- [x] Second corrections (December 14): tall panes in both outside doors, the lava lamp on the blue stool left of the fire, white round stools,
  upright wooden bars instead of a curtain at the loft's rear end, the wood floor out to the hearth's front edge,
  the ceiling's slot, seams, sheet joints and loose boards placed from the video
- [x] The ceiling again from the user's eight photographs (December 14): a slot on each slope (the fireplace's stops at the 8 ft joint,
  with its own lamp), the long beam of two boards from front wall to rear on top of the ties (two red, the rear one golden), the loft's
  floor out to it, round dark dowels and a pale rail round the loft, each plywood sheet its own colour and grain, the sapwood sweep, the
  sagging bundle of strips with the fishing rod, laths, the flue's hole. Wall plate in the room 230 cm (`PartTop`)
- [x] From the same photographs (December 14): the breaker panel by the kitchen's corner with its door open, the loft's tied corner dowels
  (no thermometer or heater); white roller blinds on the kitchen window and both outside doors, all run up, the curtains as they were (the user)
- [x] Packaged and promoted as CabinDecor (December 14, 24d79ce1, 71 steps, none failed or retried)
- [x] Music (December 14): the user's `cabin.wav` loops at the cabin (`SW_Cabin`, music region 70); their `cabin_awakened.wav` is imported
  as `SW_CabinAwakened` for the activation, not yet played
- [x] A little longer and wider (December 14, the user: "not quite enough floor space"): the house, porches and steps are built to the
  measured plan, then grown 12% in length and width about the plan's middle as they are emitted (`CabinGrow` in `CabinKit.h`;
  heights unchanged, so 20 x 32 ft becomes about 22.4 x 35.8 ft in the same proportion). Everything leaving the cabin's frame goes
  through it (surfaces, lamps, sounds, props, plants, `CabinWorld`; `CabinLocal` undoes it); the ground and woods are drawn after it
  over 7 m, so the fir and the city's tear stay put. Furniture grows with the room (12% wider and deeper, not taller)
- [x] Under the cabin (December 14, the user): an upturned rowboat under the front porch left of the steps, wholly under it, its oars
  and a coil of rope; boards and sheets leaned in round every open edge; a door on block with decking stacked on it, cans and a red
  gas can right of the steps; lumber on stickers, a plywood stack, tyres, a ladder, firewood rounds, buckets, block and a blue tarp under
  the house; a hidden wall just inside the edge (`BuildUnder`, CabinBuild.cpp). Test: walked at it from five sides, kept out each time;
  stills `Under*`
- [x] December 15 (the user): the wood floor runs to the breakfast counter's couch-side edge, the carpet starting on that line beside
  the tiles; the start moved to the forest trail (above); scale checked (below)
- [x] December 15 (the user): their special Douglas fir by the craft, from their photographs (above); stills `OldFir*`
- [ ] The user's further corrections (they look at home); then the activation, when they have described it

**Scale check (December 15).** The doors are 203 cm (80 in, US standard) against a 180 cm human NPC, the real ratio; the plate (230),
counter (88), couch and stools are standard sizes; the plan was counted from 8 in siding grooves (20 x 32 ft) and is now grown 12%
past that. Nothing calls for a bigger cabin, so it was left as it is; the evidence points slightly smaller, which waits for the user.
