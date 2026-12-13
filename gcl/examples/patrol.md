# Change a White Forest patrol

On a return visit to scene 4006, two hounds can be missing even though
the game executes both spawn commands. Here is how to change the second
patrol for ordinary exploration and leave the Escape mission untouched.

~~~python
from pathlib import Path
from tools.gclsubset import project, rooms

scene = rooms.scene(4006)
sites = [s for s in scene["sites"] if s["target"] == 1521]
patrol = next(s for s in sites if s["args"]["path"] == 1 and s["args"]["point"] == 0)
assert patrol["id"] == 4005 and patrol["args"]["name"] == 0x331e
assert patrol["selected"] == 1523
change = rooms.edit(4005, patrol["address"], {"name": 0x331f, "point": 2, "level_offset": 4})
edits = {4005: change["source"]}
image, report = project.rebuild(edits, layout="redirect")
preview = rooms.scene(4006, edits, report)
moved = next(s for s in preview["sites"] if s["args"].get("name") == 0x331f)
assert moved["position"] == {"x": 640, "y": 256, "z": 1920, "direction": 0}
assert not moved["nameConflicts"]
Path("build/forest-patrol.gba").write_bytes(image)
~~~

The original two branches of 4005 both give this hound name 331E.
They are mutually exclusive. The shared name is intentional. Examine
`guards`, `warnings` and `nameConflicts` when editing other rooms. Changing
a name gives the actor a new identity. Events targeting the old ID still
point to it, and defeating the new actor can create a new record.

## Why changing the level alone can appear to do nothing

`Dog_Create` (080E6814) calls `Dog_Init` (080E5744). At the end of setup,
`SceneActorRegistry_LinkActor` (0806FB00) requires an active registry.
When bit 2 of `GameState.flags868` is set, `SceneActorRecord_CanRecordPair`
(0806FAB0) refuses an existing scene and actor name pair or a full table.
Even with tracking disabled, the manager rejects a 21st actor and a second
live instance of the same name. Failure releases the actor immediately.
A hit on the initializer alone cannot confirm an active enemy.

Inspect the saved records before choosing a replacement ID. Only pass the
records to the room catalog. Private save files can contain unrelated data.

~~~python
from tools.assets import saves

game = saves.current(saves.read_sav(path_to_save))["game"]
state = {"records": rooms.actor_records(game)}
saved = rooms.scene(4006, actor_state=state)
for site in saved["sites"]:
    if site.get("warnings"):
        print(site["id"], site["line"], site["warnings"])
~~~

The twenty six-byte slots at GameState + 0x670 hold unsigned 16-bit scene,
name and timer. A zero name means free. New records take the registry
duration, normally three. Each enabled invocation of `TickActorRecords`
(A2E4) decrements occupied timers and frees slots reaching zero. Scene
reset 554 can tick once, while 557, 590 and 1193 can tick three times.
Timers count script invocations, so waiting in place need not change them.

For a live check use `rooms.actor_state(ewram)` on a local 256 KiB snapshot
or build the smaller input described in the [room API](../../tools/gclsubset/README.md).
A preboot save lacks the live tracking bit and its records may change
during room setup. A static candidate can still be skipped by its branch,
its mission checks or a dungeon variant roll.

## What changed in play

An mGBA Continue replay reached 4006 with timers of 3 for 331D and 331E
in both checksummed save copies. On frame 1435 the single tick reduced
both timers to 2. The game set flags868 to 0x2C. Both hounds initialized
at frames 1445 and 1446 and immediately ran `Dog_ReleaseResources`
(080E5738). The table still had 18 free slots. Changing only the second
ID proved the pair test was decisive. The fresh hound stayed linked and
executed `Dog_Update` (080E56E8) 382 times before the end of the replay.

| Second hound | Path 1 point | Level offset | HUD level | Health | Experience | Last X, Z |
|---|---:|---:|---:|---:|---:|---|
| Fresh ID only | 0 | −1 | 19 | 290 | 124 | 2176, 1902 |
| Fresh ID and script edits | 2 | 4 | 24 | 340 | 147 | 971, 1920 |

`Path_GetPointPositionById` (0821E7EC) received 1,0 and then 1,2 in the
two runs. The predicted starting coordinates are 2176,1664 and 640,1920.
The table shows the later positions after movement. Procedure 15167
computes the encounter level. For the selected dog variant in 1523,
health is 100 + 10 × level. Experience is (100 + 12 × level) × 38 / 100
with integer truncation.
