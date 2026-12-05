# The Feywild: the shambling mound in Dense Wood 2

**Status: asked for by the user 2026-11-29 ("create a Shambling Mound enemy and add it to a suitable place in dense wood
(either dense wood map, you pick), look up the creature in dnd to guide design"), with a reference figure. Built 2026-11-29 in Dense Wood 2 (see the handoff for checks).**
Part of [FEYWILD.md](FEYWILD.md) and [FEYWILD-DEEPWOOD-ROUTE.md](FEYWILD-DEEPWOOD-ROUTE.md).

## What D&D says (the guide)

- A Large plant: a heap of rotting vegetation that looks like an ordinary mound of growth until it moves. It lurks in
  swamps and deep forest and takes its prey by ambush.
- Slow (speed 20 ft). It strikes with reaching tendrils; in the 2024 rules a *Charged Tendril* (reach 10 ft) lashes with a
  crackle of lightning and **pulls** its target toward it.
- **Engulf**: it pulls a creature of its size or smaller into its mass, where the creature is blinded, held fast and
  crushed, until it breaks free or the mound lets it go.
- *Lightning Absorption*: lightning heals it rather than hurting it (it is said to grow from lightning strikes).

Sources: the 5e SRD ([5thsrd.org](https://5thsrd.org/gamemaster_rules/monsters/shambling_mound/)) and the
D&D Beyond / Roll20 entries for the 2014 and 2024 versions.

## How it is made here

The user's figure is the look: a hunched heap about 2.6 m tall (four times Chuck), its body ropy strands of green vine and
moss over a darker core, leaves stuck all over it; long arms of twisted vine ending in brown hooked root-claws; a lumpy head
sunk into its shoulders under a woody brow, a wide maw of jagged yellow-green teeth, a cluster of red white-spotted
toadstools on top; a crooked woody spur rising from its back; stumpy feet of root and moss.

The user sent a second figure on 2026-11-29 (third round) and asked for the mound to look more like it. Rebuilt to
match: thick looping mossy vines over a dark core, broad leaves, ferns, shelf fungi, many dripping moss strips; a
broad mossy skull with a huge open maw (gum lips, ten curved upper and nine lower fangs, longer canines), yellow eyes
under heavy root brows, vines running over the crown and under the jaw; one great red amanita with two medium and three
small toadstools (stem rings, cream gills, white spots); mossy root arms ending in long root-claw hands.

It stays within the brief's rules: Chuck cannot fight it or kill it, and it says nothing.

- **Lying in wait.** Beside the path in Dense Wood 2 (the harder wood) it lies slumped as a heap of moss and vine with
  toadstools on it, arms tucked. Only a twitch now and then gives it away.
- **Rising.** When he comes within 5 m it heaves itself up (1.5 s; a wet creak and the rustle of its strands).
- **Shambling.** It follows him at 1.4 m/s, slower than his run, so he can always outrun it; it gives up when he is 14 m
  away and shambles back to lie down at its place.
- **The tendril lash.** Within 3.2 m it draws an arm back (the tell, 0.5 s) and lashes it low along the ground at him with
  a dry electric crackle (the charged tendril; heard, not yet seen). A lash that catches him drags him to it. A roll under it, a
  jump over it or keeping out of reach gets him past.
- **Engulfed.** Dragged in (or caught within its reach), he is pulled into its mass and hidden there; it heaves and
  squeezes (2 Sanity, never his last point: the dense woods' rule), then spits him back out the way he came (his
  tumble and CrashLand) and stands a moment before coming on again.
- The lightning: its crackle only (there is no lightning in the Feywild to feed it).

Built procedurally in C++ (`FeyMound.h/.cpp`): body, head, legs, hands and toadstools built once and posed; the arms as twisted
vine tubes rebuilt each frame along their curves (as the flytraps' vines); its sounds synthesised (`Tools/build_fey_mound_sfx.py`). Its place
is kept in Dense Wood 2's layout (FeyDeep::Crossings, a mound place). Checks: life steps for it rising, lashing, engulfing
(2 Sanity, never the last) and being outrun, a roll under its lash, and the route walk past it calmed.

## A second mound, in the maze (2026-12-05)

The user: "add another of our shambling mound to a suitable spot in the maze".

- **Its place** (`FeyMap::MazeMound`): the first cell of a side branch off the way through (three cells or more, none on
  the way), lying in it and facing out to the way, so it rises as he passes the branch's mouth. The branch nearest 40% of
  the way through is taken, clear of the parkour beds and flytraps (7 m), the marks (4.5 m), the squeezes (6 m), the frowning
  satyrs and the shortcut plants (4 m). With the current seed it lies at (-130745, 13208).
- **In the hedges' corridors** it never goes through a hedge: each step is swept with its body. Met at an angle it edges
  round, taking the nearest clear heading up to 80 degrees either side. It goes straight for him only while it can see
  him with a probe as broad as its body; out of sight it follows his scent, the places he went, round the corners. It
  keeps its own trail and goes back along it to lie down at its place.
- The rest is as in Dense Wood 2 (wake 5 m, 1.4 m/s, lash, engulf, spit, gives up at 14 m).
- Checks (life step 65): `maze_mound` (there, and its place clear of hedges), `maze_mound_follows` (he walks on along the
  way and it follows him more than 6 m out of its branch; 10 m in the test), `maze_mound_no_hedge` (never overlapping a
  hedge while it moves), `maze_mound_returns` (lying again within 80 cm of its place). A still: `Life_MazeMound.png`.
