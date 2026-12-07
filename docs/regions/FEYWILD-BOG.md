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

## The hands (FeyBog.h/.cpp, `AFeyBog`; `M_FeyBogHand` and `M_FeyBogDrip` from `Tools/create_fey_bog_assets.py`)

- While he is over the water, a hand every 0.6-1.05 s (never more than six at once) comes up where he is heading: rings and
  bubbles on the water first (0.85 s), then a long, dark, wet arm rises out of it in 0.4 s to about his height, fingers
  spread, leaning toward him (up to 115 cm off its column) and following his height up or down. It stays 1.4 s, then sinks.
  About seven in ten rise on his line, timed to be fully up as he gets there if he keeps on; the rest rise to one side. The
  first of each crossing always rises to one side, as a warning.
- **More likely to catch** (the user, 2026-12-05: "make the deep wood bog hands more likely to catch Chuck"): until then a
  hand came every 0.75-1.3 s (five at most), 55% on his line, leaned at most 75 cm, caught within 52 cm, and only in the
  middle of its rise and stay. Now it reaches further (115 cm), follows his height, catches within 74 cm, and can catch from
  just under halfway up until it is well into sinking.
- **Dripping** (the user, 2026-12-05: "give them a dripping effect"): water and muck run off each arm out of the water, a
  stream as it comes up (about 100 drops a second, easing over 0.7 s) then a steady 20 a second off the fingers, the hand
  and the forearm; a drop hangs from each fingertip, swells and draws out on a thread, then falls. The drops fall under
  gravity and leave small rings where they land; the odd one is heard. They are their own mesh section in `M_FeyBogDrip`
  (glossy, faintly bright, so they read against the night water); a few are the arm's darker muck.
- **Ripples first, so a swerve dodges** (the user, 2026-12-06: "I found it impossible to pass, I want this slightly
  challenging but not too bad, maybe by having ripples appear before hands so as long as you swerve when you see a ripple
  you can dodge it"). The 12-05 numbers above are replaced:
  - The tell is 1.25 s of wide, bright rings (55 cm growing to 130, a new ring every 0.22 s quickening to 0.1) with a gulp
    as the first ring opens, then the arm rises in 0.45 s, stays 1.1 s and sinks in 0.7 s.
  - A hand every 1-1.6 s, never more than four at once, at least 2.6 m apart. Each is placed where he will be when it is
    part way up, about six in ten on his line (within 30 cm of it) after the first, which always rises to one side.
  - The hand rises to his height at the time and stays there (it no longer follows him up or down); it leans at most 50 cm
    toward him and catches within 50 cm, only from halfway up until it begins to sink.
  - So a ripple ahead is a hand that will be there: a swerve of a body width or two once it shows takes him past it.
- He dodges them by steering the jellyfish round the rings.
- Wading into the water on foot brings one up under him within half a second.
- **Caught** (its palm or fingers within 74 cm of his body): the jellyfish lets go and flies off for 3 s (`AFeyJelly::Flee`).
  The hand closes round him and pulls him across to its column and down. He struggles at the surface (`Tumble`, then the
  river cutscene's `RiverStruggle` clip) and goes under. The view is held from where it was, then goes dark; he respawns on
  the near bank as from any death (`EndCarried`, `FeyRespawn`).
- Sounds: the cauldron's bubbling slowed to 0.55 as the bog's murmur from the water nearest him; small splashes in the tell;
  body splashes on the rise and as he goes down; the shambling mound's engulf as a hand closes. Not auditioned by ear.
- Calm while the route walker passes (`AFeyLife::bCalm`): no hands then.

## Tests (FeyMapTest.cpp, `-ChuckFeyMapTest=life` steps 160-164, after the jellyfish's 101-108)

- 160 `bog_ring_closed` and the stills `Life_Bog_Bank` and `Life_Bog_HandDrip` (a hand forced up 13 m out, seen from 3 m).
- 161 `bog_wade_drowns`: walked in on foot from the near bank; a hand comes, he is pulled under and is back within 3 m of
  the spot (stills `Life_Bog_WadeGrab`, `Life_Bog_WadeUnder`).
- 162 `bog_hands_rise`: on the near bank's jellyfish, flown at the mouth; hands rise. `bog_hands_drip`: more than ten
  drops shed on the way. (2026-12-06) `bog_ripples_dodged`: the pilot only swerves away from ripples it can see (a tell at
  least 0.35 s old within 7 m ahead and 2.2 m to the side) and must get across uncaught (5 hands, 0 catches, across).
- 163 `bog_catch_drowns`: a hand forced close under him over the water (0.15 s ahead since 12-06, and up to two more straight under him 1.5 s apart if it misses: the first one missed in the package); the jellyfish flees, he is pulled under and is back on the
  near bank, not hanging (stills `Life_Bog_Caught`, `Life_Bog_DraggedUnder`).
- 164 `bog_jelly_crosses`: with the hands held, the jellyfish takes him across; he lets go over the far bank and lands on
  ground (still `Life_Bog_Crossing`).

## Flaws

- The hands are near black and read mostly by silhouette and the wet sheen in the Deepwood's night light; not compared with
  any reference (none supplied).
- The arm is one tapered tube with a lumpy surface.
- The drops are small; from the riding distance they read as fine specks under the hand rather than a stream.
- Not played by hand: the dodge's fairness after the 12-06 rebalance is set from the swerving test pilot only; a player
  who flies straight will still be caught, and how late a swerve can be left has not been felt.
