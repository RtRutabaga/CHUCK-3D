# Feywild: the Deepwood bog and its hands (Claude, 2026-12-05)

The user (2026-12-05): "in Feywild Deep Wood, replace the path to Dense Wood 2 with an eerie bog, it's ok if it's
technically possible to scramble around but it should at least discourage walking around it if not outright making it
impossible, the goal is to make it so the player needs to use one of the flying jellyfish mounts to get through this part
to the next part of the game. over the bog i want dark bog-water hands to reach out and grab at chuck, as a hazard he needs
to jellyfish fly around to dodge, if they catch him the jelly fish flies off and he gets dragged under (we have some
struggling in water animations from the feywild cut scene if they would look good here?) causing a death and respawn at
the start of the bog".

## The bog (FeyMap.cpp, `FeyMap::Bog()`)

- Black water in a half ring round Dense Wood 2's mouth on the Deepwood's north edge, centre (-86500, -15000 + DeepShift),
  from 15 m out to about 46 m (its outer edge wobbled), reaching the district's west wall; the mouth stands on a small far
  bank inside it. The water is at -40 cm, its bed at -110 cm. The rims are steep where the bog meets the district's edges.
  Walking round it is not possible: the water is closed all the way from wall to edge (`bog_ring_closed`, every 4 degrees).
- The old road to the mouth now ends at the **near bank**: the first ground 9 m clear of the water on that road, facing the
  mouth. That point is the `FeyDeepwoodNorth` spot. It is marked reached as he comes to the bog, so a death there respawns
  him on the near bank.
- Dressing: the Deepwood's planting is cleared from the water and its shore band after placement (so the rest of the
  district's random placement is unchanged); reeds, 11 dead snags (none on the line from the near bank to the mouth) and 22
  low mist veils. The mirror capture covers it.
- One jellyfish lives on the near bank (`AFeyLife::SpawnJellies`). Jellyfish fly over the water at the water's level as
  their ground (`AFeyJelly` heights), so the bog is crossed hanging from one (5 m/s, about 7 s).

## The hands (FeyBog.h/.cpp, `AFeyBog`; `M_FeyBogHand` from `Tools/create_fey_bog_assets.py`)

- While he is over the water, about one hand a second (never more than five at once) comes up where he is heading: rings and
  bubbles on the water first (0.85 s), then a long, dark, wet arm rises out of it in 0.4 s to about his height, fingers
  spread, leaning toward him (no more than 75 cm off its column). It stays 1.4 s, then sinks. Most hands rise on his line,
  timed to be fully up as he gets there if he keeps on; the rest rise to one side. The first of each crossing always rises
  to one side, as a warning.
- He dodges them by steering the jellyfish round the rings.
- Wading into the water on foot brings one up under him within half a second.
- **Caught** (its palm or fingers within 52 cm of his body): the jellyfish lets go and flies off for 3 s (`AFeyJelly::Flee`).
  The hand closes round him and pulls him across to its column and down. He struggles at the surface (`Tumble`, then the
  river cutscene's `RiverStruggle` clip) and goes under. The view is held from where it was, then goes dark; he respawns on
  the near bank as from any death (`EndCarried`, `FeyRespawn`).
- Sounds: the cauldron's bubbling slowed to 0.55 as the bog's murmur from the water nearest him; small splashes in the tell;
  body splashes on the rise and as he goes down; the shambling mound's engulf as a hand closes. Not auditioned by ear.
- Calm while the route walker passes (`AFeyLife::bCalm`): no hands then.

## Tests (FeyMapTest.cpp, `-ChuckFeyMapTest=life` steps 160-164, after the jellyfish's 101-108)

- 160 `bog_ring_closed` and the still `Life_Bog_Bank`.
- 161 `bog_wade_drowns`: walked in on foot from the near bank; a hand comes, he is pulled under and is back within 3 m of
  the spot (stills `Life_Bog_WadeGrab`, `Life_Bog_WadeUnder`).
- 162 `bog_hands_rise`: on the near bank's jellyfish, flown straight at the mouth; hands rise (since the measured-velocity
  fix the first one on his line catches the straight flyer).
- 163 `bog_catch_drowns`: a hand forced under him over the water; the jellyfish flees, he is pulled under and is back on the
  near bank, not hanging (stills `Life_Bog_Caught`, `Life_Bog_DraggedUnder`).
- 164 `bog_jelly_crosses`: with the hands held, the jellyfish takes him across; he lets go over the far bank and lands on
  ground (still `Life_Bog_Crossing`).

## Flaws

- The hands are near black and read mostly by silhouette and the wet sheen in the Deepwood's night light; not compared with
  any reference (none supplied).
- The arm is one tapered tube with a lumpy surface; no dripping water or streaming muck yet.
- Not played by hand: the dodge's fairness (how many hands, how far ahead) is set from the tests only.
