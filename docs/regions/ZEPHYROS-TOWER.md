# Zephyros' tower (2D phase 10)

**Status:** the user asked on 2026-11-30 to "start building the cloud ascension cut scene and tower, reference our docs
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
