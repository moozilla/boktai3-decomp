# Make a White Forest hunt pay out a fixed accessory

A [White Forest patrol](patrol.md) normally spawns a Hot Dog. Procedure
1521 selects 1523 for kind 3. Before creating the dog, 1523 tests Wanted
kind 21. If the roll passes, it calls 1525 for Hound+. The patrol's kind,
the encounter kind and the Wanted status slot are three separate numbers.

~~~python
from pathlib import Path
from tools.gclsubset import project, rooms, wanted

site = next(s for s in rooms.scene(4006)["sites"]
            if s["target"] == 1521 and s.get("selected") == 1523)
assert site["wanted"]["kind"] == 21 and site["wanted"]["slot"] == 4
plan = wanted.describe()["source"]
plan["chance"] = 100
plan["rewards"]["hound"] = [{"category": 2, "item": 42}]
edits = wanted.edits(plan)
assert set(edits) == {1640, 2218, 2269}
image, report = project.rebuild(edits, layout="redirect")
Path("build/forest-hunt.gba").write_bytes(image)
~~~

The chance setting affects **all** Wanted species. It controls the
comparison against a random number below 100. Set it to 0 to disable
random substitutions, or `null` in JSON to keep the original threshold
of one plus the number of set bits among the four ending flags. A direct
special spawn can bypass this roll entirely.

For a file-based edit, use `build/venv/bin/python -m tools.gclsubset wanted
--to build/hunts.json --info`. The console shows evidence and dialogue
excerpts when the text bank has been extracted. The file contains only the
editable settings. Run `build/venv/bin/python -m tools.gclsubset build
--wanted build/hunts.json -o build/hunt.gba` to compile. Use one to sixteen
slots per reward pool. Duplicating a prize gives it another slot. The two
supported categories are ordinary items (0) and accessories (2). If you
change the reward type, update the corresponding dialogue separately.

## When the roll can succeed

Procedure 1640 requires normal play outside a mission, a clear defeat
event flag, no previous successful substitution since the flag was reset,
and a posted request (state 1). The story minimum and dungeon must both
match. Ordinary actor registration and [defeat timers](patrol.md) still
apply after a successful roll.

| Wanted | Slot | Dungeon | Story | Extra test | Hint | Reward text | Pickup flag |
|---|---:|---|---:|---|---:|---:|---:|
| Ghoul+ | 0 | Sealed Prison | 30 | Cached light phase 0, 4 or 5 | 4976 | 3556 | 209 |
| Mummy+ | 1 | Lifeless Town | 64 | Item 22 or active actor scene mode 0 | 4978 | 3560 | 210 |
| Golem+ | 2 | Ancient Tree | 93 | Light phase outside 0, 4 and 5 | 4980 | 3564 | 211 |
| Hound+ | 4 | White Forest | 117 | Item 3 or 4 | 4982 | 3568 | 212 |
| Skeleton+ | 3 | Pirate Island | 150 | Inventory check 908 finds none of items 0–37 | 4986 | 3576 | 214 |
| Vorn+ | 5 | Dark Castle | 174 | Weather type 1 or sunlight level 0 | 4984 | 3572 | 213 |

The three random Skeleton substitutions all call 1511. The guard and
armed specials 1514 and 1517 appear as explicit choices in 1509.

## From defeat to pickup

The special actor passes its slot as the last of three script values to
the defeat callback 1641, which advances the request from 1 to 2. The
Lady checks pending requests in 2212. Procedure 2213 advances the chosen
one to 3, opens dialogue and dispatches the callback in 2214–2219 by
slot. The reward appears with spawn mode 1. On re-entry, 2269 rolls
again for mode 2 with the same pickup flag, so an uncollected prize
can change.

Two prize tables double as dungeon loot. The editor specializes only
the selected callbacks and their re-entry calls into GCL switches,
keeping the random draw of 1128 and the placement helper 1119. It
leaves the shared tables in the text bank untouched.

`tools/gclsubset/test_wanted.py` runs all six chains in the cartridge
interpreter with mGBA. It seeds the relevant state, tries each story
boundary, calls the defeat handler directly, advances dialogue through a
test callback and checks the prize arguments just before actor creation.
It also exercises the generated re-entry calls. This is a script test.
A route through all six dungeons would additionally exercise combat,
timing, the registry and the pickup itself.
