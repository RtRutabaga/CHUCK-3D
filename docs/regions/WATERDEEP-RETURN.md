# Waterdeep, better looking, and the return at midday — plan

Region 14 (2D Phase 14). Directed by the user on 2026-12-28; their message is the approval to begin. Status is at the end.

## What the user asked for

1. Waterdeep looks better, above all the sea, the buildings and the stone. Free resources may be downloaded.
2. The return map: midday, bright sun. The sewer's own grate is closed (not cemented). More people walk about the docks. A ship lies at the big dock across from the sewer. A fisherman fishes there.
3. The gates to the rest of the city are open, onto a new area. It exists in the starting map too, behind the closed gate, with an invisible wall along the real one so he can't climb over.
4. The new area has closed, guarded walls of its own at its other edges, so the town seems bigger still.
5. It is less run down than the docks: better house fronts, flower baskets in the windows, a kinder medieval fantasy feel after D&D's Waterdeep.
6. Humans, dwarves, gnomes, halflings and elves live there, standing, walking and working where they believably would.
7. A parkour paradise made of buildings, not an obstacle course. Some have lamps like the docks'. Some are really tall, with a high view.
8. The distant vista is worth climbing up to see.
9. The Waterdeep night soundtrack plays on the return map.
10. (Second message) Bobert is awake, standing in an alley of the new area. Dougmond, by the tavern, will tell Chuck that Bobert was looking for him and was off to meet a customer in the district. Talking to Bobert leads to end credits like the 2D game's. After them the player may go on running around Waterdeep.

**Waiting for the user:** all new lines (Dougmond's, Bobert's, townsfolk's, fisherman's) and the district's name in Dougmond's line. Nothing is written for them. Until then the new people say nothing. Bobert uses the 2D game's own lines, so that the ending can be played.

## The district

The user named it the **Merchants' Ward** (2026-12-31; it was built under the working name Castle Ward).

Footprint: X -2300..1500, Y -4415..-8900 (38 x 45 m), ground z = 0, beyond the plaza's gate (X 60..460, Y -4336).

| Place | Where | What it is |
| --- | --- | --- |
| Gate Street | X 10..510, Y -4415..-6200 | Shops with jettied upper floors, awnings, hanging signs, window boxes |
| Bell Square | X -700..1100, Y -6200..-7700 | Market square: statue, trees, stalls, benches |
| Bell tower | square's far side | The tallest climb, about 26 m, open gallery at the top |
| Upper Terrace | X -2300..-900, Y -5600..-7600 | 150 cm up, by steps: guildhall, garden, arcade |
| Lantern Row | between two rows west of Gate Street | 120 cm lane of ring lamps, as at the docks |
| Bobert's alley | off the lane behind the bakery | Dead end, crates, washing overhead |
| Sea Terrace | X 1100..1500 | Low houses and a balcony walk over the harbour |
| Mage's tower | north-west | Second high point, round, with a winding ledge |
| Outer walls | X -2300, X 1500 (low, over the sea), Y -8900 | Closed gates with guards. Invisible walls above |

### Parkour

Everything he climbs is part of a building: sills, jetties, balconies, string courses, buttresses, awnings, stacked barrels, washing beams. Distances are ones already proven (steps to 40 cm walked up; ledges a wall run apart; running gaps to 1.1 m; sprint leaps to 2.4 m; ring lamps 125 to 146 cm; chimney lanes 100 to 120 cm). There are at least two ways up to the roofs from every street, a roof loop round the square, and a safe way down.

## States

| | Morning / evening | Return |
| --- | --- | --- |
| Gate to the ward | closed, guarded, invisible wall over the plaza's wall | open, guards to either side |
| Ward | built, its people asleep (not spawned) | open, peopled |
| Sewer grate | as now | closed |
| Light | near dusk, as it always was | high sun, blue sky, white clouds, teal sea; wall torches out |
| New ships | none | one at a time, always under way, off the harbour's mouth (`DockShips.*`) |
| Bobert | asleep in the barrel | barrel empty; he stands in the alley |
| Music | as now | SW_WaterdeepNight |

`ADesertBlast::IsReturn(World)` is the switch. One layout serves every state.

## The ending

As in the 2D game: Bobert talks; the view fades slowly to black (6 s) and holds (3 s); the cast rolls in the order Chuck met them, each with the 2D game's one line, over views; the docks once more; the numbers; THE END. It names no one who made the game. There is no cat in the 3D game (the user, 2026-12-28), so the 2D ending's last shot of the cat and the cat's line in the cast are left out. Holding the talk button runs it faster. Then he is back in the alley, free to run about; talking to Bobert again doesn't replay it unasked. The 2D credits' "play again" choice is dropped, since the user wants free roam.

## Look

CC0 only, from Poly Haven (`Tools/Fetch-Waterdeep.ps1`, manifest with hashes). Stone picks paving on top faces and masonry on sides. Plaster has age and damp. Roofs are real slates and tiles. The sea has moving waves, depth colour and foam at walls. The vista gets real roofs, trees, Mount Waterdeep with its castle, city walls, towers and ships in the bay.

## Checks

