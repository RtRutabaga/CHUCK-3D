# The help text

**Asked for by the user, 2027-01-01:** three amounts of tutorial text in the pause menu instead of on and off. "Minimal" was to be the
first lessons plus what might be a major stumbling block; "High" was to help always, saying exactly what to do where a place wants one
particular thing. No proper nouns a player might not know.

**Options > Tutorial Text: Off / Essential / Full**, in the title menu and the pause menu alike; each press is the next. It starts at Essential. A
player who had turned the text off keeps it off.

*Why these words:* the user asked whether other terms would fit better. "Minimal" and "High" say how much text there is; "Essential" and
"Full" say what the player gets. Of the games looked at, LEGO Star Wars: The Skywalker Saga has Always On / New Only / Off for its tutorials, and
God of War Ragnarök can reduce its puzzle hints. Microsoft's Xbox Accessibility Guideline 109 is about clear objectives.

## How it works

- The docks' and sewer's first eleven lessons are as they were (`DockTutorial.h`), in Essential and in Full.
- Everything after them is one table in `ChuckTips.cpp`: a level, a checkpoint and how near it, the words, and sometimes a condition
  (on a ladder, in the wind, the cook not met yet). The first line of the table that fits is shown.
- A hint stays 7 to 15 seconds and is shown once; again after three deaths since, and in Full again if Chuck is still at that place two
  minutes on. None in a cutscene, while he is thrown or held, or while he re-forms.
- **Essential** (13 past the first lessons): the wind column; building up a swing; the giant trees and what the golden cigarettes do; the
  temple's and the burning lake's double wall runs; rolling under the saws; the black water and steering the jellyfish; the closed buds;
  the sand creature's controls, the half pipe and its ramp.
- **Full** (123 more): his moves as he first needs them, and what to do at every place on the way.

## Adding or changing one

Edit the table. Keep to two lines, plain words, and no names of places, people or creatures; `-ChuckChultTest -ChuckTipsReview` (the `tips` step of
`Tools/Verify-Package.ps1`) checks that each place exists, that no known name slipped in and that every line fits. When a route
changes, its hint must change with it.
