# Following a chest back to its reward

Tags: GCL, 08056C14, 1120, 1122, 1126, 1128, 1130, 1131, 1132, 210, 211, 2811, 2812, 3063, 3065, dolls, photos, rewards, Studio

## What will I find in the Prison Guardian room?

At story 24 the player can pick up a photo in 2803. Its identity
depends on earlier visits. The stock scripts read an ordered list
from binary record 210. Row 4 is photo 3. The following two rows
are photos 0 and 11. Each has its own persistent pickup flag.

```python
from tools.gclsubset import rewards, usage
for row in usage.item("photo", 3)["uses"]:
    print(row["scenes"], row["id"], row["line"], row["table"], row["row"], row["flag"])

edit = dict(id=210, row=4, category=10, item=8)
image, report = rewards.rebuild([edit])
live = usage.view(reward_edits=[edit])
print(live.item("doll", 8)["uses"])
```

That swaps the photo for the Blues doll. Displaying it in Violet's room
widens the Solar Smith timing window via 2123. Obtaining it alone does
not select it. Changing this table affects both restoration in 2811
and the initial drop in 2812. To keep a way to obtain photo 3, move it
to another row too. For example, replace a later potion and make sure
the restoration call also covers that row.

`rewards.trial()` uses the original local save `0005.sav`. The controller
polls from power-on are wait 950, A 6, wait 144, Start 6, wait 144,
A 6, wait 363, A 6, wait 100, up+right 150, wait 6, A 5, wait 125.
At poll 1725 the player can move. At 1881 the player can open the chest.
The stock and changed mGBA replays both call 1122 on frame 2066, set
pickup flag 6, and stop at the same coordinates. The stock photo mask
becomes 8. With the edit it stays zero and the doll mask changes from 1
to 257. Editing row 5 alone gives the stock result. The same approach
works in 3095 on `0011.sav` with record 211 row 24, where a bike part
normally appears. Flag 40 is set on frame 2063 on both paths.

## Which rows are live?

`rewards.describe(id)` returns literal call sites and the rows they cover.
`usage.references(pid)` attaches the exact row, flag, possible draws and
collection bits to the text operand. `usage.view(changes, reward_edits=...)`
follows edited slices and edited table values. It assumes the same helper
contracts as the original cartridge. Table addresses refer to the original
binary records. Script addresses follow the active code.

* 1130 and 1132 read triples of signed halfwords in mode 1 of 08056C14.
  Record 210, 211 and 9941 through 9948 have 128 rows in all. The third
  value is a persistent flag. 1131 tests up to eight consecutive rows.
* 1126 returns 0 before placement, 1 when placed, 2 if collected this lap
  and 3 if collected before this lap. Only 3 advances the search. State 2
  stops the search even though 1120 suppresses the pickup. A collected
  bit without a placed bit yields 0 while keeping the collected bit. The
  equality statement inside 1126 has no effect.
* `rewards.preview(210, 4, 3, variables, spawn_mode=2)` evaluates that
  example with the 1024-byte `vars` block from `tools.assets.saves` or
  the running script VM. Mode 2 requires an already placed item.
  The player can still miss the reward due to room conditions, mission
  mode, inventory capacity, or changes made when loading the save.
* Values 250 down to 246 in 1132 select 5450 through 5454 respectively.
  1128 reads mode 0 byte pairs and chooses one with
  `(Random(count << 4) >> 4) % count`. These tables and 9834 through 9837
  contain 43 rows. A draw in a shared table also affects its direct uses
  by Wanted enemies. Rewards carry the caller's original pickup flag.
* 211 rows 19 through 23 have no direct placement calls. In room 3056
  the girl with braids uses 3063 to set flags 35 through 38 and passes
  doll IDs 1, 5, 3, 6 in that order to 3065. That agrees exactly with
  the first four unused rows. On the next visit she calls 3066 instead
  of using row 23, which would select a draw from 5450. To change her
  gifts, edit 3063. Changing these binary rows alone has no known effect.

`rewards.rebuild` preserves flags, offsets and padding by default. With
`layout="redirect"` write the new payloads before updating the directory
entries, then reload the scene. Compose before relocating the string
directory with `dialogue.rebuild`. Pass along the image and the next
free address from `report["freeStart"] + report["freeUsed"]`.