- Existing smoke, menu, return, plaza and vista checks keep passing (updated only where the design changed).
- New trial of the ward: gate closed and unclimbable at the start; open on the return; every route up, the lamp lane, both high points; no way out over the outer walls; Bobert, the credits, and play afterwards.
- Stills from `Tools/shots/waterdeep-look.txt`, before and after.
- Frame time in the square and from the bell tower, against the docks before this work.

## Status

- 2026-12-28: built, and in the launcher as WaterdeepReturn. Code: `DockQuarter.*` (the ward), `DockMidday.*` (the return's light, grate, ship), `DockTownsfolk.*` (its people),
  `DockEnding.*` (Bobert's talk and the credits), `DockVista.cpp` (the distance), `DockSurface.*` (materials by name). Assets:
  `Tools/create_waterdeep_assets.py`, `build_waterdeep_kit.py`, `build_waterdeep_far.py`, `import_waterdeep_kit.py`,
  `make_credit_stills.py`, `import_credits.py`.
- To see it without playing the desert: `-ChuckReturned`. Tests: `-ChuckWardTest` (with and without `-ChuckReturned`), `-ChuckEndingTest`.

### The user's notes, 2026-12-29

- **Ships.** "Too cluttered": the moored ship at the big pier and the fleet in the bay are gone. On the return only, one of the three ships
  comes in from the sea to the harbour's mouth, slowly comes about and slowly leaves until she fades into the haze; then the next, in turn.
  The simple craft docked since the start are untouched. Her ropes are widened in `build_waterdeep_kit.py` so they show from the shore.
  To place one: `-ChuckReturned -ChuckShip=0..2 -ChuckShipAt=0..1`. Stills: `Tools/shots/waterdeep-ships.txt`.
- **The start is near dusk again**: the original sky (`M_DawnSky`) and a darker sea. The bright sky and sea belong to the return.

### As built, where it differs from the plan

- The bell tower stands about 29 m with its spire; the bell floor, the highest place he can stand, is at 21 m. Its corner stones are 55 cm
  apart, each within reach of the last from a hang. Above them: a chimney between two buttresses, a gallery and iron rungs.
- The houses' window guards, flower boxes, hoods and carved beams make a chain of holds up every front that has windows. Jump at a window
  from a step back; a hold juts out over whoever stands right under it.
- The tavern is shut at midday. The wall lamps and torches of the docks are out; the smithy's fire burns.
- The three guards' and market woman's first-morning lines are silenced on the return, since they speak of a shut gate and an open sewer.
- Deaths are counted for the credits' numbers and kept in the save. New Game starts them at nought.

### 2026-12-30: Bobert's lines and the ward's sounds

- **Bobert** says the user's recorded lines (`talk_00`). If all three chests were opened (the ship, the hag's cabin, the desert ruins) he pauses
  and says the second recording (`talk_01`). The chests are kept in the save (`ADockEnding::Chests`); saves made before this have none marked.
- **The ward is heard** (`AWardAmbience`, `WardAmbience.*`): a murmur of the square and one of the streets, seven placed loops (five knots of
  talk, an inn, children and so on), now and then a laugh, coins, a broom, a hammer, pigeons, a dog, hooves, dishes, and the bell: twelve
  strokes the first time he comes in, one every five minutes after. It drops under anyone speaking a line and falls silent for the ending.
  25 recordings by Joseph Sardin, BigSoundBank, CC0 (`Tools/Fetch-WardSounds.ps1`, `Tools/build_ward_sfx.py`). The talk is French
  speech blended into a murmur, since no lines may be written for these people.

### Waiting for the user

- Dougmond's line. (The ward's people and the fisherman have theirs, and the district its name, since 2026-12-31.)

### 2026-12-31: the townsfolk's lines

The user's recordings (`SourceAssets/NPCs/dialogue.json`, `Folk*`, `WardGuard*`, `AlleyGuard`), spoken when Chuck talks to them:

| Recording | Said by |
|---|---|
| "Good day." | the clerk on the docks; the elf lord looking out to sea |
| "Hello, little fellow." | the townswoman on the docks; the elf lady in the ward |
| "Do you come to the Merchants' Ward often?..." | the gentleman |
| "Lovely day, innit?" | the apprentice; the fisherman |
| "The city guard should do a better job..." | the lady of the pair |
| "And I told him, didn't I?..." (24 s) | the gnome at the stalls |
| "Three copper for a cabbage!..." | the dwarf women (docks and ward) |
| "Much to do, so little time." | the walking gnome and halfling women |
| "My belly is full of pie." | the halfling men (docks and ward) |
| "Move along." / "Keep out of trouble." | the gate's guard and guardswoman; the docks' patrol says the first |
| "The sale of Halfling Leaf is strictly prohibited here." | the guard in Bobert's alley |
| "Ach, it's you again, ye scruffy wee bastard..." | the dwarf by the smithy (`DwarfReturned`) |
| "Summon, tell your master I've still no word from Athkatla..." | the alchemist (`AlchemistReturned`) |

The last two are of 2026-12-31 (night): on the return these two no longer say their lines of the start. The dwarf's line of the start has a new
recording, the same words.

Still silent, without recordings: the market woman on the return, the dwarf merchants, the second of each pair, the halfling woman at the toy
window, the dockhand and the homeless man. The end of the gnome's line was written down by ear ("regarding the bucket", "Convenient, that").
