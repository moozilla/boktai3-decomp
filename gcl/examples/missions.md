# Edit mission ranks, rewards and statue locations

Use the local U33J image. To give players another ten seconds to earn the
top rank in Sealed Prison's Eradication mission, run

~~~sh
build/venv/bin/python -m tools.gclsubset missions --to build/missions.json
build/venv/bin/python -m tools.gclsubset show 1246
~~~

In `build/missions.json`, under `sealed_prison` → `eradication` → `"5"`,
lower `minimum_seconds_left` by ten. Rebuild with

~~~sh
build/venv/bin/python -m tools.gclsubset build --missions build/missions.json -o build/challenge.gba
~~~

You can combine `--missions` with individual `.gcl` files, `--from` or
`--scene`. Each table stays at its original address. The report beside the
image lists changed ranges. Rebuilding an untouched mission file reproduces
the input image exactly.

## What the game reads

The menu shows Eradication, Search and Escape. The saved mode index maps
0 to Eradication, 1 to Escape and 2 to Search. Procedure 1202 multiplies
the dungeon number by three and adds that mode. This is why the challenge
menus 2580–2584 pass the middle two rank records in reverse order.

* **Rank thresholds** in data entry 1567 supply four signed halfwords per
  record. Procedure 1246 multiplies by 60 and checks remaining frames, using
  `>=` from rank five down to rank two. Rank one is the fallback. Keep
  thresholds in descending order. Procedure 1194 sets the initial time limit.
* **Rewards** in entry 1568 have five groups of five signed halfwords. Procedure
  1248 selects the column with `5 - rank`. Each rank has a standard item
  (category and ID) and an optional first reward. When its flag is clear,
  the first reward takes priority. Flags 216–230 belong to first rewards and
  231–245 to repeat rewards. Use a unique first flag or set `first` to null.
  Categories 0 and 2 select items and accessories respectively. For special
  unlocks the editor accepts pairs already used by these tables. To move
  the prizes themselves, edit calls to `@place_mission_reward` in 2836, 2964,
  3370, 3870 or 8808. Claim callbacks 1249–1263 clear the pending reward rank
  through 1264. The menu's best rank lives in a separate array.
* **Statue layouts** in entry 1569 are six triples per dungeon. Procedure
  1218 picks a layout by clock second modulo six. To make a fixed hunt,
  repeat the same layout six times. Within each layout choose three distinct
  stages from the dungeon's existing statue locations. Procedure 1219 can
  place only one statue per stage, and 1220 requires all three pickups.

The data entries share the text directory. `Text_LookupString` resolves the
address and `ScriptUtility_ReadIndexed` mode 1 indexes signed halfwords.
Only 375 words of the reward entry are read. The following two bytes are
preserved. Ownership of these spans stays with the text bank.

## Verification

`build/venv/bin/python -m unittest tools.gclsubset.test_missions` checks
round-trip assembly, conflicts, aliases and malformed layouts. With the local
mGBA harness, a boot script calls the unmodified procedure 1246 at every
threshold and one frame below it. All 120 stock checks pass. Lowering the first
threshold by one second changes exactly the intended below-threshold result.
