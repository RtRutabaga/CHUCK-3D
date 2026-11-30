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
- **The cutscene** (no control; Esc skips):
  1. behind him at the stair's foot: the cloud stirs, and the treads begin to carry him up like an escalator;
  2. beside him: the hedge tops sink away;
  3. wide, from the maze: a tiny figure on the winding white band;
  4. high over the Feywild: the maze, the woods and the low sun below;
  5. the tower looms, from low under its cloud;
  6. the side view (the 2D beat): the tower on its cloud, while the stair draws up behind him into the cloud;
  7. he steps off onto the southern platform, and control returns.
  - **Music:** the 2D game's own `zephyros_tower.wav` (its Cloud Staircase/Tower piece), faded at the end of a phrase,
    until the user supplies another.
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
- **Tests:** life step 57 (it replaced the walked climb's check): he walks onto the first tread and it begins; stills
  at each shot; it runs its 45 s and leaves him standing on the platform with the stair drawn up; the doors stop him
  (1781 cm from the axis), the platform's far edge and side stop him (1086 cm from its centre, on the floor); started
  again and skipped 4 s in, he is on the platform. Stills `Life_Ascend*`, `Life_TowerDoors`, `Life_TowerUp`,
  `Life_TowerSide`, `Life_TowerFromMaze`.
- **As built, differences from the plan above:** no fade-back when stepping off the edge (hidden walls stop him instead);
  the walked stair's landing and its respawn spot are still there but unreachable except from the dev menu; the tower
  piece plays once (105 s) and the maze's music returns after it.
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
